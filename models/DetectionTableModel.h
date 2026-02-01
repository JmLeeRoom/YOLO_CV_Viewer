#pragma once

#include <QAbstractTableModel>
#include <QVector>
#include "../common/Types.h"

class DetectionTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column {
        ColClass = 0,
        ColScore,
        ColX,
        ColY,
        ColWidth,
        ColHeight,
        ColTrackId,
        ColCount
    };

    explicit DetectionTableModel(QObject* parent = nullptr);

    // QAbstractTableModel 인터페이스
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    // 데이터 관리
    void setDetections(const QVector<AIViewer::Detection>& detections);
    void clearDetections();
    void addDetection(const AIViewer::Detection& detection);

    // 조회
    AIViewer::Detection detectionAt(int row) const;
    int detectionCount() const { return m_detections.size(); }

private:
    QVector<AIViewer::Detection> m_detections;
};
