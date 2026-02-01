#pragma once

#include <QObject>
#include <QMap>
#include <QVector>
#include "../common/Types.h"

/**
 * Upgrade.md F-1: 프레임별 detection 저장/조회.
 * 플레이백 이동 시 해당 프레임의 과거 결과를 DetectionStore에 복원해 Viewport에 재표시.
 */
class FrameDetectionStore : public QObject {
    Q_OBJECT
public:
    explicit FrameDetectionStore(QObject* parent = nullptr);

    void setDetections(int frameIndex, const QVector<AIViewer::BoundingBox>& boxes);
    QVector<AIViewer::BoundingBox> getDetections(int frameIndex) const;
    bool hasDetections(int frameIndex) const;
    void clear();
    void clearFrame(int frameIndex);

signals:
    void detectionsStored(int frameIndex);

private:
    QMap<int, QVector<AIViewer::BoundingBox>> m_frameToBoxes;
};
