#pragma once

// Bemodule.md Phase 5: MainWindow는 조립·라우팅만 담당.
// 위젯 생성·연결, 모델/코디네이터 시그널 → UI 반영, 사용자 시그널 → 서비스 호출.
// 비즈니스 로직·상태 변경은 Coordinator/Model에서만 수행.

#include <QMainWindow>
#include <QByteArray>
#include <QImage>
#include <QVector>
#include "common/Types.h"

class Viewport;
class PlaybackBar;
class StatusBarManager;
class DataManagementDock;
class RightDock;
class BottomDock;
class TransportClient;
class InferenceCoordinator;
class RemoteInferenceClient;
class AutoInferenceController;
class LocalInferenceEngine;
class LocalVideoDecoder;
class ConnectionController;
class PlaybackController;
class PlaybackCoordinator;
class SourceController;
class StreamSubscriptionClient;
class LogService;
class StatsService;
class DetectionStore;
class FrameDetectionStore;
class OverlaySettings;
class StatsModel;
class QAction;
class QToolBar;
class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // File menu
    void onOpenVideo();
    void onOpenVideoUrl();  // RTSP/HTTP URL 로드
    void onExportSnapshot();
    void onExit();

    // View menu
    void onResetLayout();

    // Toolbar: Connect / Disconnect (ConnectionController 위임)
    void onConnect();
    void onDisconnect();
    void onConnectionStateChanged(AIViewer::ConnectionState state);

    // Toolbar: Play/Pause / Step
    void onPlayPause();
    void onStep();
    void onPlayPauseToggled(bool playing);  // process9: PlaybackBar playPauseToggled
    void onStepRequested(int delta);        // process9: PlaybackBar stepRequested(-1/+1)

    // Toolbar: Fit / 100%
    void onFit();
    void onZoom100();

    // Toolbar: Boxes On/Off
    void onBoxesToggled(bool on);

    // Playback bar
    void onFrameChanged(int frame);
    void onSpeedChanged(double speed);

    // Results table (더블클릭만; 선택은 DetectionStore 구독)
    void onDetectionDoubleClicked(int index);

    // Detection 파이프라인: 단일 진입점 → DetectionStore
    void onDetectionsReceived(const QVector<AIViewer::BoundingBox>& boxes);

    // Viewport
    void onFrameSizeChanged(int width, int height);

    // C-1: SourceController needUnloadStream → 스트림 해제 시 재생/UI 리셋
    void onUnloadStream();

private:
    void setupMenuBar();
    void setupViewMenu();
    void setupToolBar();
    void setupStatusBar();
    void setupCentral();
    void setupDocks();
    void connectSignals();

    void updateConnectionActions();  // reads m_connectionController->connectionState()
    void updateConnectionDependentUi();  // reads m_connectionController->connectionState()
    void loadSettings();   // E-1: SettingsStore → layout·패널 상태 복원
    void saveSettings();  // E-1: layout·패널 상태 → SettingsStore
    void updatePlayPauseAction();
    void applyOverlaySettings();  // m_overlaySettings → Viewport + FilterPanel + toolbar + table
    QVector<AIViewer::Detection> getFilteredDetections() const;  // score/class/max/showOnlySelected → ResultsTable
    void log(AIViewer::LogLevel level, const QString& message);
    bool isLiveLikeSource() const;
    /// Sync Fix: needDetectionsForFrame 시 DetectionStore 반영 여부. Live=항상 true, non-live=frameId==currentFrame()일 때만.
    bool shouldApplyRemoteDetectionsNow(int frameId) const;

    void sendSetConfigToServer();  // Server.md set_config: model, device 등
    void sendGetCapabilitiesToServer();  // Upgrade.md A-2: 연결 직후 get_capabilities 전송
    /// Remote 추론: needSendInferenceRequest 수신 시 RemoteInferenceClient::requestInference 호출
    void sendInferenceRequestToServer();
    /// Local 추론: 대상이 Local일 때 InferencePanel의 localModelName으로 엔진 로드
    void loadLocalModel();

    void onPlaybackFrameRequested(int frameIndex);
    void onPlaybackEnded();
    void onPlaybackPlayingChanged(bool playing);
    void updateAutoInferenceControllerState();  // 재생/패널 상태를 AutoInferenceController에 전달

    // Central widgets
    Viewport* m_viewport = nullptr;
    PlaybackBar* m_playbackBar = nullptr;

    // Status bar
    StatusBarManager* m_statusBarManager = nullptr;

    // Docks
    DataManagementDock* m_dataManagementDock = nullptr;
    RightDock* m_rightDock = nullptr;
    BottomDock* m_bottomDock = nullptr;

    // Core: 서버 통신 + 연결 상태머신 + 추론 코디네이터
    TransportClient* m_transport = nullptr;
    ConnectionController* m_connectionController = nullptr;
    InferenceCoordinator* m_inferenceCoordinator = nullptr;
    RemoteInferenceClient* m_remoteInferenceClient = nullptr;
    AutoInferenceController* m_autoInferenceController = nullptr;
    LocalInferenceEngine* m_localInferenceEngine = nullptr;
    SourceController* m_sourceController = nullptr;
    StreamSubscriptionClient* m_streamSubscriptionClient = nullptr;
    LogService* m_logService = nullptr;
    StatsService* m_statsService = nullptr;
    // Core: 로컬 비디오 디코딩 (Qt Multimedia)
    LocalVideoDecoder* m_videoDecoder = nullptr;
    // Core: 재생 상태·타이머
    PlaybackController* m_playbackController = nullptr;
    PlaybackCoordinator* m_playbackCoordinator = nullptr;
    // Core: detection/선택 단일 소스 (Viewport·ResultsTable 구독)
    DetectionStore* m_detectionStore = nullptr;
    // F-1: 프레임별 detection 저장·조회, 플레이백 이동 시 결과 재표시
    FrameDetectionStore* m_frameDetectionStore = nullptr;
    // Core: 필터·오버레이 옵션 단일 소스 (FilterPanel 갱신, Viewport 구독)
    OverlaySettings* m_overlaySettings = nullptr;
    // Core: StatusBar·Stats 탭 단일 소스 (StatusBarManager·StatsWidget 구독)
    StatsModel* m_statsModel = nullptr;

    // Default state
    QByteArray m_defaultState;

    // Toolbar and actions
    QToolBar* m_toolBar = nullptr;
    QAction* m_actConnect = nullptr;
    QAction* m_actDisconnect = nullptr;
    QAction* m_actPlayPause = nullptr;
    QAction* m_actStep = nullptr;
    QAction* m_actFit = nullptr;
    QAction* m_actZoom100 = nullptr;
    QAction* m_actBoxesOnOff = nullptr;

    // State (connection/playback from controllers; UI-only below)
    bool m_boxesVisible = true;
    bool m_suppressFrameRequest = false;  // frameReady에서 setCurrentFrame 시 재진입 방지
    QImage m_lastFrameForInference;  // Remote 추론 요청 시 전송할 마지막 프레임 (C-2: needFrameForInference로 갱신)
    int m_lastFrameId = 0;          // needFrameForInference로 갱신
    int m_remoteInferenceRetryCount = 0;  // B-3: needRemoteRequestFailed 시 재시도 (RemoteInferenceRetryPolicy)
};
