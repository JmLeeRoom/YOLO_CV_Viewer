#include "StreamSubscriptionClient.h"
#include "TransportClient.h"
#include "ProtocolConstants.h"

#include <QJsonDocument>
#include <QJsonObject>

StreamSubscriptionClient::StreamSubscriptionClient(QObject* parent)
    : QObject(parent)
{
}

StreamSubscriptionClient::~StreamSubscriptionClient() = default;

void StreamSubscriptionClient::setTransport(TransportClient* transport) {
    if (m_transport) {
        disconnect(m_transport, &TransportClient::textMessageReceived,
                  this, &StreamSubscriptionClient::onTextMessage);
    }
    m_transport = transport;
    if (m_transport) {
        connect(m_transport, &TransportClient::textMessageReceived,
                this, &StreamSubscriptionClient::onTextMessage);
    }
}

void StreamSubscriptionClient::subscribe(const QString& streamId) {
    if (!m_transport || !m_transport->isConnected()) {
        emit subscribeResult(false, tr("연결되지 않음"));
        return;
    }
    if (streamId.isEmpty()) {
        emit subscribeResult(false, tr("stream_id가 비어 있음"));
        return;
    }
    using namespace ProtocolConstants;
    QJsonObject obj;
    obj.insert(Type, Subscribe);
    obj.insert(StreamId, streamId);
    QJsonDocument doc(obj);
    m_transport->sendTextMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
    m_waitingSubscribe = true;
    emit subscribeSent(streamId);
}

void StreamSubscriptionClient::unsubscribe() {
    if (!m_transport || !m_transport->isConnected()) {
        emit unsubscribeResult(false);
        return;
    }
    using namespace ProtocolConstants;
    QJsonObject obj;
    obj.insert(Type, Unsubscribe);
    QJsonDocument doc(obj);
    m_transport->sendTextMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
    m_waitingUnsubscribe = true;
    emit unsubscribeSent();
}

void StreamSubscriptionClient::onTextMessage(const QString& text) {
    parseAndDispatch(text);
}

void StreamSubscriptionClient::parseAndDispatch(const QString& text) {
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return;
    QJsonObject obj = doc.object();
    using namespace ProtocolConstants;
    QString type = obj.value(Type).toString();

    if (type == SubscribeResult) {
        m_waitingSubscribe = false;
        bool success = obj.value(Success).toBool(true);
        QString message = obj.value(Message).toString();
        emit subscribeResult(success, message);
        return;
    }
    if (type == UnsubscribeResult) {
        m_waitingUnsubscribe = false;
        bool success = obj.value(Success).toBool(true);
        emit unsubscribeResult(success);
        return;
    }
    if (type == Error && m_waitingSubscribe) {
        m_waitingSubscribe = false;
        QString code = obj.value(Code).toString();
        QString message = obj.value(Message).toString();
        emit subscribeError(code, message);
        return;
    }
    if (type == Error && m_waitingUnsubscribe) {
        m_waitingUnsubscribe = false;
        emit unsubscribeResult(false);
        return;
    }
}
