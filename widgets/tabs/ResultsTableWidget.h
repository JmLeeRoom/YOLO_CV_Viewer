#pragma once

#include <QWidget>
#include <QVector>
#include "../../common/Types.h"

class QTableView;
class QLabel;
class DetectionTableModel;

class ResultsTableWidget : public QWidget {
    Q_OBJECT
public:
    explicit ResultsTableWidget(QWidget* parent = nullptr);

    // 데이터 설정
    void setDetections(const QVector<AIViewer::Detection>& detections);
    void clearDetections();

    // 선택
    void selectDetection(int index);
    void clearSelection();
    int selectedIndex() const;

signals:
    void detectionSelected(int index);
    void detectionDoubleClicked(int index);

private slots:
    void onSelectionChanged();
    void onDoubleClicked(const QModelIndex& index);

private:
    void setupUi();
    void updateSummary();

    QTableView* m_tableView = nullptr;
    DetectionTableModel* m_model = nullptr;
    QLabel* m_summaryLabel = nullptr;
};
