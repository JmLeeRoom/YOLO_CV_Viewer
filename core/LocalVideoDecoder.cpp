#include "LocalVideoDecoder.h"
#include <QMediaPlayer>
#include <QVideoSink>
#include <QVideoFrame>
#include <QVideoFrameFormat>
#include <QUrl>
#include <QFileInfo>
#include <QMediaMetaData>
#include <QAudioOutput>
#include <QTimer>

namespace {
constexpr double FpsMin = 0.1;
constexpr double FpsMax = 120.0;
// 스트림(rtsp 등)에서 duration 미지원 시 재생만 허용하기 위한 가상 총 프레임
constexpr int InfiniteStreamFrames = 24 * 60 * 60 * 30;  // 1시간 @ 30fps
// 로컬 파일 최소 크기: 헤더만 있는 빈 MP4(손상/미완성 저장) 조기 감지. 1KB 미만이면 의심.
constexpr qint64 MinLocalFileSizeBytes = 1024;
}

LocalVideoDecoder::LocalVideoDecoder(QObject* parent)
    : QObject(parent)
{
    m_sink = new QVideoSink(this);
    m_player = new QMediaPlayer(this);
    m_player->setVideoSink(m_sink);
    m_player->setAudioOutput(nullptr);
    m_player->setLoops(QMediaPlayer::Once);

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, &LocalVideoDecoder::onMediaStatusChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &LocalVideoDecoder::onDurationChanged);
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this]() {
        QString msg = m_player->errorString();
        if (msg.isEmpty()) msg = tr("알 수 없는 미디어 오류");
        msg += QStringLiteral(" [error=%1, mediaStatus=%2]")
                   .arg(static_cast<int>(m_player->error()))
                   .arg(static_cast<int>(m_player->mediaStatus()));
        if (m_path.contains(QStringLiteral("rtsp://"), Qt::CaseInsensitive)) {
            msg += QStringLiteral(" ");
            msg += tr("RTSP 연결 실패 시: VLC에서 'RTSP over TCP'로만 재생된다면 Qt Multimedia는 TCP 전송 강제를 지원하지 않아 재생이 불가할 수 있습니다. (QTBUG-117074)");
        }
        emit playbackError(msg);
    });
    connect(m_sink, &QVideoSink::videoFrameChanged, this, &LocalVideoDecoder::onVideoFrameChanged);
}

LocalVideoDecoder::~LocalVideoDecoder() = default;

bool LocalVideoDecoder::load(const QString& path) {
    unload();

    if (path.isEmpty()) {
        emit loaded(false, tr("파일 경로가 비어 있습니다."));
        return false;
    }

    m_path = path;
    m_loaded = false;
    m_durationMs = 0;
    m_fps = 30.0;
    m_totalFrames = 0;
    m_pendingFrameIndex = -1;
    m_waitingForFrame = false;
    m_videoFrameDiagnosticEmitted = false;

    QUrl url;
    if (path.contains("://")) {
        url = QUrl(path);
        m_sourceType = AIViewer::VideoSourceType::LiveStream;
    } else {
        QFileInfo fi(path);
        if (!fi.exists()) {
            m_path.clear();
            emit loaded(false, tr("파일이 존재하지 않습니다."));
            return false;
        }
        if (fi.size() < MinLocalFileSizeBytes) {
            m_path.clear();
            emit loaded(false,
                tr("파일이 비정상적으로 작습니다(%1 bytes). 손상되었거나 저장이 완료되지 않았을 수 있습니다. "
                   "정상 MP4는 보통 수십 KB 이상입니다.")
                    .arg(fi.size()));
            return false;
        }
        url = QUrl::fromLocalFile(path);
        m_sourceType = AIViewer::VideoSourceType::LocalFile;
        // 일부 환경(예: Windows 특정 코덱)에서 LoadedMedia가 오지 않을 수 있음 → 폴백으로 2초 후 로드 완료 시도
        QTimer::singleShot(2000, this, [this]() {
            if (m_loaded || m_path.isEmpty()) return;
            if (m_player->mediaStatus() == QMediaPlayer::InvalidMedia) {
                m_loaded = false;
                emit loaded(false, m_player->errorString().isEmpty() ? tr("미디어를 열 수 없습니다.") : m_player->errorString());
                return;
            }
            m_durationMs = m_player->duration();
            QMediaMetaData meta = m_player->metaData();
            QVariant frameRate = meta.value(QMediaMetaData::VideoFrameRate);
            if (frameRate.isValid() && frameRate.canConvert<double>()) {
                double rate = frameRate.toDouble();
                if (rate > FpsMin && rate < FpsMax)
                    m_fps = rate;
            }
            if (m_durationMs > 0) {
                updateMetadataFromDuration();
            } else {
                // duration 0 → unknown-length: 1프레임으로 두면 "재생 시작→즉시 재생 끝" 발생. 큰 값으로 두고 EndOfMedia에서 종료.
                m_totalFrames = InfiniteStreamFrames;
                m_fps = 30.0;
                m_unknownDuration = true;
            }
            m_loaded = true;
            emit sourceTypeChanged(m_sourceType);
            emit loaded(true, QString());
        });
    }
    m_player->setSource(url);
    return true;
}

