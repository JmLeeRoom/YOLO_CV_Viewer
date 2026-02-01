#include "InferencePanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QProgressBar>
#include <QLabel>
#include <QStringList>

InferencePanel::InferencePanel(QWidget* parent)
    : QGroupBox(tr("추론 요청"), parent)
{
    setupUi();
    updateUiForMode();
    updateUiForInferenceTarget();
}

void InferencePanel::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // A. Mode 섹션 (process_2.md 5-1.A)
    auto* modeLayout = new QHBoxLayout();
    auto* modeLabel = new QLabel(tr("Inference Mode"), this);
    modeLayout->addWidget(modeLabel);

    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItem(tr("On-demand (1회 요청)"), static_cast<int>(AIViewer::InferenceMode::OnDemand));
    m_modeCombo->addItem(tr("Auto while playing"), static_cast<int>(AIViewer::InferenceMode::Auto));
    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InferencePanel::onModeChanged);
    modeLayout->addWidget(m_modeCombo, 1);
    mainLayout->addLayout(modeLayout);

    // B. Request Rate 섹션 (process_2.md 5-1.B)
    m_rateSectionLabel = new QLabel(tr("Request Rate"), this);
    m_rateSectionLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(m_rateSectionLabel);

    auto* rateTypeLayout = new QHBoxLayout();
    m_rateTypeCombo = new QComboBox(this);
    m_rateTypeCombo->addItem(tr("By frame"), static_cast<int>(AIViewer::RateType::ByFrame));
    m_rateTypeCombo->addItem(tr("By time"), static_cast<int>(AIViewer::RateType::ByTime));
    connect(m_rateTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InferencePanel::onRateTypeChanged);
    rateTypeLayout->addWidget(m_rateTypeCombo);
    rateTypeLayout->addStretch();
    mainLayout->addLayout(rateTypeLayout);

    m_rateFrameRow = new QWidget(this);
    auto* frameRowLayout = new QHBoxLayout(m_rateFrameRow);
    frameRowLayout->setContentsMargins(0, 2, 0, 0);
    m_rateFrameLabel = new QLabel(tr("Every N frames"), m_rateFrameRow);
    frameRowLayout->addWidget(m_rateFrameLabel);
    m_rateSpinFrame = new QSpinBox(m_rateFrameRow);
    m_rateSpinFrame->setRange(1, 60);
    m_rateSpinFrame->setValue(1);
    m_rateSpinFrame->setToolTip(tr("요청 간격 (프레임 단위)"));
    connect(m_rateSpinFrame, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &InferencePanel::onFrameRateChanged);
    frameRowLayout->addWidget(m_rateSpinFrame);
    frameRowLayout->addStretch();
    mainLayout->addWidget(m_rateFrameRow);

    m_rateTimeRow = new QWidget(this);
    auto* timeRowLayout = new QHBoxLayout(m_rateTimeRow);
    timeRowLayout->setContentsMargins(0, 2, 0, 0);
    m_rateTimeLabel = new QLabel(tr("N requests/sec"), m_rateTimeRow);
    timeRowLayout->addWidget(m_rateTimeLabel);
    m_rateSpinTime = new QSpinBox(m_rateTimeRow);
    m_rateSpinTime->setRange(1, 60);
    m_rateSpinTime->setValue(1);
    m_rateSpinTime->setToolTip(tr("초당 요청 수"));
    connect(m_rateSpinTime, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &InferencePanel::onTimeRateChanged);
    timeRowLayout->addWidget(m_rateSpinTime);
    timeRowLayout->addStretch();
    mainLayout->addWidget(m_rateTimeRow);

    // C. Action 섹션 (On-demand 전용, process_2.md 5-1.C)
    m_btnInfer = new QPushButton(tr("Request Inference"), this);
    m_btnInfer->setStyleSheet(R"(
        QPushButton {
            background-color: #0078d4;
            color: white;
            border: none;
            padding: 8px 16px;
            border-radius: 4px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #1a8cff;
        }
        QPushButton:pressed {
            background-color: #0056a3;
        }
        QPushButton:disabled {
            background-color: #95a5a6;
        }
    )");
    connect(m_btnInfer, &QPushButton::clicked, this, &InferencePanel::onInferClicked);
    mainLayout->addWidget(m_btnInfer);

    // D. Server Status 섹션 (process_2.md 5-1.D)
    m_serverStatusLabel = new QLabel(tr("Server Status"), this);
    m_serverStatusLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(m_serverStatusLabel);

    auto* progressLayout = new QHBoxLayout();
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setToolTip(tr("Queue processing status"));
    progressLayout->addWidget(m_progressBar, 1);
    mainLayout->addLayout(progressLayout);

    m_pendingLabel = new QLabel(tr("Pending requests: %1").arg(0), this);
    m_pendingLabel->setStyleSheet("font-weight: bold; color: #27ae60;");
    mainLayout->addWidget(m_pendingLabel);

    // E. Inference target (AI.md Phase 1: Local / Remote)
    m_inferenceTargetLabel = new QLabel(tr("추론 대상"), this);
    m_inferenceTargetLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(m_inferenceTargetLabel);

    m_inferenceTargetCombo = new QComboBox(this);
    m_inferenceTargetCombo->addItem(tr("Local"), static_cast<int>(AIViewer::InferenceTarget::Local));
    m_inferenceTargetCombo->addItem(tr("Remote"), static_cast<int>(AIViewer::InferenceTarget::Remote));
    m_inferenceTargetCombo->setToolTip(tr("로컬(ONNX) 또는 서버로 추론 요청"));
    connect(m_inferenceTargetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InferencePanel::onInferenceTargetChanged);
    mainLayout->addWidget(m_inferenceTargetCombo);

    // F. Local Options (AI.md Phase 1) — Local일 때만 표시, Model: Tiny만
    m_localOptionsLabel = new QLabel(tr("Local Options"), this);
    m_localOptionsLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(m_localOptionsLabel);

    auto* localModelRow = new QHBoxLayout();
    auto* localModelLabel = new QLabel(tr("Model"), this);
    m_localModelCombo = new QComboBox(this);
    m_localModelCombo->addItem(tr("Tiny"));
    m_localModelCombo->setToolTip(tr("로컬 ONNX 모델 (Tiny만 지원)"));
    connect(m_localModelCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InferencePanel::onLocalModelChanged);
    localModelRow->addWidget(localModelLabel);
    localModelRow->addWidget(m_localModelCombo, 1);
    mainLayout->addLayout(localModelRow);

    // G. Remote Options (process_2.md 5-1.E) — Remote일 때만 표시
    m_remoteOptionsLabel = new QLabel(tr("Remote Options"), this);
    m_remoteOptionsLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(m_remoteOptionsLabel);

    m_remoteModelRow = new QWidget(this);
    auto* modelLayout = new QHBoxLayout(m_remoteModelRow);
    modelLayout->setContentsMargins(0, 0, 0, 0);
    auto* modelNameLabel = new QLabel(tr("Model name"), m_remoteModelRow);
    m_modelCombo = new QComboBox(m_remoteModelRow);
    m_modelCombo->setToolTip(tr("서버가 제공하는 모델 목록"));
    connect(m_modelCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InferencePanel::onModelChanged);
    modelLayout->addWidget(modelNameLabel);
    modelLayout->addWidget(m_modelCombo, 1);
    mainLayout->addWidget(m_remoteModelRow);

    m_remoteDeviceRow = new QWidget(this);
    auto* deviceLayout = new QHBoxLayout(m_remoteDeviceRow);
    deviceLayout->setContentsMargins(0, 0, 0, 0);
    auto* deviceLabel = new QLabel(tr("Device"), m_remoteDeviceRow);
    m_deviceCombo = new QComboBox(m_remoteDeviceRow);
    m_deviceCombo->setToolTip(tr("GPU/CPU 등 장치 선택"));
    connect(m_deviceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InferencePanel::onDeviceChanged);
    deviceLayout->addWidget(deviceLabel);
    deviceLayout->addWidget(m_deviceCombo, 1);
    mainLayout->addWidget(m_remoteDeviceRow);

    // 기본 옵션 — 서버가 capabilities 를 보내면 setAvailableModels/setAvailableDevices 로 교체
    m_modelCombo->addItem(tr("(default)"));
    m_deviceCombo->addItem(tr("CPU"));
    m_deviceCombo->addItem(tr("CUDA:0"));

    updateUiForInferenceTarget();
}

