#include "DetectionStore.h"

DetectionStore::DetectionStore(QObject* parent)
    : QObject(parent)
{
}

void DetectionStore::setBoxes(const QVector<AIViewer::BoundingBox>& boxes) {
    if (m_boxes == boxes) return;
    m_boxes = boxes;
    bool selectionClamped = false;
    if (m_selectedIndex >= m_boxes.size()) {
        m_selectedIndex = -1;
        selectionClamped = true;
    }
    emit boxesChanged(m_boxes);
    if (selectionClamped)
        emit selectionChanged(-1);
}

void DetectionStore::setSelection(int index) {
    if (index < -1 || index >= m_boxes.size())
        index = -1;
    if (m_selectedIndex == index) return;
    m_selectedIndex = index;
    emit selectionChanged(m_selectedIndex);
}

void DetectionStore::clear() {
    m_boxes.clear();
    m_selectedIndex = -1;
    emit boxesChanged(m_boxes);
    emit selectionChanged(-1);
}

QVector<AIViewer::Detection> DetectionStore::detections() const {
    QVector<AIViewer::Detection> out;
    out.reserve(m_boxes.size());
    for (int i = 0; i < m_boxes.size(); ++i) {
        const auto& b = m_boxes[i];
        AIViewer::Detection d;
        d.index = i;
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
