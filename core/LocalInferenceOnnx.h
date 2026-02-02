#pragma once

#include "LocalInferenceEngine.h"
#include <QString>
#include <QMutex>

/**
 * ONNX Runtime 기반 로컬 추론 엔진 (AI.md Phase 2).
 * loadModel("Tiny") → resources/models/tiny.onnx 또는 실행 경로 기준 models/tiny.onnx 로드.
 * inferAsync: 별도 스레드에서 전처리·Run·후처리 후 inferenceFinished(boxes) 발생.
 */
class LocalInferenceOnnx : public LocalInferenceEngine {
    Q_OBJECT
public:
    explicit LocalInferenceOnnx(QObject* parent = nullptr);
    ~LocalInferenceOnnx() override;

    bool loadModel(const QString& modelPathOrId) override;
    bool isLoaded() const override { return m_loaded; }
    void inferAsync(const QImage& image) override;

private slots:
    void emitInferenceFinished(const QVector<AIViewer::BoundingBox>& boxes);
    void emitInferenceError(const QString& message);

private:
    QString resolveModelPath(const QString& modelPathOrId) const;
    QVector<AIViewer::BoundingBox> runInferenceSync(const QImage& image);

    class Impl;  // ONNX Runtime 타입 숨김 (헤더에 Ort 포함 최소화)
    Impl* m_impl = nullptr;
    QMutex m_inferMutex;
    bool m_loaded = false;
    QString m_modelPath;
};
