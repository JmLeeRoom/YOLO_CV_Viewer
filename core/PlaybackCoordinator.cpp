#include "PlaybackCoordinator.h"
#include "LocalVideoDecoder.h"
#include "PlaybackController.h"
#include "StatsModel.h"
#include "../widgets/Viewport.h"
#include "../widgets/PlaybackBar.h"

PlaybackCoordinator::PlaybackCoordinator(QObject* parent)
    : QObject(parent)
{
}

PlaybackCoordinator::~PlaybackCoordinator() = default;

void PlaybackCoordinator::setVideoDecoder(LocalVideoDecoder* decoder) {
    if (m_videoDecoder) {
        disconnect(m_videoDecoder, &LocalVideoDecoder::loaded, this, &PlaybackCoordinator::onLoaded);
        disconnect(m_videoDecoder, &LocalVideoDecoder::metadataUpdated, this, &PlaybackCoordinator::onMetadataUpdated);
        disconnect(m_videoDecoder, &LocalVideoDecoder::frameReady, this, &PlaybackCoordinator::onFrameReady);
        disconnect(m_videoDecoder, &LocalVideoDecoder::continuousPlaybackFinished, this, &PlaybackCoordinator::onContinuousPlaybackFinished);
        disconnect(m_videoDecoder, &LocalVideoDecoder::playbackError, this, &PlaybackCoordinator::onPlaybackError);
        disconnect(m_videoDecoder, &LocalVideoDecoder::videoFrameDiagnostic, this, &PlaybackCoordinator::onVideoFrameDiagnostic);
    }
    m_videoDecoder = decoder;
    if (m_videoDecoder) {
        connect(m_videoDecoder, &LocalVideoDecoder::loaded, this, &PlaybackCoordinator::onLoaded);
        connect(m_videoDecoder, &LocalVideoDecoder::metadataUpdated, this, &PlaybackCoordinator::onMetadataUpdated);
        connect(m_videoDecoder, &LocalVideoDecoder::frameReady, this, &PlaybackCoordinator::onFrameReady);
        connect(m_videoDecoder, &LocalVideoDecoder::continuousPlaybackFinished, this, &PlaybackCoordinator::onContinuousPlaybackFinished);
        connect(m_videoDecoder, &LocalVideoDecoder::playbackError, this, &PlaybackCoordinator::onPlaybackError);
        connect(m_videoDecoder, &LocalVideoDecoder::videoFrameDiagnostic, this, &PlaybackCoordinator::onVideoFrameDiagnostic);
    }
}

void PlaybackCoordinator::setPlaybackController(PlaybackController* controller) {
    m_playbackController = controller;
}

void PlaybackCoordinator::setPlaybackBar(PlaybackBar* bar) {
    m_playbackBar = bar;
}

void PlaybackCoordinator::setViewport(Viewport* viewport) {
    m_viewport = viewport;
}

void PlaybackCoordinator::setStatsModel(StatsModel* statsModel) {
    m_statsModel = statsModel;
}

bool PlaybackCoordinator::isLiveLikeSource() const {
    return m_videoDecoder && m_videoDecoder->isLoaded() && m_videoDecoder->isLiveStream();
}

void PlaybackCoordinator::resetPlaybackUi() {
    if (m_playbackController) {
        m_playbackController->stopPlayback();
        m_playbackController->setLiveStream(false);
        m_playbackController->setVideoInfo(0, 30.0);
    }
    if (m_playbackBar) {
        m_playbackBar->setPlaying(false);
        m_playbackBar->setLiveStream(false);
        m_playbackBar->setFrameRange(0, 0);
        m_playbackBar->setCurrentFrame(0);
    }
    if (m_statsModel) {
        m_statsModel->setFrame(0, 0);
        m_statsModel->setSendFPS(-1);
        m_statsModel->setReceiveFPS(-1);
    }
    if (m_viewport)
        m_viewport->clearFrame();
}

