#include "TransportClientPlaceholder.h"
#include <QTimer>

namespace {
constexpr int DummyConnectDelayMs = 500;  // placeholder: 더미 연결 시뮬레이션 지연
}

TransportClientPlaceholder::TransportClientPlaceholder(QObject* parent)
    : TransportClient(parent)
{
    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    connect(m_connectTimer, &QTimer::timeout, this, &TransportClientPlaceholder::onConnectTimeout);
}

TransportClientPlaceholder::~TransportClientPlaceholder() = default;

void TransportClientPlaceholder::connectToServer(const QString& url, int timeoutMs) {
    if (m_connected) return;

    m_lastUrl = url;
    m_lastTimeoutMs = timeoutMs > 0 ? timeoutMs : 5000;
    // 시뮬레이션: 짧은 지연 후 connected 시그널
    m_connectTimer->start(DummyConnectDelayMs);
}

void TransportClientPlaceholder::disconnectFromServer() {
    m_connectTimer->stop();
    if (!m_connected) return;
    m_connected = false;
    emit disconnected();
}

void TransportClientPlaceholder::sendTextMessage(const QString&) {
    // Placeholder: no-op
}

void TransportClientPlaceholder::sendBinaryMessage(const QByteArray&) {
    // Placeholder: no-op
}
// Binary receive: inherited binaryMessageReceived is never emitted (no-op).

void TransportClientPlaceholder::onConnectTimeout() {
    m_connected = true;
    emit connected();
    emit latencyUpdated(25);  // 더미 RTT
}
