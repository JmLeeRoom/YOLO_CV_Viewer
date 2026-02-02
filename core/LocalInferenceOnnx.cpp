#include "LocalInferenceOnnx.h"
#include "../common/Types.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include <QMetaObject>
#include <QtConcurrent>
#include <QFuture>
#include <vector>
#include <cmath>
#include <algorithm>

#if HAVE_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace {
constexpr int InputWidth = 640;
constexpr int InputHeight = 640;
constexpr int InputChannels = 3;
constexpr double ConfidenceThreshold = 0.25;
constexpr int MaxDetections = 100;

// COCO 80클래스명 — FilterOverlayPanel 기본 목록과 맞추어 로컬 추론 결과가 클래스 필터를 통과하도록 함
const char* const cocoClassNames[80] = {
    "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat",
    "traffic light", "fire hydrant", "stop sign", "parking meter", "bench", "bird", "cat", "dog", "horse", "sheep", "cow",
    "elephant", "bear", "zebra", "giraffe", "backpack", "umbrella", "handbag", "tie", "suitcase", "frisbee",
    "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove", "skateboard", "surfboard", "tennis racket",
    "bottle", "wine glass", "cup", "fork", "knife", "spoon", "bowl", "banana", "apple", "sandwich",
    "orange", "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch", "potted plant",
    "bed", "dining table", "toilet", "tv", "laptop", "mouse", "remote", "keyboard", "cell phone",
    "microwave", "oven", "toaster", "sink", "refrigerator", "book", "clock", "vase", "scissors", "teddy bear",
    "hair drier", "toothbrush"
};
constexpr int cocoNumClasses = 80;
} // namespace

#if HAVE_ONNXRUNTIME
struct LocalInferenceOnnx::Impl {
    // Ort::Env 지연 생성: MinGW + MSVC DLL 조합 시 생성자에서 초기화하면 0xC0000005 크래시 가능
    std::unique_ptr<Ort::Env> env;
    std::unique_ptr<Ort::Session> session;
    std::vector<std::string> inputNames;
    std::vector<std::string> outputNames;
    std::vector<const char*> inputNamesC;
    std::vector<const char*> outputNamesC;
};
#else
struct LocalInferenceOnnx::Impl {};
#endif

LocalInferenceOnnx::LocalInferenceOnnx(QObject* parent)
    : LocalInferenceEngine(parent)
{
    static bool metaRegistered = false;
    if (!metaRegistered) {
        qRegisterMetaType<QVector<AIViewer::BoundingBox>>("QVector<AIViewer::BoundingBox>");
        metaRegistered = true;
    }
    m_impl = new Impl;
}

LocalInferenceOnnx::~LocalInferenceOnnx() {
    delete m_impl;
    m_impl = nullptr;
    m_loaded = false;
}

#if !HAVE_ONNXRUNTIME
QString LocalInferenceOnnx::resolveModelPath(const QString&) const {
    return QString();
}
bool LocalInferenceOnnx::loadModel(const QString&) {
    qWarning("LocalInferenceOnnx: ONNX Runtime not available (HAVE_ONNXRUNTIME=0). Ensure ONNXRUNTIME_ROOT has include/, lib/, bin/ (or add lib/ and bin/ from prebuilt zip), then reconfigure and rebuild.");
    return false;
}
QVector<AIViewer::BoundingBox> LocalInferenceOnnx::runInferenceSync(const QImage&) {
    return {};
}
void LocalInferenceOnnx::emitInferenceFinished(const QVector<AIViewer::BoundingBox>& boxes) {
    emit inferenceFinished(boxes);
}
void LocalInferenceOnnx::emitInferenceError(const QString& message) {
    emit inferenceError(message);
}
void LocalInferenceOnnx::inferAsync(const QImage&) {
    emit inferenceError(QStringLiteral("ONNX Runtime not available. Add lib/ and bin/ to ONNXRUNTIME_ROOT, reconfigure and rebuild."));
}
#else
QString LocalInferenceOnnx::resolveModelPath(const QString& modelPathOrId) const {
    QString id = modelPathOrId.trimmed().toLower();
    if (id == QStringLiteral("tiny") || id == QStringLiteral("yolo-tiny")) {
        QStringList candidates;
        QString appDir = QCoreApplication::applicationDirPath();
        // 프로젝트 resources/models (exe가 cmake-build-debug 또는 cmake-build-debug/Debug 등에 있을 때 모두 검사)
        candidates << appDir + QStringLiteral("/../resources/models/tiny.onnx");
        candidates << appDir + QStringLiteral("/../../resources/models/tiny.onnx");
        candidates << appDir + QStringLiteral("/models/tiny.onnx");
        candidates << appDir + QStringLiteral("/../models/tiny.onnx");
        candidates << QStringLiteral(":/models/tiny.onnx");
        for (const QString& p : candidates) {
            if (p.startsWith(QStringLiteral(":/"))) {
                if (QFile::exists(p))
                    return p;
            } else if (QFileInfo::exists(p)) {
                return QDir::cleanPath(p);
            }
        }
        return QDir::cleanPath(candidates.first());
    }
    return QDir::cleanPath(modelPathOrId);
}

