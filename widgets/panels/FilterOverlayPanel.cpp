#include "FilterOverlayPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QListWidget>
#include <QListWidgetItem>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>

FilterOverlayPanel::FilterOverlayPanel(QWidget* parent)
    : QGroupBox(tr("필터·오버레이"), parent)
{
    setupUi();
}

void FilterOverlayPanel::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    // ─── 박스 표시 On/Off ───────────────────────────────────────────────
    m_boxesVisibleCheck = new QCheckBox(tr("박스 표시"), this);
    m_boxesVisibleCheck->setChecked(true);
    connect(m_boxesVisibleCheck, &QCheckBox::toggled,
            this, &FilterOverlayPanel::boxesVisibleChanged);
    mainLayout->addWidget(m_boxesVisibleCheck);

    // ─── Score Threshold ───────────────────────────────────────────────
    auto* scoreLabel = new QLabel(tr("Score Threshold:"), this);
    mainLayout->addWidget(scoreLabel);

    auto* scoreLayout = new QHBoxLayout();
    m_scoreSlider = new QSlider(Qt::Horizontal, this);
    m_scoreSlider->setRange(0, 100);
    m_scoreSlider->setValue(0);  // C-ISSUE-3: 기본 0으로 해서 서버 점수 스키마가 달라도 박스가 안 걸러지게
    connect(m_scoreSlider, &QSlider::valueChanged,
            this, &FilterOverlayPanel::onScoreSliderChanged);
    scoreLayout->addWidget(m_scoreSlider, 1);

    m_scoreSpin = new QDoubleSpinBox(this);
    m_scoreSpin->setRange(0.0, 1.0);
    m_scoreSpin->setSingleStep(0.05);
    m_scoreSpin->setDecimals(2);
    m_scoreSpin->setValue(0.0);
    connect(m_scoreSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &FilterOverlayPanel::onScoreSpinChanged);
    scoreLayout->addWidget(m_scoreSpin);
    mainLayout->addLayout(scoreLayout);

    // ─── Class Filter ──────────────────────────────────────────────────
    auto* classLabel = new QLabel(tr("Class Filter:"), this);
    mainLayout->addWidget(classLabel);

    auto* classButtonLayout = new QHBoxLayout();
    auto* btnSelectAll = new QPushButton(tr("전체 선택"), this);
    btnSelectAll->setMaximumWidth(80);
    connect(btnSelectAll, &QPushButton::clicked, this, &FilterOverlayPanel::onSelectAllClicked);
    classButtonLayout->addWidget(btnSelectAll);

    auto* btnSelectNone = new QPushButton(tr("전체 해제"), this);
    btnSelectNone->setMaximumWidth(80);
    connect(btnSelectNone, &QPushButton::clicked, this, &FilterOverlayPanel::onSelectNoneClicked);
    classButtonLayout->addWidget(btnSelectNone);
    classButtonLayout->addStretch();
    mainLayout->addLayout(classButtonLayout);

    m_classFilter = new QListWidget(this);
    m_classFilter->setMaximumHeight(120);
    m_classFilter->setSelectionMode(QAbstractItemView::NoSelection);
    connect(m_classFilter, &QListWidget::itemChanged,
            this, &FilterOverlayPanel::onClassItemChanged);
    mainLayout->addWidget(m_classFilter);

    // ─── Max detections (process6.md Filter) ────────────────────────────
    auto* maxDetLayout = new QHBoxLayout();
    auto* maxDetLabel = new QLabel(tr("Max detections:"), this);
    m_maxDetectionsSpin = new QSpinBox(this);
    m_maxDetectionsSpin->setRange(0, 1000);
    m_maxDetectionsSpin->setValue(0);
    m_maxDetectionsSpin->setSpecialValueText(tr("Unlimited"));
    m_maxDetectionsSpin->setToolTip(tr("Score 순 상위 N개만 표시 (0=전체)"));
    connect(m_maxDetectionsSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &FilterOverlayPanel::maxDetectionsChanged);
    maxDetLayout->addWidget(maxDetLabel);
    maxDetLayout->addWidget(m_maxDetectionsSpin);
    maxDetLayout->addStretch();
    mainLayout->addLayout(maxDetLayout);

    // ─── Show only selected class (process6.md Filter) ───────────────────
    m_showOnlySelectedCheck = new QCheckBox(tr("Show only selected class"), this);
    m_showOnlySelectedCheck->setToolTip(tr("ResultsTable 선택 행의 클래스만 표시"));
    m_showOnlySelectedCheck->setChecked(false);
    connect(m_showOnlySelectedCheck, &QCheckBox::toggled,
            this, &FilterOverlayPanel::showOnlySelectedClassChanged);
    mainLayout->addWidget(m_showOnlySelectedCheck);

    // ─── Label Format ──────────────────────────────────────────────────
    auto* labelFormatLayout = new QHBoxLayout();
    auto* labelFormatLabel = new QLabel(tr("Label:"), this);
    labelFormatLayout->addWidget(labelFormatLabel);

    m_labelFormatCombo = new QComboBox(this);
    m_labelFormatCombo->addItem(tr("Class만"), static_cast<int>(AIViewer::LabelFormat::ClassOnly));
    m_labelFormatCombo->addItem(tr("Class + Score"), static_cast<int>(AIViewer::LabelFormat::ClassScore));
    m_labelFormatCombo->addItem(tr("Class + ID"), static_cast<int>(AIViewer::LabelFormat::ClassId));
    m_labelFormatCombo->setCurrentIndex(1);  // Class + Score default
    connect(m_labelFormatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                auto format = static_cast<AIViewer::LabelFormat>(m_labelFormatCombo->itemData(index).toInt());
                emit labelFormatChanged(format);
            });
    labelFormatLayout->addWidget(m_labelFormatCombo, 1);
    mainLayout->addLayout(labelFormatLayout);

    // ─── Box Thickness ─────────────────────────────────────────────────
    auto* thicknessLayout = new QHBoxLayout();
    auto* thicknessLabel = new QLabel(tr("박스 두께:"), this);
    thicknessLayout->addWidget(thicknessLabel);

    m_thicknessSpin = new QSpinBox(this);
    m_thicknessSpin->setRange(1, 10);
    m_thicknessSpin->setValue(2);
    connect(m_thicknessSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &FilterOverlayPanel::boxThicknessChanged);
    thicknessLayout->addWidget(m_thicknessSpin);
    thicknessLayout->addStretch();
    mainLayout->addLayout(thicknessLayout);

    // ─── Color Policy ──────────────────────────────────────────────────
    auto* colorLayout = new QHBoxLayout();
    auto* colorLabel = new QLabel(tr("색상:"), this);
    colorLayout->addWidget(colorLabel);

    m_colorPolicyCombo = new QComboBox(this);
    m_colorPolicyCombo->addItem(tr("클래스별"), static_cast<int>(AIViewer::ColorPolicy::ByClass));
    m_colorPolicyCombo->addItem(tr("트랙별"), static_cast<int>(AIViewer::ColorPolicy::ByTrack));
    connect(m_colorPolicyCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                auto policy = static_cast<AIViewer::ColorPolicy>(m_colorPolicyCombo->itemData(index).toInt());
                emit colorPolicyChanged(policy);
            });
    colorLayout->addWidget(m_colorPolicyCombo, 1);
    mainLayout->addLayout(colorLayout);

    // 기본 COCO 80클래스 — 로컬 추론(class_0→person 등)과 필터 목록 일치
    QStringList defaultClasses = {
        "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat",
        "traffic light", "fire hydrant", "stop sign", "parking meter", "bench", "bird", "cat", "dog", "horse", "sheep", "cow",
        "elephant", "bear", "zebra", "giraffe", "backpack", "umbrella", "handbag", "tie", "suitcase", "frisbee",
        "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove", "skateboard", "surfboard", "tennis racket",
        "bottle", "wine glass", "cup", "fork", "knife", "spoon", "bowl", "banana", "apple", "sandwich",
        "orange", "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch", "potted plant",
        "bed", "dining table", "toilet", "tv", "laptop", "mouse", "remote", "keyboard", "cell phone",
        "microwave", "oven", "toaster", "sink", "refrigerator", "book", "clock", "vase", "scissors", "teddy bear",
        "hair drier", "toothbrush"
    };
    setAvailableClasses(defaultClasses);
}

