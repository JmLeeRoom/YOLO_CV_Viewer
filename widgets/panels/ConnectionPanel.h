#pragma once

#include <QGroupBox>
#include "../../common/Types.h"

class QLineEdit;
class QPushButton;
class QLabel;
class QSpinBox;
class QCheckBox;

class ConnectionPanel : public QGroupBox {
    Q_OBJECT
public:
    explicit ConnectionPanel(QWidget* parent = nullptr);

    // 상태 조회 (3-1 필수 위젯)
    QString serverUrl() const;
    int timeout() const;
    bool autoReconnect() const;
    bool heartbeatKeepalive() const;
    /// Upgrade.md A-2: true면 연결 직후 get_capabilities 전송 (서버가 push만 하면 false로 토글)
    bool requestCapabilitiesOnConnect() const;

    // 상태 설정
    void setServerUrl(const QString& url);
    void setTimeout(int ms);
    void setAutoReconnect(bool enabled);
    void setHeartbeatKeepalive(bool enabled);
    void setConnectionState(AIViewer::ConnectionState state);
    void setRequestCapabilitiesOnConnect(bool enabled);

    /// Heartbeat/Keepalive 체크박스 표시 여부 (3-1: "또는 hidden 설정")
    void setHeartbeatVisible(bool visible);

signals:
    void connectRequested(const QString& url, int timeoutMs);
    void disconnectRequested();
    void settingsChanged();

private slots:
    void onConnectClicked();
    void onDisconnectClicked();

private:
    void setupUi();
    void updateUiState();

    QLineEdit* m_urlEdit = nullptr;
    QPushButton* m_btnConnect = nullptr;
    QPushButton* m_btnDisconnect = nullptr;
    QLabel* m_statusLed = nullptr;
    QLabel* m_statusText = nullptr;
    QSpinBox* m_timeoutSpin = nullptr;
    QCheckBox* m_autoReconnect = nullptr;
    QCheckBox* m_heartbeatKeepalive = nullptr;  // 3-1: Heartbeat/Keepalive (또는 hidden)
    QCheckBox* m_requestCapabilitiesOnConnect = nullptr;  // A-2: 연결 직후 get_capabilities 전송

    AIViewer::ConnectionState m_state = AIViewer::ConnectionState::Disconnected;
};
