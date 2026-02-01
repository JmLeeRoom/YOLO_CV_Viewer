#pragma once

#include <QFrame>

class QPushButton;
class QSlider;
class QSpinBox;
class QLabel;
class QComboBox;
class QCheckBox;

class PlaybackBar : public QFrame {
    Q_OBJECT
public:
    explicit PlaybackBar(QWidget* parent = nullptr);

    // 상태 설정 (process9: Controller → PlaybackBar)
    void setFrameRange(int min, int max);
    void setTotalFrames(int total);  // setFrameRange(0, total-1)
    void setCurrentFrame(int frame);
    void setPlaying(bool playing);
    void setSpeed(double speed);
    void setFps(double fps);

    // 상태 조회
    int currentFrame() const { return m_currentFrame; }
    int totalFrames() const { return m_totalFrames; }
    bool isPlaying() const { return m_playing; }
    double speed() const { return m_speed; }
    double fps() const { return m_fps; }
    bool isAutoInferOn() const { return m_autoInfer; }

    void setAutoInfer(bool on);
    void setLiveStream(bool live);
    bool isLiveStream() const { return m_liveStream; }

    // 활성화/비활성화
    void setEnabled(bool enabled);

signals:
    void playPauseClicked();
    void playPauseToggled(bool playing);  // process9: 요청된 재생 상태
    void prevFrameClicked();
    void nextFrameClicked();
    void stepRequested(int delta);        // process9: -1 prev, +1 next
    void frameChanged(int frame);
    void speedChanged(double speed);
    void autoInferToggled(bool enabled);  // process9: 재생 중 자동 추론 요청

private slots:
    void onSliderMoved(int value);
    void onSpinBoxChanged(int value);
    void onSpeedComboChanged(int index);

private:
    void setupUi();
    void updateTimecodeLabel();
    void updatePlayPauseButton();
    QString formatTimecode(int frame) const;

    QPushButton* m_btnPrev = nullptr;
    QPushButton* m_btnPlayPause = nullptr;
    QPushButton* m_btnNext = nullptr;
    QSlider* m_slider = nullptr;
    QSpinBox* m_frameSpinBox = nullptr;
    QLabel* m_timecodeLabel = nullptr;
    QComboBox* m_speedCombo = nullptr;
    QCheckBox* m_autoInferCheck = nullptr;
    QLabel* m_liveIndicator = nullptr;

    int m_currentFrame = 0;
    int m_totalFrames = 0;
    bool m_playing = false;
    double m_speed = 1.0;
    double m_fps = 30.0;
    bool m_autoInfer = false;
    bool m_liveStream = false;

    bool m_updatingSlider = false;  // 재귀 방지
};