bool LocalInferenceOnnx::loadModel(const QString& modelPathOrId) {
    if (m_impl->session) {
        m_impl->session.reset();
        m_impl->inputNames.clear();
        m_impl->outputNames.clear();
        m_impl->inputNamesC.clear();
        m_impl->outputNamesC.clear();
        m_loaded = false;
    }

    QString path = resolveModelPath(modelPathOrId);
    if (!path.startsWith(QStringLiteral(":/")) && !QFileInfo::exists(path)) {
        qWarning("LocalInferenceOnnx: model file not found. Resolved path: %s (applicationDirPath: %s)",
                 qPrintable(QDir::toNativeSeparators(path)),
                 qPrintable(QDir::toNativeSeparators(QCoreApplication::applicationDirPath())));
        return false;
    }

    try {
        if (!m_impl->env) {
            m_impl->env = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "ai_viewer");
        }
        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads(1);
        opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);

        if (path.startsWith(QStringLiteral(":/"))) {
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly))
                return false;
            QByteArray modelBytes = f.readAll();
            f.close();
            m_impl->session = std::make_unique<Ort::Session>(
                *m_impl->env,
                modelBytes.constData(),
                static_cast<size_t>(modelBytes.size()),
                opts
            );
        } else {
#if defined(_WIN32) && defined(UNICODE)
            std::wstring wpath = path.toStdWString();
            m_impl->session = std::make_unique<Ort::Session>(
                *m_impl->env,
                wpath.c_str(),
                opts
            );
#else
            m_impl->session = std::make_unique<Ort::Session>(
                *m_impl->env,
                path.toStdString().c_str(),
                opts
            );
#endif
        }

        std::vector<std::string> inputNamesVec = m_impl->session->GetInputNames();
        for (const auto& name : inputNamesVec) {
            m_impl->inputNames.push_back(name);
            m_impl->inputNamesC.push_back(m_impl->inputNames.back().c_str());
        }
        std::vector<std::string> outputNamesVec = m_impl->session->GetOutputNames();
        for (const auto& name : outputNamesVec) {
            m_impl->outputNames.push_back(name);
            m_impl->outputNamesC.push_back(m_impl->outputNames.back().c_str());
        }

        m_modelPath = path;
        m_loaded = true;
        return true;
    } catch (const Ort::Exception& e) {
        m_loaded = false;
        qWarning("LocalInferenceOnnx: ONNX session load failed: %s", e.what());
        return false;
    }
}

