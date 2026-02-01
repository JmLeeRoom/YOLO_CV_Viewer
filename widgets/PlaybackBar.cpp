#include "PlaybackBar.h"
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QLabel>
#include <QComboBox>
#include <QCheckBox>
#include <QStyle>
#include <QApplication>

PlaybackBar::PlaybackBar(QWidget* parent)
    : QFrame(parent)
{
    setupUi();
}

void PlaybackBar::setupUi() {
    setObjectName("PlaybackBar");
    setFixedHeight(48);
    setFrameStyle(QFrame::StyledPanel);
    setStyleSheet(R"(
        #PlaybackBar {
            background-color: #2d2d2d;
            border: none;
            border-top: 1px solid #3d3d3d;
        }
        QPushButton {
            background-color: #3d3d3d;
            border: 1px solid #4d4d4d;
            border-radius: 4px;
            padding: 4px 8px;
            color: #ffffff;
            min-width: 32px;
        }
        QPushButton:hover {
            background-color: #4d4d4d;
        }
        QPushButton:pressed {
            background-color: #5d5d5d;
        }
        QPushButton:disabled {
            background-color: #2d2d2d;
            color: #666666;
        }
        QSlider::groove:horizontal {
            border: 1px solid #4d4d4d;
            height: 6px;
            background: #3d3d3d;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #0078d4;
            border: none;
            width: 14px;
            height: 14px;
            margin: -4px 0;
            border-radius: 7px;
        }
        QSlider::handle:horizontal:hover {
            background: #1a8cff;
        }
        QSpinBox {
            background-color: #3d3d3d;
            border: 1px solid #4d4d4d;
            border-radius: 4px;
            padding: 2px 4px;
            color: #ffffff;
        }
        QComboBox {
            background-color: #3d3d3d;
            border: 1px solid #4d4d4d;
            border-radius: 4px;
            padding: 2px 8px;
            color: #ffffff;
            min-width: 60px;
        }
        QComboBox::drop-down {
            border: none;
        }
        QComboBox QAbstractItemView {
            background-color: #3d3d3d;
            color: #ffffff;
            selection-background-color: #0078d4;
        }
        QLabel {
            color: #cccccc;
        }
    )");

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 4);
    layout->setSpacing(8);

    auto* style = QApplication::style();

    // 이전 버튼
    m_btnPrev = new QPushButton(this);
    m_btnPrev->setIcon(style->standardIcon(QStyle::SP_MediaSkipBackward));
    m_btnPrev->setToolTip(tr("이전 프레임 (←)"));
    m_btnPrev->setShortcut(Qt::Key_Left);
    connect(m_btnPrev, &QPushButton::clicked, this, [this]() {
        emit prevFrameClicked();
        emit stepRequested(-1);
    });
    layout->addWidget(m_btnPrev);

    // 재생/일시정지 버튼
    m_btnPlayPause = new QPushButton(this);
    m_btnPlayPause->setIcon(style->standardIcon(QStyle::SP_MediaPlay));
    m_btnPlayPause->setToolTip(tr("재생/일시정지 (Space)"));
    connect(m_btnPlayPause, &QPushButton::clicked, this, [this]() {
        emit playPauseClicked();
        // playPauseToggled 제거: MainWindow에서 playPauseClicked → onPlayPause()로 단일 경로 처리.
        // 동일 클릭에서 playPauseToggled(true) 후 playPauseClicked가 오면 isPlaying()이 이미 true라 onPlayPause()가 pause 호출해 즉시 일시정지되는 문제 방지.
    });
    layout->addWidget(m_btnPlayPause);

    // 다음 버튼
    m_btnNext = new QPushButton(this);
    m_btnNext->setIcon(style->standardIcon(QStyle::SP_MediaSkipForward));
    m_btnNext->setToolTip(tr("다음 프레임 (→)"));
    m_btnNext->setShortcut(Qt::Key_Right);
    connect(m_btnNext, &QPushButton::clicked, this, [this]() {
        emit nextFrameClicked();
        emit stepRequested(1);
    });
    layout->addWidget(m_btnNext);

    layout->addSpacing(8);

    // 타임코드 라벨
    m_timecodeLabel = new QLabel("00:00 / 00:00", this);
    m_timecodeLabel->setMinimumWidth(100);
    layout->addWidget(m_timecodeLabel);

    // LIVE 인디케이터 (라이브 스트림 전용, 기본 숨김)
    m_liveIndicator = new QLabel(this);
    m_liveIndicator->setText(tr(" LIVE "));
    m_liveIndicator->setStyleSheet(
        "background-color: #cc0000; color: white; font-weight: bold; "
        "border-radius: 3px; padding: 2px 6px; font-size: 11px;");
    m_liveIndicator->setVisible(false);
    layout->addWidget(m_liveIndicator);

    // 슬라이더
    m_slider = new QSlider(Qt::Horizontal, this);
    m_slider->setRange(0, 0);
    m_slider->setValue(0);
    connect(m_slider, &QSlider::sliderMoved, this, &PlaybackBar::onSliderMoved);
    connect(m_slider, &QSlider::valueChanged, this, [this](int value) {
        if (!m_updatingSlider && !m_slider->isSliderDown()) {
            onSliderMoved(value);
        }
    });
    layout->addWidget(m_slider, 1);  // stretch

    // 프레임 스핀박스
    m_frameSpinBox = new QSpinBox(this);
    m_frameSpinBox->setRange(0, 0);
    m_frameSpinBox->setValue(0);
    m_frameSpinBox->setMinimumWidth(70);
    m_frameSpinBox->setToolTip(tr("현재 프레임"));
    connect(m_frameSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &PlaybackBar::onSpinBoxChanged);
    layout->addWidget(m_frameSpinBox);

    layout->addSpacing(8);

    // 속도 콤보박스
    auto* speedLabel = new QLabel(tr("Speed:"), this);
    layout->addWidget(speedLabel);

    m_speedCombo = new QComboBox(this);
    m_speedCombo->addItem("0.25x", 0.25);
    m_speedCombo->addItem("0.5x", 0.5);
    m_speedCombo->addItem("1x", 1.0);
    m_speedCombo->addItem("1.5x", 1.5);
    m_speedCombo->addItem("2x", 2.0);
    m_speedCombo->addItem("4x", 4.0);
    m_speedCombo->setCurrentIndex(2);  // 1x
    m_speedCombo->setToolTip(tr("재생 속도"));
    connect(m_speedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PlaybackBar::onSpeedComboChanged);
    layout->addWidget(m_speedCombo);

    // process9: Auto infer 토글 (재생 중 자동 추론 요청)
    m_autoInferCheck = new QCheckBox(tr("Auto infer"), this);
    m_autoInferCheck->setToolTip(tr("재생 중 자동 추론 요청"));
    m_autoInferCheck->setChecked(false);
    connect(m_autoInferCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_autoInfer = checked;
        emit autoInferToggled(checked);
    });
    layout->addWidget(m_autoInferCheck);

    updatePlayPauseButton();
    updateTimecodeLabel();
}

