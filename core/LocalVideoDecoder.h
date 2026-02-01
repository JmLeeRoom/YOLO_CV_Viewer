#pragma once

#include <QObject>
#include <QImage>
#include <QString>
#include <QMutex>
#include "../common/Types.h"

class QMediaPlayer;
class QVideoSink;

/**
 * 비디오 소스를 Qt Multimedia로 디코딩하여 프레임 단위로 QImage를 제공한다.
 * - 로컬 파일: load(경로) → QUrl::fromLocalFile
 * - RTSP/HTTP URL: load(rtsp://... 또는 http://...) → QUrl(url)
 * - load(pathOrUrl): 파일 또는 URL 로드, duration/FPS 기반 totalFrames 계산.
 *   스트림(duration 0)은 totalFrames를 큰 값으로 두어 재생만 지원.
 * - requestFrame(index): 비동기로 해당 프레임 이미지 요청 → frameReady 시그널
 */
class LocalVideoDecoder : public QObject {
    Q_OBJECT
public:
    explicit LocalVideoDecoder(QObject* parent = nullptr);
    ~LocalVideoDecoder() override;

    bool load(const QString& path);
    void unload();

    bool isLoaded() const { return m_loaded; }
    QString path() const { return m_path; }
    int totalFrames() const { return m_totalFrames; }
    double fps() const { return m_fps; }
    qint64 durationMs() const { return m_durationMs; }
    AIViewer::VideoSourceType sourceType() const { return m_sourceType; }
    bool isLiveStream() const { return m_sourceType == AIViewer::VideoSourceType::LiveStream; }
    /** 로컬 파일이라도 duration을 못 읽으면(unknown-duration) seek 불가 */
    bool isSeekable() const { return m_sourceType == AIViewer::VideoSourceType::LocalFile && !m_unknownDuration; }
    bool isUnknownDuration() const { return m_unknownDuration; }

    /** 비동기: 해당 프레임을 디코딩해 frameReady(int frameIndex, QImage) 발생 */
    void requestFrame(int frameIndex);

    /** 연속 재생 모드: QMediaPlayer를 멈추지 않고 연속으로 프레임을 전달한다. */
    void setContinuousPlayback(bool enabled, double speed = 1.0);
    bool isContinuousPlayback() const { return m_continuousPlayback; }
    void setPlaybackSpeed(double speed);

signals:
    void loaded(bool success, const QString& errorMessage);
    /** 로드 후 duration이 나중에 알려진 경우(예: 폴백 totalFrames=1 후) UI 갱신용 */
    void metadataUpdated(int totalFrames, double fps);
    void frameReady(int frameIndex, const QImage& image);
    void sourceTypeChanged(AIViewer::VideoSourceType type);
    void continuousPlaybackFinished();
    void playbackError(const QString& message);
    /** 디버그: 프레임 수신/변환 실패 시 포맷·사유 (로그 연결용) */
    void videoFrameDiagnostic(const QString& message);

private slots:
    void onMediaStatusChanged();
    void onDurationChanged(qint64 duration);
    void onVideoFrameChanged(const class QVideoFrame& frame);

private:
    void updateMetadataFromDuration();
    void takeNextFrameAsRequested();
    /** toImage()가 null일 때 map 기반 변환 시도 (RGB 계열). map/unmap 호출을 위해 복사본 사용. */
    static QImage imageFromVideoFrame(QVideoFrame frame);

    QMediaPlayer* m_player = nullptr;
    QVideoSink* m_sink = nullptr;

    QString m_path;
    bool m_loaded = false;
    qint64 m_durationMs = 0;
    double m_fps = 30.0;
    int m_totalFrames = 0;
    AIViewer::VideoSourceType m_sourceType = AIViewer::VideoSourceType::None;

    mutable QMutex m_pendingMutex;  // client_develop §3: requestFrame 경쟁 조건 방지
    int m_pendingFrameIndex = -1;
    bool m_waitingForFrame = false;
    bool m_continuousPlayback = false;
    bool m_unknownDuration = false;  // 로컬 파일인데 duration 0 → unknown-length, seek/step 비활성
    bool m_videoFrameDiagnosticEmitted = false;  // 동일 원인 로그 스팸 방지
};
