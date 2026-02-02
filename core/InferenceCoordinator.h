#pragma once

#include <QObject>
#include <QImage>
#include <QStringList>
#include <QVector>
#include <QQueue>
#include "../common/Types.h"
#include "InferenceRequestBuilder.h"

class TransportClient;
class LocalInferenceEngine;
class RemoteInferenceClient;
class QTimer;

/**
 * 추론 요청/응답을 담당하는 Coordinator.
 * - Local/Remote 분기: Remote+연결 시 needSendInferenceRequest 발생, Local 시 더미 타이머 후 needDetections 등 발생.
 * - 서버 Text 메시지 파싱: capabilities, result, progress, stats, error → 각 need* 시그널 발생.
 * - UI(Progress/Pending/Detections/Stats)는 MainWindow가 need* 시그널을 구독해 반영.
 */
class InferenceCoordinator : public QObject {
    Q_OBJECT
public:
    explicit InferenceCoordinator(QObject* parent = nullptr);
    ~InferenceCoordinator() override;

    void setTransport(TransportClient* transport);
    void setInferenceTarget(AIViewer::InferenceTarget target);
    void setLocalEngine(LocalInferenceEngine* engine);
    void setRemoteInferenceClient(RemoteInferenceClient* client);

    /// Remote 추론 요청: UI 파라미터만 전달, 내부에서 조립 후 전송 (Upgrade.md B-1)
    void requestRemoteInference(const InferenceRequestBuilder::RequestParams& params);

    /// 사용자 추론 요청 (MainWindow가 현재 프레임 전달)
    void requestInference(const QImage& frame);

    /// 로컬 모델 로드 (MainWindow가 Local 선택/로컬 모델 변경 시 호출)
    void loadLocalModel(const QString& modelName);

    /// 서버 Text 메시지 수신 시 호출 (transport->textMessageReceived → 이 슬롯 연결)
    void onServerTextMessage(const QString& text);

    /// G-2: 연결 해제 시 호출 — pending/큐 초기화
    void resetRemoteBackpressure();

signals:
    /// Remote 추론 요청 전송 필요 (MainWindow가 패킷 구성 후 sendBinaryMessage)
    void needSendInferenceRequest();
    /// capabilities 수신 → MainWindow가 InferencePanel에 models/devices 설정
    void needCapabilities(const QStringList& models, const QStringList& devices);
    /// result 수신 → MainWindow가 onDetectionsReceived 등 호출 (Local/더미용)
    void needDetections(const QVector<AIViewer::BoundingBox>& boxes);
    /// Remote result 수신 → MainWindow가 FrameDetectionStore 저장 및 현재 프레임이면 DetectionStore 갱신 (Upgrade F-1)
    void needDetectionsForFrame(int frameId, const QVector<AIViewer::BoundingBox>& boxes);
    /// result 수신 시 로그용 (frame_id, detection count)
    void resultReceived(int frameId, int detectionCount);
    void needProgress(int value, int max);
    void needPendingCount(int count);
    /// stats 수신 → MainWindow가 StatsModel 갱신
    void needStats(int latencyMs, int queueDepth, int droppedFrames, int rttMs, double receiveFps);
    /// error 수신 → MainWindow가 로그 출력 및 progress/pending 초기화
    void needError(const QString& code, const QString& message, int frameId);
    /// Upgrade.md B-3: Remote 전송 실패 시 progress/pending 리셋 후 발생. MainWindow는 로그·재시도만 수행.
    void needRemoteRequestFailed(int frameId, const QString& error);
    /// Local 더미 추론 시작 시 (MainWindow가 로그 "추론 요청 (더미)" 출력용)
    void localDummyRequested();
    /// Local 추론 성공 시 (MainWindow가 로그 "로컬 추론 완료: N개" 출력용)
    void localInferenceSucceeded(int detectionCount);
    /// Local 엔진 모델 로드/추론 에러 (MainWindow가 로그 출력)
    void needLocalError(const QString& message);
    /// 로컬 모델 로드 결과 (MainWindow가 로그 출력)
    void needLocalModelLoadResult(bool success, const QString& modelName);
private slots:
    void onDummyTimerFinished();
    void onLocalInferenceFinished(const QVector<AIViewer::BoundingBox>& boxes);
    void onLocalInferenceError(const QString& message);
    void onRemoteRequestFailed(int frameId, const QString& error);

    /// G-2: 서버 pending 수신 시 대기 중인 요청 전송
    void tryFlushPendingRequests();

private:
    TransportClient* m_transport = nullptr;
    RemoteInferenceClient* m_remoteInferenceClient = nullptr;
    LocalInferenceEngine* m_localEngine = nullptr;
    AIViewer::InferenceTarget m_inferenceTarget = AIViewer::InferenceTarget::Remote;
    QTimer* m_dummyTimer = nullptr;
    static constexpr int DummyInferenceDelayMs = 400;

    /// G-2: sendMode=stream 시 pending 기반 스로틀링
    int m_lastPendingCount = 0;
    static constexpr int MaxPendingThreshold = 5;
    QQueue<InferenceRequestBuilder::RequestParams> m_pendingRequestQueue;
};
