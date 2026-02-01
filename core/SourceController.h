#pragma once

#include <QObject>
#include <QString>
#include "../common/Types.h"

class SourcePanel;
class LocalVideoDecoder;
class QWidget;

/**
 * Upgrade.md C-1: SourcePanel 이벤트 처리(오픈/구독/옵션 변경) 전담.
 * MainWindow는 SourcePanel ↔ SourceController 연결 및 need* 시그널 → 디코더/리셋/로그만 수행.
 */
class SourceController : public QObject {
    Q_OBJECT
public:
    explicit SourceController(QObject* parent = nullptr);
    ~SourceController() override;

    void setSourcePanel(SourcePanel* panel);
    void setParentWidget(QWidget* parent);
    void setVideoDecoder(LocalVideoDecoder* decoder);

    /// File 메뉴 또는 Panel Open 버튼: 로컬 파일 선택 대화상자 → 패널 경로 설정 → needLoadLocalVideo 발생
    void requestOpenLocalFile();
    /// File 메뉴 Open URL: URL 입력 대화상자 → 패널 URL 설정 → needLoadStream 발생
    void requestOpenUrl();

signals:
    void needLoadLocalVideo(const QString& path);
    void needLoadStream(const QString& url);
    void needUnloadStream();
    /// C-3: Remote stream ID 구독(Subscribe 버튼, URL에 "://" 없음) → StreamSubscriptionClient.subscribe
    void needSubscribeStream(const QString& streamId);
    /// C-3: Remote stream 구독 해제(Unsubscribe 버튼, 직접 URL 로드 아님) → StreamSubscriptionClient.unsubscribe
    void needUnsubscribeStream();
    void needLog(AIViewer::LogLevel level, const QString& message);

private slots:
    void onOpenRequested();
    void onSubscribeRequested();
    void onUnsubscribeRequested();
    void onSendModeChanged(int modeIndex);
    void onResizeBeforeSendChanged(int index);
    void onJpegQualityChanged(int quality);

private:
    SourcePanel* m_sourcePanel = nullptr;
    QWidget* m_parentWidget = nullptr;
    LocalVideoDecoder* m_videoDecoder = nullptr;
};
