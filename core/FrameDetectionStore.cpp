#include "FrameDetectionStore.h"

FrameDetectionStore::FrameDetectionStore(QObject* parent)
    : QObject(parent)
{
}

void FrameDetectionStore::setDetections(int frameIndex, const QVector<AIViewer::BoundingBox>& boxes) {
    m_frameToBoxes.insert(frameIndex, boxes);
    emit detectionsStored(frameIndex);
}

QVector<AIViewer::BoundingBox> FrameDetectionStore::getDetections(int frameIndex) const {
    return m_frameToBoxes.value(frameIndex);
}

bool FrameDetectionStore::hasDetections(int frameIndex) const {
    return m_frameToBoxes.contains(frameIndex);
}

void FrameDetectionStore::clear() {
    if (!m_frameToBoxes.isEmpty()) {
        m_frameToBoxes.clear();
    }
}

void FrameDetectionStore::clearFrame(int frameIndex) {
    m_frameToBoxes.remove(frameIndex);
}
