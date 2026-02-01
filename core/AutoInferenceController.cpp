#include "AutoInferenceController.h"
#include <QTimer>

AutoInferenceController::AutoInferenceController(QObject* parent)
    : QObject(parent)
{
    m_byTimeTimer = new QTimer(this);
    m_byTimeTimer->setSingleShot(false);
    connect(m_byTimeTimer, &QTimer::timeout, this, &AutoInferenceController::onByTimeTimeout);
}

AutoInferenceController::~AutoInferenceController() = default;

void AutoInferenceController::setPlaying(bool playing) {
    if (m_playing == playing) return;
    m_playing = playing;
    updateByTimeTimer();
}

void AutoInferenceController::setAutoMode(bool autoMode) {
    if (m_autoMode == autoMode) return;
    m_autoMode = autoMode;
    updateByTimeTimer();
}

void AutoInferenceController::setRateType(AIViewer::RateType type) {
    if (m_rateType == type) return;
    m_rateType = type;
    updateByTimeTimer();
}

void AutoInferenceController::setRate(int value) {
    if (m_rate == value) return;
    m_rate = value;
    updateByTimeTimer();
}

void AutoInferenceController::onFrameReceived(int frameIndex) {
    if (!m_playing || !m_autoMode || m_rateType != AIViewer::RateType::ByFrame || m_rate <= 0)
        return;
    if (frameIndex % m_rate == 0)
        emit needInferenceRequest();
}

void AutoInferenceController::onByTimeTimeout() {
    emit needInferenceRequest();
}

void AutoInferenceController::updateByTimeTimer() {
    if (!m_byTimeTimer) return;
    if (m_playing && m_autoMode && m_rateType == AIViewer::RateType::ByTime && m_rate > 0) {
        int intervalMs = 1000 / m_rate;
        if (intervalMs < 1) intervalMs = 1;
        m_byTimeTimer->setInterval(intervalMs);
        m_byTimeTimer->start();
    } else {
        m_byTimeTimer->stop();
    }
}
