#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <variant>
#include "../common/Types.h"

/**
 * 서버 → 클라이언트 텍스트(JSON) 메시지 파서.
 * Bemodule.md Phase 2: capabilities, result, progress, stats, error 파싱만 담당.
 * InferenceCoordinator가 parse() 결과를 받아 need* 시그널로 전달.
 */
class ServerMessageParser {
public:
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
};
