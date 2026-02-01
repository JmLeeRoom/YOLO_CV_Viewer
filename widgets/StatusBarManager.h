#pragma once

#include <QObject>
#include "../common/Types.h"

class QStatusBar;
class QLabel;
class QFrame;

class StatusBarManager : public QObject {
    Q_OBJECT
public:
    explicit StatusBarManager(QStatusBar* statusBar, QObject* parent = nullptr);

    // 상태 업데이트 메서드
    void setConnectionStatus(AIViewer::ConnectionState state);
    void setLatency(int rttMs);
    void setFPS(double displayFps, double inferenceFps);
    void setFrame(int current, int total);
    void setResolution(int width, int height);

    // 초기화
    void reset();

private:
    void setupWidgets();
    QFrame* createSeparator();
    QString formatTimecode(int frameNumber, double fps = 30.0) const;

    QStatusBar* m_statusBar = nullptr;

    QLabel* m_connectionLabel = nullptr;    // "● Connected"
    QLabel* m_latencyLabel = nullptr;       // "RTT: 15ms"
    QLabel* m_fpsLabel = nullptr;           // "FPS: 30 | Inf: 10"
    QLabel* m_frameLabel = nullptr;         // "Frame: 120/3600"
    QLabel* m_resolutionLabel = nullptr;    // "1920x1080"

    AIViewer::ConnectionState m_connectionState = AIViewer::ConnectionState::Disconnected;
    int m_currentFrame = 0;
    int m_totalFrames = 0;
    double m_displayFps = 0.0;
    double m_inferenceFps = 0.0;
};
