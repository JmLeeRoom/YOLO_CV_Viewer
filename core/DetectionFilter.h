#pragma once

#include <QVector>
#include <QPair>
#include <QSet>
#include <QString>
#include "../common/Types.h"

/**
 * Detection 필터링 로직 단일 구현.
 * Viewport::updateBoxItems()와 MainWindow::getFilteredDetections()에서 공통 사용하여
 * 필터 규칙 중복을 제거함. (client_develop.md §2, claude_client_develop.md §2-2)
 */
class DetectionFilter {
public:
    /// 필터 통과한 (원본 인덱스, 박스) 목록 반환. score 내림차순, maxDetections 적용.
    static QVector<QPair<int, AIViewer::BoundingBox>> filterBoxes(
        const QVector<AIViewer::BoundingBox>& boxes,
        double scoreThreshold,
        const QSet<QString>& enabledClasses,
        int maxDetections,
        bool showOnlySelectedClass,
        const QString& selectedClassName
    );

    /// filterBoxes 결과를 테이블용 QVector<Detection>으로 변환 (index = raw index 유지).
    static QVector<AIViewer::Detection> toDetections(
        const QVector<QPair<int, AIViewer::BoundingBox>>& filtered
    );
};
