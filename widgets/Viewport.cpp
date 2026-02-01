#include "Viewport.h"
#include "../core/DetectionFilter.h"
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QtMath>

Viewport::Viewport(QWidget* parent)
    : QGraphicsView(parent)
{
    setupScene();
}

Viewport::~Viewport() {
    clearBoxes();
}

void Viewport::setupScene() {
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);

    // 뷰 설정
    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setDragMode(QGraphicsView::NoDrag);

    // 스타일
    setBackgroundBrush(QBrush(QColor(30, 30, 30)));
    setFrameShape(QFrame::NoFrame);

    // 프레임 아이템 생성
    m_frameItem = new QGraphicsPixmapItem();
    m_scene->addItem(m_frameItem);
}

void Viewport::setFrame(const QImage& frame) {
    setFrame(QPixmap::fromImage(frame));
}

void Viewport::setFrame(const QPixmap& pixmap) {
    if (!m_frameItem) return;

    QSize oldSize = frameSize();
    m_frameItem->setPixmap(pixmap);

    if (!pixmap.isNull()) {
        m_scene->setSceneRect(pixmap.rect());
        QSize newSize = pixmap.size();
        if (oldSize != newSize) {
            emit frameSizeChanged(newSize.width(), newSize.height());
        }
    }

    updateBoxItems();
}

void Viewport::clearFrame() {
    if (m_frameItem) {
        m_frameItem->setPixmap(QPixmap());
        m_scene->setSceneRect(QRectF());
    }
}

void Viewport::setBoxes(const QVector<AIViewer::BoundingBox>& boxes) {
    m_boxes = boxes;
    updateBoxItems();
}

// ─── Step 2: clearBoxes() / clearBoxGraphicsOnly() 분리 ─────────────────────
// 공개 API: 박스 데이터(m_boxes) + 그래픽 모두 제거.
// 내부용: 그래픽만 제거해 updateBoxItems()가 m_boxes 기준으로 다시 그릴 수 있게 함.

void Viewport::clearBoxes() {
    m_boxes.clear();
    clearBoxGraphicsOnly();
}

void Viewport::clearBoxGraphicsOnly() {
    for (auto& item : m_boxItems) {
        if (item.rect) {
            m_scene->removeItem(item.rect);
            delete item.rect;
        }
        if (item.label) {
            m_scene->removeItem(item.label);
            delete item.label;
        }
    }
    m_boxItems.clear();
    m_selectedBoxIndex = -1;
}

void Viewport::setBoxesVisible(bool visible) {
    if (m_boxesVisible == visible) return;
    m_boxesVisible = visible;
    if (visible)
        updateBoxItems();
    else
        updateBoxVisibility();
}

void Viewport::setScoreThreshold(double value) {
    if (qFuzzyCompare(m_scoreThreshold, value)) return;
    m_scoreThreshold = value;
    updateBoxItems();
}

void Viewport::setEnabledClasses(const QSet<QString>& classes) {
    if (m_enabledClasses == classes) return;
    m_enabledClasses = classes;
    updateBoxItems();
}

void Viewport::setMaxDetections(int maxCount) {
    if (m_maxDetections == maxCount) return;
    m_maxDetections = qBound(0, maxCount, 1000);
    updateBoxItems();
}

void Viewport::setShowOnlySelectedClass(bool only) {
    if (m_showOnlySelectedClass == only) return;
    m_showOnlySelectedClass = only;
    updateBoxItems();
}

void Viewport::setSelectedClassName(const QString& className) {
    if (m_selectedClassName == className) return;
    m_selectedClassName = className;
    updateBoxItems();
}

void Viewport::setLabelFormat(AIViewer::LabelFormat format) {
    if (m_labelFormat == format) return;
    m_labelFormat = format;
    updateBoxItems();
}

void Viewport::setBoxThickness(int thickness) {
    if (m_boxThickness == thickness) return;
    m_boxThickness = qBound(1, thickness, 10);
    updateBoxItems();
}

void Viewport::setColorPolicy(AIViewer::ColorPolicy policy) {
    if (m_colorPolicy == policy) return;
    m_colorPolicy = policy;
    updateBoxItems();
}

static QColor colorForTrackId(int trackId) {
    static const QList<QColor> palette = {
        Qt::green, Qt::cyan, Qt::magenta, Qt::yellow, Qt::blue,
        QColor(255, 165, 0), QColor(128, 0, 128), QColor(0, 128, 128)
    };
    if (trackId < 0) return Qt::green;
    return palette.at(trackId % palette.size());
}

