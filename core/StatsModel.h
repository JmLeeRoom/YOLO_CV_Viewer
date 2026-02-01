#pragma once

#include <QObject>
#include "../common/Types.h"

/**
 * StatusBar·Stats 탭용 통계 단일 소스.
 * MainWindow는 이 모델만 갱신하고, StatusBarManager·StatsWidget는 시그널 구독만 함.
 */
class StatsModel : public QObject {
    Q_OBJECT
public:
    explicit StatsModel(QObject* parent = nullptr);

    void setConnectionStatus(AIViewer::ConnectionState state);
    void setRTT(int ms);
    void setLatency(int ms);
    void setSendFPS(double fps);
    void setReceiveFPS(double fps);
    void setFrame(int current, int total);
    void setResolution(int width, int height);
    void setDroppedFrames(int count);
    void setServerQueueDepth(int depth);
    void reset();

    AIViewer::ConnectionState connectionStatus() const { return m_connectionStatus; }
    int rttMs() const { return m_rttMs; }
    int latencyMs() const { return m_latencyMs; }
    double sendFps() const { return m_sendFps; }
    double receiveFps() const { return m_receiveFps; }
    int currentFrame() const { return m_currentFrame; }
    int totalFrames() const { return m_totalFrames; }
    int resolutionWidth() const { return m_resolutionWidth; }
    int resolutionHeight() const { return m_resolutionHeight; }
    int droppedFrames() const { return m_droppedFrames; }
    int serverQueueDepth() const { return m_serverQueueDepth; }

signals:
    void connectionStatusChanged(AIViewer::ConnectionState state);
    void rttChanged(int ms);
    void latencyChanged(int ms);
    void sendFpsChanged(double fps);
    void receiveFpsChanged(double fps);
    void frameChanged(int current, int total);
    void resolutionChanged(int width, int height);
    void droppedFramesChanged(int count);
    void serverQueueDepthChanged(int depth);
    void resetRequested();

private:
    AIViewer::ConnectionState m_connectionStatus = AIViewer::ConnectionState::Disconnected;
    int m_rttMs = -1;
    int m_latencyMs = -1;
    double m_sendFps = -1.0;
    double m_receiveFps = -1.0;
    int m_currentFrame = 0;
    int m_totalFrames = 0;
    int m_resolutionWidth = 0;
    int m_resolutionHeight = 0;
    int m_droppedFrames = 0;
    int m_serverQueueDepth = 0;
};
