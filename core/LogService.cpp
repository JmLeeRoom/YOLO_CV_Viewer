#include "LogService.h"

LogService::LogService(QObject* parent)
    : QObject(parent)
{
}

void LogService::log(AIViewer::LogLevel level, const QString& message) {
    emit messageLogged(level, message);
}
