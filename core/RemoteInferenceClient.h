#pragma once

#include <QObject>
#include <QImage>
#include <QString>
#include <QByteArray>
#include <QQueue>
#include <QStringList>

class TransportClient;
template<typename T> class QFutureWatcher;

/// G-1: 비동기 인코딩 결과 (스레드에서 반환)
struct EncodeResult {
    bool ok = false;
    int frameId = 0;
    QString error;
    QByteArray metaUtf8;
    QByteArray jpegData;
};

/** Upgrade.md B-3: 재시도 횟수/백오프 정책. MainWindow에서 needRemoteRequestFailed 수신 시 사용. */
struct RemoteInferenceRetryPolicy {
    static constexpr int maxRetries = 3;
    static constexpr int baseDelayMs = 1000;
    /// N번째 재시도(1-based) 대기 ms = baseDelayMs * 2^(N-1). attemptIndex 1→1s, 2→2s, 3→4s
    static int delayMsForAttempt(int attemptIndex);
};

/**
 * 원격 추론 요청 전송 전담.
 * Bemodule.md Phase 3: 서버로 Binary Frame(meta_len + meta_json + jpeg) 송신.
 * Upgrade.md G-1: JPEG 인코딩을 별도 스레드에서 수행해 UI 프리징 감소.
 * 응답 수신/파싱·DetectionStore 반영은 InferenceCoordinator + MainWindow에서 처리.
 */
class RemoteInferenceClient : public QObject {
    Q_OBJECT
public:
    /// 요청 시 필요한 옵션 (MainWindow가 Panel 값으로 채워 전달)
    struct RequestOptions {
        QImage frame;
        int frameId = 0;
        int resizeWidth = 0;   // 0=원본, 640/960/1280
        int jpegQuality = 80;
        QString model;
        QString device;
        QString sourceType;    // "local" | "remote"
        QString sendMode;      // "current" | "stream"
        double confThres = 0.25;
        int maxDet = 100;
        QStringList classFilter;  // 비어 있으면 전체, 있으면 해당 클래스만 요청 (서버 미지원 시 무시)
    };

    explicit RemoteInferenceClient(QObject* parent = nullptr);
    ~RemoteInferenceClient() override;

    void setTransport(TransportClient* transport);

    /// 패킷 구성(인코딩은 비동기) 후 전송. 성공 시 requestSent, 실패 시 requestFailed 발생.
    /// @return 전송 시도 수락 여부(연결/유효성). 실제 전송 완료는 requestSent로 알림.
    bool requestInference(const RequestOptions& opts);

signals:
    void requestSent(int frameId);
    void requestFailed(int frameId, const QString& error);

private slots:
    void onEncodeFinished();

private:
    void startEncode(const RequestOptions& opts);

    TransportClient* m_transport = nullptr;
    QFutureWatcher<EncodeResult>* m_encodeWatcher = nullptr;
    QQueue<RequestOptions> m_pendingEncodeQueue;
    static constexpr int MaxPendingEncodeQueueSize = 2;
};
