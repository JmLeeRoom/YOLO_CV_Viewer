#pragma once

#include <QObject>
#include <QMap>
#include <QVector>

class StatsModel;

/**
 * Upgrade.md D-1: 전송/수신 FPS, RTT, latency 계산을 별도 서비스로 분리.
 * Inference 요청/응답 시간 기반 클라이언트 측 latency·receiveFPS 계산.
 * 서버에서 오는 needStats 값은 feedServerStats로 전달해 StatsModel에 반영.
 */
class StatsService : public QObject {
    Q_OBJECT
public:
    explicit StatsService(QObject* parent = nullptr);
    ~StatsService() override;

    void setStatsModel(StatsModel* model);

    /// Inference 요청 전송 시 호출 (frameId별 타임스탬프 기록)
    void feedRequestSent(int frameId);
    /// Inference 결과 수신 시 호출 — latency 및 수신 FPS 계산 후 StatsModel 갱신
    void feedResultReceived(int frameId);
    /// 서버에서 needStats로 전달된 값 전달 — StatsModel에 그대로 반영
    void feedServerStats(int latencyMs, int queueDepth, int droppedFrames, int rttMs, double receiveFps);

private:
    void updateReceiveFpsFromWindow();

    StatsModel* m_statsModel = nullptr;
    QMap<int, qint64> m_requestTimes;
    QVector<qint64> m_resultTimestamps;
    static constexpr int kReceiveFpsWindowSize = 30;
};
