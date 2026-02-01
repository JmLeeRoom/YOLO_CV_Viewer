#include "OverlaySettings.h"

OverlaySettings::OverlaySettings(QObject* parent)
    : QObject(parent)
{
}

void OverlaySettings::setScoreThreshold(double value) {
    if (qFuzzyCompare(m_scoreThreshold, value)) return;
    m_scoreThreshold = value;
    emit changed();
}

void OverlaySettings::setEnabledClasses(const QSet<QString>& classes) {
    if (m_enabledClasses == classes) return;
    m_enabledClasses = classes;
    emit changed();
}

void OverlaySettings::setMaxDetections(int maxCount) {
    if (m_maxDetections == maxCount) return;
    m_maxDetections = qBound(0, maxCount, 1000);
    emit changed();
}

void OverlaySettings::setShowOnlySelectedClass(bool only) {
    if (m_showOnlySelectedClass == only) return;
    m_showOnlySelectedClass = only;
    emit changed();
}

void OverlaySettings::setSelectedClassName(const QString& className) {
    if (m_selectedClassName == className) return;
    m_selectedClassName = className;
    emit changed();
}

void OverlaySettings::setLabelFormat(AIViewer::LabelFormat format) {
    if (m_labelFormat == format) return;
    m_labelFormat = format;
    emit changed();
}

void OverlaySettings::setBoxThickness(int thickness) {
    if (m_boxThickness == thickness) return;
    m_boxThickness = thickness;
    emit changed();
}

void OverlaySettings::setColorPolicy(AIViewer::ColorPolicy policy) {
    if (m_colorPolicy == policy) return;
    m_colorPolicy = policy;
    emit changed();
}

void OverlaySettings::setBoxesVisible(bool visible) {
    if (m_boxesVisible == visible) return;
    m_boxesVisible = visible;
    emit changed();
}
