#pragma once

#include <QGroupBox>
#include <QSet>
#include "../../common/Types.h"

class QSlider;
class QDoubleSpinBox;
class QListWidget;
class QComboBox;
class QSpinBox;
class QCheckBox;

class FilterOverlayPanel : public QGroupBox {
    Q_OBJECT
public:
    explicit FilterOverlayPanel(QWidget* parent = nullptr);

    // 상태 조회
    double scoreThreshold() const;
    QSet<QString> enabledClasses() const;
    int maxDetections() const;
    bool showOnlySelectedClass() const;
    AIViewer::LabelFormat labelFormat() const;
    int boxThickness() const;
    AIViewer::ColorPolicy colorPolicy() const;
    bool boxesVisible() const;

    // 상태 설정
    void setScoreThreshold(double value);
    void setAvailableClasses(const QStringList& classes);
    void setEnabledClasses(const QSet<QString>& classes);
    void setMaxDetections(int maxCount);
    void setShowOnlySelectedClass(bool only);
    void setLabelFormat(AIViewer::LabelFormat format);
    void setBoxThickness(int thickness);
    void setColorPolicy(AIViewer::ColorPolicy policy);
    void setBoxesVisible(bool visible);

signals:
    void scoreThresholdChanged(double value);
    void classFilterChanged(const QSet<QString>& enabledClasses);
    void maxDetectionsChanged(int maxCount);
    void showOnlySelectedClassChanged(bool only);
    void labelFormatChanged(AIViewer::LabelFormat format);
    void boxThicknessChanged(int thickness);
    void colorPolicyChanged(AIViewer::ColorPolicy policy);
    void boxesVisibleChanged(bool visible);

private slots:
    void onScoreSliderChanged(int value);
    void onScoreSpinChanged(double value);
    void onClassItemChanged();
    void onSelectAllClicked();
    void onSelectNoneClicked();

private:
    void setupUi();

    QSlider* m_scoreSlider = nullptr;
    QDoubleSpinBox* m_scoreSpin = nullptr;
    QListWidget* m_classFilter = nullptr;
    QSpinBox* m_maxDetectionsSpin = nullptr;
    QCheckBox* m_showOnlySelectedCheck = nullptr;
    QComboBox* m_labelFormatCombo = nullptr;
    QSpinBox* m_thicknessSpin = nullptr;
    QComboBox* m_colorPolicyCombo = nullptr;
    QCheckBox* m_boxesVisibleCheck = nullptr;

    bool m_updatingScore = false;
};
