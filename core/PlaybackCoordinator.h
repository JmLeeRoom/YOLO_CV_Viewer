#pragma once

#include <QObject>
#include <QImage>
#include <QString>
#include "../common/Types.h"

class LocalVideoDecoder;
class PlaybackController;
class PlaybackBar;
class Viewport;
class StatsModel;

/**
 * Upgrade.md C-2: 재생 흐름(로딩/메타/프레임/Stats) 전담.
 * LocalVideoDecoder 시그널 수신 → PlaybackController/PlaybackBar/Viewport/StatsModel 갱신.
 * MainWindow는 need* 시그널만 구독해 m_lastFrameForInference 갱신·updateConnectionDependentUi·log 등만 수행.
 */
class PlaybackCoordinator : public QObject {
    Q_OBJECT
public:
    explicit PlaybackCoordinator(QObject* parent = nullptr);
    ~PlaybackCoordinator() override;

    void setVideoDecoder(LocalVideoDecoder* decoder);
    void setPlaybackController(PlaybackController* controller);
    void setPlaybackBar(PlaybackBar* bar);
    void setViewport(Viewport* viewport);
    void setStatsModel(StatsModel* statsModel);

signals:
    void needFrameForInference(int frameIndex, QImage image);
    void needUpdateConnectionDependentUi();
    void needUpdatePlayPauseAction();
    void needLog(AIViewer::LogLevel level, const QString& message);

private slots:
    void onLoaded(bool success, const QString& errorMessage);
    void onMetadataUpdated(int totalFrames, double fps);
    void onFrameReady(int frameIndex, const QImage& image);
    void onContinuousPlaybackFinished();
    void onPlaybackError(const QString& message);
    void onVideoFrameDiagnostic(const QString& message);

private:
    bool isLiveLikeSource() const;
    void resetPlaybackUi();

    LocalVideoDecoder* m_videoDecoder = nullptr;
    PlaybackController* m_playbackController = nullptr;
    PlaybackBar* m_playbackBar = nullptr;
    Viewport* m_viewport = nullptr;
    StatsModel* m_statsModel = nullptr;
};
