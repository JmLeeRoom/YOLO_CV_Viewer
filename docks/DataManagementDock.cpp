#include "DataManagementDock.h"
#include "../widgets/panels/SourcePanel.h"
#include <QWidget>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QFrame>

DataManagementDock::DataManagementDock(QWidget* parent)
    : QDockWidget(parent)
{
    setObjectName("DataManagementDock");
    setWindowTitle(tr("데이터 관리"));
    setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    setupUi();
}

void DataManagementDock::setupUi() {
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(8, 8, 8, 8);

    // Step 4) 입력 소스 UI (방식 A: 로컬 영상 / 방식 B: 원격 스트림)
    m_sourcePanel = new SourcePanel(content);
    layout->addWidget(m_sourcePanel);

    layout->addStretch();
    scroll->setWidget(content);
    setWidget(scroll);
}
