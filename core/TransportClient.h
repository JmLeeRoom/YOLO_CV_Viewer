#pragma once

// 서버 통신 클라이언트 추상 인터페이스 (WebSocket/HTTP 등 구현체 연결용)
// MainWindow는 이 인터페이스만 사용해 Connecting → Connected 상태머신 + url/timeout 전달

#include <QObject>
#include <QString>
#include <QByteArray>

class TransportClient : public QObject {
    Q_OBJECT
public:
    explicit TransportClient(QObject* parent = nullptr) : QObject(parent) {}

    virtual void connectToServer(const QString& url, int timeoutMs) = 0;
    virtual void disconnectFromServer() = 0;
    virtual bool isConnected() const = 0;

    /// 서버에 JSON 등 텍스트 메시지 전송 (set_config 등)
    virtual void sendTextMessage(const QString& text) = 0;
    /// 서버에 바이너리 메시지 전송 (추론 요청: meta_len + meta_json + jpeg)
    virtual void sendBinaryMessage(const QByteArray& data) = 0;

signals:
    void connected();
    void disconnected();
    void connectionError(const QString& message);
    void latencyUpdated(int rttMs);
    /// 서버에서 받은 텍스트 메시지 (capabilities, stats 등 JSON)
    void textMessageReceived(const QString& text);
    /// 서버에서 받은 바이너리 메시지 (Upgrade.md Phase A-1)
    void binaryMessageReceived(const QByteArray& data);
};
