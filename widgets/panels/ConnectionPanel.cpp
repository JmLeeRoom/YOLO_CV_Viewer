#include "ConnectionPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QCheckBox>

ConnectionPanel::ConnectionPanel(QWidget* parent)
    : QGroupBox(tr("서버 연결"), parent)
{
    setupUi();
    updateUiState();
}

void ConnectionPanel::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // 상태 표시 영역
    auto* statusLayout = new QHBoxLayout();
    m_statusLed = new QLabel(this);
    m_statusLed->setFixedSize(12, 12);
    m_statusLed->setStyleSheet("background-color: #e74c3c; border-radius: 6px;");
    statusLayout->addWidget(m_statusLed);

    m_statusText = new QLabel(tr("Disconnected"), this);
    m_statusText->setStyleSheet("font-weight: bold;");
    statusLayout->addWidget(m_statusText);
    statusLayout->addStretch();
    mainLayout->addLayout(statusLayout);

    // URL 입력
    auto* urlLayout = new QHBoxLayout();
    auto* urlLabel = new QLabel(tr("URL:"), this);
    urlLayout->addWidget(urlLabel);

    m_urlEdit = new QLineEdit(this);
    m_urlEdit->setPlaceholderText("ws://192.168.1.100:8080");
    m_urlEdit->setText("ws://localhost:8080");
    urlLayout->addWidget(m_urlEdit, 1);
    mainLayout->addLayout(urlLayout);

    // Timeout 설정
    auto* timeoutLayout = new QHBoxLayout();
    auto* timeoutLabel = new QLabel(tr("Timeout (ms):"), this);
    timeoutLayout->addWidget(timeoutLabel);

    m_timeoutSpin = new QSpinBox(this);
    m_timeoutSpin->setRange(1000, 60000);
    m_timeoutSpin->setValue(5000);
    m_timeoutSpin->setSingleStep(1000);
    m_timeoutSpin->setSuffix(" ms");
    timeoutLayout->addWidget(m_timeoutSpin);
    timeoutLayout->addStretch();
    mainLayout->addLayout(timeoutLayout);

    // Auto-reconnect (3-1)
    m_autoReconnect = new QCheckBox(tr("Auto-reconnect"), this);
    m_autoReconnect->setChecked(true);
    mainLayout->addWidget(m_autoReconnect);

    // Heartbeat/Keepalive (3-1, "또는 hidden 설정" — 기본 표시)
    m_heartbeatKeepalive = new QCheckBox(tr("Heartbeat/Keepalive"), this);
    m_heartbeatKeepalive->setChecked(false);
    mainLayout->addWidget(m_heartbeatKeepalive);

    // Upgrade.md A-2: 연결 직후 get_capabilities 전송 (서버가 push만 하면 해제)
    m_requestCapabilitiesOnConnect = new QCheckBox(tr("Request capabilities on connect"), this);
    m_requestCapabilitiesOnConnect->setChecked(true);
    m_requestCapabilitiesOnConnect->setToolTip(tr("연결 직후 서버에 get_capabilities 전송. 서버가 handshake 후 자동으로 capabilities를 보내면 해제."));
    mainLayout->addWidget(m_requestCapabilitiesOnConnect);

    // 버튼 영역
    auto* buttonLayout = new QHBoxLayout();

    m_btnConnect = new QPushButton(tr("Connect"), this);
    m_btnConnect->setStyleSheet(R"(
        QPushButton {
            background-color: #27ae60;
            color: white;
            border: none;
            padding: 6px 16px;
            border-radius: 4px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #2ecc71;
        }
        QPushButton:pressed {
            background-color: #1e8449;
        }
        QPushButton:disabled {
            background-color: #95a5a6;
        }
    )");
    connect(m_btnConnect, &QPushButton::clicked, this, &ConnectionPanel::onConnectClicked);
    buttonLayout->addWidget(m_btnConnect);

    m_btnDisconnect = new QPushButton(tr("Disconnect"), this);
    m_btnDisconnect->setStyleSheet(R"(
        QPushButton {
            background-color: #e74c3c;
            color: white;
            border: none;
            padding: 6px 16px;
            border-radius: 4px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #ec7063;
        }
        QPushButton:pressed {
            background-color: #c0392b;
        }
        QPushButton:disabled {
            background-color: #95a5a6;
        }
    )");
    connect(m_btnDisconnect, &QPushButton::clicked, this, &ConnectionPanel::onDisconnectClicked);
    buttonLayout->addWidget(m_btnDisconnect);

    mainLayout->addLayout(buttonLayout);

    // 설정 변경 시그널 연결
    connect(m_urlEdit, &QLineEdit::textChanged, this, &ConnectionPanel::settingsChanged);
    connect(m_timeoutSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ConnectionPanel::settingsChanged);
    connect(m_autoReconnect, &QCheckBox::toggled, this, &ConnectionPanel::settingsChanged);
    connect(m_heartbeatKeepalive, &QCheckBox::toggled, this, &ConnectionPanel::settingsChanged);
    connect(m_requestCapabilitiesOnConnect, &QCheckBox::toggled, this, &ConnectionPanel::settingsChanged);
}

