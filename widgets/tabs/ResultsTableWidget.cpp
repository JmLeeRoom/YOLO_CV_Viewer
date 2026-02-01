#include "ResultsTableWidget.h"
#include "../../models/DetectionTableModel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableView>
#include <QHeaderView>
#include <QLabel>

ResultsTableWidget::ResultsTableWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void ResultsTableWidget::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    // 요약 라벨
    m_summaryLabel = new QLabel(tr("검출: 0개"), this);
    m_summaryLabel->setStyleSheet("font-weight: bold; padding: 4px;");
    layout->addWidget(m_summaryLabel);

    // 테이블 뷰
    m_tableView = new QTableView(this);
    m_model = new DetectionTableModel(this);
    m_tableView->setModel(m_model);

    // 테이블 설정
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSortingEnabled(true);
    m_tableView->setShowGrid(false);

    // 헤더 설정
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableView->horizontalHeader()->setSectionResizeMode(DetectionTableModel::ColClass, QHeaderView::Stretch);
    m_tableView->verticalHeader()->setVisible(false);
    m_tableView->verticalHeader()->setDefaultSectionSize(24);

    // 컬럼 너비 설정
    m_tableView->setColumnWidth(DetectionTableModel::ColScore, 60);
    m_tableView->setColumnWidth(DetectionTableModel::ColX, 50);
    m_tableView->setColumnWidth(DetectionTableModel::ColY, 50);
    m_tableView->setColumnWidth(DetectionTableModel::ColWidth, 50);
    m_tableView->setColumnWidth(DetectionTableModel::ColHeight, 50);
    m_tableView->setColumnWidth(DetectionTableModel::ColTrackId, 50);

    // 시그널 연결
    connect(m_tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &ResultsTableWidget::onSelectionChanged);
    connect(m_tableView, &QTableView::doubleClicked,
            this, &ResultsTableWidget::onDoubleClicked);

    layout->addWidget(m_tableView, 1);
}

void ResultsTableWidget::setDetections(const QVector<AIViewer::Detection>& detections) {
    m_model->setDetections(detections);
    updateSummary();
}

void ResultsTableWidget::clearDetections() {
    m_model->clearDetections();
    updateSummary();
}

void ResultsTableWidget::selectDetection(int index) {
    // index = raw index (DetectionStore/Viewport). 해당 raw index를 가진 행 찾기
    if (index < 0) {
        clearSelection();
        return;
    }
    int row = -1;
    for (int r = 0; r < m_model->detectionCount(); ++r) {
        if (m_model->detectionAt(r).index == index) {
            row = r;
            break;
        }
    }
    if (row < 0) {
        clearSelection();
        return;
    }
    QModelIndex modelIndex = m_model->index(row, 0);
    m_tableView->selectionModel()->select(modelIndex,
        QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    m_tableView->scrollTo(modelIndex);
}

void ResultsTableWidget::clearSelection() {
    m_tableView->selectionModel()->clearSelection();
}

int ResultsTableWidget::selectedIndex() const {
    auto selection = m_tableView->selectionModel()->selectedRows();
    if (selection.isEmpty()) return -1;
    return selection.first().row();
}

void ResultsTableWidget::onSelectionChanged() {
    int row = selectedIndex();
    if (row >= 0 && row < m_model->detectionCount()) {
        // raw index (DetectionStore와 Viewport 동기화용)
        emit detectionSelected(m_model->detectionAt(row).index);
    }
}

void ResultsTableWidget::onDoubleClicked(const QModelIndex& index) {
    if (index.isValid() && index.row() < m_model->detectionCount()) {
        // raw index (DetectionStore·Viewport·프레임 이동 동기화용)
        emit detectionDoubleClicked(m_model->detectionAt(index.row()).index);
    }
}

void ResultsTableWidget::updateSummary() {
    int count = m_model->detectionCount();
    m_summaryLabel->setText(tr("검출: %1개").arg(count));
}
