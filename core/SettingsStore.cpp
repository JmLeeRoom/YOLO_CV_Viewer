#include "SettingsStore.h"

#include <QSettings>

namespace {
const char kOrg[] = "AIViewer";
const char kApp[] = "ai_viewer";
const char kGroupLayout[] = "layout";
const char kGroupConnection[] = "connection";
const char kGroupSource[] = "source";
const char kGroupInference[] = "inference";
}

SettingsStore::SettingsStore() {
    m_settings = new QSettings(QSettings::IniFormat, QSettings::UserScope, kOrg, kApp);
}

SettingsStore::~SettingsStore() {
    delete m_settings;
    m_settings = nullptr;
}

void SettingsStore::saveLayout(const QByteArray& state) {
    m_settings->beginGroup(kGroupLayout);
    m_settings->setValue(QStringLiteral("state"), state);
    m_settings->endGroup();
    m_settings->sync();
}

QByteArray SettingsStore::loadLayout() const {
    m_settings->beginGroup(kGroupLayout);
    QByteArray state = m_settings->value(QStringLiteral("state")).toByteArray();
    m_settings->endGroup();
    return state;
}

void SettingsStore::saveConnection(const QString& serverUrl, int timeoutMs, bool requestCapabilitiesOnConnect) {
    m_settings->beginGroup(kGroupConnection);
    m_settings->setValue(QStringLiteral("serverUrl"), serverUrl);
    m_settings->setValue(QStringLiteral("timeoutMs"), timeoutMs);
    m_settings->setValue(QStringLiteral("requestCapabilitiesOnConnect"), requestCapabilitiesOnConnect);
    m_settings->endGroup();
    m_settings->sync();
}

void SettingsStore::loadConnection(QString* outServerUrl, int* outTimeoutMs, bool* outRequestCapabilitiesOnConnect) const {
    m_settings->beginGroup(kGroupConnection);
    if (outServerUrl)
        *outServerUrl = m_settings->value(QStringLiteral("serverUrl"), QStringLiteral("ws://localhost:8080")).toString();
    if (outTimeoutMs)
        *outTimeoutMs = m_settings->value(QStringLiteral("timeoutMs"), 5000).toInt();
    if (outRequestCapabilitiesOnConnect)
        *outRequestCapabilitiesOnConnect = m_settings->value(QStringLiteral("requestCapabilitiesOnConnect"), true).toBool();
    m_settings->endGroup();
}

void SettingsStore::saveSource(const QString& lastLocalPath, const QString& lastStreamIdOrUrl,
                               int sourceTypeIndex, int sendModeIndex, int resizeIndex, int jpegQuality) {
    m_settings->beginGroup(kGroupSource);
    m_settings->setValue(QStringLiteral("lastLocalPath"), lastLocalPath);
    m_settings->setValue(QStringLiteral("lastStreamIdOrUrl"), lastStreamIdOrUrl);
    m_settings->setValue(QStringLiteral("sourceTypeIndex"), sourceTypeIndex);
    m_settings->setValue(QStringLiteral("sendModeIndex"), sendModeIndex);
    m_settings->setValue(QStringLiteral("resizeIndex"), resizeIndex);
    m_settings->setValue(QStringLiteral("jpegQuality"), jpegQuality);
    m_settings->endGroup();
    m_settings->sync();
}

void SettingsStore::loadSource(QString* outLastLocalPath, QString* outLastStreamIdOrUrl,
                               int* outSourceTypeIndex, int* outSendModeIndex, int* outResizeIndex, int* outJpegQuality) const {
    m_settings->beginGroup(kGroupSource);
    if (outLastLocalPath)
        *outLastLocalPath = m_settings->value(QStringLiteral("lastLocalPath")).toString();
    if (outLastStreamIdOrUrl)
        *outLastStreamIdOrUrl = m_settings->value(QStringLiteral("lastStreamIdOrUrl")).toString();
    if (outSourceTypeIndex)
        *outSourceTypeIndex = m_settings->value(QStringLiteral("sourceTypeIndex"), 0).toInt();
    if (outSendModeIndex)
        *outSendModeIndex = m_settings->value(QStringLiteral("sendModeIndex"), 0).toInt();
    if (outResizeIndex)
        *outResizeIndex = m_settings->value(QStringLiteral("resizeIndex"), 0).toInt();
    if (outJpegQuality)
        *outJpegQuality = m_settings->value(QStringLiteral("jpegQuality"), 80).toInt();
    m_settings->endGroup();
}

void SettingsStore::saveInference(int modeIndex, int rateTypeIndex, int rateLimit, int targetIndex,
                                  const QString& modelName, const QString& deviceName, const QString& localModelName) {
    m_settings->beginGroup(kGroupInference);
    m_settings->setValue(QStringLiteral("modeIndex"), modeIndex);
    m_settings->setValue(QStringLiteral("rateTypeIndex"), rateTypeIndex);
    m_settings->setValue(QStringLiteral("rateLimit"), rateLimit);
    m_settings->setValue(QStringLiteral("targetIndex"), targetIndex);
    m_settings->setValue(QStringLiteral("modelName"), modelName);
    m_settings->setValue(QStringLiteral("deviceName"), deviceName);
    m_settings->setValue(QStringLiteral("localModelName"), localModelName);
    m_settings->endGroup();
    m_settings->sync();
}

void SettingsStore::loadInference(int* outModeIndex, int* outRateTypeIndex, int* outRateLimit, int* outTargetIndex,
                                  QString* outModelName, QString* outDeviceName, QString* outLocalModelName) const {
    m_settings->beginGroup(kGroupInference);
    if (outModeIndex)
        *outModeIndex = m_settings->value(QStringLiteral("modeIndex"), 0).toInt();
    if (outRateTypeIndex)
        *outRateTypeIndex = m_settings->value(QStringLiteral("rateTypeIndex"), 0).toInt();
    if (outRateLimit)
        *outRateLimit = m_settings->value(QStringLiteral("rateLimit"), 1).toInt();
    if (outTargetIndex)
        *outTargetIndex = m_settings->value(QStringLiteral("targetIndex"), 0).toInt();
    if (outModelName)
        *outModelName = m_settings->value(QStringLiteral("modelName")).toString();
    if (outDeviceName)
        *outDeviceName = m_settings->value(QStringLiteral("deviceName")).toString();
    if (outLocalModelName)
        *outLocalModelName = m_settings->value(QStringLiteral("localModelName"), QStringLiteral("Tiny")).toString();
    m_settings->endGroup();
}