void Viewport::updateBoxItems() {
    clearBoxGraphicsOnly();
    if (!m_boxesVisible || m_boxes.isEmpty()) return;
    if (!m_frameItem) return;  // claude_client_develop §3-2: null 방어

    QSizeF frameSize = m_frameItem->pixmap().size();
    if (frameSize.isEmpty()) return;

    // DetectionFilter 단일 구현 사용 (client_develop.md §2, Viewport/MainWindow 중복 제거)
    QVector<QPair<int, AIViewer::BoundingBox>> candidates = DetectionFilter::filterBoxes(
        m_boxes, m_scoreThreshold, m_enabledClasses, m_maxDetections,
        m_showOnlySelectedClass, m_selectedClassName);

    int itemIndex = 0;
    for (const auto& pair : candidates) {
        int i = pair.first;
        const auto& box = pair.second;

        QRectF rect = box.rect;
        if (rect.width() <= 1.0 && rect.height() <= 1.0) {
            rect = QRectF(
                rect.x() * frameSize.width(),
                rect.y() * frameSize.height(),
                rect.width() * frameSize.width(),
                rect.height() * frameSize.height()
            );
        }

        QColor penColor = box.color.isValid() ? box.color : Qt::green;
        if (m_colorPolicy == AIViewer::ColorPolicy::ByTrack)
            penColor = colorForTrackId(box.trackId);

        auto* rectItem = new QGraphicsRectItem(rect);
        QPen pen(penColor);
        pen.setWidth(box.selected ? m_boxThickness + 2 : m_boxThickness);
        rectItem->setPen(pen);
        rectItem->setBrush(Qt::NoBrush);
        rectItem->setZValue(10);
        m_scene->addItem(rectItem);

        QString labelText;
        switch (m_labelFormat) {
        case AIViewer::LabelFormat::ClassOnly:
            labelText = box.className;
            break;
        case AIViewer::LabelFormat::ClassScore:
            labelText = box.className;
            if (box.score > 0)
                labelText += QString(" %1").arg(box.score, 0, 'f', 2);
            break;
        case AIViewer::LabelFormat::ClassId:
            labelText = box.className;
            if (box.trackId >= 0)
                labelText += QString(" #%1").arg(box.trackId);
            break;
        }

        auto* labelItem = new QGraphicsSimpleTextItem(labelText);
        labelItem->setBrush(penColor);
        labelItem->setPos(rect.topLeft() + QPointF(2, -18));
        labelItem->setZValue(11);

        QFont font = labelItem->font();
        font.setPointSize(10);
        font.setBold(true);
        labelItem->setFont(font);
        m_scene->addItem(labelItem);

        BoxItem item;
        item.rect = rectItem;
        item.label = labelItem;
        item.index = i;
        m_boxItems.append(item);
        ++itemIndex;
    }
}

void Viewport::updateBoxVisibility() {
    for (const auto& item : m_boxItems) {
        if (item.rect) item.rect->setVisible(m_boxesVisible);
        if (item.label) item.label->setVisible(m_boxesVisible);
    }
}

void Viewport::fitToWindow() {
    if (!m_frameItem || m_frameItem->pixmap().isNull()) return;

    fitInView(m_frameItem, Qt::KeepAspectRatio);
    m_zoomFactor = transform().m11();
    emit zoomChanged(m_zoomFactor);
}

void Viewport::zoomToOriginal() {
    resetTransform();
    m_zoomFactor = 1.0;
    emit zoomChanged(m_zoomFactor);
}

void Viewport::zoomIn() {
    setZoomFactor(m_zoomFactor * ZoomStep);
}

void Viewport::zoomOut() {
    setZoomFactor(m_zoomFactor / ZoomStep);
}

void Viewport::setZoomFactor(double factor) {
    factor = qBound(MinZoom, factor, MaxZoom);
    if (qFuzzyCompare(factor, m_zoomFactor)) return;

    double scaleFactor = factor / m_zoomFactor;
    scale(scaleFactor, scaleFactor);
    m_zoomFactor = factor;
    emit zoomChanged(m_zoomFactor);
}

void Viewport::selectBox(int index) {
    // index = detection/박스 인덱스 (m_boxes 인덱스). 스토어·테이블과 동일한 인덱스 사용.
    if (index < -1 || index >= m_boxes.size())
        index = -1;
    if (index == m_selectedBoxIndex) return;

    if (m_selectedBoxIndex >= 0)
        highlightBox(m_selectedBoxIndex, false);
    m_selectedBoxIndex = index;
    if (m_selectedBoxIndex >= 0)
        highlightBox(m_selectedBoxIndex, true);
    syncBoxSelectedState(m_selectedBoxIndex);
    emit boxSelected(m_selectedBoxIndex);
}

void Viewport::syncBoxSelectedState(int selectedIndex) {
    for (int i = 0; i < m_boxes.size(); ++i) {
        m_boxes[i].selected = (i == selectedIndex);
    }
}

void Viewport::clearSelection() {
    selectBox(-1);
}

void Viewport::scrollToBox(int index) {
    if (index < 0) return;
    int itemIdx = -1;
    for (int i = 0; i < m_boxItems.size(); ++i) {
        if (m_boxItems[i].index == index) { itemIdx = i; break; }
    }
    if (itemIdx < 0 || !m_boxItems[itemIdx].rect) return;
    ensureVisible(m_boxItems[itemIdx].rect->sceneBoundingRect(), 20, 20);
}

