#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <variant>
#include "../common/Types.h"

/**
 * 서버 → 클라이언트 텍스트(JSON) 메시지 파서.
 * Bemodule.md Phase 2: capabilities, result, progress, stats, error 파싱만 담당.
 * C-ISSUE-2/4: 다중 키(conf/score/confidence, class_name/class), bbox 포맷(cxcywh/xyxy) 지원.
 */
class ServerMessageParser {
public:
    /// C-ISSUE-4: bbox 해석 방식
    enum class BboxFormat {
        CxCyWh,         /// [cx, cy, w, h] (기본)
        XyxyNormalized  /// [x1, y1, x2, y2] 정규화 [0,1]
    };
    struct ParseOptions {
        BboxFormat bboxFormat = BboxFormat::CxCyWh;
    };

    struct ParsedCapabilities {
        QStringList models;
        QStringList devices;
    };

    struct ParsedResult {
        int frameId = 0;
        QVector<AIViewer::BoundingBox> detections;
        int latencyMs = 0;
        int queueDepth = 0;
        int droppedFrames = 0;
    };

    struct ParsedProgress {
        int pending = 0;
        int queueDepth = 0;
    };

    struct ParsedStats {
        int rttMs = 0;
        double receiveFps = 0.0;
        int latencyMs = 0;
        int droppedFrames = 0;
        int serverQueueDepth = 0;
    };

    struct ParsedError {
        QString code;
        QString message;
        int frameId = -1;
    };

    /// 파싱 결과: 알려진 타입이면 해당 구조체, 그 외/파싱 실패면 std::monostate
    using ParsedMessage = std::variant<
        std::monostate,
        ParsedCapabilities,
        ParsedResult,
        ParsedProgress,
        ParsedStats,
        ParsedError
    >;

    /// JSON 문자열 파싱. type 필드에 따라 해당 variant 보관 후 반환.
    static ParsedMessage parse(const QString& text);
    /// opts로 bbox 포맷 등 지정 (기본은 parse(text)에서 ParseOptions() 사용)
    static ParsedMessage parse(const QString& text, const ParseOptions& opts);
};
