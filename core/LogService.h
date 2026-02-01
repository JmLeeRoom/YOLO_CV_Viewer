#pragma once

#include <QObject>
#include <QString>
#include "../common/Types.h"

/**
 * Upgrade.md D-2: 로그 출력 통합.
 * MainWindow::log 및 기타 호출을 LogService로 위임. 시그널 구독 시 LogWidget 등에 전달.
 */
class LogService : public QObject {
    Q_OBJECT
public:
    explicit LogService(QObject* parent = nullptr);

    void log(AIViewer::LogLevel level, const QString& message);

signals:
    void messageLogged(AIViewer::LogLevel level, const QString& message);
};
