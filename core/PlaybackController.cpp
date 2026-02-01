#include "PlaybackController.h"
#include <QTimer>
#include <QtMath>

PlaybackController::PlaybackController(QObject* parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setSingleShot(false);
    connect(m_timer, &QTimer::timeout, this, &PlaybackController::onTimer);
}

PlaybackController::~PlaybackController() = default;

void PlaybackController::setVideoInfo(int totalFrames, double fps) {
    m_totalFrames = totalFrames;
    m_fps = fps > 0 ? fps : 30.0;
    m_currentFrame = 0;
}

void PlaybackController::setCurrentFrame(int frame) {
    if (frame < 0) frame = 0;
    if (!m_liveStream && m_totalFrames > 0 && frame >= m_totalFrames)
        frame = m_totalFrames - 1;
    m_currentFrame = frame;
}

void PlaybackController::setLiveStream(bool live) {
    m_liveStream = live;
}

void PlaybackController::setSpeed(double speed) {
    m_speed = speed > 0 ? speed : 1.0;
    if (m_playing)
        restartTimer();
}

void PlaybackController::startPlayback() {
    if (m_playing) return;
    if (m_totalFrames <= 0 || m_fps <= 0) return;
    m_playing = true;
    emit playingChanged(true);
    restartTimer();
}

void PlaybackController::stopPlayback() {
    if (!m_playing) return;
    m_playing = false;
    m_timer->stop();
    emit playingChanged(false);
}

void PlaybackController::onTimer() {
    if (m_totalFrames <= 0) {
        stopPlayback();
        return;
    }
    int next = m_currentFrame + 1;
    if (!m_liveStream && next >= m_totalFrames) {
        stopPlayback();
        emit playbackEnded();
        return;
    }
    m_currentFrame = next;
    emit frameChangeRequested(next);
}

void PlaybackController::restartTimer() {
    if (!m_timer || m_totalFrames <= 0 || m_fps <= 0) return;
    double s = m_speed > 0 ? m_speed : 1.0;
    int intervalMs = qRound((1000.0 / m_fps) / s);
    if (intervalMs < 1) intervalMs = 1;
    m_timer->start(intervalMs);
}
