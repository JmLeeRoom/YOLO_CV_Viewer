#pragma once

#include <QObject>
#include <QString>

class TransportClient;

/**
 * Upgrade.md C-3: Remote stream 구독/해제 메시지 전송 및 서버 응답/에러 처리.
 * subscribe(streamId) → {"type":"subscribe","stream_id":"..."} 전송.
 * unsubscribe() → {"type":"unsubscribe"} 전송.
 * 서버 subscribe_result / unsubscribe_result / error 수신 시 시그널 발생.
 */
class StreamSubscriptionClient : public QObject {
    Q_OBJECT
public:
    explicit StreamSubscriptionClient(QObject* parent = nullptr);
    ~StreamSubscriptionClient() override;

    void setTransport(TransportClient* transport);

    /// stream_id로 구독 요청 전송. 서버 응답은 subscribeResult / subscribeError로 전달.
    void subscribe(const QString& streamId);
    /// 구독 해제 요청 전송. 서버 응답은 unsubscribeResult로 전달.
    void unsubscribe();

signals:
    void subscribeSent(const QString& streamId);
    void unsubscribeSent();
    void subscribeResult(bool success, const QString& message);
    void unsubscribeResult(bool success);
    void subscribeError(const QString& code, const QString& message);

private slots:
    void onTextMessage(const QString& text);

private:
    void parseAndDispatch(const QString& text);

    TransportClient* m_transport = nullptr;
    bool m_waitingSubscribe = false;
    bool m_waitingUnsubscribe = false;
};
