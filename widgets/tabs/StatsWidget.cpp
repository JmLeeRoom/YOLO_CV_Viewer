#include "StatsWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QGroupBox>

StatsWidget::StatsWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
    reset();
}

void StatsWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(12);

    // ─── Network Stats ─────────────────────────────────────────────────
    auto* networkGroup = new QGroupBox(tr("Network"), this);
    auto* networkGrid = new QGridLayout(networkGroup);
    networkGrid->setColumnStretch(1, 1);

    int row = 0;

    // RTT
    networkGrid->addWidget(new QLabel(tr("RTT:"), networkGroup), row, 0);
    m_rttValue = createValueLabel();
    networkGrid->addWidget(m_rttValue, row++, 1);

    // Send FPS
    networkGrid->addWidget(new QLabel(tr("Send FPS:"), networkGroup), row, 0);
    m_sendFpsValue = createValueLabel();
    networkGrid->addWidget(m_sendFpsValue, row++, 1);

    // Receive FPS
    networkGrid->addWidget(new QLabel(tr("Receive FPS:"), networkGroup), row, 0);
    m_recvFpsValue = createValueLabel();
    networkGrid->addWidget(m_recvFpsValue, row++, 1);

    // Latency
    networkGrid->addWidget(new QLabel(tr("Latency:"), networkGroup), row, 0);
    m_latencyValue = createValueLabel();
    networkGrid->addWidget(m_latencyValue, row++, 1);

    mainLayout->addWidget(networkGroup);

    // ─── Processing Stats ──────────────────────────────────────────────
    auto* processGroup = new QGroupBox(tr("Processing"), this);
    auto* processGrid = new QGridLayout(processGroup);
    processGrid->setColumnStretch(1, 1);

    row = 0;

    // Dropped Frames
    processGrid->addWidget(new QLabel(tr("Dropped Frames:"), processGroup), row, 0);
    m_droppedValue = createValueLabel("0");
    processGrid->addWidget(m_droppedValue, row++, 1);

    // Server Queue
    processGrid->addWidget(new QLabel(tr("Server Queue:"), processGroup), row, 0);
    m_queueValue = createValueLabel("0");
    processGrid->addWidget(m_queueValue, row++, 1);

    mainLayout->addWidget(processGroup);

    mainLayout->addStretch();
}

QLabel* StatsWidget::createValueLabel(const QString& defaultText) {
    auto* label = new QLabel(defaultText, this);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    label->setStyleSheet("font-weight: bold; font-size: 12px;");
    return label;
}

void StatsWidget::updateValueStyle(QLabel* label, double value, double goodThreshold, double badThreshold) {
    QString color;
    if (value <= goodThreshold) {
        color = "#27ae60";  // Green
    } else if (value <= badThreshold) {
        color = "#f39c12";  // Orange
    } else {
        color = "#e74c3c";  // Red
    }
    label->setStyleSheet(QString("font-weight: bold; font-size: 12px; color: %1;").arg(color));
}

void StatsWidget::setStats(const AIViewer::StatsData& stats) {
    setRTT(stats.rttMs);
    setSendFPS(stats.sendFps);
    setReceiveFPS(stats.receiveFps);
    setLatency(stats.latencyMs);
    setDroppedFrames(stats.droppedFrames);
    setServerQueueDepth(stats.serverQueueDepth);
}

void StatsWidget::setRTT(int ms) {
    if (ms < 0) {
        m_rttValue->setText("--");
        m_rttValue->setStyleSheet("font-weight: bold; font-size: 12px;");
    } else {
        m_rttValue->setText(QString("%1 ms").arg(ms));
        updateValueStyle(m_rttValue, ms, 50, 100);
    }
}

void StatsWidget::setSendFPS(double fps) {
    if (fps < 0) {
        m_sendFpsValue->setText("--");
        m_sendFpsValue->setStyleSheet("font-weight: bold; font-size: 12px;");
    } else {
        m_sendFpsValue->setText(QString::number(fps, 'f', 1));
        // FPS는 높을수록 좋음 - 역전된 임계값
        QString color;
        if (fps >= 25) {
            color = "#27ae60";  // Green
        } else if (fps >= 15) {
            color = "#f39c12";  // Orange
        } else {
            color = "#e74c3c";  // Red
        }
        m_sendFpsValue->setStyleSheet(QString("font-weight: bold; font-size: 12px; color: %1;").arg(color));
    }
}

void StatsWidget::setReceiveFPS(double fps) {
    if (fps < 0) {
        m_recvFpsValue->setText("--");
        m_recvFpsValue->setStyleSheet("font-weight: bold; font-size: 12px;");
    } else {
        m_recvFpsValue->setText(QString::number(fps, 'f', 1));
        QString color;
        if (fps >= 25) {
            color = "#27ae60";
        } else if (fps >= 15) {
            color = "#f39c12";
        } else {
            color = "#e74c3c";
        }
        m_recvFpsValue->setStyleSheet(QString("font-weight: bold; font-size: 12px; color: %1;").arg(color));
    }
}

void StatsWidget::setLatency(int ms) {
    if (ms < 0) {
        m_latencyValue->setText("--");
        m_latencyValue->setStyleSheet("font-weight: bold; font-size: 12px;");
    } else {
        m_latencyValue->setText(QString("%1 ms").arg(ms));
        updateValueStyle(m_latencyValue, ms, 100, 200);
    }
}

void StatsWidget::setDroppedFrames(int count) {
    m_droppedValue->setText(QString::number(count));
    if (count == 0) {
        m_droppedValue->setStyleSheet("font-weight: bold; font-size: 12px; color: #27ae60;");
    } else if (count < 10) {
        m_droppedValue->setStyleSheet("font-weight: bold; font-size: 12px; color: #f39c12;");
    } else {
        m_droppedValue->setStyleSheet("font-weight: bold; font-size: 12px; color: #e74c3c;");
    }
}

void StatsWidget::setServerQueueDepth(int depth) {
    m_queueValue->setText(QString::number(depth));
    if (depth <= 1) {
        m_queueValue->setStyleSheet("font-weight: bold; font-size: 12px; color: #27ae60;");
    } else if (depth <= 5) {
        m_queueValue->setStyleSheet("font-weight: bold; font-size: 12px; color: #f39c12;");
    } else {
        m_queueValue->setStyleSheet("font-weight: bold; font-size: 12px; color: #e74c3c;");
    }
}

void StatsWidget::reset() {
    setRTT(-1);
    setSendFPS(-1);
    setReceiveFPS(-1);
    setLatency(-1);
    setDroppedFrames(0);
    setServerQueueDepth(0);
}
