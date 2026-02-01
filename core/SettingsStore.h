#pragma once

#include <QByteArray>
#include <QString>

class QSettings;  // QSettings* only in .cpp

/**
 * Upgrade.md E-1: 레이아웃·설정 영속성(QSettings).
 * layout, server url, last source path, panel 상태 저장/로드.
 */
class SettingsStore {
public:
    SettingsStore();
    ~SettingsStore();

    void saveLayout(const QByteArray& state);
    QByteArray loadLayout() const;

    void saveConnection(const QString& serverUrl, int timeoutMs, bool requestCapabilitiesOnConnect);
    void loadConnection(QString* outServerUrl, int* outTimeoutMs, bool* outRequestCapabilitiesOnConnect) const;

    void saveSource(const QString& lastLocalPath, const QString& lastStreamIdOrUrl,
                    int sourceTypeIndex, int sendModeIndex, int resizeIndex, int jpegQuality);
    void loadSource(QString* outLastLocalPath, QString* outLastStreamIdOrUrl,
                    int* outSourceTypeIndex, int* outSendModeIndex, int* outResizeIndex, int* outJpegQuality) const;

    void saveInference(int modeIndex, int rateTypeIndex, int rateLimit, int targetIndex,
                      const QString& modelName, const QString& deviceName, const QString& localModelName);
    void loadInference(int* outModeIndex, int* outRateTypeIndex, int* outRateLimit, int* outTargetIndex,
                      QString* outModelName, QString* outDeviceName, QString* outLocalModelName) const;

private:
    QSettings* m_settings = nullptr;
};
