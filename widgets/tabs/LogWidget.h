#pragma once

#include <QWidget>
#include "../../common/Types.h"

class QPlainTextEdit;
class QComboBox;
class QPushButton;

class LogWidget : public QWidget {
    Q_OBJECT
public:
    explicit LogWidget(QWidget* parent = nullptr);

    // 로그 추가
    void appendLog(AIViewer::LogLevel level, const QString& message);
    void appendInfo(const QString& message);
    void appendWarning(const QString& message);
    void appendError(const QString& message);

    // 로그 관리
    void clear();
    QString logText() const;

    // 필터 설정
    void setFilterLevel(AIViewer::LogLevel level);

public slots:
    void copyToClipboard();

private slots:
    void onFilterChanged(int index);

private:
    void setupUi();
    void applyFilter();
    QString formatLogEntry(AIViewer::LogLevel level, const QString& message) const;
    QString formatLogEntryWithTimestamp(AIViewer::LogLevel level, const QString& message, const QString& timestamp) const;

    struct LogEntry {
        AIViewer::LogLevel level;
        QString timestamp;
        QString message;
        QString formatted;
    };

    QPlainTextEdit* m_textEdit = nullptr;
    QComboBox* m_levelFilter = nullptr;
    QPushButton* m_btnCopy = nullptr;
    QPushButton* m_btnClear = nullptr;

    QVector<LogEntry> m_logs;
    AIViewer::LogLevel m_filterLevel = AIViewer::LogLevel::Info;
};
