#pragma once

#include <QObject>
#include <QVector>
#include "../common/Types.h"

/**
 * 단일 소스: detection(박스) 목록 + 선택 인덱스.
 * Viewport와 ResultsTable은 이 스토어를 구독하고, 선택 변경 시 setSelection만 호출.
 */
class DetectionStore : public QObject {
    Q_OBJECT
public:
    explicit DetectionStore(QObject* parent = nullptr);

    void setBoxes(const QVector<AIViewer::BoundingBox>& boxes);
    void setSelection(int index);
    void clear();

    QVector<AIViewer::BoundingBox> boxes() const { return m_boxes; }
    int selectedIndex() const { return m_selectedIndex; }
    /// 테이블용: BoundingBox → Detection 변환 (index 보정)
    QVector<AIViewer::Detection> detections() const;

signals:
    void boxesChanged(const QVector<AIViewer::BoundingBox>& boxes);
    void selectionChanged(int index);

private:
    QVector<AIViewer::BoundingBox> m_boxes;
    int m_selectedIndex = -1;
};
