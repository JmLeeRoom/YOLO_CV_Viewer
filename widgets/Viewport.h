#pragma once

#include <QGraphicsView>
#include <QVector>
#include <QSet>
#include <QString>
#include "../common/Types.h"

class QGraphicsScene;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class QGraphicsSimpleTextItem;

class Viewport : public QGraphicsView {
    Q_OBJECT
public:
    explicit Viewport(QWidget* parent = nullptr);
    ~Viewport() override;

    // 프레임 설정
    void setFrame(const QImage& frame);
    void setFrame(const QPixmap& pixmap);
    void clearFrame();

    // BBox 설정
    void setBoxes(const QVector<AIViewer::BoundingBox>& boxes);
    void clearBoxes();
    void setBoxesVisible(bool visible);
    bool boxesVisible() const { return m_boxesVisible; }

    // FilterOverlayPanel 연동 (score/class/maxDetections/showOnlySelectedClass/labelFormat/thickness/colorPolicy)
    void setScoreThreshold(double value);
    void setEnabledClasses(const QSet<QString>& classes);
    void setMaxDetections(int maxCount);
    void setShowOnlySelectedClass(bool only);
    void setSelectedClassName(const QString& className);
    void setLabelFormat(AIViewer::LabelFormat format);
    void setBoxThickness(int thickness);
    void setColorPolicy(AIViewer::ColorPolicy policy);

    // 뷰 컨트롤
    void fitToWindow();
    void zoomToOriginal();
    void zoomIn();
    void zoomOut();
    void setZoomFactor(double factor);
    double zoomFactor() const { return m_zoomFactor; }

    // 박스 선택
    void selectBox(int index);
    void clearSelection();
    int selectedBoxIndex() const { return m_selectedBoxIndex; }
    /// 해당 박스가 보이도록 스크롤 (더블클릭 시 프레임/박스로 이동용)
    void scrollToBox(int index);

    // 프레임 정보
    QSize frameSize() const;
    bool hasFrame() const;

signals:
    void boxSelected(int index);
    void boxDoubleClicked(int index);
    void zoomChanged(double factor);
    void frameSizeChanged(int width, int height);

protected:
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct BoxItem {
        QGraphicsRectItem* rect = nullptr;
        QGraphicsSimpleTextItem* label = nullptr;
        int index = -1;
    };

    void setupScene();
    /// 내부용: 그래픽 아이템만 제거, m_boxes는 유지 (updateBoxItems에서 사용)
    void clearBoxGraphicsOnly();
    void updateBoxItems();
    void updateBoxVisibility();
    int findBoxAtPosition(const QPointF& scenePos) const;
    void highlightBox(int index, bool highlight);
    /// 박스 선택 시 m_boxes[i].selected 동기화
    void syncBoxSelectedState(int selectedIndex);

    QGraphicsScene* m_scene = nullptr;
    QGraphicsPixmapItem* m_frameItem = nullptr;
    QVector<BoxItem> m_boxItems;
    QVector<AIViewer::BoundingBox> m_boxes;

    bool m_boxesVisible = true;
    double m_zoomFactor = 1.0;
    int m_selectedBoxIndex = -1;

    // FilterOverlayPanel 옵션 (렌더링 반영)
    double m_scoreThreshold = 0.0;
    QSet<QString> m_enabledClasses;  // 비어 있으면 전체 표시
    int m_maxDetections = 0;        // 0 = 무제한
    bool m_showOnlySelectedClass = false;
    QString m_selectedClassName;
    AIViewer::LabelFormat m_labelFormat = AIViewer::LabelFormat::ClassScore;
    int m_boxThickness = 2;
    AIViewer::ColorPolicy m_colorPolicy = AIViewer::ColorPolicy::ByClass;

    // 패닝: 중간 버튼 + 좌클릭 드래그(빈 영역)
    bool m_panning = false;
    QPoint m_lastPanPoint;
    bool m_leftButtonDownOnEmpty = false;  // 빈 영역 좌클릭 후 아직 드래그 시작 전
    QPoint m_leftPressPos;                 // 좌클릭 시 위치 (드래그 임계값 판단용)
    static constexpr int DragThresholdPixels = 5;

    // 기본 스타일
    static constexpr double MinZoom = 0.1;
    static constexpr double MaxZoom = 10.0;
    static constexpr double ZoomStep = 1.2;
};
