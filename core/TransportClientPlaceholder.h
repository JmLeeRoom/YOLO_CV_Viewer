#pragma once

#include <QObject>
#include "TransportClient.h"

class QTimer;

/// 시연/테스트용: 실제 네트워크 없이 Connecting → Connected 시뮬레이션, url/timeout 저장
class TransportClientPlaceholder : public TransportClient {
    Q_OBJECT
public:
    explicit TransportClientPlaceholder(QObject* parent = nullptr);
    ~TransportClientPlaceholder() override;

    void connectToServer(const QString& url, int timeoutMs) override;
    void disconnectFromServer() override;
    bool isConnected() const override { return m_connected; }
    void sendTextMessage(const QString& text) override;
    void sendBinaryMessage(const QByteArray& data) override;

    QString lastUrl() const { return m_lastUrl; }
    int lastTimeoutMs() const { return m_lastTimeoutMs; }

private slots:
    void onConnectTimeout();

private:
    QTimer* m_connectTimer = nullptr;
    QString m_lastUrl;
    int m_lastTimeoutMs = 5000;
    bool m_connected = false;
};
