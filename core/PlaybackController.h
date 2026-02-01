#pragma once

#include <QObject>

class QTimer;

/**
 * 재생 상태·타이머 관리. MainWindow는 frameChangeRequested(n) 수신 시 프레임 요청/UI 갱신,
 * playbackEnded/playingChanged 수신 시 UI만 갱신.
 */
class PlaybackController : public QObject {
    Q_OBJECT
public:
    explicit PlaybackController(QObject* parent = nullptr);
    ~PlaybackController() override;

    void setVideoInfo(int totalFrames, double fps);
    void setCurrentFrame(int frame);
    void setSpeed(double speed);
    void setLiveStream(bool live);

    int currentFrame() const { return m_currentFrame; }
    int totalFrames() const { return m_totalFrames; }
    double fps() const { return m_fps; }
    double speed() const { return m_speed; }
    bool isPlaying() const { return m_playing; }
    bool isLiveStream() const { return m_liveStream; }

    void startPlayback();
    void stopPlayback();

signals:
    void frameChangeRequested(int frameIndex);
    void playbackEnded();
    void playingChanged(bool playing);

private slots:
    void onTimer();

private:
    void restartTimer();

    QTimer* m_timer = nullptr;
    int m_currentFrame = 0;
    int m_totalFrames = 0;
    double m_fps = 30.0;
    double m_speed = 1.0;
    bool m_playing = false;
    bool m_liveStream = false;
};
