#pragma once

#include <QObject>
#include "../common/Types.h"

class QTimer;

/**
 * Upgrade.md B-2: ByFrame/ByTime 자동 추론 로직 통합.
 * MainWindow는 재생/모드/레이트 상태와 frame 이벤트만 전달; 발화 시 needInferenceRequest 발생.
 */
class AutoInferenceController : public QObject {
    Q_OBJECT
public:
    explicit AutoInferenceController(QObject* parent = nullptr);
    ~AutoInferenceController() override;

    void setPlaying(bool playing);
    void setAutoMode(bool autoMode);
    void setRateType(AIViewer::RateType type);
    void setRate(int value);  // ByFrame: every N frames; ByTime: N per sec

    /// 재생 중 프레임 요청 시 MainWindow가 호출 (ByFrame 시 N프레임마다 needInferenceRequest)
    void onFrameReceived(int frameIndex);

signals:
    void needInferenceRequest();

private slots:
    void onByTimeTimeout();

private:
    void updateByTimeTimer();

    bool m_playing = false;
    bool m_autoMode = false;
    AIViewer::RateType m_rateType = AIViewer::RateType::ByFrame;
    int m_rate = 1;
    QTimer* m_byTimeTimer = nullptr;
};
