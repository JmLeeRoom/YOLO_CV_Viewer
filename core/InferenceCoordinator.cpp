#include "InferenceCoordinator.h"
#include "TransportClient.h"
#include "RemoteInferenceClient.h"
#include "ServerMessageParser.h"
#include "LocalInferenceEngine.h"
#include "InferenceRequestBuilder.h"

#include <QTimer>
#include <variant>

InferenceCoordinator::InferenceCoordinator(QObject* parent)
    : QObject(parent)
{
    m_dummyTimer = new QTimer(this);
    m_dummyTimer->setSingleShot(true);
    connect(m_dummyTimer, &QTimer::timeout, this, &InferenceCoordinator::onDummyTimerFinished);
}

InferenceCoordinator::~InferenceCoordinator() = default;

void InferenceCoordinator::setTransport(TransportClient* transport) {
    m_transport = transport;
}

void InferenceCoordinator::setInferenceTarget(AIViewer::InferenceTarget target) {
    m_inferenceTarget = target;
}

void InferenceCoordinator::setLocalEngine(LocalInferenceEngine* engine) {
    if (m_localEngine) {
        disconnect(m_localEngine, &LocalInferenceEngine::inferenceFinished,
                   this, &InferenceCoordinator::onLocalInferenceFinished);
        disconnect(m_localEngine, &LocalInferenceEngine::inferenceError,
                   this, &InferenceCoordinator::onLocalInferenceError);
    }
    m_localEngine = engine;
    if (m_localEngine) {
        connect(m_localEngine, &LocalInferenceEngine::inferenceFinished,
                this, &InferenceCoordinator::onLocalInferenceFinished);
        connect(m_localEngine, &LocalInferenceEngine::inferenceError,
                this, &InferenceCoordinator::onLocalInferenceError);
    }
}

void InferenceCoordinator::setRemoteInferenceClient(RemoteInferenceClient* client) {
    if (m_remoteInferenceClient) {
        disconnect(m_remoteInferenceClient, &RemoteInferenceClient::requestFailed,
                   this, &InferenceCoordinator::onRemoteRequestFailed);
    }
    m_remoteInferenceClient = client;
    if (m_remoteInferenceClient) {
        connect(m_remoteInferenceClient, &RemoteInferenceClient::requestFailed,
                this, &InferenceCoordinator::onRemoteRequestFailed);
    }
}

void InferenceCoordinator::requestRemoteInference(const InferenceRequestBuilder::RequestParams& params) {
    if (!m_remoteInferenceClient) return;
    if (m_lastPendingCount >= MaxPendingThreshold) {
        m_pendingRequestQueue.enqueue(params);
        return;
    }
    RemoteInferenceClient::RequestOptions opts = InferenceRequestBuilder::build(params);
    m_remoteInferenceClient->requestInference(opts);
    m_lastPendingCount++;
}

void InferenceCoordinator::tryFlushPendingRequests() {
    while (m_lastPendingCount < MaxPendingThreshold && !m_pendingRequestQueue.isEmpty()) {
        InferenceRequestBuilder::RequestParams params = m_pendingRequestQueue.dequeue();
        RemoteInferenceClient::RequestOptions opts = InferenceRequestBuilder::build(params);
        m_remoteInferenceClient->requestInference(opts);
        m_lastPendingCount++;
    }
}

void InferenceCoordinator::resetRemoteBackpressure() {
    m_lastPendingCount = 0;
    m_pendingRequestQueue.clear();
}

void InferenceCoordinator::requestInference(const QImage& frame) {
    if (m_inferenceTarget == AIViewer::InferenceTarget::Remote
            && m_transport && m_transport->isConnected()) {
        emit needSendInferenceRequest();
        emit needProgress(0, 100);
        emit needPendingCount(1);
        return;
    }
    if (m_inferenceTarget == AIViewer::InferenceTarget::Local
            && m_localEngine && m_localEngine->isLoaded()) {
        emit needProgress(0, 100);
        emit needPendingCount(1);
        m_localEngine->inferAsync(frame);
        return;
    }
    // Local without loaded engine, or disconnected Remote: dummy inference
    emit localDummyRequested();
    emit needProgress(0, 100);
    emit needPendingCount(1);
    m_dummyTimer->start(DummyInferenceDelayMs);
}

void InferenceCoordinator::onLocalInferenceFinished(const QVector<AIViewer::BoundingBox>& boxes) {
    emit needProgress(100, 100);
    emit needPendingCount(0);
    emit localInferenceSucceeded(boxes.size());
    emit needDetections(boxes);
}

void InferenceCoordinator::onLocalInferenceError(const QString& message) {
    emit needProgress(0, 100);
    emit needPendingCount(0);
    emit needLocalError(message);
}

void InferenceCoordinator::loadLocalModel(const QString& modelName) {
    if (!m_localEngine) {
        emit needLocalModelLoadResult(false, modelName);
        return;
    }
    QString name = modelName.trimmed();
    if (name.isEmpty())
        name = QStringLiteral("Tiny");
    bool ok = m_localEngine->loadModel(name);
    emit needLocalModelLoadResult(ok, name);
}

void InferenceCoordinator::onRemoteRequestFailed(int frameId, const QString& error) {
    emit needProgress(0, 100);
    emit needPendingCount(0);
    emit needRemoteRequestFailed(frameId, error);
}

void InferenceCoordinator::onDummyTimerFinished() {
    QVector<AIViewer::BoundingBox> dummyBoxes;
    dummyBoxes.append({QRectF(0.15, 0.2, 0.25, 0.3), QString("person"), 0.95, -1, QColor(), false});
    dummyBoxes.append({QRectF(0.55, 0.35, 0.2, 0.25), QString("car"), 0.87, -1, QColor(), false});
    emit needProgress(100, 100);
    emit needPendingCount(0);
    emit needDetections(dummyBoxes);
}

void InferenceCoordinator::onServerTextMessage(const QString& text) {
    ServerMessageParser::ParsedMessage msg = ServerMessageParser::parse(text);

    std::visit([this](auto&& arg) {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, std::monostate>) {
            (void)arg;
        } else if constexpr (std::is_same_v<T, ServerMessageParser::ParsedCapabilities>) {
            emit needCapabilities(arg.models, arg.devices);
        } else if constexpr (std::is_same_v<T, ServerMessageParser::ParsedResult>) {
            m_lastPendingCount = qMax(0, m_lastPendingCount - 1);
            tryFlushPendingRequests();
            emit needProgress(100, 100);
            emit needPendingCount(m_lastPendingCount);
            emit needStats(arg.latencyMs, arg.queueDepth, arg.droppedFrames, -1, -1.0);
            emit needDetectionsForFrame(arg.frameId, arg.detections);
            emit resultReceived(arg.frameId, arg.detections.size());
        } else if constexpr (std::is_same_v<T, ServerMessageParser::ParsedProgress>) {
            m_lastPendingCount = arg.pending;
            tryFlushPendingRequests();
            emit needPendingCount(arg.pending);
            emit needStats(-1, arg.queueDepth, -1, -1, -1.0);
        } else if constexpr (std::is_same_v<T, ServerMessageParser::ParsedStats>) {
            emit needStats(arg.latencyMs, arg.serverQueueDepth, arg.droppedFrames, arg.rttMs, arg.receiveFps);
        } else if constexpr (std::is_same_v<T, ServerMessageParser::ParsedError>) {
            emit needProgress(0, 100);
            emit needPendingCount(0);
            emit needError(arg.code, arg.message, arg.frameId);
        }
    }, msg);
}
