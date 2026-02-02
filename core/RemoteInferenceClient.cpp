#include "RemoteInferenceClient.h"
#include "TransportClient.h"
#include "ProtocolConstants.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QBuffer>
#include <QDateTime>
#include <QtEndian>
#include <QtConcurrent>
#include <QFutureWatcher>

namespace {
constexpr qint64 MaxMetaJsonBytes = 32 * 1024;
constexpr qint64 MaxFrameBytes = 5 * 1024 * 1024;  // 5MB, 서버 max_frame_bytes 기본값

/// G-1: 스레드에서 실행 — 스케일·메타·JPEG 인코딩만 수행
EncodeResult runEncode(RemoteInferenceClient::RequestOptions opts) {
    EncodeResult out;
    out.frameId = opts.frameId;
    out.ok = false;

    QImage img = opts.frame;
    if (img.isNull()) {
        out.error = QStringLiteral("전송할 프레임이 없음");
        return out;
    }
    int origW = img.width();
    int origH = img.height();
    int resizeW = opts.resizeWidth;
    if (resizeW > 0 && origW > resizeW) {
        int resizeH = (origH * resizeW) / origW;
        img = img.scaled(resizeW, resizeH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    using namespace ProtocolConstants;
    QJsonObject meta;
    meta.insert(FrameId, opts.frameId);
    meta.insert(OrigW, origW);
    meta.insert(OrigH, origH);
    meta.insert(RequestId, QStringLiteral("req-%1").arg(opts.frameId));
    meta.insert(TimestampMs, static_cast<qint64>(QDateTime::currentMSecsSinceEpoch()));
    if (img.width() != origW || img.height() != origH) {
        meta.insert(ResizeW, img.width());
        meta.insert(ResizeH, img.height());
    }
    meta.insert(ConfThres, opts.confThres);
    meta.insert(MaxDet, opts.maxDet);
    meta.insert(IouThres, 0.45);
    if (!opts.model.isEmpty())
        meta.insert(Model, opts.model);
    if (!opts.device.isEmpty())
        meta.insert(Device, opts.device);
    meta.insert(SourceType, opts.sourceType);
    meta.insert(SendMode, opts.sendMode);
    if (!opts.classFilter.isEmpty()) {
        QJsonArray arr;
        for (const QString& c : opts.classFilter)
            arr.append(c);
        meta.insert(ProtocolConstants::ClassFilter, arr);
    }

    out.metaUtf8 = QJsonDocument(meta).toJson(QJsonDocument::Compact);
    if (out.metaUtf8.size() > MaxMetaJsonBytes) {
        out.error = QStringLiteral("메타 JSON이 너무 큼");
        return out;
    }

    QBuffer jpegBuf;
    jpegBuf.open(QIODevice::WriteOnly);
    if (!img.save(&jpegBuf, "JPEG", opts.jpegQuality)) {
        out.error = QStringLiteral("JPEG 인코딩 실패");
        return out;
    }
    out.jpegData = jpegBuf.data();
    if (out.jpegData.size() > MaxFrameBytes) {
        out.error = QStringLiteral("JPEG 크기가 서버 제한 초과");
        return out;
    }
    out.ok = true;
    return out;
}
}

int RemoteInferenceRetryPolicy::delayMsForAttempt(int attemptIndex) {
    if (attemptIndex <= 0) return baseDelayMs;
    return baseDelayMs * (1 << (attemptIndex - 1));
}

RemoteInferenceClient::RemoteInferenceClient(QObject* parent)
    : QObject(parent)
{
    m_encodeWatcher = new QFutureWatcher<EncodeResult>(this);
    connect(m_encodeWatcher, &QFutureWatcher<EncodeResult>::finished, this, &RemoteInferenceClient::onEncodeFinished);
}

RemoteInferenceClient::~RemoteInferenceClient() = default;

void RemoteInferenceClient::setTransport(TransportClient* transport) {
    m_transport = transport;
}

bool RemoteInferenceClient::requestInference(const RequestOptions& opts) {
    if (!m_transport || !m_transport->isConnected()) {
        emit requestFailed(opts.frameId, QStringLiteral("연결되지 않음"));
        return false;
    }
    if (opts.frame.isNull()) {
        emit requestFailed(opts.frameId, QStringLiteral("전송할 프레임이 없음"));
        return false;
    }

    if (m_encodeWatcher->isRunning()) {
        while (m_pendingEncodeQueue.size() >= MaxPendingEncodeQueueSize)
            m_pendingEncodeQueue.dequeue();
        m_pendingEncodeQueue.enqueue(opts);
        return true;
    }
    startEncode(opts);
    return true;
}

void RemoteInferenceClient::startEncode(const RequestOptions& opts) {
    QFuture<EncodeResult> future = QtConcurrent::run(runEncode, opts);
    m_encodeWatcher->setFuture(future);
}

void RemoteInferenceClient::onEncodeFinished() {
    QFuture<EncodeResult> future = m_encodeWatcher->future();
    EncodeResult result = future.result();
    if (!m_transport || !m_transport->isConnected()) {
        emit requestFailed(result.frameId, QStringLiteral("연결 해제됨"));
    } else if (!result.ok) {
        emit requestFailed(result.frameId, result.error);
    } else {
        QByteArray packet;
        packet.reserve(4 + result.metaUtf8.size() + result.jpegData.size());
        quint32 metaLen = static_cast<quint32>(result.metaUtf8.size());
        quint32 metaLenLE = qToLittleEndian(metaLen);
        packet.append(reinterpret_cast<const char*>(&metaLenLE), 4);
        packet.append(result.metaUtf8);
        packet.append(result.jpegData);
        m_transport->sendBinaryMessage(packet);
        emit requestSent(result.frameId);
    }

    if (!m_pendingEncodeQueue.isEmpty()) {
        RequestOptions next = m_pendingEncodeQueue.dequeue();
        startEncode(next);
    }
}