void LocalVideoDecoder::unload() {
    m_continuousPlayback = false;
    m_pendingFrameIndex = -1;
    m_waitingForFrame = false;
    m_player->setPlaybackRate(1.0);
    m_player->setSource(QUrl());
    m_path.clear();
    m_loaded = false;
    m_durationMs = 0;
    m_fps = 30.0;
    m_totalFrames = 0;
    m_sourceType = AIViewer::VideoSourceType::None;
    m_unknownDuration = false;
    m_videoFrameDiagnosticEmitted = false;
}

void LocalVideoDecoder::onMediaStatusChanged() {
    auto status = m_player->mediaStatus();
    if (status == QMediaPlayer::InvalidMedia) {
        m_loaded = false;
        emit loaded(false, m_player->errorString().isEmpty() ? tr("미디어를 열 수 없습니다.") : m_player->errorString());
        return;
    }
    if (status == QMediaPlayer::EndOfMedia && m_continuousPlayback) {
        m_continuousPlayback = false;
        m_player->setPlaybackRate(1.0);
        emit continuousPlaybackFinished();
        return;
    }
    if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
        m_durationMs = m_player->duration();
        QMediaMetaData meta = m_player->metaData();
        QVariant frameRate = meta.value(QMediaMetaData::VideoFrameRate);
        if (frameRate.isValid() && frameRate.canConvert<double>()) {
            double rate = frameRate.toDouble();
            if (rate > FpsMin && rate < FpsMax)
                m_fps = rate;
        }
        if (m_durationMs > 0) {
            updateMetadataFromDuration();
            m_loaded = true;
            emit sourceTypeChanged(m_sourceType);
            emit loaded(true, QString());
        } else if (m_sourceType == AIViewer::VideoSourceType::LiveStream) {
            // RTSP 등 스트림: duration 미지원 → 재생만 지원 (seek 불가)
            m_totalFrames = InfiniteStreamFrames;
            m_loaded = true;
            emit sourceTypeChanged(m_sourceType);
            emit loaded(true, QString());
        } else {
            // 로컬 파일인데 duration이 0: 백엔드가 나중에 알려줌. onDurationChanged 또는 지연 재확인으로 loaded 발생
            auto tryEmitLoaded = [this]() {
                if (m_loaded || m_path.isEmpty()) return;
                m_durationMs = m_player->duration();
                if (m_durationMs > 0) {
                    QMediaMetaData meta = m_player->metaData();
                    QVariant frameRate = meta.value(QMediaMetaData::VideoFrameRate);
                    if (frameRate.isValid() && frameRate.canConvert<double>()) {
                        double rate = frameRate.toDouble();
                        if (rate > FpsMin && rate < FpsMax)
                            m_fps = rate;
                    }
                    updateMetadataFromDuration();
                    m_loaded = true;
                    emit sourceTypeChanged(m_sourceType);
                    emit loaded(true, QString());
                }
            };
            QTimer::singleShot(300, this, tryEmitLoaded);
            // 일부 플랫폼/코덱에서는 duration이 300ms 내에 오지 않음. 1초 후 한 번 더 시도 후, 그래도 0이면 폴백으로 loaded 발생
            QTimer::singleShot(1000, this, [this]() {
                if (m_loaded || m_path.isEmpty()) return;
                m_durationMs = m_player->duration();
                if (m_durationMs > 0) {
                    QMediaMetaData meta = m_player->metaData();
                    QVariant frameRate = meta.value(QMediaMetaData::VideoFrameRate);
                    if (frameRate.isValid() && frameRate.canConvert<double>()) {
                        double rate = frameRate.toDouble();
                        if (rate > FpsMin && rate < FpsMax)
                            m_fps = rate;
                    }
                    updateMetadataFromDuration();
                    m_loaded = true;
                    emit sourceTypeChanged(m_sourceType);
                    emit loaded(true, QString());
                } else {
                    // duration 미보고: totalFrames=1이면 PlaybackController가 한 틱에 재생 끝 처리 → unknown-length로 두고 EndOfMedia에서 종료
                    m_totalFrames = InfiniteStreamFrames;
                    m_fps = 30.0;
                    m_unknownDuration = true;
                    m_loaded = true;
                    emit sourceTypeChanged(m_sourceType);
                    emit loaded(true, QString());
                }
            });
        }
    }
}

