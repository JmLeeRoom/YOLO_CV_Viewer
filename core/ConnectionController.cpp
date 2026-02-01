#include "ConnectionController.h"
#include "TransportClient.h"

ConnectionController::ConnectionController(TransportClient* transport, QObject* parent)
    : QObject(parent)
    , m_transport(transport)
{
    if (m_transport) {
        connect(m_transport, &TransportClient::connected, this, &ConnectionController::onTransportConnected);
        connect(m_transport, &TransportClient::disconnected, this, &ConnectionController::onTransportDisconnected);
    }
}

void ConnectionController::connectToServer(const QString& url, int timeoutMs) {
    if (!m_transport || m_transport->isConnected()) return;
    setState(AIViewer::ConnectionState::Connecting);
    m_transport->connectToServer(url, timeoutMs);
}

void ConnectionController::disconnectFromServer() {
    if (m_transport)
        m_transport->disconnectFromServer();
}

void ConnectionController::onTransportConnected() {
    setState(AIViewer::ConnectionState::Connected);
}

void ConnectionController::onTransportDisconnected() {
    setState(AIViewer::ConnectionState::Disconnected);
}

void ConnectionController::setState(AIViewer::ConnectionState state) {
    if (m_state == state) return;
    m_state = state;
    emit stateChanged(m_state);
}
