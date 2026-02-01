#pragma once

#include <QDockWidget>

class SourcePanel;

class DataManagementDock : public QDockWidget {
    Q_OBJECT
public:
    explicit DataManagementDock(QWidget* parent = nullptr);

    SourcePanel* sourcePanel() const { return m_sourcePanel; }

private:
    void setupUi();

    SourcePanel* m_sourcePanel = nullptr;
};