void Viewport::highlightBox(int index, bool highlight) {
    // index = 원본 m_boxes 인덱스. 해당 BoxItem 찾기
    int itemIdx = -1;
    for (int i = 0; i < m_boxItems.size(); ++i) {
        if (m_boxItems[i].index == index) { itemIdx = i; break; }
    }
    if (itemIdx < 0 || itemIdx >= m_boxItems.size()) return;

    auto& item = m_boxItems[itemIdx];
    QColor restoreColor = Qt::green;
    if (index < m_boxes.size()) {
        const auto& box = m_boxes[index];
        restoreColor = box.color.isValid() ? box.color : Qt::green;
        if (m_colorPolicy == AIViewer::ColorPolicy::ByTrack)
            restoreColor = colorForTrackId(box.trackId);
    }
    if (item.rect) {
        QPen pen = item.rect->pen();
        pen.setWidth(highlight ? m_boxThickness + 2 : m_boxThickness);
        pen.setColor(highlight ? Qt::yellow : restoreColor);
        item.rect->setPen(pen);
    }
    if (item.label) {
        item.label->setBrush(highlight ? Qt::yellow : restoreColor);
    }
}

int Viewport::findBoxAtPosition(const QPointF& scenePos) const {
    for (int i = m_boxItems.size() - 1; i >= 0; --i) {
        if (m_boxItems[i].rect && m_boxItems[i].rect->contains(scenePos)) {
            return i;
        }
    }
    return -1;
}

QSize Viewport::frameSize() const {
    if (m_frameItem && !m_frameItem->pixmap().isNull()) {
        return m_frameItem->pixmap().size();
    }
    return QSize();
}

bool Viewport::hasFrame() const {
    return m_frameItem && !m_frameItem->pixmap().isNull();
}

void Viewport::wheelEvent(QWheelEvent* event) {
    if (event->modifiers() & Qt::ControlModifier) {
        // Ctrl + Wheel = Zoom
        if (event->angleDelta().y() > 0) {
            zoomIn();
        } else {
            zoomOut();
        }
        event->accept();
    } else {
        // 일반 Wheel = 줌 (패닝은 스크롤바로)
        if (event->angleDelta().y() > 0) {
            zoomIn();
        } else {
            zoomOut();
        }
        event->accept();
    }
}

// ─── Step 1: 드래그 패닝 (2-2 필수 UX) ─────────────────────────────────────
// - 중간 버튼: 즉시 패닝.
// - 좌클릭 빈 영역: 클릭(이동 거리 < 임계값) → 선택 해제; 드래그(이동 >= 임계값) → 패닝.

void Viewport::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton) {
        m_panning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        QPointF scenePos = mapToScene(event->pos());
        int boxItemIndex = findBoxAtPosition(scenePos);
        if (boxItemIndex >= 0) {
            m_leftButtonDownOnEmpty = false;
            int detectionIndex = (boxItemIndex < m_boxItems.size()) ? m_boxItems[boxItemIndex].index : -1;
            selectBox(detectionIndex);
        } else {
            m_leftButtonDownOnEmpty = true;
            m_leftPressPos = event->pos();
        }
        event->accept();
        return;
    }
    QGraphicsView::mousePressEvent(event);
}

void Viewport::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        QPointF scenePos = mapToScene(event->pos());
        int boxItemIndex = findBoxAtPosition(scenePos);
        if (boxItemIndex >= 0 && boxItemIndex < m_boxItems.size()) {
            emit boxDoubleClicked(m_boxItems[boxItemIndex].index);
        }
        event->accept();
    } else {
        QGraphicsView::mouseDoubleClickEvent(event);
    }
}

void Viewport::mouseMoveEvent(QMouseEvent* event) {
    // 좌클릭 빈 영역에서 일정 거리 이상 이동 시 패닝으로 전환
    if (m_leftButtonDownOnEmpty && (event->buttons() & Qt::LeftButton)) {
        if ((event->pos() - m_leftPressPos).manhattanLength() >= DragThresholdPixels) {
            m_leftButtonDownOnEmpty = false;
            m_panning = true;
            m_lastPanPoint = event->pos();
            setCursor(Qt::ClosedHandCursor);
        }
    }
    if (m_panning) {
        QPoint delta = event->pos() - m_lastPanPoint;
        m_lastPanPoint = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        event->accept();
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }
}

void Viewport::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton && m_panning) {
        m_panning = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        if (m_panning) {
            m_panning = false;
            setCursor(Qt::ArrowCursor);
        } else if (m_leftButtonDownOnEmpty) {
            clearSelection();
            m_leftButtonDownOnEmpty = false;
        }
        event->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void Viewport::resizeEvent(QResizeEvent* event) {
    QGraphicsView::resizeEvent(event);
}