void PlaybackCoordinator::onLoaded(bool success, const QString& errorMessage) {
    if (m_playbackController)
        m_playbackController->stopPlayback();
    emit needUpdatePlayPauseAction();
    if (m_playbackBar)
        m_playbackBar->setPlaying(false);

    if (!success) {
        emit needLog(AIViewer::LogLevel::Error, tr("영상 로드 실패: %1").arg(errorMessage));
        resetPlaybackUi();
        emit needUpdateConnectionDependentUi();
        return;
    }

    int totalFrames = m_videoDecoder->totalFrames();
    double fps = m_videoDecoder->fps();
    bool live = isLiveLikeSource();
    bool unknownDuration = m_videoDecoder->isUnknownDuration();

    if (m_playbackController) {
        m_playbackController->setLiveStream(live);
        m_playbackController->setVideoInfo(totalFrames, fps);
        m_playbackController->setCurrentFrame(0);
    }
    if (m_playbackBar) {
        m_playbackBar->setLiveStream(live);
        m_playbackBar->setFps(fps);
        if (!live) {
            if (unknownDuration) {
                m_playbackBar->setFrameRange(0, 0);
                m_playbackBar->setCurrentFrame(0);
                emit needLog(AIViewer::LogLevel::Warning,
                    tr("duration을 읽지 못했습니다. 재생만 가능하며 seek/step은 비활성화됩니다."));
                emit needLog(AIViewer::LogLevel::Warning,
                    tr("조치: Qt Maintenance Tool에서 Qt Multimedia+FFmpeg 설치, windeployqt로 plugins 복사, 또는 실행 시 QT_MEDIA_BACKEND=ffmpeg 설정. "
                       "VLC 등 다른 미디어 앱 설치 시 시스템 디코더가 바뀌어 FFmpeg 대신 WMF 등이 쓰일 수 있음 — QT_MEDIA_BACKEND=ffmpeg 로 우회 가능."));
            } else {
                m_playbackBar->setFrameRange(0, qMax(0, totalFrames - 1));
                m_playbackBar->setCurrentFrame(0);
            }
        } else {
            m_playbackBar->setFrameRange(0, 0);
            m_playbackBar->setCurrentFrame(0);
        }
    }
    if (m_statsModel) {
        m_statsModel->setFrame(0, live || unknownDuration ? 0 : totalFrames);
        m_statsModel->setSendFPS(fps);
        m_statsModel->setReceiveFPS(-1);
    }
    m_videoDecoder->requestFrame(0);
    emit needUpdateConnectionDependentUi();

    if (live)
        emit needLog(AIViewer::LogLevel::Info, tr("라이브 스트림 로드됨 (fps: %1)").arg(fps, 0, 'f', 1));
}

void PlaybackCoordinator::onMetadataUpdated(int totalFrames, double fps) {
    bool live = isLiveLikeSource();
    if (m_playbackController) {
        m_playbackController->setLiveStream(live);
    }
    if (m_playbackBar) {
        m_playbackBar->setLiveStream(live);
        if (!live && totalFrames > 0 && fps > 0) {
            if (m_playbackController)
                m_playbackController->setVideoInfo(totalFrames, fps);
            m_playbackBar->setFps(fps);
            m_playbackBar->setFrameRange(0, qMax(0, totalFrames - 1));
            if (m_statsModel)
                m_statsModel->setFrame(m_playbackBar->currentFrame(), totalFrames);
        }
    }
}

void PlaybackCoordinator::onFrameReady(int frameIndex, const QImage& image) {
    if (m_viewport)
        m_viewport->setFrame(image);
    emit needFrameForInference(frameIndex, image.copy());

    bool live = isLiveLikeSource();
    bool unknownDuration = m_videoDecoder && m_videoDecoder->isUnknownDuration();
    int totalFrames = m_playbackController ? m_playbackController->totalFrames() : 0;

    if (m_playbackBar && !live && !unknownDuration)
        m_playbackBar->setCurrentFrame(frameIndex);
    if (m_statsModel)
        m_statsModel->setFrame(frameIndex, live || unknownDuration ? 0 : totalFrames);
    if (m_videoDecoder && m_videoDecoder->isContinuousPlayback() && m_playbackController)
        m_playbackController->setCurrentFrame(frameIndex);
}

void PlaybackCoordinator::onContinuousPlaybackFinished() {
    if (m_playbackController)
        m_playbackController->stopPlayback();
    if (m_statsModel) {
        m_statsModel->setSendFPS(-1);
        m_statsModel->setReceiveFPS(-1);
    }
    emit needLog(AIViewer::LogLevel::Info, tr("재생 끝"));
}

void PlaybackCoordinator::onPlaybackError(const QString& message) {
    if (!message.isEmpty())
        emit needLog(AIViewer::LogLevel::Warning, tr("미디어 오류: %1").arg(message));
}

void PlaybackCoordinator::onVideoFrameDiagnostic(const QString& message) {
    emit needLog(AIViewer::LogLevel::Warning, tr("[비디오 프레임] %1").arg(message));
}
