#include "RightDock.h"
#include "../widgets/panels/ConnectionPanel.h"
#include "../widgets/panels/InferencePanel.h"
#include "../widgets/panels/FilterOverlayPanel.h"
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>

RightDock::RightDock(QWidget* parent)
    : QDockWidget(tr("서버·추론·필터"), parent)
{
    setObjectName("RightDock");
    setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    setMinimumWidth(280);

    setupUi();
}

void RightDock::setupUi() {
    // 스크롤 영역 생성
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // 컨텐츠 위젯
    auto* content = new QWidget(m_scrollArea);
    auto* layout = new QVBoxLayout(content);
    layout->setSpacing(12);
    layout->setContentsMargins(8, 8, 8, 8);

    // 패널들 생성
    m_connectionPanel = new ConnectionPanel(content);
    layout->addWidget(m_connectionPanel);

    m_inferencePanel = new InferencePanel(content);
    layout->addWidget(m_inferencePanel);

    m_filterPanel = new FilterOverlayPanel(content);
    layout->addWidget(m_filterPanel);

    layout->addStretch();

    m_scrollArea->setWidget(content);
    setWidget(m_scrollArea);
}