QString ConnectionPanel::serverUrl() const {
    return m_urlEdit->text().trimmed();
}

int ConnectionPanel::timeout() const {
    return m_timeoutSpin->value();
}

bool ConnectionPanel::autoReconnect() const {
    return m_autoReconnect->isChecked();
}

bool ConnectionPanel::heartbeatKeepalive() const {
    return m_heartbeatKeepalive ? m_heartbeatKeepalive->isChecked() : false;
}

bool ConnectionPanel::requestCapabilitiesOnConnect() const {
    return m_requestCapabilitiesOnConnect ? m_requestCapabilitiesOnConnect->isChecked() : true;
}

void ConnectionPanel::setServerUrl(const QString& url) {
    m_urlEdit->setText(url);
}

void ConnectionPanel::setTimeout(int ms) {
    m_timeoutSpin->setValue(ms);
}

void ConnectionPanel::setAutoReconnect(bool enabled) {
    m_autoReconnect->setChecked(enabled);
}

void ConnectionPanel::setHeartbeatKeepalive(bool enabled) {
    if (m_heartbeatKeepalive)
        m_heartbeatKeepalive->setChecked(enabled);
}

void ConnectionPanel::setRequestCapabilitiesOnConnect(bool enabled) {
    if (m_requestCapabilitiesOnConnect)
        m_requestCapabilitiesOnConnect->setChecked(enabled);
}

void ConnectionPanel::setHeartbeatVisible(bool visible) {
    if (m_heartbeatKeepalive)
        m_heartbeatKeepalive->setVisible(visible);
}

void ConnectionPanel::setConnectionState(AIViewer::ConnectionState state) {
    m_state = state;
    updateUiState();
}

void ConnectionPanel::onConnectClicked() {
    emit connectRequested(serverUrl(), timeout());
}

void ConnectionPanel::onDisconnectClicked() {
    emit disconnectRequested();
}

// 3-2. 연결 상태에 따른 UI 활성/비활성: Disconnected → Connect만 활성,
// Connecting → 입력 잠금 + Cancel(Disconnect)만, Connected → Disconnect만 활성
void ConnectionPanel::updateUiState() {
    QString ledColor;
    QString statusText;

    switch (m_state) {
        case AIViewer::ConnectionState::Disconnected:
            ledColor = "#e74c3c";  // Red
            statusText = tr("Disconnected");
            m_btnConnect->setEnabled(true);
            m_btnDisconnect->setEnabled(false);
            m_urlEdit->setEnabled(true);
            m_timeoutSpin->setEnabled(true);
            m_autoReconnect->setEnabled(true);
            if (m_heartbeatKeepalive)
                m_heartbeatKeepalive->setEnabled(true);
            break;

        case AIViewer::ConnectionState::Connecting:
            ledColor = "#f39c12";  // Orange
            statusText = tr("Connecting...");
            m_btnConnect->setEnabled(false);
            m_btnDisconnect->setEnabled(true);  // Cancel 역할
            m_urlEdit->setEnabled(false);
            m_timeoutSpin->setEnabled(false);
            m_autoReconnect->setEnabled(false);  // 입력 잠금
            if (m_heartbeatKeepalive)
                m_heartbeatKeepalive->setEnabled(false);
            break;

        case AIViewer::ConnectionState::Connected:
            ledColor = "#27ae60";  // Green
            statusText = tr("Connected");
            m_btnConnect->setEnabled(false);
            m_btnDisconnect->setEnabled(true);
            m_urlEdit->setEnabled(false);
            m_timeoutSpin->setEnabled(false);
            m_autoReconnect->setEnabled(false);
            if (m_heartbeatKeepalive)
                m_heartbeatKeepalive->setEnabled(false);
            break;
    }

    m_statusLed->setStyleSheet(QString("background-color: %1; border-radius: 6px;").arg(ledColor));
    m_statusText->setText(statusText);
}
