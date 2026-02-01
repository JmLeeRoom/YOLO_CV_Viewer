#include "BottomDock.h"
#include "../widgets/tabs/ResultsTableWidget.h"
#include "../widgets/tabs/LogWidget.h"
#include "../widgets/tabs/StatsWidget.h"
#include <QTabWidget>

BottomDock::BottomDock(QWidget* parent)
    : QDockWidget(tr("결과·로그·통계"), parent)
{
    setObjectName("BottomDock");
    setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);

    setupUi();
}

void BottomDock::setupUi() {
    m_tabWidget = new QTabWidget(this);

    // Results Table 탭
    m_resultsTable = new ResultsTableWidget(m_tabWidget);
    m_tabWidget->addTab(m_resultsTable, tr("Results Table"));

    // Log 탭
    m_logWidget = new LogWidget(m_tabWidget);
    m_tabWidget->addTab(m_logWidget, tr("Log"));

    // Stats 탭
    m_statsWidget = new StatsWidget(m_tabWidget);
    m_tabWidget->addTab(m_statsWidget, tr("Stats"));

    setWidget(m_tabWidget);
}

void BottomDock::showResultsTab() {
    m_tabWidget->setCurrentWidget(m_resultsTable);
}

void BottomDock::showLogTab() {
    m_tabWidget->setCurrentWidget(m_logWidget);
}

void BottomDock::showStatsTab() {
    m_tabWidget->setCurrentWidget(m_statsWidget);
}
