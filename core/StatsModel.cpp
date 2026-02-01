#include "StatsModel.h"

StatsModel::StatsModel(QObject* parent)
    : QObject(parent)
{
}

void StatsModel::setConnectionStatus(AIViewer::ConnectionState state) {
    if (m_connectionStatus == state) return;
    m_connectionStatus = state;
    emit connectionStatusChanged(m_connectionStatus);
}

void StatsModel::setRTT(int ms) {
    if (m_rttMs == ms) return;
    m_rttMs = ms;
    emit rttChanged(m_rttMs);
}

void StatsModel::setLatency(int ms) {
    if (m_latencyMs == ms) return;
    m_latencyMs = ms;
    emit latencyChanged(m_latencyMs);
}

void StatsModel::setSendFPS(double fps) {
    if (qFuzzyCompare(m_sendFps, fps)) return;
    m_sendFps = fps;
    emit sendFpsChanged(m_sendFps);
}

void StatsModel::setReceiveFPS(double fps) {
    if (qFuzzyCompare(m_receiveFps, fps)) return;
    m_receiveFps = fps;
    emit receiveFpsChanged(m_receiveFps);
}

void StatsModel::setFrame(int current, int total) {
    if (m_currentFrame == current && m_totalFrames == total) return;
    m_currentFrame = current;
    m_totalFrames = total;
    emit frameChanged(m_currentFrame, m_totalFrames);
}

void StatsModel::setResolution(int width, int height) {
    if (m_resolutionWidth == width && m_resolutionHeight == height) return;
    m_resolutionWidth = width;
    m_resolutionHeight = height;
    emit resolutionChanged(m_resolutionWidth, m_resolutionHeight);
}

void StatsModel::setDroppedFrames(int count) {
    if (m_droppedFrames == count) return;
    m_droppedFrames = count;
    emit droppedFramesChanged(m_droppedFrames);
}

void StatsModel::setServerQueueDepth(int depth) {
    if (m_serverQueueDepth == depth) return;
    m_serverQueueDepth = depth;
    emit serverQueueDepthChanged(m_serverQueueDepth);
}

void StatsModel::reset() {
    m_connectionStatus = AIViewer::ConnectionState::Disconnected;
    m_rttMs = -1;
    m_latencyMs = -1;
    m_sendFps = -1.0;
    m_receiveFps = -1.0;
    m_currentFrame = 0;
    m_totalFrames = 0;
    m_resolutionWidth = 0;
    m_resolutionHeight = 0;
    m_droppedFrames = 0;
    m_serverQueueDepth = 0;
    emit resetRequested();
}
