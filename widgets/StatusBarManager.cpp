#include "StatusBarManager.h"
#include <QStatusBar>
#include <QLabel>
#include <QFrame>
#include <QHBoxLayout>

StatusBarManager::StatusBarManager(QStatusBar* statusBar, QObject* parent)
    : QObject(parent)
    , m_statusBar(statusBar)
{
    setupWidgets();
    reset();
}

void StatusBarManager::setupWidgets() {
    if (!m_statusBar) return;

    // Connection status (● Disconnected)
    m_connectionLabel = new QLabel(m_statusBar);
    m_connectionLabel->setMinimumWidth(120);
    m_statusBar->addPermanentWidget(m_connectionLabel);
    m_statusBar->addPermanentWidget(createSeparator());

    // Latency (RTT: --ms)
    m_latencyLabel = new QLabel(m_statusBar);
    m_latencyLabel->setMinimumWidth(80);
    m_statusBar->addPermanentWidget(m_latencyLabel);
    m_statusBar->addPermanentWidget(createSeparator());

    // FPS (FPS: -- | Inf: --)
    m_fpsLabel = new QLabel(m_statusBar);
    m_fpsLabel->setMinimumWidth(130);
    m_statusBar->addPermanentWidget(m_fpsLabel);
    m_statusBar->addPermanentWidget(createSeparator());

    // Frame (Frame: 0/0)
    m_frameLabel = new QLabel(m_statusBar);
    m_frameLabel->setMinimumWidth(120);
    m_statusBar->addPermanentWidget(m_frameLabel);
    m_statusBar->addPermanentWidget(createSeparator());

    // Resolution (--x--)
    m_resolutionLabel = new QLabel(m_statusBar);
    m_resolutionLabel->setMinimumWidth(80);
    m_statusBar->addPermanentWidget(m_resolutionLabel);
}

QFrame* StatusBarManager::createSeparator() {
    auto* separator = new QFrame(m_statusBar);
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);
    return separator;
}

void StatusBarManager::setConnectionStatus(AIViewer::ConnectionState state) {
    m_connectionState = state;

    QString text;
    QString style;

    switch (state) {
        case AIViewer::ConnectionState::Disconnected:
            text = QString::fromUtf8("● Disconnected");
            style = "color: #e74c3c; font-weight: bold;";  // Red
            break;
        case AIViewer::ConnectionState::Connecting:
            text = QString::fromUtf8("● Connecting...");
            style = "color: #f39c12; font-weight: bold;";  // Orange
            break;
        case AIViewer::ConnectionState::Connected:
            text = QString::fromUtf8("● Connected");
            style = "color: #27ae60; font-weight: bold;";  // Green
            break;
    }

    if (m_connectionLabel) {
        m_connectionLabel->setText(text);
        m_connectionLabel->setStyleSheet(style);
    }
}

void StatusBarManager::setLatency(int rttMs) {
    if (m_latencyLabel) {
        if (rttMs < 0) {
            m_latencyLabel->setText("RTT: --ms");
            m_latencyLabel->setStyleSheet("");
        } else {
            m_latencyLabel->setText(QString("RTT: %1ms").arg(rttMs));
            // 색상으로 지연 수준 표시
            if (rttMs < 50) {
                m_latencyLabel->setStyleSheet("color: #27ae60;");  // Green
            } else if (rttMs < 100) {
                m_latencyLabel->setStyleSheet("color: #f39c12;");  // Orange
            } else {
                m_latencyLabel->setStyleSheet("color: #e74c3c;");  // Red
            }
        }
    }
}

void StatusBarManager::setFPS(double displayFps, double inferenceFps) {
    m_displayFps = displayFps;
    m_inferenceFps = inferenceFps;

    if (m_fpsLabel) {
        QString text;
        if (displayFps < 0 && inferenceFps < 0) {
            text = "FPS: -- | Inf: --";
        } else {
            text = QString("FPS: %1 | Inf: %2")
                .arg(displayFps >= 0 ? QString::number(displayFps, 'f', 1) : "--")
                .arg(inferenceFps >= 0 ? QString::number(inferenceFps, 'f', 1) : "--");
        }
        m_fpsLabel->setText(text);
    }
}

void StatusBarManager::setFrame(int current, int total) {
    m_currentFrame = current;
    m_totalFrames = total;

    if (m_frameLabel) {
        QString timecodeNow = formatTimecode(current, m_displayFps > 0 ? m_displayFps : 30.0);
        QString timecodeTotal = formatTimecode(total, m_displayFps > 0 ? m_displayFps : 30.0);
        m_frameLabel->setText(QString("Frame: %1/%2 [%3]")
            .arg(current)
            .arg(total)
            .arg(timecodeNow));
    }
}

void StatusBarManager::setResolution(int width, int height) {
    if (m_resolutionLabel) {
        if (width <= 0 || height <= 0) {
            m_resolutionLabel->setText("--x--");
        } else {
            m_resolutionLabel->setText(QString("%1x%2").arg(width).arg(height));
        }
    }
}

void StatusBarManager::reset() {
    setConnectionStatus(AIViewer::ConnectionState::Disconnected);
    setLatency(-1);
    setFPS(-1, -1);
    setFrame(0, 0);
    setResolution(0, 0);
}

QString StatusBarManager::formatTimecode(int frameNumber, double fps) const {
    if (fps <= 0) fps = 30.0;

    int totalSeconds = static_cast<int>(frameNumber / fps);
    int hours = totalSeconds / 3600;
    int minutes = (totalSeconds % 3600) / 60;
    int seconds = totalSeconds % 60;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    } else {
        return QString("%1:%2")
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }
}
