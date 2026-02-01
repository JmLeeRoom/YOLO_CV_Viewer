#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include "../common/Types.h"

/**
 * 필터·오버레이 옵션 단일 소스.
 * FilterOverlayPanel은 이 설정을 갱신하고, Viewport는 changed() 구독으로 렌더 반영.
 */
class OverlaySettings : public QObject {
    Q_OBJECT
public:
    explicit OverlaySettings(QObject* parent = nullptr);

    double scoreThreshold() const { return m_scoreThreshold; }
    QSet<QString> enabledClasses() const { return m_enabledClasses; }
    int maxDetections() const { return m_maxDetections; }
    bool showOnlySelectedClass() const { return m_showOnlySelectedClass; }
    QString selectedClassName() const { return m_selectedClassName; }
    AIViewer::LabelFormat labelFormat() const { return m_labelFormat; }
    int boxThickness() const { return m_boxThickness; }
    AIViewer::ColorPolicy colorPolicy() const { return m_colorPolicy; }
    bool boxesVisible() const { return m_boxesVisible; }

    void setScoreThreshold(double value);
    void setEnabledClasses(const QSet<QString>& classes);
    void setMaxDetections(int maxCount);
    void setShowOnlySelectedClass(bool only);
    void setSelectedClassName(const QString& className);
    void setLabelFormat(AIViewer::LabelFormat format);
    void setBoxThickness(int thickness);
    void setColorPolicy(AIViewer::ColorPolicy policy);
    void setBoxesVisible(bool visible);

signals:
    void changed();

private:
    double m_scoreThreshold = 0.0;
    QSet<QString> m_enabledClasses;
    int m_maxDetections = 0;
    bool m_showOnlySelectedClass = false;
    QString m_selectedClassName;
    AIViewer::LabelFormat m_labelFormat = AIViewer::LabelFormat::ClassScore;
    int m_boxThickness = 2;
    AIViewer::ColorPolicy m_colorPolicy = AIViewer::ColorPolicy::ByClass;
    bool m_boxesVisible = true;
};
