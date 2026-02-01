#include "DetectionFilter.h"
#include <algorithm>

QVector<QPair<int, AIViewer::BoundingBox>> DetectionFilter::filterBoxes(
    const QVector<AIViewer::BoundingBox>& boxes,
    double scoreThreshold,
    const QSet<QString>& enabledClasses,
    int maxDetections,
    bool showOnlySelectedClass,
    const QString& selectedClassName
) {
    QVector<QPair<int, AIViewer::BoundingBox>> candidates;
    for (int i = 0; i < boxes.size(); ++i) {
        const auto& b = boxes[i];
        if (b.score < scoreThreshold) continue;
        if (!enabledClasses.isEmpty() && !enabledClasses.contains(b.className)) continue;
        if (showOnlySelectedClass && !selectedClassName.isEmpty() && b.className != selectedClassName)
            continue;
        candidates.append(qMakePair(i, b));
    }
    std::sort(candidates.begin(), candidates.end(),
        [](const QPair<int, AIViewer::BoundingBox>& a, const QPair<int, AIViewer::BoundingBox>& b) {
            return a.second.score > b.second.score;
        });
    if (maxDetections > 0 && candidates.size() > maxDetections)
        candidates.resize(maxDetections);
    return candidates;
}

QVector<AIViewer::Detection> DetectionFilter::toDetections(
    const QVector<QPair<int, AIViewer::BoundingBox>>& filtered
) {
    QVector<AIViewer::Detection> out;
    out.reserve(filtered.size());
    for (const auto& pair : filtered) {
        int idx = pair.first;
        const auto& b = pair.second;
        AIViewer::Detection d;
        d.index = idx;
        d.className = b.className;
        d.score = b.score;
        d.x = b.rect.x();
        d.y = b.rect.y();
        d.width = b.rect.width();
        d.height = b.rect.height();
        d.trackId = b.trackId;
        out.append(d);
    }
    return out;
}