int InferencePanel::rateLimit() const {
    if (m_rateType == AIViewer::RateType::ByFrame && m_rateSpinFrame)
        return m_rateSpinFrame->value();
    if (m_rateType == AIViewer::RateType::ByTime && m_rateSpinTime)
        return m_rateSpinTime->value();
    return 1;
}

void InferencePanel::setMode(AIViewer::InferenceMode mode) {
    m_mode = mode;
    int index = m_modeCombo->findData(static_cast<int>(mode));
    if (index >= 0) {
        m_modeCombo->setCurrentIndex(index);
    }
    updateUiForMode();
}

void InferencePanel::setRateLimit(int value) {
    if (m_rateSpinFrame) m_rateSpinFrame->setValue(qBound(1, value, 60));
    if (m_rateSpinTime) m_rateSpinTime->setValue(qBound(1, value, 60));
}

void InferencePanel::setRateType(AIViewer::RateType type) {
    if (m_rateType == type) return;
    m_rateType = type;
    int index = m_rateTypeCombo ? m_rateTypeCombo->findData(static_cast<int>(type)) : -1;
    if (m_rateTypeCombo && index >= 0)
        m_rateTypeCombo->setCurrentIndex(index);
    updateUiForRateType();
}

void InferencePanel::setProgress(int value, int max) {
    m_progressBar->setMaximum(max);
    m_progressBar->setValue(value);
}

