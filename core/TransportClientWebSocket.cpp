#include "TransportClientWebSocket.h"

#include <QTimer>
#include <QUrl>
#include <QWebSocket>

namespace {
constexpr int DefaultTimeoutMs = 5000;
constexpr int PingIntervalMs = 2000;
}

TransportClientWebSocket::TransportClientWebSocket(QObject* parent)
    : TransportClient(parent)
    , m_socket(new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this))
{
    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    connect(m_connectTimer, &QTimer::timeout, this, &TransportClientWebSocket::onConnectionTimeout);

    m_pingTimer = new QTimer(this);
    m_pingTimer->setSingleShot(false);
    m_pingTimer->setInterval(PingIntervalMs);
    connect(m_pingTimer, &QTimer::timeout, this, &TransportClientWebSocket::sendPing);

    connect(m_socket, &QWebSocket::connected, this, &TransportClientWebSocket::onSocketConnected);
    connect(m_socket, &QWebSocket::disconnected, this, &TransportClientWebSocket::onSocketDisconnected);
    connect(m_socket, &QWebSocket::errorOccurred, this, &TransportClientWebSocket::onSocketError);
    connect(m_socket, &QWebSocket::pong, this, &TransportClientWebSocket::onPong);
    connect(m_socket, &QWebSocket::textMessageReceived, this, &TransportClientWebSocket::onTextMessageReceived);
    connect(m_socket, &QWebSocket::binaryMessageReceived, this, &TransportClientWebSocket::onBinaryMessageReceived);
}

TransportClientWebSocket::~TransportClientWebSocket() = default;

void TransportClientWebSocket::connectToServer(const QString& url, int timeoutMs) {
    if (m_connected || m_connecting) return;
    if (m_socket->state() != QAbstractSocket::UnconnectedState) return;

    QUrl target(url.trimmed());
    if (!target.isValid() || (target.scheme() != "ws" && target.scheme() != "wss")) {
        emit connectionError("Invalid WebSocket URL.");
        emit disconnected();
        return;
    }

    m_lastUrl = target.toString();
    m_lastTimeoutMs = timeoutMs > 0 ? timeoutMs : DefaultTimeoutMs;
    m_connecting = true;
    m_connectTimer->start(m_lastTimeoutMs);
    m_socket->open(target);
}

void TransportClientWebSocket::disconnectFromServer() {
    if (!m_connected && !m_connecting) return;
    setDisconnected();
    m_socket->abort();
}

void TransportClientWebSocket::onSocketConnected() {
    if (!m_connecting) return;
    m_connectTimer->stop();
    m_connecting = false;
    m_connected = true;
    m_pingTimer->start();
    emit connected();
}

void TransportClientWebSocket::onSocketDisconnected() {
    if (!m_connected && !m_connecting) return;
    setDisconnected();
}

void TransportClientWebSocket::onSocketError(QAbstractSocket::SocketError) {
    if (!m_connected && !m_connecting) return;
    emit connectionError(m_socket->errorString());
    setDisconnected();
    m_socket->abort();
}

void TransportClientWebSocket::onConnectionTimeout() {
    if (!m_connecting) return;
    emit connectionError("Connection timeout.");
    setDisconnected();
    m_socket->abort();
}

void TransportClientWebSocket::onPong(quint64 elapsedTime, const QByteArray&) {
    if (!m_connected) return;
    emit latencyUpdated(static_cast<int>(elapsedTime));
}

void TransportClientWebSocket::sendPing() {
    if (!m_connected) return;
    m_socket->ping();
}

void TransportClientWebSocket::stopPing() {
    if (m_pingTimer)
        m_pingTimer->stop();
}

void TransportClientWebSocket::sendTextMessage(const QString& text) {
    if (!m_connected || !m_socket) return;
    m_socket->sendTextMessage(text);
}

void TransportClientWebSocket::sendBinaryMessage(const QByteArray& data) {
    if (!m_connected || !m_socket) return;
    m_socket->sendBinaryMessage(data);
}

void TransportClientWebSocket::onTextMessageReceived(const QString& message) {
    emit textMessageReceived(message);
}

void TransportClientWebSocket::onBinaryMessageReceived(const QByteArray& data) {
    emit binaryMessageReceived(data);
}

void TransportClientWebSocket::setDisconnected() {
    if (!m_connected && !m_connecting) return;
    m_connected = false;
    m_connecting = false;
    m_connectTimer->stop();
    stopPing();
    emit disconnected();
}