void LocalVideoDecoder::onDurationChanged(qint64 duration) {
    if (duration <= 0) return;
    m_durationMs = duration;
    QMediaMetaData meta = m_player->metaData();
    QVariant frameRate = meta.value(QMediaMetaData::VideoFrameRate);
    if (frameRate.isValid() && frameRate.canConvert<double>()) {
        double rate = frameRate.toDouble();
        if (rate > FpsMin && rate < FpsMax)
            m_fps = rate;
    }
    int oldTotal = m_totalFrames;
    updateMetadataFromDuration();
    if (!m_loaded && m_totalFrames > 0) {
        m_loaded = true;
        emit sourceTypeChanged(m_sourceType);
        emit loaded(true, QString());
    } else if (m_loaded && m_totalFrames > 0 && m_totalFrames != oldTotal) {
        emit metadataUpdated(m_totalFrames, m_fps);
    }
}

void LocalVideoDecoder::updateMetadataFromDuration() {
    if (m_durationMs <= 0 || m_fps <= 0) return;
    m_totalFrames = static_cast<int>((m_durationMs / 1000.0) * m_fps);
    if (m_totalFrames < 1) m_totalFrames = 1;
}

QImage LocalVideoDecoder::imageFromVideoFrame(QVideoFrame frame) {
    QImage image = frame.toImage();
    if (!image.isNull()) return image;
    if (!frame.isValid() || !frame.map(QVideoFrame::ReadOnly)) return QImage();
    QVideoFrameFormat fmt = frame.surfaceFormat();
    QImage::Format imgFmt = QVideoFrameFormat::imageFormatFromPixelFormat(fmt.pixelFormat());
    if (imgFmt != QImage::Format_Invalid && frame.planeCount() > 0) {
        const int w = frame.width();
        const int h = frame.height();
        const uchar* bits = frame.bits(0);
        const int bytesPerLine = frame.bytesPerLine(0);
        if (bits && w > 0 && h > 0 && bytesPerLine > 0)
            image = QImage(bits, w, h, bytesPerLine, imgFmt).copy();
    }
    frame.unmap();
    return image;
}

