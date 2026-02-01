#pragma once

#include <QString>
#include <QRectF>
#include <QColor>

namespace AIViewer {

// ─── Connection States ─────────────────────────────────────────────────────
enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected
};

// ─── Inference Modes ───────────────────────────────────────────────────────
enum class InferenceMode {
    OnDemand,   // 버튼 눌러 1회 요청
    Auto        // 재생 중 자동 요청
};

// ─── Request Rate Type (process_2.md 5-1.B, 5-4) ────────────────────────────
enum class RateType {
    ByFrame,    // Every N frames
    ByTime      // N requests/sec
};

// ─── Inference Target (AI.md Phase 1: Local / Remote) ──────────────────────
enum class InferenceTarget {
    Local,   // 로컬 엔진 (ONNX Runtime, Tiny 등)
    Remote   // 서버 전송
};

// ─── Video Source Type ────────────────────────────────────────────────────────
enum class VideoSourceType {
    None,        // No video loaded
    LocalFile,   // Seekable local file with finite duration
    LiveStream   // RTSP/HTTP live stream (not seekable)
};

// ─── Log Levels ────────────────────────────────────────────────────────────
enum class LogLevel {
    Info,
    Warning,
    Error
};

// ─── Label Format ──────────────────────────────────────────────────────────
enum class LabelFormat {
    ClassOnly,      // "person"
    ClassScore,     // "person 0.95"
    ClassId         // "person #3"
};

// ─── Color Policy ──────────────────────────────────────────────────────────
enum class ColorPolicy {
    ByClass,    // 클래스별 고정 색상
    ByTrack     // 트래킹 ID별 색상
};

// ─── Bounding Box ──────────────────────────────────────────────────────────
struct BoundingBox {
    QRectF rect;        // x, y, width, height (normalized or pixel)
    QString className;
    double score = 0.0;
    int trackId = -1;   // -1 if not tracking
    QColor color;       // 표시용 색상
    bool selected = false;

    bool operator==(const BoundingBox& other) const {
        return rect == other.rect && className == other.className
            && qFuzzyCompare(score, other.score) && trackId == other.trackId
            && color == other.color && selected == other.selected;
    }
};

// ─── Detection Result ──────────────────────────────────────────────────────
struct Detection {
    int index = 0;
    QString className;
    double score = 0.0;
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
    int trackId = -1;
};

// ─── Stats Data ────────────────────────────────────────────────────────────
struct StatsData {
    int rttMs = 0;              // Round Trip Time
    double sendFps = 0.0;       // 전송 FPS
    double receiveFps = 0.0;    // 수신 FPS
    int latencyMs = 0;          // End-to-end latency
    int droppedFrames = 0;      // 누락된 프레임
    int serverQueueDepth = 0;   // 서버 대기열 깊이
};

// ─── Helper Functions ──────────────────────────────────────────────────────
inline QString connectionStateToString(ConnectionState state) {
    switch (state) {
        case ConnectionState::Disconnected: return "Disconnected";
        case ConnectionState::Connecting:   return "Connecting";
        case ConnectionState::Connected:    return "Connected";
        default: return "Unknown";
    }
}

inline QString logLevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
        default: return "UNKNOWN";
    }
}

} // namespace AIViewer