double FilterOverlayPanel::scoreThreshold() const {
    return m_scoreSpin->value();
}

QSet<QString> FilterOverlayPanel::enabledClasses() const {
    QSet<QString> result;
    for (int i = 0; i < m_classFilter->count(); ++i) {
        auto* item = m_classFilter->item(i);
        if (item->checkState() == Qt::Checked) {
            result.insert(item->text());
        }
    }
    return result;
}

int FilterOverlayPanel::maxDetections() const {
    return m_maxDetectionsSpin ? m_maxDetectionsSpin->value() : 0;
}

bool FilterOverlayPanel::showOnlySelectedClass() const {
    return m_showOnlySelectedCheck ? m_showOnlySelectedCheck->isChecked() : false;
}

AIViewer::LabelFormat FilterOverlayPanel::labelFormat() const {
    return static_cast<AIViewer::LabelFormat>(
        m_labelFormatCombo->currentData().toInt()
    );
}

int FilterOverlayPanel::boxThickness() const {
    return m_thicknessSpin->value();
}

AIViewer::ColorPolicy FilterOverlayPanel::colorPolicy() const {
    return static_cast<AIViewer::ColorPolicy>(
        m_colorPolicyCombo->currentData().toInt()
    );
}

bool FilterOverlayPanel::boxesVisible() const {
    return m_boxesVisibleCheck->isChecked();
}

