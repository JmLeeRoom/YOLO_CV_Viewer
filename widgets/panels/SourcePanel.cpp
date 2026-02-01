#include "SourcePanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QStackedWidget>
#include <QFrame>

SourcePanel::SourcePanel(QWidget* parent)
    : QGroupBox(tr("입력 소스"), parent)
{
    setupUi();
}

void SourcePanel::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // ─── Step 4: 소스 타입 선택 (방식 A / 방식 B) ─────────────────────────
    auto* sourceRow = new QHBoxLayout();
    auto* sourceLabel = new QLabel(tr("Source:"), this);
    m_sourceTypeCombo = new QComboBox(this);
    m_sourceTypeCombo->addItem(tr("Local Video File"), static_cast<int>(SourceType::LocalVideoFile));
    m_sourceTypeCombo->addItem(tr("Remote Stream"), static_cast<int>(SourceType::RemoteStream));
    connect(m_sourceTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SourcePanel::onSourceTypeChanged);
    sourceRow->addWidget(sourceLabel);
    sourceRow->addWidget(m_sourceTypeCombo, 1);
    mainLayout->addLayout(sourceRow);

    m_stack = new QStackedWidget(this);
    m_localPage = new QWidget(this);
    m_remotePage = new QWidget(this);
    buildLocalVideoPage(m_localPage);
    buildRemoteStreamPage(m_remotePage);
    m_stack->addWidget(m_localPage);
    m_stack->addWidget(m_remotePage);
    mainLayout->addWidget(m_stack);

    updateStack();
}

void SourcePanel::buildLocalVideoPage(QWidget* page) {
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 8, 0, 0);

    // Open 버튼 (3-1 방식 A)
    auto* openRow = new QHBoxLayout();
    m_btnOpen = new QPushButton(tr("Open"), page);
    connect(m_btnOpen, &QPushButton::clicked, this, &SourcePanel::onOpenClicked);
    openRow->addWidget(m_btnOpen);

    m_localPathLabel = new QLabel(tr("(선택된 파일 없음)"), page);
    m_localPathLabel->setStyleSheet("color: #888; font-size: 11px;");
    m_localPathLabel->setWordWrap(true);
    openRow->addWidget(m_localPathLabel, 1);
    layout->addLayout(openRow);

    // Send mode: Current Frame Only / Streaming While Playing
    auto* sendModeRow = new QHBoxLayout();
    auto* sendModeLabel = new QLabel(tr("Send mode:"), page);
    m_sendModeCombo = new QComboBox(page);
    m_sendModeCombo->addItem(tr("Current Frame Only"), static_cast<int>(SendMode::CurrentFrameOnly));
    m_sendModeCombo->addItem(tr("Streaming While Playing"), static_cast<int>(SendMode::StreamingWhilePlaying));
    connect(m_sendModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SourcePanel::onSendModeChanged);
    sendModeRow->addWidget(sendModeLabel);
    sendModeRow->addWidget(m_sendModeCombo, 1);
    layout->addLayout(sendModeRow);

    // Resize before send: 원본/640/960/1280
    auto* resizeRow = new QHBoxLayout();
    auto* resizeLabel = new QLabel(tr("Resize before send:"), page);
    m_resizeCombo = new QComboBox(page);
    m_resizeCombo->addItem(tr("원본"), 0);
    m_resizeCombo->addItem(tr("640"), 640);
    m_resizeCombo->addItem(tr("960"), 960);
    m_resizeCombo->addItem(tr("1280"), 1280);
    connect(m_resizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SourcePanel::onResizeBeforeSendChanged);
    resizeRow->addWidget(resizeLabel);
    resizeRow->addWidget(m_resizeCombo, 1);
    layout->addLayout(resizeRow);

    // JPEG Quality (전송량 줄이기)
    auto* qualityRow = new QVBoxLayout();
    auto* qualityLabelRow = new QHBoxLayout();
    auto* qualityLabel = new QLabel(tr("JPEG Quality:"), page);
    m_jpegQualityValue = new QLabel(tr("80"), page);
    qualityLabelRow->addWidget(qualityLabel);
    qualityLabelRow->addStretch();
    qualityLabelRow->addWidget(m_jpegQualityValue);
    qualityRow->addLayout(qualityLabelRow);
    m_jpegQualitySlider = new QSlider(Qt::Horizontal, page);
    m_jpegQualitySlider->setRange(1, 100);
    m_jpegQualitySlider->setValue(80);
    connect(m_jpegQualitySlider, &QSlider::valueChanged, this, &SourcePanel::onJpegQualityChanged);
    qualityRow->addWidget(m_jpegQualitySlider);
    layout->addLayout(qualityRow);

    layout->addStretch();
}

