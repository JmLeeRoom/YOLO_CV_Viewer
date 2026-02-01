#pragma once

#include <QWidget>
#include "../../common/Types.h"

class QLabel;
class QGridLayout;

class StatsWidget : public QWidget {
    Q_OBJECT
public:
    explicit StatsWidget(QWidget* parent = nullptr);

    // 통계 업데이트
    void setStats(const AIViewer::StatsData& stats);
    void setRTT(int ms);
    void setSendFPS(double fps);
    void setReceiveFPS(double fps);
    void setLatency(int ms);
    void setDroppedFrames(int count);
    void setServerQueueDepth(int depth);

    // 초기화
    void reset();

private:
    void setupUi();
    QLabel* createValueLabel(const QString& defaultText = "--");
    void updateValueStyle(QLabel* label, double value, double goodThreshold, double badThreshold);

    QLabel* m_rttValue = nullptr;
    QLabel* m_sendFpsValue = nullptr;
    QLabel* m_recvFpsValue = nullptr;
    QLabel* m_latencyValue = nullptr;
    QLabel* m_droppedValue = nullptr;
    QLabel* m_queueValue = nullptr;
};