void PlaybackBar::setFrameRange(int min, int max) {
    m_totalFrames = max;
    m_slider->setRange(min, max);
    m_frameSpinBox->setRange(min, max);
    updateTimecodeLabel();
}

void PlaybackBar::setTotalFrames(int total) {
    setFrameRange(0, qMax(0, total - 1));
}

void PlaybackBar::setCurrentFrame(int frame) {
    if (m_currentFrame == frame) return;
    m_currentFrame = frame;

    m_updatingSlider = true;
    m_slider->setValue(frame);
    m_frameSpinBox->setValue(frame);
    m_updatingSlider = false;

    updateTimecodeLabel();
    emit frameChanged(m_currentFrame);
}

void PlaybackBar::setPlaying(bool playing) {
    if (m_playing == playing) return;
    m_playing = playing;
    updatePlayPauseButton();
    // process9: 재생 중 Step 버튼 비활성 (live mode에서는 항상 숨김)
    if (!m_liveStream) {
        if (m_btnPrev) m_btnPrev->setEnabled(!playing);
        if (m_btnNext) m_btnNext->setEnabled(!playing);
    }
}

void PlaybackBar::setSpeed(double speed) {
    m_speed = speed;

    // 콤보박스에서 해당 속도 찾기
    for (int i = 0; i < m_speedCombo->count(); ++i) {
        if (qFuzzyCompare(m_speedCombo->itemData(i).toDouble(), speed)) {
            m_speedCombo->setCurrentIndex(i);
            break;
        }
    }
}