void SourcePanel::buildRemoteStreamPage(QWidget* page) {
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 8, 0, 0);

    // Stream ID/URL 선택 (방식 B)
    auto* streamRow = new QHBoxLayout();
    auto* streamLabel = new QLabel(tr("Stream ID/URL:"), page);
    m_streamIdCombo = new QComboBox(page);
    m_streamIdCombo->setEditable(true);
    m_streamIdCombo->setPlaceholderText(tr("스트림 URL 또는 ID 입력"));
    connect(m_streamIdCombo, &QComboBox::currentTextChanged, this, &SourcePanel::onStreamComboEdited);
    streamRow->addWidget(streamLabel);
    streamRow->addWidget(m_streamIdCombo, 1);
    layout->addLayout(streamRow);

    // Subscribe / Unsubscribe 버튼
    auto* btnRow = new QHBoxLayout();
    m_btnSubscribe = new QPushButton(tr("Subscribe"), page);
    m_btnUnsubscribe = new QPushButton(tr("Unsubscribe"), page);
    connect(m_btnSubscribe, &QPushButton::clicked, this, &SourcePanel::onSubscribeClicked);
    connect(m_btnUnsubscribe, &QPushButton::clicked, this, &SourcePanel::onUnsubscribeClicked);
    btnRow->addWidget(m_btnSubscribe);
    btnRow->addWidget(m_btnUnsubscribe);
    layout->addLayout(btnRow);

    layout->addStretch();
}

void SourcePanel::updateStack() {
    auto type = sourceType();
    if (type == SourceType::LocalVideoFile)
        m_stack->setCurrentWidget(m_localPage);
    else
        m_stack->setCurrentWidget(m_remotePage);
}

void SourcePanel::onSourceTypeChanged(int index) {
    Q_UNUSED(index);
    updateStack();
    emit sourceTypeChanged(sourceType());
}

void SourcePanel::onOpenClicked() {
    emit openRequested();
}

void SourcePanel::onSendModeChanged(int index) {
    Q_UNUSED(index);
    emit sendModeChanged(sendMode());
}

void SourcePanel::onResizeBeforeSendChanged(int index) {
    Q_UNUSED(index);
    emit resizeBeforeSendChanged(resizeBeforeSendIndex());
}

void SourcePanel::onJpegQualityChanged(int value) {
    if (m_jpegQualityValue)
        m_jpegQualityValue->setText(QString::number(value));
    emit jpegQualityChanged(value);
}

void SourcePanel::onSubscribeClicked() {
    emit subscribeRequested();
}

void SourcePanel::onUnsubscribeClicked() {
    emit unsubscribeRequested();
}

void SourcePanel::onStreamComboEdited() {
    emit streamIdOrUrlChanged(streamIdOrUrl());
}

// ─── Getters / Setters ────────────────────────────────────────────────────

SourcePanel::SourceType SourcePanel::sourceType() const {
    if (!m_sourceTypeCombo) return SourceType::LocalVideoFile;
    return static_cast<SourceType>(m_sourceTypeCombo->currentData().toInt());
}

void SourcePanel::setSourceType(SourceType type) {
    if (!m_sourceTypeCombo) return;
    int idx = m_sourceTypeCombo->findData(static_cast<int>(type));
    if (idx >= 0) m_sourceTypeCombo->setCurrentIndex(idx);
    updateStack();
}

QString SourcePanel::localVideoPath() const {
    return m_localVideoPath;
}

void SourcePanel::setLocalVideoPath(const QString& path) {
    m_localVideoPath = path;
    if (m_localPathLabel) {
        m_localPathLabel->setText(path.isEmpty() ? tr("(선택된 파일 없음)") : path);
        m_localPathLabel->setToolTip(path);
    }
}

SourcePanel::SendMode SourcePanel::sendMode() const {
    if (!m_sendModeCombo) return SendMode::CurrentFrameOnly;
    return static_cast<SendMode>(m_sendModeCombo->currentData().toInt());
}

void SourcePanel::setSendMode(SendMode mode) {
    if (!m_sendModeCombo) return;
    int idx = m_sendModeCombo->findData(static_cast<int>(mode));
    if (idx >= 0) m_sendModeCombo->setCurrentIndex(idx);
}

int SourcePanel::resizeBeforeSendIndex() const {
    return m_resizeCombo ? m_resizeCombo->currentIndex() : 0;
}

void SourcePanel::setResizeBeforeSendIndex(int index) {
    if (m_resizeCombo && index >= 0 && index < m_resizeCombo->count())
        m_resizeCombo->setCurrentIndex(index);
}

int SourcePanel::jpegQuality() const {
    return m_jpegQualitySlider ? m_jpegQualitySlider->value() : 80;
}

void SourcePanel::setJpegQuality(int quality) {
    if (m_jpegQualitySlider) {
        m_jpegQualitySlider->setValue(qBound(1, quality, 100));
        if (m_jpegQualityValue) m_jpegQualityValue->setText(QString::number(m_jpegQualitySlider->value()));
    }
}

QString SourcePanel::streamIdOrUrl() const {
    return m_streamIdCombo ? m_streamIdCombo->currentText().trimmed() : QString();
}

void SourcePanel::setStreamIdOrUrl(const QString& idOrUrl) {
    if (m_streamIdCombo) {
        int idx = m_streamIdCombo->findText(idOrUrl);
        if (idx >= 0)
            m_streamIdCombo->setCurrentIndex(idx);
        else
            m_streamIdCombo->setCurrentText(idOrUrl);
    }
}
