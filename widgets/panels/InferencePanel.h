#pragma once

// Bemodule.md Phase 5: UI 위젯은 사용자 입력→시그널, 모델/시그널→표시만 담당. 비즈니스 로직 없음.

#include <QGroupBox>
#include <QStringList>
#include "../../common/Types.h"

class QComboBox;
class QPushButton;
class QSpinBox;
class QProgressBar;
class QLabel;

class InferencePanel : public QGroupBox {
    Q_OBJECT
public:
    explicit InferencePanel(QWidget* parent = nullptr);

    // 상태 조회
    AIViewer::InferenceMode mode() const { return m_mode; }
    AIViewer::RateType rateType() const { return m_rateType; }
    int rateLimit() const;
    AIViewer::InferenceTarget inferenceTarget() const { return m_inferenceTarget; }
    QString modelName() const;
    QString deviceName() const;
    /// Local 선택 시 의미 있음. 현재는 "Tiny" 한 종류만 (AI.md Phase 1)
    QString localModelName() const;

    /// process9: 재생 중 자동 추론 시 프로그램에서 요청 (Auto infer 등)
    void requestInference();

    // 상태 설정
    void setMode(AIViewer::InferenceMode mode);
    void setRateType(AIViewer::RateType type);
    void setRateLimit(int value);
    void setProgress(int value, int max = 100);
    void setPendingCount(int count);
    void setAvailableModels(const QStringList& names);
    void setAvailableDevices(const QStringList& names);
    void setEnabled(bool enabled);
    void setInferenceTarget(AIViewer::InferenceTarget target);
    /// E-1: 저장된 로컬 모델명 복원
    void setLocalModelName(const QString& name);

signals:
    void inferenceRequested();
    void modeChanged(AIViewer::InferenceMode mode);
    void rateLimitChanged(int everyNFrames);  // backward compat (frame rate only)
    void requestRateChanged(int value, AIViewer::RateType type);
    void remoteModelChanged(const QString& modelName);
    void remoteDeviceChanged(const QString& deviceName);
    void localModelChanged(const QString& modelName);
    void inferenceTargetChanged(AIViewer::InferenceTarget target);

private slots:
    void onModeChanged(int index);
    void onInferClicked();
    void onRateTypeChanged(int index);
    void onFrameRateChanged(int value);
    void onTimeRateChanged(int value);
    void onModelChanged(int index);
    void onDeviceChanged(int index);
    void onLocalModelChanged(int index);
    void onInferenceTargetChanged(int index);

private:
    void setupUi();
    void updateUiForMode();
    void updateUiForRateType();
    void updateUiForInferenceTarget();

    QComboBox* m_modeCombo = nullptr;
    QPushButton* m_btnInfer = nullptr;
    QComboBox* m_rateTypeCombo = nullptr;
    QSpinBox* m_rateSpinFrame = nullptr;
    QSpinBox* m_rateSpinTime = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_pendingLabel = nullptr;
    QLabel* m_rateSectionLabel = nullptr;
    QLabel* m_serverStatusLabel = nullptr;
    QLabel* m_rateFrameLabel = nullptr;
    QLabel* m_rateTimeLabel = nullptr;
    QWidget* m_rateFrameRow = nullptr;
    QWidget* m_rateTimeRow = nullptr;
    QLabel* m_inferenceTargetLabel = nullptr;
    QComboBox* m_inferenceTargetCombo = nullptr;
    QLabel* m_localOptionsLabel = nullptr;
    QComboBox* m_localModelCombo = nullptr;
    QLabel* m_remoteOptionsLabel = nullptr;
    QWidget* m_remoteModelRow = nullptr;
    QWidget* m_remoteDeviceRow = nullptr;
    QComboBox* m_modelCombo = nullptr;
    QComboBox* m_deviceCombo = nullptr;

    AIViewer::InferenceMode m_mode = AIViewer::InferenceMode::OnDemand;
    AIViewer::RateType m_rateType = AIViewer::RateType::ByFrame;
    AIViewer::InferenceTarget m_inferenceTarget = AIViewer::InferenceTarget::Local;
};
