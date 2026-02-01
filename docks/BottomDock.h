#pragma once

#include <QDockWidget>

class QTabWidget;
class ResultsTableWidget;
class LogWidget;
class StatsWidget;

class BottomDock : public QDockWidget {
    Q_OBJECT
public:
    explicit BottomDock(QWidget* parent = nullptr);

    ResultsTableWidget* resultsTable() const { return m_resultsTable; }
    LogWidget* logWidget() const { return m_logWidget; }
    StatsWidget* statsWidget() const { return m_statsWidget; }

    // 탭 전환
    void showResultsTab();
    void showLogTab();
    void showStatsTab();

private:
    void setupUi();

    QTabWidget* m_tabWidget = nullptr;
    ResultsTableWidget* m_resultsTable = nullptr;
    LogWidget* m_logWidget = nullptr;
    StatsWidget* m_statsWidget = nullptr;
};