void FilterOverlayPanel::setScoreThreshold(double value) {
    m_updatingScore = true;
    m_scoreSpin->setValue(value);
    m_scoreSlider->setValue(static_cast<int>(value * 100));
    m_updatingScore = false;
}

void FilterOverlayPanel::setAvailableClasses(const QStringList& classes) {
    m_classFilter->clear();
    for (const QString& className : classes) {
        auto* item = new QListWidgetItem(className, m_classFilter);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
    }
}

void FilterOverlayPanel::setEnabledClasses(const QSet<QString>& classes) {
    for (int i = 0; i < m_classFilter->count(); ++i) {
        auto* item = m_classFilter->item(i);
        item->setCheckState(classes.contains(item->text()) ? Qt::Checked : Qt::Unchecked);
    }
}

void FilterOverlayPanel::setMaxDetections(int maxCount) {
    if (m_maxDetectionsSpin)
        m_maxDetectionsSpin->setValue(qBound(0, maxCount, 1000));
}

void FilterOverlayPanel::setShowOnlySelectedClass(bool only) {
    if (m_showOnlySelectedCheck)
        m_showOnlySelectedCheck->setChecked(only);
}

void FilterOverlayPanel::setLabelFormat(AIViewer::LabelFormat format) {
    int index = m_labelFormatCombo->findData(static_cast<int>(format));
    if (index >= 0) {
        m_labelFormatCombo->setCurrentIndex(index);
    }
}

void FilterOverlayPanel::setBoxThickness(int thickness) {
    m_thicknessSpin->setValue(thickness);
}

void FilterOverlayPanel::setColorPolicy(AIViewer::ColorPolicy policy) {
    int index = m_colorPolicyCombo->findData(static_cast<int>(policy));
    if (index >= 0) {
        m_colorPolicyCombo->setCurrentIndex(index);
    }
}

void FilterOverlayPanel::setBoxesVisible(bool visible) {
    m_boxesVisibleCheck->setChecked(visible);
}

void FilterOverlayPanel::onScoreSliderChanged(int value) {
    if (m_updatingScore) return;
    m_updatingScore = true;
    double score = value / 100.0;
    m_scoreSpin->setValue(score);
    m_updatingScore = false;
    emit scoreThresholdChanged(score);
}

void FilterOverlayPanel::onScoreSpinChanged(double value) {
    if (m_updatingScore) return;
    m_updatingScore = true;
    m_scoreSlider->setValue(static_cast<int>(value * 100));
    m_updatingScore = false;
    emit scoreThresholdChanged(value);
}

void FilterOverlayPanel::onClassItemChanged() {
    emit classFilterChanged(enabledClasses());
}

void FilterOverlayPanel::onSelectAllClicked() {
    for (int i = 0; i < m_classFilter->count(); ++i) {
        m_classFilter->item(i)->setCheckState(Qt::Checked);
    }
}

void FilterOverlayPanel::onSelectNoneClicked() {
    for (int i = 0; i < m_classFilter->count(); ++i) {
        m_classFilter->item(i)->setCheckState(Qt::Unchecked);
    }
}