void LocalVideoDecoder::onVideoFrameChanged(const QVideoFrame& frame) {
    if (!frame.isValid()) {
        if (!m_videoFrameDiagnosticEmitted) {
            m_videoFrameDiagnosticEmitted = true;
            emit videoFrameDiagnostic(tr("videoFrameChanged: frame invalid. 백엔드가 프레임을 전달하지 않음."));
        }
        return;
    }

    QImage image = frame.toImage();
    if (image.isNull())
        image = imageFromVideoFrame(QVideoFrame(frame));
    if (image.isNull()) {
        if (!m_videoFrameDiagnosticEmitted) {
            m_videoFrameDiagnosticEmitted = true;
            QString fmtStr = QVideoFrameFormat::pixelFormatToString(frame.surfaceFormat().pixelFormat());
            emit videoFrameDiagnostic(tr("toImage 실패 (포맷=%1). FFmpeg 플러그인·코덱 확인.").arg(fmtStr));
        }
        return;
    }
    m_videoFrameDiagnosticEmitted = false;  // 성공 시 리셋해 다음 실패 시 다시 로그

    // 연속 재생 모드: pause 없이 매 프레임을 그대로 전달
    if (m_continuousPlayback) {
        qint64 posMs = m_player->position();
        int frameIndex = (m_fps > 0) ? static_cast<int>(posMs * m_fps / 1000.0) : 0;
        if (frameIndex < 0) frameIndex = 0;
        if (m_totalFrames > 0 && frameIndex >= m_totalFrames)
            frameIndex = m_totalFrames - 1;
        emit frameReady(frameIndex, image);
        return;
    }

    // 단일 프레임 모드 (프레임 스텝, 슬라이더 이동 등)
    QMutexLocker lock(&m_pendingMutex);
    if (!m_waitingForFrame || m_pendingFrameIndex < 0) return;
    int index = m_pendingFrameIndex;
    m_pendingFrameIndex = -1;
    m_waitingForFrame = false;
    lock.unlock();

    if (m_sourceType != AIViewer::VideoSourceType::LiveStream)
        m_player->pause();
    emit frameReady(index, image);
}

void LocalVideoDecoder::takeNextFrameAsRequested() {
    QMutexLocker lock(&m_pendingMutex);
    if (!m_waitingForFrame || m_pendingFrameIndex < 0) return;
    int index = m_pendingFrameIndex;
    m_pendingFrameIndex = -1;
    m_waitingForFrame = false;
    lock.unlock();

    QVideoFrame frame = m_sink->videoFrame();
    if (!frame.isValid()) return;
    QImage image = frame.toImage();
    if (image.isNull()) return;
    emit frameReady(index, image);
}

void LocalVideoDecoder::requestFrame(int frameIndex) {
    if (!m_loaded || m_totalFrames <= 0) return;
    if (frameIndex < 0) frameIndex = 0;
    if (frameIndex >= m_totalFrames) frameIndex = m_totalFrames - 1;

    // 연속 재생 중에는 seek 하지 않음 — QMediaPlayer가 자체적으로 프레임 전달
    if (m_continuousPlayback) return;

    {
        QMutexLocker lock(&m_pendingMutex);
        m_pendingFrameIndex = frameIndex;
        m_waitingForFrame = true;
    }

    if (m_sourceType == AIViewer::VideoSourceType::LiveStream) {
        // Live stream: don't seek — just ensure playback is running.
        if (m_player->playbackState() != QMediaPlayer::PlayingState)
            m_player->play();
    } else if (m_unknownDuration) {
        // unknown-duration 로컬: seek 불가, 처음부터 재생만 (UI에서 requestFrame(0)만 호출됨)
        m_player->setPosition(0);
        m_player->play();
    } else {
        // Local file (known duration): seek to position then play
        qint64 posMs = static_cast<qint64>(frameIndex * 1000.0 / m_fps);
        m_player->setPosition(posMs);
        m_player->play();
    }
}

void LocalVideoDecoder::setContinuousPlayback(bool enabled, double speed) {
    if (m_continuousPlayback == enabled) return;
    m_continuousPlayback = enabled;
    if (!m_loaded) return;
    if (m_sourceType == AIViewer::VideoSourceType::LiveStream) return;

    if (enabled) {
        m_player->setPlaybackRate(speed);
        m_player->play();
    } else {
        m_player->pause();
        m_player->setPlaybackRate(1.0);
    }
}

void LocalVideoDecoder::setPlaybackSpeed(double speed) {
    if (m_continuousPlayback && m_sourceType != AIViewer::VideoSourceType::LiveStream) {
        m_player->setPlaybackRate(speed > 0 ? speed : 1.0);
    }
}
