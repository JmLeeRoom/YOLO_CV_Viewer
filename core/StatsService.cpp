#include "StatsService.h"
#include "StatsModel.h"

#include <QtCore/qdatetime.h>

StatsService::StatsService(QObject* parent)
    : QObject(parent)
{
}

StatsService::~StatsService() = default;

void StatsService::setStatsModel(StatsModel* model) {
    m_statsModel = model;
}

void StatsService::feedRequestSent(int frameId) {
    m_requestTimes.insert(frameId, QDateTime::currentMSecsSinceEpoch());
}

void StatsService::feedResultReceived(int frameId) {
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    qint64 requestTime = m_requestTimes.value(frameId, now);
    m_requestTimes.remove(frameId);
    int latencyMs = static_cast<int>(now - requestTime);
    if (latencyMs < 0)
        latencyMs = 0;

    m_resultTimestamps.append(now);
    while (m_resultTimestamps.size() > kReceiveFpsWindowSize)
        m_resultTimestamps.removeFirst();

    if (m_statsModel)
        m_statsModel->setLatency(latencyMs);
    updateReceiveFpsFromWindow();
}

void StatsService::feedServerStats(int latencyMs, int queueDepth, int droppedFrames, int rttMs, double receiveFps) {
    if (!m_statsModel) return;
    if (latencyMs >= 0)
        m_statsModel->setLatency(latencyMs);
    if (queueDepth >= 0)
        m_statsModel->setServerQueueDepth(queueDepth);
    if (droppedFrames >= 0)
        m_statsModel->setDroppedFrames(droppedFrames);
    if (rttMs >= 0)
        m_statsModel->setRTT(rttMs);
    if (receiveFps >= 0)
        m_statsModel->setReceiveFPS(receiveFps);
}

void StatsService::updateReceiveFpsFromWindow() {
    if (!m_statsModel || m_resultTimestamps.size() < 2)
        return;
    qint64 span = m_resultTimestamps.last() - m_resultTimestamps.first();
    if (span <= 0)
        return;
    double fps = 1000.0 * (m_resultTimestamps.size() - 1) / span;
    m_statsModel->setReceiveFPS(fps);
}