void InferencePanel::setPendingCount(int count) {
    if (m_pendingLabel) {
        m_pendingLabel->setText(tr("Pending requests: %1").arg(count));
        if (count > 5) {
            m_pendingLabel->setStyleSheet("font-weight: bold; color: #e74c3c;");
        } else if (count > 0) {
            m_pendingLabel->setStyleSheet("font-weight: bold; color: #f39c12;");
        } else {
            m_pendingLabel->setStyleSheet("font-weight: bold; color: #27ae60;");
        }
    }
}

QString InferencePanel::modelName() const {
    if (!m_modelCombo || m_modelCombo->currentIndex() < 0) return QString();
    QString t = m_modelCombo->itemText(m_modelCombo->currentIndex()).trimmed();
    if (t == tr("(default)")) return QString();
    return t;
}

QString InferencePanel::deviceName() const {
    if (!m_deviceCombo || m_deviceCombo->currentIndex() < 0) return QString();
    return m_deviceCombo->itemText(m_deviceCombo->currentIndex()).trimmed();
}

QString InferencePanel::localModelName() const {
    if (m_inferenceTarget != AIViewer::InferenceTarget::Local) return QString();
    if (!m_localModelCombo || m_localModelCombo->currentIndex() < 0) return QString();
    return m_localModelCombo->itemText(m_localModelCombo->currentIndex()).trimmed();
}

void InferencePanel::setInferenceTarget(AIViewer::InferenceTarget target) {
    if (m_inferenceTarget == target) return;
    m_inferenceTarget = target;
    int index = m_inferenceTargetCombo ? m_inferenceTargetCombo->findData(static_cast<int>(target)) : -1;
    if (m_inferenceTargetCombo && index >= 0)
        m_inferenceTargetCombo->setCurrentIndex(index);
    updateUiForInferenceTarget();
    emit inferenceTargetChanged(m_inferenceTarget);
}

void InferencePanel::setLocalModelName(const QString& name) {
    if (!m_localModelCombo || name.isEmpty()) return;
    int i = m_localModelCombo->findText(name);
    if (i >= 0)
        m_localModelCombo->setCurrentIndex(i);
}

void InferencePanel::setAvailableModels(const QStringList& names) {
    if (!m_modelCombo) return;
    m_modelCombo->blockSignals(true);
    m_modelCombo->clear();
    m_modelCombo->addItems(names);
    m_modelCombo->blockSignals(false);
    m_modelCombo->setEnabled(!names.isEmpty() && isEnabled());
}

void InferencePanel::setAvailableDevices(const QStringList& names) {
    if (!m_deviceCombo) return;
    m_deviceCombo->blockSignals(true);
    m_deviceCombo->clear();
    m_deviceCombo->addItems(names);
    m_deviceCombo->blockSignals(false);
    m_deviceCombo->setEnabled(!names.isEmpty() && isEnabled());
}

void InferencePanel::setEnabled(bool enabled) {
    if (m_modeCombo) m_modeCombo->setEnabled(enabled);
    bool rateActive = enabled && (m_mode == AIViewer::InferenceMode::Auto);
    if (m_rateTypeCombo) m_rateTypeCombo->setEnabled(rateActive);
    if (m_rateSpinFrame) m_rateSpinFrame->setEnabled(rateActive && m_rateType == AIViewer::RateType::ByFrame);
    if (m_rateSpinTime) m_rateSpinTime->setEnabled(rateActive && m_rateType == AIViewer::RateType::ByTime);
    if (m_btnInfer) m_btnInfer->setEnabled(enabled && m_mode == AIViewer::InferenceMode::OnDemand);
    if (m_inferenceTargetCombo) m_inferenceTargetCombo->setEnabled(enabled);
    if (m_localModelCombo) m_localModelCombo->setEnabled(enabled && m_inferenceTarget == AIViewer::InferenceTarget::Local);
    if (m_modelCombo) m_modelCombo->setEnabled(enabled && m_inferenceTarget == AIViewer::InferenceTarget::Remote && m_modelCombo->count() > 0);
    if (m_deviceCombo) m_deviceCombo->setEnabled(enabled && m_inferenceTarget == AIViewer::InferenceTarget::Remote && m_deviceCombo->count() > 0);
}