static void imageToInputTensor(const QImage& image, std::vector<float>& outData) {
    outData.resize(1 * InputChannels * InputHeight * InputWidth);
    QImage scaled = image.scaled(InputWidth, InputHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (scaled.format() != QImage::Format_RGB888)
        scaled = scaled.convertToFormat(QImage::Format_RGB888);

    for (int y = 0; y < InputHeight; ++y) {
        const uchar* row = scaled.constScanLine(y);
        for (int x = 0; x < InputWidth; ++x) {
            int base = x * 3;  // row가 이미 y행 시작이므로 행 오프셋은 x만 사용
            float r = row[base + 0] / 255.f;
            float g = row[base + 1] / 255.f;
            float b = row[base + 2] / 255.f;
            outData[0 * InputHeight * InputWidth + y * InputWidth + x] = r;
            outData[1 * InputHeight * InputWidth + y * InputWidth + x] = g;
            outData[2 * InputHeight * InputWidth + y * InputWidth + x] = b;
        }
    }
}

static QVector<AIViewer::BoundingBox> parseYoloOutput(
    const float* data, int dim0, int dim1,
    double confThresh, int maxDet)
{
    QVector<AIViewer::BoundingBox> boxes;
    int numProposals, numValuesPerProposal;
    bool rowMajor;
    if (dim0 >= 4 + 1 && dim1 >= 4 + 1) {
        if (dim0 < dim1) {
            numProposals = dim1;
            numValuesPerProposal = dim0;
            rowMajor = false;
        } else {
            numProposals = dim0;
            numValuesPerProposal = dim1;
            rowMajor = true;
        }
    } else {
        return boxes;
    }
    int numClasses = numValuesPerProposal - 4;
    for (int i = 0; i < numProposals && boxes.size() < maxDet; ++i) {
        float cx, cy, w, h;
        int bestClass = 0;
        float bestScore = 0.f;
        if (rowMajor) {
            const float* row = data + i * numValuesPerProposal;
            cx = row[0]; cy = row[1]; w = row[2]; h = row[3];
            for (int c = 0; c < numClasses; ++c) {
                float s = row[4 + c];
                if (s > bestScore) { bestScore = s; bestClass = c; }
            }
        } else {
            cx = data[0 * numProposals + i];
            cy = data[1 * numProposals + i];
            w = data[2 * numProposals + i];
            h = data[3 * numProposals + i];
            for (int c = 0; c < numClasses; ++c) {
                float s = data[(4 + c) * numProposals + i];
                if (s > bestScore) { bestScore = s; bestClass = c; }
            }
        }
        if (bestScore < static_cast<float>(confThresh))
            continue;
        float x = cx - w * 0.5f;
        float y = cy - h * 0.5f;
        x = std::max(0.f, std::min(1.f, x));
        y = std::max(0.f, std::min(1.f, y));
        w = std::max(0.f, std::min(1.f, w));
        h = std::max(0.f, std::min(1.f, h));
        AIViewer::BoundingBox box;
        box.rect = QRectF(static_cast<qreal>(x), static_cast<qreal>(y), static_cast<qreal>(w), static_cast<qreal>(h));
        if (bestClass >= 0 && bestClass < cocoNumClasses)
            box.className = QString::fromUtf8(cocoClassNames[bestClass]);
        else
            box.className = QStringLiteral("class_%1").arg(bestClass);
        box.score = static_cast<double>(bestScore);
        box.trackId = -1;
        box.color = QColor();
        box.selected = false;
        boxes.append(box);
    }
    return boxes;
}

QVector<AIViewer::BoundingBox> LocalInferenceOnnx::runInferenceSync(const QImage& image) {
    QMutexLocker lock(&m_inferMutex);
    if (!m_impl->session || image.isNull())
        return {};

    std::vector<float> inputData;
    imageToInputTensor(image, inputData);

    std::vector<int64_t> inputShape = {1, InputChannels, InputHeight, InputWidth};
    size_t inputTensorSize = inputData.size() * sizeof(float);

    Ort::MemoryInfo memoryInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
        memoryInfo,
        inputData.data(),
        inputData.size(),
        inputShape.data(),
        inputShape.size()
    );

    auto outputTensors = m_impl->session->Run(
        Ort::RunOptions{nullptr},
        m_impl->inputNamesC.data(),
        &inputTensor,
        1,
        m_impl->outputNamesC.data(),
        m_impl->outputNamesC.size()
    );

    if (outputTensors.empty())
        return {};

    const Ort::Value& out = outputTensors[0];
    auto shape = out.GetTensorTypeAndShapeInfo().GetShape();
    const float* outData = out.GetTensorData<float>();
    int totalElements = static_cast<int>(out.GetTensorTypeAndShapeInfo().GetElementCount());

    int numRows, numCols;
    if (shape.size() == 3) {
        numRows = static_cast<int>(shape[1]);
        numCols = static_cast<int>(shape[2]);
    } else if (shape.size() == 2) {
        numRows = static_cast<int>(shape[0]);
        numCols = static_cast<int>(shape[1]);
    } else {
        return {};
    }

    if (numRows * numCols > totalElements)
        return {};

    return parseYoloOutput(outData, numRows, numCols, ConfidenceThreshold, MaxDetections);
}

void LocalInferenceOnnx::emitInferenceFinished(const QVector<AIViewer::BoundingBox>& boxes) {
    emit inferenceFinished(boxes);
}

void LocalInferenceOnnx::emitInferenceError(const QString& message) {
    emit inferenceError(message);
}

void LocalInferenceOnnx::inferAsync(const QImage& image) {
    if (!m_loaded) {
        emit inferenceError(QStringLiteral("Model not loaded."));
        return;
    }

    QFuture<void> future = QtConcurrent::run([this, image]() {
        try {
            QVector<AIViewer::BoundingBox> boxes = runInferenceSync(image);
            QMetaObject::invokeMethod(
                this,
                "emitInferenceFinished",
                Qt::QueuedConnection,
                Q_ARG(QVector<AIViewer::BoundingBox>, boxes)
            );
        } catch (const Ort::Exception& e) {
            QString msg = QString::fromUtf8(e.what());
            QMetaObject::invokeMethod(
                this,
                "emitInferenceError",
                Qt::QueuedConnection,
                Q_ARG(QString, msg)
            );
        } catch (...) {
            QMetaObject::invokeMethod(
                this,
                "emitInferenceError",
                Qt::QueuedConnection,
                Q_ARG(QString, QStringLiteral("Inference failed."))
            );
        }
    });
    Q_UNUSED(future);
}
#endif
