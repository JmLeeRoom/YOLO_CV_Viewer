#pragma once

#include <QAbstractSocket>
#include <QByteArray>
#include <QObject>
#include <QString>

#include "TransportClient.h"

class QTimer;
class QWebSocket;

class TransportClientWebSocket : public TransportClient {
    Q_OBJECT
public:
    explicit TransportClientWebSocket(QObject* parent = nullptr);
    ~TransportClientWebSocket() override;

    void connectToServer(const QString& url, int timeoutMs) override;
    void disconnectFromServer() override;
    bool isConnected() const override { return m_connected; }
    void sendTextMessage(const QString& text) override;
    void sendBinaryMessage(const QByteArray& data) override;

    QString lastUrl() const { return m_lastUrl; }
    int lastTimeoutMs() const { return m_lastTimeoutMs; }

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketError(QAbstractSocket::SocketError error);
    void onConnectionTimeout();
    void onPong(quint64 elapsedTime, const QByteArray& payload);
    void onTextMessageReceived(const QString& message);
    void onBinaryMessageReceived(const QByteArray& data);
    void sendPing();

private:
    void stopPing();
    void setDisconnected();

    QWebSocket* m_socket = nullptr;
    QTimer* m_connectTimer = nullptr;
    QTimer* m_pingTimer = nullptr;
    QString m_lastUrl;
    int m_lastTimeoutMs = 5000;
    bool m_connected = false;
    bool m_connecting = false;
};