void PlaybackBar::setFps(double fps) {
    m_fps = fps > 0 ? fps : 30.0;
    updateTimecodeLabel();
}

void PlaybackBar::setAutoInfer(bool on) {
    if (m_autoInfer == on) return;
    m_autoInfer = on;
    if (m_autoInferCheck) m_autoInferCheck->setChecked(on);
}

void PlaybackBar::setLiveStream(bool live) {
    if (m_liveStream == live) return;
    m_liveStream = live;

    if (m_liveIndicator) m_liveIndicator->setVisible(live);

    if (live) {
        // Hide seek controls for live streams
        m_slider->setVisible(false);
        m_frameSpinBox->setVisible(false);
        m_btnPrev->setVisible(false);
        m_btnNext->setVisible(false);
        m_timecodeLabel->setVisible(false);
    } else {
        // Restore controls for local file mode
        m_slider->setVisible(true);
        m_frameSpinBox->setVisible(true);
        m_btnPrev->setVisible(true);
        m_btnNext->setVisible(true);
        m_timecodeLabel->setVisible(true);
    }
}

void PlaybackBar::setEnabled(bool enabled) {
    m_btnPlayPause->setEnabled(enabled);
    m_speedCombo->setEnabled(enabled);
    if (m_autoInferCheck) m_autoInferCheck->setEnabled(enabled);

    if (m_liveStream) {
        // In live mode, seek controls are hidden
        m_btnPrev->setVisible(false);
        m_btnNext->setVisible(false);
        m_slider->setVisible(false);
        m_frameSpinBox->setVisible(false);
    } else {
        m_btnPrev->setVisible(true);
        m_btnNext->setVisible(true);
        m_slider->setVisible(true);
        m_frameSpinBox->setVisible(true);
        m_btnPrev->setEnabled(enabled && !m_playing);
        m_btnNext->setEnabled(enabled && !m_playing);
        m_slider->setEnabled(enabled);
        m_frameSpinBox->setEnabled(enabled);
    }
}

void PlaybackBar::onSliderMoved(int value) {
    if (m_updatingSlider) return;
    m_currentFrame = value;
    m_updatingSlider = true;
    m_frameSpinBox->setValue(value);
    m_updatingSlider = false;
    updateTimecodeLabel();
    emit frameChanged(value);
}

void PlaybackBar::onSpinBoxChanged(int value) {
    if (m_updatingSlider) return;
    m_currentFrame = value;
    m_updatingSlider = true;
    m_slider->setValue(value);
    m_updatingSlider = false;
    updateTimecodeLabel();
    emit frameChanged(value);
}

void PlaybackBar::onSpeedComboChanged(int index) {
    double speed = m_speedCombo->itemData(index).toDouble();
    if (!qFuzzyCompare(m_speed, speed)) {
        m_speed = speed;
        emit speedChanged(speed);
    }
}

void PlaybackBar::updatePlayPauseButton() {
    auto* style = QApplication::style();
    if (m_playing) {
        m_btnPlayPause->setIcon(style->standardIcon(QStyle::SP_MediaPause));
        m_btnPlayPause->setToolTip(tr("일시정지 (Space)"));
    } else {
        m_btnPlayPause->setIcon(style->standardIcon(QStyle::SP_MediaPlay));
        m_btnPlayPause->setToolTip(tr("재생 (Space)"));
    }
}

void PlaybackBar::updateTimecodeLabel() {
    if (m_liveStream) {
        m_timecodeLabel->setText(tr("LIVE"));
        return;
    }
    QString current = formatTimecode(m_currentFrame);
    // client_develop §3: 총 시간 = 프레임 개수 기준 (setFrameRange(0,max) 시 max+1이 총 개수)
    int totalFrameCount = (m_slider->maximum() >= 0) ? (m_slider->maximum() + 1) : 0;
    QString total = formatTimecode(totalFrameCount);
    m_timecodeLabel->setText(QString("%1 / %2").arg(current, total));
}

QString PlaybackBar::formatTimecode(int frame) const {
    int totalSeconds = static_cast<int>(frame / m_fps);
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;

    return QString("%1:%2")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}
