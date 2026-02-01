#include "DetectionTableModel.h"
#include <QColor>
#include <algorithm>

DetectionTableModel::DetectionTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

int DetectionTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return m_detections.size();
}

int DetectionTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return ColCount;
}

QVariant DetectionTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return QVariant();
    if (index.row() >= m_detections.size()) return QVariant();

    const auto& det = m_detections[index.row()];

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case ColClass:   return det.className;
            case ColScore:   return QString::number(det.score, 'f', 2);
            case ColX:       return QString::number(det.x, 'f', 1);
            case ColY:       return QString::number(det.y, 'f', 1);
            case ColWidth:   return QString::number(det.width, 'f', 1);
            case ColHeight:  return QString::number(det.height, 'f', 1);
            case ColTrackId: return det.trackId >= 0 ? QString::number(det.trackId) : "-";
            default: return QVariant();
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColClass) {
            return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
        }
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    }

    if (role == Qt::BackgroundRole) {
        // 높은 점수는 연한 초록 배경
        if (det.score >= 0.8) {
            return QColor(39, 174, 96, 30);  // #27ae60 with alpha
        } else if (det.score >= 0.5) {
            return QColor(243, 156, 18, 30);  // #f39c12 with alpha
        }
    }

    if (role == Qt::UserRole) {
        // UserRole: 원본 Detection 인덱스
        return det.index;
    }

    return QVariant();
}

QVariant DetectionTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) return QVariant();

    if (orientation == Qt::Horizontal) {
        switch (section) {
            case ColClass:   return tr("Class");
            case ColScore:   return tr("Score");
            case ColX:       return tr("X");
            case ColY:       return tr("Y");
            case ColWidth:   return tr("W");
            case ColHeight:  return tr("H");
            case ColTrackId: return tr("Track");
            default: return QVariant();
        }
    }

    return section + 1;  // Row numbers
}

void DetectionTableModel::sort(int column, Qt::SortOrder order) {
    if (m_detections.isEmpty()) return;
    bool ascending = (order == Qt::AscendingOrder);
    std::sort(m_detections.begin(), m_detections.end(), [column, ascending](const AIViewer::Detection& a, const AIViewer::Detection& b) {
        int cmp = 0;
        switch (column) {
            case ColClass:   cmp = QString::compare(a.className, b.className, Qt::CaseInsensitive); break;
            case ColScore:   cmp = (a.score < b.score) ? -1 : ((a.score > b.score) ? 1 : 0); break;
            case ColX:       cmp = (a.x < b.x) ? -1 : ((a.x > b.x) ? 1 : 0); break;
            case ColY:       cmp = (a.y < b.y) ? -1 : ((a.y > b.y) ? 1 : 0); break;
            case ColWidth:   cmp = (a.width < b.width) ? -1 : ((a.width > b.width) ? 1 : 0); break;
            case ColHeight:  cmp = (a.height < b.height) ? -1 : ((a.height > b.height) ? 1 : 0); break;
            case ColTrackId: cmp = (a.trackId < b.trackId) ? -1 : ((a.trackId > b.trackId) ? 1 : 0); break;
            default:         cmp = (a.index < b.index) ? -1 : ((a.index > b.index) ? 1 : 0); break;
        }
        return ascending ? (cmp < 0) : (cmp > 0);
    });
    emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
}

void DetectionTableModel::setDetections(const QVector<AIViewer::Detection>& detections) {
    beginResetModel();
    m_detections = detections;
    // index는 호출자(DetectionStore raw index)가 설정한 값 유지 — 테이블 선택/더블클릭 시 동기화에 사용
    endResetModel();
}

void DetectionTableModel::clearDetections() {
    beginResetModel();
    m_detections.clear();
    endResetModel();
}

void DetectionTableModel::addDetection(const AIViewer::Detection& detection) {
    int row = m_detections.size();
    beginInsertRows(QModelIndex(), row, row);
    AIViewer::Detection det = detection;
    det.index = row;
    m_detections.append(det);
    endInsertRows();
}

AIViewer::Detection DetectionTableModel::detectionAt(int row) const {
    if (row < 0 || row >= m_detections.size()) {
        return AIViewer::Detection();
    }
    return m_detections[row];
}
