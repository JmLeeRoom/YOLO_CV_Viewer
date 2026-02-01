#include "LogWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QDateTime>
#include <QClipboard>
#include <QApplication>

static constexpr int MaxLogLines = 2000;  // process8: 최대 라인 수

LogWidget::LogWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void LogWidget::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    // 툴바 영역
    auto* toolbar = new QHBoxLayout();
    toolbar->setContentsMargins(4, 4, 4, 4);

    auto* filterLabel = new QLabel(tr("Level:"), this);
    toolbar->addWidget(filterLabel);

    m_levelFilter = new QComboBox(this);
    m_levelFilter->addItem(tr("All"), -1);
    m_levelFilter->addItem(tr("Info"), static_cast<int>(AIViewer::LogLevel::Info));
    m_levelFilter->addItem(tr("Warning"), static_cast<int>(AIViewer::LogLevel::Warning));
    m_levelFilter->addItem(tr("Error"), static_cast<int>(AIViewer::LogLevel::Error));
    connect(m_levelFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LogWidget::onFilterChanged);
    toolbar->addWidget(m_levelFilter);

    toolbar->addStretch();

    m_btnCopy = new QPushButton(tr("Copy Log"), this);
    m_btnCopy->setMaximumWidth(80);
    connect(m_btnCopy, &QPushButton::clicked, this, &LogWidget::copyToClipboard);
    toolbar->addWidget(m_btnCopy);

    m_btnClear = new QPushButton(tr("Clear"), this);
    m_btnClear->setMaximumWidth(60);
    connect(m_btnClear, &QPushButton::clicked, this, &LogWidget::clear);
    toolbar->addWidget(m_btnClear);

    layout->addLayout(toolbar);

    // 로그 텍스트 영역
    m_textEdit = new QPlainTextEdit(this);
    m_textEdit->setReadOnly(true);
    m_textEdit->setFont(QFont("Consolas", 9));
    m_textEdit->setStyleSheet(R"(
        QPlainTextEdit {
            background-color: #1e1e1e;
            color: #cccccc;
            border: 1px solid #3d3d3d;
        }
    )");
    m_textEdit->setMaximumBlockCount(MaxLogLines);
    layout->addWidget(m_textEdit, 1);
}

void LogWidget::appendLog(AIViewer::LogLevel level, const QString& message) {
    LogEntry entry;
    entry.level = level;
    entry.timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    entry.message = message;
    entry.formatted = formatLogEntryWithTimestamp(level, message, entry.timestamp);

    m_logs.append(entry);

    // process8: 최대 라인 수 제한 후 오래된 로그 삭제 (저장 데이터는 유지하다가 초과 시 앞쪽 삭제)
    if (m_logs.size() > MaxLogLines) {
        m_logs.erase(m_logs.begin(), m_logs.begin() + (m_logs.size() - MaxLogLines));
        applyFilter();
    } else {
        int filterValue = m_levelFilter->currentData().toInt();
        if (filterValue < 0 || static_cast<int>(level) >= filterValue) {
            m_textEdit->appendHtml(entry.formatted);
        }
    }

    // process8: 새 로그가 들어오면 마지막 줄로 자동 스크롤
    m_textEdit->verticalScrollBar()->setValue(m_textEdit->verticalScrollBar()->maximum());
}

void LogWidget::appendInfo(const QString& message) {
    appendLog(AIViewer::LogLevel::Info, message);
}

void LogWidget::appendWarning(const QString& message) {
    appendLog(AIViewer::LogLevel::Warning, message);
}

void LogWidget::appendError(const QString& message) {
    appendLog(AIViewer::LogLevel::Error, message);
}

void LogWidget::clear() {
    m_logs.clear();
    m_textEdit->clear();
}

QString LogWidget::logText() const {
    QString result;
    for (const auto& entry : m_logs) {
        result += QString("[%1] [%2] %3\n")
            .arg(entry.timestamp)
            .arg(AIViewer::logLevelToString(entry.level))
            .arg(entry.message);
    }
    return result;
}

void LogWidget::setFilterLevel(AIViewer::LogLevel level) {
    int index = m_levelFilter->findData(static_cast<int>(level));
    if (index >= 0) {
        m_levelFilter->setCurrentIndex(index);
    }
}

void LogWidget::copyToClipboard() {
    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setText(logText());
}

void LogWidget::onFilterChanged(int index) {
    Q_UNUSED(index);
    applyFilter();
}

void LogWidget::applyFilter() {
    m_textEdit->clear();

    int filterValue = m_levelFilter->currentData().toInt();

    for (const auto& entry : m_logs) {
        if (filterValue < 0 || static_cast<int>(entry.level) >= filterValue) {
            m_textEdit->appendHtml(entry.formatted);
        }
    }
}

QString LogWidget::formatLogEntry(AIViewer::LogLevel level, const QString& message) const {
    return formatLogEntryWithTimestamp(level, message, QDateTime::currentDateTime().toString("HH:mm:ss.zzz"));
}

QString LogWidget::formatLogEntryWithTimestamp(AIViewer::LogLevel level, const QString& message, const QString& timestamp) const {
    QString color;
    QString levelStr;
    switch (level) {
        case AIViewer::LogLevel::Info:
            color = "#27ae60";
            levelStr = "INFO";
            break;
        case AIViewer::LogLevel::Warning:
            color = "#f39c12";
            levelStr = "WARN";
            break;
        case AIViewer::LogLevel::Error:
            color = "#e74c3c";
            levelStr = "ERROR";
            break;
    }
    return QString("<span style='color: #888888;'>[%1]</span> "
                   "<span style='color: %2; font-weight: bold;'>[%3]</span> "
                   "<span style='color: #cccccc;'>%4</span>")
        .arg(timestamp, color, levelStr, message.toHtmlEscaped());
}
