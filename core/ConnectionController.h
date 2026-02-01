#pragma once

#include <QObject>
#include <QString>
#include "../common/Types.h"

class TransportClient;

/**
 * 연결 상태머신: TransportClient 위에 Disconnected/Connecting/Connected 관리.
 * MainWindow는 stateChanged(ConnectionState)만 구독해 UI 갱신.
 */
class ConnectionController : public QObject {
    Q_OBJECT
public:
    explicit ConnectionController(TransportClient* transport, QObject* parent = nullptr);

    AIViewer::ConnectionState connectionState() const { return m_state; }

    void connectToServer(const QString& url, int timeoutMs);
    void disconnectFromServer();

signals:
    void stateChanged(AIViewer::ConnectionState state);

private slots:
    void onTransportConnected();
    void onTransportDisconnected();

private:
    void setState(AIViewer::ConnectionState state);

    TransportClient* m_transport = nullptr;
    AIViewer::ConnectionState m_state = AIViewer::ConnectionState::Disconnected;
};
