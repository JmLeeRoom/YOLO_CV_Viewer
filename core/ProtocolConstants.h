#pragma once

#include <QString>

/**
 * Upgrade.md A-3: 서버·클라이언트 JSON 프로토콜 타입/키 문자열 통합.
 * Server.md 및 기존 JSON 처리와 동일한 문자열 사용.
 */
namespace ProtocolConstants {

// ─── 메시지 타입 (공통) ─────────────────────────────────────────────────────
inline const QString Type = QStringLiteral("type");

// Client → Server (Text)
inline const QString GetCapabilities = QStringLiteral("get_capabilities");
inline const QString SetConfig = QStringLiteral("set_config");
inline const QString Subscribe = QStringLiteral("subscribe");
inline const QString Unsubscribe = QStringLiteral("unsubscribe");

// Server → Client (Text)
inline const QString Capabilities = QStringLiteral("capabilities");
inline const QString Result = QStringLiteral("result");
inline const QString Progress = QStringLiteral("progress");
inline const QString Stats = QStringLiteral("stats");
inline const QString Error = QStringLiteral("error");
inline const QString SubscribeResult = QStringLiteral("subscribe_result");
inline const QString UnsubscribeResult = QStringLiteral("unsubscribe_result");

// ─── Subscribe / Unsubscribe ─────────────────────────────────────────────
inline const QString StreamId = QStringLiteral("stream_id");
inline const QString Success = QStringLiteral("success");

// ─── Capabilities ─────────────────────────────────────────────────────────
inline const QString Models = QStringLiteral("models");
inline const QString Devices = QStringLiteral("devices");

// ─── Result / Detection ───────────────────────────────────────────────────
inline const QString FrameId = QStringLiteral("frame_id");
inline const QString Detections = QStringLiteral("detections");
inline const QString Bbox = QStringLiteral("bbox");
inline const QString ClassName = QStringLiteral("class_name");
inline const QString Conf = QStringLiteral("conf");
/// C-ISSUE-2: 서버 스키마 변형 지원 (score, confidence, class 등)
inline const QString Score = QStringLiteral("score");
inline const QString Confidence = QStringLiteral("confidence");
inline const QString Prob = QStringLiteral("prob");
inline const QString Class = QStringLiteral("class");
inline const QString TrackId = QStringLiteral("track_id");
inline const QString LatencyMs = QStringLiteral("latency_ms");
inline const QString QueueDepth = QStringLiteral("queue_depth");
inline const QString DroppedFrames = QStringLiteral("dropped_frames");

// ─── Progress ─────────────────────────────────────────────────────────────
inline const QString Pending = QStringLiteral("pending");

// ─── Stats ────────────────────────────────────────────────────────────────
inline const QString RttMs = QStringLiteral("rtt_ms");
inline const QString ReceiveFps = QStringLiteral("receive_fps");
inline const QString ServerQueueDepth = QStringLiteral("server_queue_depth");

// ─── Error ────────────────────────────────────────────────────────────────
inline const QString Code = QStringLiteral("code");
inline const QString Message = QStringLiteral("message");

// ─── Binary meta (Client → Server 추론 요청) ───────────────────────────────
inline const QString RequestId = QStringLiteral("request_id");
inline const QString TimestampMs = QStringLiteral("timestamp_ms");
inline const QString OrigW = QStringLiteral("orig_w");
inline const QString OrigH = QStringLiteral("orig_h");
inline const QString ResizeW = QStringLiteral("resize_w");
inline const QString ResizeH = QStringLiteral("resize_h");
inline const QString ConfThres = QStringLiteral("conf_thres");
inline const QString MaxDet = QStringLiteral("max_det");
inline const QString IouThres = QStringLiteral("iou_thres");
inline const QString Model = QStringLiteral("model");
inline const QString Device = QStringLiteral("device");
inline const QString SourceType = QStringLiteral("source_type");
inline const QString SendMode = QStringLiteral("send_mode");
/// 선택 시 해당 클래스만 검출 요청 (서버 미지원 시 무시됨)
inline const QString ClassFilter = QStringLiteral("class_filter");

} // namespace ProtocolConstants
