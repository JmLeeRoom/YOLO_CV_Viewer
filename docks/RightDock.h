#pragma once

#include <QDockWidget>

class ConnectionPanel;
class InferencePanel;
class FilterOverlayPanel;
class QScrollArea;

class RightDock : public QDockWidget {
    Q_OBJECT
public:
    explicit RightDock(QWidget* parent = nullptr);

    ConnectionPanel* connectionPanel() const { return m_connectionPanel; }
    InferencePanel* inferencePanel() const { return m_inferencePanel; }
    FilterOverlayPanel* filterPanel() const { return m_filterPanel; }

private:
    void setupUi();

    QScrollArea* m_scrollArea = nullptr;
    ConnectionPanel* m_connectionPanel = nullptr;
    InferencePanel* m_inferencePanel = nullptr;
    FilterOverlayPanel* m_filterPanel = nullptr;
};