void InferencePanel::onModeChanged(int index) {
    int modeInt = m_modeCombo->itemData(index).toInt();
    m_mode = static_cast<AIViewer::InferenceMode>(modeInt);
    updateUiForMode();
    emit modeChanged(m_mode);
}

void InferencePanel::onInferClicked() {
    emit inferenceRequested();
}

void InferencePanel::requestInference() {
    emit inferenceRequested();
}

void InferencePanel::onRateTypeChanged(int index) {
    if (index < 0 || !m_rateTypeCombo) return;
    int typeInt = m_rateTypeCombo->itemData(index).toInt();
    m_rateType = static_cast<AIViewer::RateType>(typeInt);
    updateUiForRateType();
    int value = (m_rateType == AIViewer::RateType::ByFrame && m_rateSpinFrame)
        ? m_rateSpinFrame->value()
        : (m_rateSpinTime ? m_rateSpinTime->value() : 1);
    emit requestRateChanged(value, m_rateType);
}

void InferencePanel::onFrameRateChanged(int value) {
    emit rateLimitChanged(value);
    emit requestRateChanged(value, AIViewer::RateType::ByFrame);
}

void InferencePanel::onTimeRateChanged(int value) {
    emit requestRateChanged(value, AIViewer::RateType::ByTime);
}

void InferencePanel::onModelChanged(int index) {
    if (m_modelCombo && index >= 0)
        emit remoteModelChanged(m_modelCombo->itemText(index));
}

void InferencePanel::onDeviceChanged(int index) {
    if (m_deviceCombo && index >= 0)
        emit remoteDeviceChanged(m_deviceCombo->itemText(index));
}

void InferencePanel::onLocalModelChanged(int index) {
    if (m_inferenceTarget == AIViewer::InferenceTarget::Local && m_localModelCombo && index >= 0)
        emit localModelChanged(localModelName());
}

void InferencePanel::onInferenceTargetChanged(int index) {
    if (index < 0 || !m_inferenceTargetCombo) return;
    int targetInt = m_inferenceTargetCombo->itemData(index).toInt();
    m_inferenceTarget = static_cast<AIViewer::InferenceTarget>(targetInt);
    updateUiForInferenceTarget();
    emit inferenceTargetChanged(m_inferenceTarget);
}

void InferencePanel::updateUiForInferenceTarget() {
    bool isLocal = (m_inferenceTarget == AIViewer::InferenceTarget::Local);
    if (m_localOptionsLabel) m_localOptionsLabel->setVisible(isLocal);
    if (m_localModelCombo) m_localModelCombo->setVisible(isLocal);
    if (m_remoteOptionsLabel) m_remoteOptionsLabel->setVisible(!isLocal);
    if (m_remoteModelRow) m_remoteModelRow->setVisible(!isLocal);
    if (m_remoteDeviceRow) m_remoteDeviceRow->setVisible(!isLocal);
}

void InferencePanel::updateUiForMode() {
    bool isOnDemand = (m_mode == AIViewer::InferenceMode::OnDemand);

    if (m_btnInfer) m_btnInfer->setVisible(isOnDemand);
    if (m_rateSectionLabel) m_rateSectionLabel->setVisible(!isOnDemand);
    if (m_rateTypeCombo) m_rateTypeCombo->setVisible(!isOnDemand);
    if (m_rateFrameRow) m_rateFrameRow->setVisible(!isOnDemand);
    if (m_rateTimeRow) m_rateTimeRow->setVisible(!isOnDemand);
    updateUiForRateType();
}

void InferencePanel::updateUiForRateType() {
    bool byFrame = (m_rateType == AIViewer::RateType::ByFrame);
    bool rateSectionVisible = (m_mode == AIViewer::InferenceMode::Auto);
    if (m_rateFrameRow) m_rateFrameRow->setVisible(rateSectionVisible && byFrame);
    if (m_rateTimeRow) m_rateTimeRow->setVisible(rateSectionVisible && !byFrame);
}
