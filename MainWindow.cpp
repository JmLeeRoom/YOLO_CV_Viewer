#include "MainWindow.h"
#include "widgets/Viewport.h"
#include "widgets/PlaybackBar.h"
#include "widgets/StatusBarManager.h"
#include "widgets/panels/ConnectionPanel.h"
#include "widgets/panels/InferencePanel.h"
#include "widgets/panels/FilterOverlayPanel.h"
#include "widgets/panels/SourcePanel.h"
#include "widgets/tabs/ResultsTableWidget.h"
#include "widgets/tabs/LogWidget.h"
#include "widgets/tabs/StatsWidget.h"
#include "core/TransportClientWebSocket.h"
#include "core/LocalVideoDecoder.h"
#include "core/ConnectionController.h"
#include "core/PlaybackController.h"
#include "core/DetectionStore.h"
#include "core/FrameDetectionStore.h"
#include "core/OverlaySettings.h"
#include "core/StatsModel.h"
#include "core/InferenceCoordinator.h"
#include "core/RemoteInferenceClient.h"
#include "core/InferenceRequestBuilder.h"
#include "core/AutoInferenceController.h"
#include "core/SourceController.h"
#include "core/StreamSubscriptionClient.h"
#include "core/LogService.h"
#include "core/StatsService.h"
#include "core/SettingsStore.h"
#include "core/PlaybackCoordinator.h"
#include "core/ProtocolConstants.h"
#include "core/LocalInferenceOnnx.h"
#include "core/DetectionFilter.h"
#include "docks/DataManagementDock.h"
#include "docks/RightDock.h"
#include "docks/BottomDock.h"

#include <QApplication>
#include <QCloseEvent>
#include <QWidget>
#include <QVBoxLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QToolBar>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStatusBar>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QStyle>
#include <QKeySequence>
#include <QTimer>
#include <QInputDialog>
#include <QProcessEnvironment>
#include <QDateTime>


MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("AI Viewer");
    resize(1400, 800);

    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    setupCentral();
    setupDocks();
    setupViewMenu();
    connectSignals();

    // E-1: 저장된 레이아웃·설정 복원
    loadSettings();

    // 초기 상태 설정
    updateConnectionActions();
    updateConnectionDependentUi();
    updatePlayPauseAction();
    log(AIViewer::LogLevel::Info, tr("AI Viewer 시작됨"));
    QString mediaBackend = QProcessEnvironment::systemEnvironment().value(QStringLiteral("QT_MEDIA_BACKEND"));
    log(AIViewer::LogLevel::Info,
        tr("Qt Multimedia 백엔드(환경변수 QT_MEDIA_BACKEND): %1")
            .arg(mediaBackend.isEmpty() ? tr("미설정(기본값)") : mediaBackend));
}

// ─── Menu Bar ──────────────────────────────────────────────────────────────
void MainWindow::setupMenuBar() {
    auto* menuFile = menuBar()->addMenu(tr("File"));

    auto* actOpenVideo = menuFile->addAction(tr("Open Video..."));
    actOpenVideo->setShortcut(QKeySequence::Open);
    connect(actOpenVideo, &QAction::triggered, this, &MainWindow::onOpenVideo);

    auto* actOpenVideoUrl = menuFile->addAction(tr("Open Video URL (RTSP/HTTP)..."));
    connect(actOpenVideoUrl, &QAction::triggered, this, &MainWindow::onOpenVideoUrl);

    auto* actExportSnapshot = menuFile->addAction(tr("Export Snapshot..."));
    connect(actExportSnapshot, &QAction::triggered, this, &MainWindow::onExportSnapshot);

    menuFile->addSeparator();

    auto* actExit = menuFile->addAction(tr("Exit"));
    actExit->setShortcut(QKeySequence::Quit);
    connect(actExit, &QAction::triggered, this, &MainWindow::onExit);
}

void MainWindow::setupViewMenu() {
    auto* menuView = menuBar()->addMenu(tr("View"));

    // Dock 표시/숨김: QDockWidget::toggleViewAction() 사용.
    // 최소화 시 visibilityChanged(false)가 발생해 커스텀 액션을 unchecked 로 두면
    // 복원 후 dock 이 사라지는 플랫폼 버그를 피할 수 있음.
    QAction* actDataManagement = m_dataManagementDock->toggleViewAction();
    actDataManagement->setText(tr("데이터 관리"));
    menuView->addAction(actDataManagement);

    QAction* actRightDock = m_rightDock->toggleViewAction();
    actRightDock->setText(tr("서버·추론·필터"));
    menuView->addAction(actRightDock);

    QAction* actBottomDock = m_bottomDock->toggleViewAction();
    actBottomDock->setText(tr("결과·로그·통계"));
    menuView->addAction(actBottomDock);

    menuView->addSeparator();

    auto* actResetLayout = menuView->addAction(tr("Reset layout"));
    connect(actResetLayout, &QAction::triggered, this, &MainWindow::onResetLayout);
}

// ─── Toolbar ───────────────────────────────────────────────────────────────
void MainWindow::setupToolBar() {
    m_toolBar = new QToolBar(tr("Main Toolbar"), this);
    m_toolBar->setObjectName("MainToolBar");
    m_toolBar->setMovable(true);
    m_toolBar->setFloatable(true);
    addToolBar(m_toolBar);

    auto* style = QApplication::style();

    // 1) Connect / Disconnect
    m_actConnect = m_toolBar->addAction(style->standardIcon(QStyle::SP_DialogOkButton), tr("Connect"));
    m_actConnect->setToolTip(tr("서버에 연결"));
    m_actConnect->setShortcut(QKeySequence(tr("Ctrl+Shift+C")));
    connect(m_actConnect, &QAction::triggered, this, &MainWindow::onConnect);

    m_actDisconnect = m_toolBar->addAction(style->standardIcon(QStyle::SP_DialogCloseButton), tr("Disconnect"));
    m_actDisconnect->setToolTip(tr("서버 연결 해제"));
    m_actDisconnect->setShortcut(QKeySequence(tr("Ctrl+Shift+D")));
    connect(m_actDisconnect, &QAction::triggered, this, &MainWindow::onDisconnect);
    m_actDisconnect->setEnabled(false);

    m_toolBar->addSeparator();

    // 2) Play/Pause / Step
    m_actPlayPause = m_toolBar->addAction(style->standardIcon(QStyle::SP_MediaPlay), tr("Play"));
    m_actPlayPause->setToolTip(tr("재생 / 일시정지"));
    m_actPlayPause->setShortcut(Qt::Key_Space);
    connect(m_actPlayPause, &QAction::triggered, this, &MainWindow::onPlayPause);

    m_actStep = m_toolBar->addAction(style->standardIcon(QStyle::SP_MediaSkipForward), tr("Step"));
    m_actStep->setToolTip(tr("다음 프레임"));
    m_actStep->setShortcut(Qt::Key_N);
    connect(m_actStep, &QAction::triggered, this, &MainWindow::onStep);

    m_toolBar->addSeparator();

    // 3) Fit / 100%
    m_actFit = m_toolBar->addAction(style->standardIcon(QStyle::SP_TitleBarMaxButton), tr("Fit"));
    m_actFit->setToolTip(tr("창에 맞춤"));
    m_actFit->setShortcut(QKeySequence(tr("Ctrl+0")));
    connect(m_actFit, &QAction::triggered, this, &MainWindow::onFit);

    m_actZoom100 = m_toolBar->addAction(tr("100%"));
    m_actZoom100->setToolTip(tr("원본 크기 (100%)"));
    m_actZoom100->setShortcut(QKeySequence(tr("Ctrl+1")));
    connect(m_actZoom100, &QAction::triggered, this, &MainWindow::onZoom100);

    m_toolBar->addSeparator();

    // 4) Boxes On/Off
    m_actBoxesOnOff = m_toolBar->addAction(tr("Boxes"));
    m_actBoxesOnOff->setCheckable(true);
    m_actBoxesOnOff->setChecked(m_boxesVisible);
    m_actBoxesOnOff->setToolTip(tr("검출 박스 표시 On/Off"));
    m_actBoxesOnOff->setShortcut(QKeySequence(tr("Ctrl+B")));
    connect(m_actBoxesOnOff, &QAction::toggled, this, &MainWindow::onBoxesToggled);
}

// ─── Status Bar ────────────────────────────────────────────────────────────
void MainWindow::setupStatusBar() {
    m_statusBarManager = new StatusBarManager(statusBar(), this);
}

// ─── Central Widget ────────────────────────────────────────────────────────
void MainWindow::setupCentral() {
    auto* centralContainer = new QWidget(this);
    auto* centralLayout = new QVBoxLayout(centralContainer);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    // Viewport
    m_viewport = new Viewport(centralContainer);
    centralLayout->addWidget(m_viewport, 1);

    // Playback Bar
    m_playbackBar = new PlaybackBar(centralContainer);
    centralLayout->addWidget(m_playbackBar);

    setCentralWidget(centralContainer);
}

// ─── Docks ─────────────────────────────────────────────────────────────────
void MainWindow::setupDocks() {
    // 왼쪽 Dock: 데이터 관리
    m_dataManagementDock = new DataManagementDock(this);
    addDockWidget(Qt::LeftDockWidgetArea, m_dataManagementDock);

    m_transport = new TransportClientWebSocket(this);
    m_connectionController = new ConnectionController(m_transport, this);
    m_videoDecoder = new LocalVideoDecoder(this);
    m_playbackController = new PlaybackController(this);
    m_detectionStore = new DetectionStore(this);
    m_frameDetectionStore = new FrameDetectionStore(this);
    m_overlaySettings = new OverlaySettings(this);
    m_statsModel = new StatsModel(this);
    m_inferenceCoordinator = new InferenceCoordinator(this);
    m_remoteInferenceClient = new RemoteInferenceClient(this);
    m_localInferenceEngine = new LocalInferenceOnnx(this);

    // 오른쪽 Dock: 서버·추론·필터
    m_rightDock = new RightDock(this);
    addDockWidget(Qt::RightDockWidgetArea, m_rightDock);

    // 아래 Dock: 결과·로그·통계
    m_bottomDock = new BottomDock(this);
    addDockWidget(Qt::BottomDockWidgetArea, m_bottomDock);

    // 기본 상태 저장
    m_defaultState = saveState();
}

// ─── Signal Connections ────────────────────────────────────────────────────
void MainWindow::connectSignals() {
    // D-2: LogService — log() 호출을 통합, messageLogged → LogWidget
    m_logService = new LogService(this);
    connect(m_logService, &LogService::messageLogged, this, [this](AIViewer::LogLevel level, const QString& message) {
        if (m_bottomDock && m_bottomDock->logWidget())
            m_bottomDock->logWidget()->appendLog(level, message);
    });

    // Playback bar signals (process9: playPauseToggled, stepRequested, autoInferToggled)
    connect(m_playbackBar, &PlaybackBar::playPauseClicked, this, &MainWindow::onPlayPause);
    // playPauseToggled 연결 제거: 한 번의 클릭으로 playPauseClicked + playPauseToggled 둘 다 오면,
    // playPauseToggled(true)로 재생 시작 후 playPauseClicked → onPlayPause()가 이미 재생 중이라 onPlayPauseToggled(false) 호출되어 즉시 일시정지되던 문제 방지.
    connect(m_playbackBar, &PlaybackBar::stepRequested, this, &MainWindow::onStepRequested);
    connect(m_playbackBar, &PlaybackBar::frameChanged, this, &MainWindow::onFrameChanged);
    connect(m_playbackBar, &PlaybackBar::speedChanged, this, &MainWindow::onSpeedChanged);
    // client_develop.md §2: Auto infer 상태 단일화 — PlaybackBar ↔ InferencePanel 동기화
    connect(m_playbackBar, &PlaybackBar::autoInferToggled, this, [this](bool enabled) {
        if (m_rightDock && m_rightDock->inferencePanel())
            m_rightDock->inferencePanel()->setMode(enabled ? AIViewer::InferenceMode::Auto : AIViewer::InferenceMode::OnDemand);
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::modeChanged, this, [this](AIViewer::InferenceMode mode) {
        if (m_playbackBar)
            m_playbackBar->setAutoInfer(mode == AIViewer::InferenceMode::Auto);
    });
    m_playbackBar->setAutoInfer(m_rightDock->inferencePanel()->mode() == AIViewer::InferenceMode::Auto);

    // Viewport signals (선택 → DetectionStore; 더블클릭만 MainWindow)
    connect(m_viewport, &Viewport::boxSelected, m_detectionStore, &DetectionStore::setSelection);
    connect(m_viewport, &Viewport::boxDoubleClicked, this, &MainWindow::onDetectionDoubleClicked);
    connect(m_viewport, &Viewport::frameSizeChanged, this, &MainWindow::onFrameSizeChanged);

    // Results table + DetectionStore (단일 소스 구독)
    connect(m_bottomDock->resultsTable(), &ResultsTableWidget::detectionSelected,
            m_detectionStore, &DetectionStore::setSelection);
    connect(m_bottomDock->resultsTable(), &ResultsTableWidget::detectionDoubleClicked,
            this, &MainWindow::onDetectionDoubleClicked);
    connect(m_detectionStore, &DetectionStore::boxesChanged, m_viewport, &Viewport::setBoxes);
    connect(m_detectionStore, &DetectionStore::boxesChanged, this, [this](const QVector<AIViewer::BoundingBox>&) {
        m_bottomDock->resultsTable()->setDetections(getFilteredDetections());
    });
    connect(m_detectionStore, &DetectionStore::selectionChanged, m_viewport, &Viewport::selectBox);
    connect(m_detectionStore, &DetectionStore::selectionChanged, this, [this](int index) {
        if (m_overlaySettings && m_detectionStore && index >= 0 && index < m_detectionStore->boxes().size())
            m_overlaySettings->setSelectedClassName(m_detectionStore->boxes().at(index).className);
        else if (m_overlaySettings)
            m_overlaySettings->setSelectedClassName(QString());
    });
    connect(m_detectionStore, &DetectionStore::selectionChanged, m_bottomDock->resultsTable(), &ResultsTableWidget::selectDetection);

    // Connection: ConnectionController 위임, 상태 변경 시 UI만 갱신
    connect(m_rightDock->connectionPanel(), &ConnectionPanel::connectRequested, this, [this](const QString& url, int timeoutMs) {
        log(AIViewer::LogLevel::Info, tr("연결 중: %1 (timeout %2ms)").arg(url).arg(timeoutMs));
        m_connectionController->connectToServer(url, timeoutMs);
    });
    connect(m_rightDock->connectionPanel(), &ConnectionPanel::disconnectRequested,
            m_connectionController, &ConnectionController::disconnectFromServer);
    connect(m_connectionController, &ConnectionController::stateChanged, this, &MainWindow::onConnectionStateChanged);
    connect(m_transport, &TransportClient::connectionError, this, [this](const QString& message) {
        log(AIViewer::LogLevel::Error, tr("Connection error: %1").arg(message));
    });
    connect(m_transport, &TransportClient::latencyUpdated, m_statsModel, &StatsModel::setRTT);

    // StatsModel → StatusBarManager·StatsWidget 구독
    connect(m_statsModel, &StatsModel::connectionStatusChanged, m_statusBarManager, &StatusBarManager::setConnectionStatus);
    connect(m_statsModel, &StatsModel::latencyChanged, m_statusBarManager, &StatusBarManager::setLatency);
    connect(m_statsModel, &StatsModel::sendFpsChanged, this, [this](double sendFps) {
        m_statusBarManager->setFPS(sendFps, m_statsModel->receiveFps());
    });
    connect(m_statsModel, &StatsModel::receiveFpsChanged, this, [this](double receiveFps) {
        m_statusBarManager->setFPS(m_statsModel->sendFps(), receiveFps);
    });
    connect(m_statsModel, &StatsModel::frameChanged, m_statusBarManager, &StatusBarManager::setFrame);
    connect(m_statsModel, &StatsModel::resolutionChanged, m_statusBarManager, &StatusBarManager::setResolution);
    connect(m_statsModel, &StatsModel::rttChanged, m_bottomDock->statsWidget(), &StatsWidget::setRTT);
    connect(m_statsModel, &StatsModel::latencyChanged, m_bottomDock->statsWidget(), &StatsWidget::setLatency);
    connect(m_statsModel, &StatsModel::sendFpsChanged, m_bottomDock->statsWidget(), &StatsWidget::setSendFPS);
    connect(m_statsModel, &StatsModel::receiveFpsChanged, m_bottomDock->statsWidget(), &StatsWidget::setReceiveFPS);
    connect(m_statsModel, &StatsModel::droppedFramesChanged, m_bottomDock->statsWidget(), &StatsWidget::setDroppedFrames);
    connect(m_statsModel, &StatsModel::serverQueueDepthChanged, m_bottomDock->statsWidget(), &StatsWidget::setServerQueueDepth);
    connect(m_statsModel, &StatsModel::resetRequested, m_statusBarManager, &StatusBarManager::reset);
    connect(m_statsModel, &StatsModel::resetRequested, m_bottomDock->statsWidget(), &StatsWidget::reset);

    // Playback: PlaybackController 위임
    connect(m_playbackController, &PlaybackController::frameChangeRequested, this, &MainWindow::onPlaybackFrameRequested);
    connect(m_playbackController, &PlaybackController::playbackEnded, this, &MainWindow::onPlaybackEnded);
    connect(m_playbackController, &PlaybackController::playingChanged, this, &MainWindow::onPlaybackPlayingChanged);

    // Filter·Overlay: OverlaySettings 단일 소스 — Panel 갱신 → Store → Viewport·Panel·Toolbar
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::boxesVisibleChanged,
            m_overlaySettings, &OverlaySettings::setBoxesVisible);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::scoreThresholdChanged,
            m_overlaySettings, &OverlaySettings::setScoreThreshold);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::classFilterChanged,
            m_overlaySettings, &OverlaySettings::setEnabledClasses);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::maxDetectionsChanged,
            m_overlaySettings, &OverlaySettings::setMaxDetections);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::showOnlySelectedClassChanged,
            m_overlaySettings, &OverlaySettings::setShowOnlySelectedClass);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::labelFormatChanged,
            m_overlaySettings, &OverlaySettings::setLabelFormat);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::boxThicknessChanged,
            m_overlaySettings, &OverlaySettings::setBoxThickness);
    connect(m_rightDock->filterPanel(), &FilterOverlayPanel::colorPolicyChanged,
            m_overlaySettings, &OverlaySettings::setColorPolicy);
    connect(m_overlaySettings, &OverlaySettings::changed, this, &MainWindow::applyOverlaySettings);
    // 초기값: Panel → Store 동기화 후 한 번 적용
    m_overlaySettings->setScoreThreshold(m_rightDock->filterPanel()->scoreThreshold());
    m_overlaySettings->setEnabledClasses(m_rightDock->filterPanel()->enabledClasses());
    m_overlaySettings->setMaxDetections(m_rightDock->filterPanel()->maxDetections());
    m_overlaySettings->setShowOnlySelectedClass(m_rightDock->filterPanel()->showOnlySelectedClass());
    m_overlaySettings->setLabelFormat(m_rightDock->filterPanel()->labelFormat());
    m_overlaySettings->setBoxThickness(m_rightDock->filterPanel()->boxThickness());
    m_overlaySettings->setColorPolicy(m_rightDock->filterPanel()->colorPolicy());
    m_overlaySettings->setBoxesVisible(m_rightDock->filterPanel()->boxesVisible());
    applyOverlaySettings();

    // InferencePanel ↔ InferenceCoordinator: 요청은 코디네이터로, 결과는 need* 시그널로 UI 반영
    m_inferenceCoordinator->setTransport(m_transport);
    m_inferenceCoordinator->setInferenceTarget(m_rightDock->inferencePanel()->inferenceTarget());
    m_inferenceCoordinator->setLocalEngine(m_localInferenceEngine);
    m_inferenceCoordinator->setRemoteInferenceClient(m_remoteInferenceClient);
    m_remoteInferenceClient->setTransport(m_transport);
    m_autoInferenceController = new AutoInferenceController(this);
    connect(m_autoInferenceController, &AutoInferenceController::needInferenceRequest,
            this, [this]() { m_inferenceCoordinator->requestInference(m_lastFrameForInference); });
    connect(m_rightDock->inferencePanel(), &InferencePanel::inferenceRequested,
            this, [this]() { m_inferenceCoordinator->requestInference(m_lastFrameForInference); });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needSendInferenceRequest,
            this, &MainWindow::sendInferenceRequestToServer);
    connect(m_remoteInferenceClient, &RemoteInferenceClient::requestSent, this, [this](int frameId) {
        m_remoteInferenceRetryCount = 0;
        log(AIViewer::LogLevel::Info, tr("추론 요청 전송 (frame_id=%1)").arg(frameId));
    });
    // B-3: Remote 실패 시 pending/progress는 InferenceCoordinator에서 리셋. 여기서는 로그·재시도만.
    connect(m_inferenceCoordinator, &InferenceCoordinator::needRemoteRequestFailed, this, [this](int frameId, const QString& error) {
        log(AIViewer::LogLevel::Warning, tr("추론 요청 실패 (frame_id=%1): %2").arg(frameId).arg(error));
        if (m_remoteInferenceRetryCount < RemoteInferenceRetryPolicy::maxRetries) {
            m_remoteInferenceRetryCount++;
            int delayMs = RemoteInferenceRetryPolicy::delayMsForAttempt(m_remoteInferenceRetryCount);
            log(AIViewer::LogLevel::Info, tr("%1초 후 재시도 (%2/%3)").arg(delayMs / 1000).arg(m_remoteInferenceRetryCount).arg(RemoteInferenceRetryPolicy::maxRetries));
            QTimer::singleShot(delayMs, this, &MainWindow::sendInferenceRequestToServer);
        }
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needCapabilities, this, [this](const QStringList& models, const QStringList& devices) {
        if (m_rightDock && m_rightDock->inferencePanel()) {
            if (!models.isEmpty()) m_rightDock->inferencePanel()->setAvailableModels(models);
            if (!devices.isEmpty()) m_rightDock->inferencePanel()->setAvailableDevices(devices);
        }
    });
    // F-1 + Sync Fix: Remote result → FrameDetectionStore 저장. DetectionStore 반영은 shouldApplyRemoteDetectionsNow로 제어.
    // Live: 항상 최신 결과 표시. Non-live: frameId == currentFrame()일 때만 반영해 이전 프레임 박스가 섞이지 않게 함.
    connect(m_inferenceCoordinator, &InferenceCoordinator::needDetectionsForFrame, this, [this](int frameId, const QVector<AIViewer::BoundingBox>& boxes) {
        if (m_frameDetectionStore) m_frameDetectionStore->setDetections(frameId, boxes);
        if (m_detectionStore && shouldApplyRemoteDetectionsNow(frameId))
            m_detectionStore->setBoxes(boxes);
    });
    // Local/더미 result → FrameDetectionStore에 현재 프레임으로 저장 후 DetectionStore 갱신
    connect(m_inferenceCoordinator, &InferenceCoordinator::needDetections, this, [this](const QVector<AIViewer::BoundingBox>& boxes) {
        if (m_frameDetectionStore) m_frameDetectionStore->setDetections(m_lastFrameId, boxes);
        if (m_detectionStore) m_detectionStore->setBoxes(boxes);
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::resultReceived, this, [this](int frameId, int detectionCount) {
        log(AIViewer::LogLevel::Info, tr("추론 결과 수신 frame_id=%1, detections=%2").arg(frameId).arg(detectionCount));
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needProgress, m_rightDock->inferencePanel(), &InferencePanel::setProgress);
    connect(m_inferenceCoordinator, &InferenceCoordinator::needPendingCount, m_rightDock->inferencePanel(), &InferencePanel::setPendingCount);
    // D-1: StatsService — needStats(서버 값) 및 requestSent/resultReceived(클라이언트 계산) → StatsModel
    m_statsService = new StatsService(this);
    m_statsService->setStatsModel(m_statsModel);
    connect(m_remoteInferenceClient, &RemoteInferenceClient::requestSent, this, [this](int frameId) {
        if (m_statsService) m_statsService->feedRequestSent(frameId);
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::resultReceived, this, [this](int frameId, int) {
        if (m_statsService) m_statsService->feedResultReceived(frameId);
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needStats, this, [this](int latencyMs, int queueDepth, int droppedFrames, int rttMs, double receiveFps) {
        if (m_statsService) m_statsService->feedServerStats(latencyMs, queueDepth, droppedFrames, rttMs, receiveFps);
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needError, this, [this](const QString& code, const QString& message, int frameId) {
        log(AIViewer::LogLevel::Error, tr("서버 오류: %1 - %2 (frame_id=%3)").arg(code).arg(message).arg(frameId));
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::localDummyRequested, this, [this]() {
        const bool isLocal = m_rightDock && m_rightDock->inferencePanel()
                && m_rightDock->inferencePanel()->inferenceTarget() == AIViewer::InferenceTarget::Local;
        if (isLocal) {
            log(AIViewer::LogLevel::Info, tr("추론 요청 (더미 — 로컬 모델 미로드)"));
            log(AIViewer::LogLevel::Warning,
                tr("로컬이 선택되었으나 모델 미로드 → 더미 사용. ONNX Runtime 포함 빌드(ONNXRUNTIME_ROOT) 및 resources/models/tiny.onnx 경로 확인."));
            if (m_inferenceCoordinator)
                m_inferenceCoordinator->loadLocalModel(m_rightDock->inferencePanel()->localModelName());
        }
        // Remote 선택 시 연결 안 됨으로 더미 사용은 매 요청마다 로그하지 않음 (노이즈 감소)
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::localInferenceSucceeded, this, [this](int count) {
        log(AIViewer::LogLevel::Info, tr("로컬 추론 완료: %1개").arg(count));
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needLocalError, this, [this](const QString& message) {
        log(AIViewer::LogLevel::Warning, tr("로컬 추론: %1").arg(message));
    });
    connect(m_inferenceCoordinator, &InferenceCoordinator::needLocalModelLoadResult, this, [this](bool success, const QString& modelName) {
        if (success)
            log(AIViewer::LogLevel::Info, tr("로컬 모델 로드됨: %1").arg(modelName));
        else
            log(AIViewer::LogLevel::Warning,
                tr("로컬 모델 로드 실패: %1 — ONNX Runtime 포함 빌드(ONNXRUNTIME_ROOT) 및 실행 파일 기준 resources/models/tiny.onnx 확인.").arg(modelName.isEmpty() ? QStringLiteral("Tiny") : modelName));
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::localModelChanged, this, [this](const QString&) {
        if (m_inferenceCoordinator) m_inferenceCoordinator->loadLocalModel(m_rightDock->inferencePanel()->localModelName());
    });
    connect(m_transport, &TransportClient::textMessageReceived, m_inferenceCoordinator, &InferenceCoordinator::onServerTextMessage);
    // C-ISSUE-5: 바이너리로 온 JSON 결과도 처리 (서버가 binary로 result 전송 시)
    connect(m_transport, &TransportClient::binaryMessageReceived, this, [this](const QByteArray& data) {
        QString text = QString::fromUtf8(data);
        if (text.trimmed().startsWith(QLatin1Char('{')))
            m_inferenceCoordinator->onServerTextMessage(text);
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::modeChanged, this, [this](AIViewer::InferenceMode mode) {
        log(AIViewer::LogLevel::Info, mode == AIViewer::InferenceMode::OnDemand ? tr("추론 모드: On-demand") : tr("추론 모드: Auto"));
        updateAutoInferenceControllerState();
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::rateLimitChanged, this, [this](int everyNFrames) {
        log(AIViewer::LogLevel::Info, tr("추론 레이트: 매 %1 프레임").arg(everyNFrames));
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::requestRateChanged, this, [this](int value, AIViewer::RateType type) {
        if (type == AIViewer::RateType::ByFrame)
            log(AIViewer::LogLevel::Info, tr("Request Rate: Every %1 frames").arg(value));
        else
            log(AIViewer::LogLevel::Info, tr("Request Rate: %1 requests/sec").arg(value));
        updateAutoInferenceControllerState();
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::remoteModelChanged, this, [this](const QString& modelName) {
        log(AIViewer::LogLevel::Info, tr("Remote model: %1").arg(modelName));
        sendSetConfigToServer();
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::remoteDeviceChanged, this, [this](const QString& deviceName) {
        log(AIViewer::LogLevel::Info, tr("Remote device: %1").arg(deviceName));
        sendSetConfigToServer();
    });
    connect(m_rightDock->inferencePanel(), &InferencePanel::inferenceTargetChanged, this, [this](AIViewer::InferenceTarget target) {
        if (m_inferenceCoordinator) m_inferenceCoordinator->setInferenceTarget(target);
        if (target == AIViewer::InferenceTarget::Local && m_inferenceCoordinator)
            m_inferenceCoordinator->loadLocalModel(m_rightDock->inferencePanel()->localModelName());
        log(AIViewer::LogLevel::Info, target == AIViewer::InferenceTarget::Local ? tr("추론 대상: Local (ONNX)") : tr("추론 대상: Remote"));
    });
    if (m_rightDock->inferencePanel()->inferenceTarget() == AIViewer::InferenceTarget::Local && m_inferenceCoordinator)
        m_inferenceCoordinator->loadLocalModel(m_rightDock->inferencePanel()->localModelName());
    updateAutoInferenceControllerState();

    // C-1: SourcePanel 이벤트는 SourceController에서 처리. MainWindow는 need* 시그널만 연결.
    m_sourceController = new SourceController(this);
    m_sourceController->setSourcePanel(m_dataManagementDock->sourcePanel());
    m_sourceController->setParentWidget(this);
    m_sourceController->setVideoDecoder(m_videoDecoder);
    connect(m_sourceController, &SourceController::needLoadLocalVideo, this, [this](const QString& path) {
        m_videoDecoder->load(path);
    });
    connect(m_sourceController, &SourceController::needLoadStream, this, [this](const QString& url) {
        m_videoDecoder->load(url);
    });
    connect(m_sourceController, &SourceController::needUnloadStream, this, &MainWindow::onUnloadStream);
    connect(m_sourceController, &SourceController::needLog, this, [this](AIViewer::LogLevel level, const QString& message) {
        log(level, message);
    });

    // C-3: Remote stream 구독/해제 메시지 전송 및 서버 응답 처리.
    m_streamSubscriptionClient = new StreamSubscriptionClient(this);
    m_streamSubscriptionClient->setTransport(m_transport);
    connect(m_sourceController, &SourceController::needSubscribeStream, this, [this](const QString& streamId) {
        if (m_streamSubscriptionClient)
            m_streamSubscriptionClient->subscribe(streamId);
    });
    connect(m_sourceController, &SourceController::needUnsubscribeStream, this, [this]() {
        if (m_streamSubscriptionClient)
            m_streamSubscriptionClient->unsubscribe();
    });
    connect(m_streamSubscriptionClient, &StreamSubscriptionClient::subscribeResult, this, [this](bool success, const QString& message) {
        if (success)
            log(AIViewer::LogLevel::Info, tr("원격 스트림 구독 성공: %1").arg(message.isEmpty() ? tr("OK") : message));
        else
            log(AIViewer::LogLevel::Error, tr("원격 스트림 구독 실패: %1").arg(message.isEmpty() ? tr("알 수 없음") : message));
    });
    connect(m_streamSubscriptionClient, &StreamSubscriptionClient::unsubscribeResult, this, [this](bool success) {
        if (success)
            log(AIViewer::LogLevel::Info, tr("원격 스트림 구독 해제됨"));
        else
            log(AIViewer::LogLevel::Warning, tr("원격 스트림 구독 해제 실패 또는 응답 없음"));
    });
    connect(m_streamSubscriptionClient, &StreamSubscriptionClient::subscribeError, this, [this](const QString& code, const QString& message) {
        log(AIViewer::LogLevel::Error, tr("원격 스트림 구독 오류 [%1]: %2").arg(code).arg(message));
    });

    // C-2: 재생 흐름은 PlaybackCoordinator에서 처리. MainWindow는 need* 시그널만 연결.
    m_playbackCoordinator = new PlaybackCoordinator(this);
    m_playbackCoordinator->setVideoDecoder(m_videoDecoder);
    m_playbackCoordinator->setPlaybackController(m_playbackController);
    m_playbackCoordinator->setPlaybackBar(m_playbackBar);
    m_playbackCoordinator->setViewport(m_viewport);
    m_playbackCoordinator->setStatsModel(m_statsModel);
    // Sync Fix: 매 프레임 도착 시 박스를 해당 프레임 결과와 동기화. Non-live만 결과 없을 때 비움(깜빡임 방지).
    connect(m_playbackCoordinator, &PlaybackCoordinator::needFrameForInference, this, [this](int frameIndex, const QImage& image) {
        m_lastFrameForInference = image;
        m_lastFrameId = frameIndex;
        if (m_frameDetectionStore && m_detectionStore) {
            if (m_frameDetectionStore->hasDetections(frameIndex)) {
                m_detectionStore->setBoxes(m_frameDetectionStore->getDetections(frameIndex));
            } else if (!isLiveLikeSource()) {
                m_detectionStore->setBoxes({});
            }
            // Live: 결과 없을 때는 clear 안 함(깜빡임 방지). strict sync 원하면 else에서 setBoxes({}) 추가.
        }
    });
    connect(m_playbackCoordinator, &PlaybackCoordinator::needUpdateConnectionDependentUi, this, &MainWindow::updateConnectionDependentUi);
    connect(m_playbackCoordinator, &PlaybackCoordinator::needUpdatePlayPauseAction, this, &MainWindow::updatePlayPauseAction);
    connect(m_playbackCoordinator, &PlaybackCoordinator::needLog, this, [this](AIViewer::LogLevel level, const QString& message) {
        log(level, message);
    });
}

// ─── Action Handlers ───────────────────────────────────────────────────────
void MainWindow::onOpenVideo() {
    if (m_sourceController)
        m_sourceController->requestOpenLocalFile();
}

void MainWindow::onOpenVideoUrl() {
    if (m_sourceController)
        m_sourceController->requestOpenUrl();
}

void MainWindow::onUnloadStream() {
    m_videoDecoder->unload();
    m_playbackController->stopPlayback();
    m_playbackController->setLiveStream(false);
    m_playbackController->setVideoInfo(0, 30.0);
    m_playbackBar->setPlaying(false);
    m_playbackBar->setLiveStream(false);
    m_playbackBar->setFrameRange(0, 0);
    m_playbackBar->setCurrentFrame(0);
    if (m_frameDetectionStore) m_frameDetectionStore->clear();
    m_statsModel->setFrame(0, 0);
    m_viewport->clearFrame();
    updateConnectionDependentUi();
}

void MainWindow::onExportSnapshot() {
    QString path = QFileDialog::getSaveFileName(this, tr("현재 화면 저장"), QString(),
                                                tr("PNG (*.png);;JPEG (*.jpg);;All Files (*)"));
    if (path.isEmpty()) return;

    QImage image = m_viewport->grab().toImage();
    if (image.isNull()) {
        log(AIViewer::LogLevel::Warning, tr("Viewport 캡처 실패"));
        return;
    }
    QString ext = QFileInfo(path).suffix().toLower();
    if (ext != "png" && ext != "jpg" && ext != "jpeg")
        ext = "png";
    if (!image.save(path, ext == "png" ? "PNG" : "JPEG")) {
        log(AIViewer::LogLevel::Error, tr("저장 실패: %1").arg(path));
        return;
    }
    log(AIViewer::LogLevel::Info, tr("스냅샷 저장: %1").arg(path));
}

void MainWindow::onExit() {
    close();
}

void MainWindow::onResetLayout() {
    restoreState(m_defaultState);
    log(AIViewer::LogLevel::Info, tr("레이아웃 초기화됨"));
}

void MainWindow::onConnect() {
    QString url = m_rightDock->connectionPanel()->serverUrl();
    int timeoutMs = m_rightDock->connectionPanel()->timeout();
    log(AIViewer::LogLevel::Info, tr("연결 중: %1 (timeout %2ms)").arg(url).arg(timeoutMs));
    m_connectionController->connectToServer(url, timeoutMs);
}

void MainWindow::onDisconnect() {
    m_connectionController->disconnectFromServer();
}

void MainWindow::loadLocalModel() {
    if (!m_inferenceCoordinator || !m_rightDock || !m_rightDock->inferencePanel()) return;
    m_inferenceCoordinator->loadLocalModel(m_rightDock->inferencePanel()->localModelName());
}

void MainWindow::sendGetCapabilitiesToServer() {
    if (!m_transport || !m_transport->isConnected()) return;
    QJsonObject obj;
    obj.insert(ProtocolConstants::Type, ProtocolConstants::GetCapabilities);
    QJsonDocument doc(obj);
    m_transport->sendTextMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
}

void MainWindow::sendSetConfigToServer() {
    if (!m_transport || !m_transport->isConnected()) return;
    auto* panel = m_rightDock ? m_rightDock->inferencePanel() : nullptr;
    if (!panel) return;

    QJsonObject obj;
    obj.insert(ProtocolConstants::Type, ProtocolConstants::SetConfig);
    QString model = panel->modelName();
    if (!model.isEmpty())
        obj.insert(ProtocolConstants::Model, model);
    QString device = panel->deviceName();
    if (!device.isEmpty())
        obj.insert(ProtocolConstants::Device, device);

    QJsonDocument doc(obj);
    m_transport->sendTextMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
}

void MainWindow::sendInferenceRequestToServer() {
    InferenceRequestBuilder::RequestParams params;
    params.frame = m_lastFrameForInference;
    params.frameId = m_lastFrameId;
    auto* sourcePanel = m_dataManagementDock->sourcePanel();
    params.resizeIndex = sourcePanel ? sourcePanel->resizeBeforeSendIndex() : 0;
    params.jpegQuality = sourcePanel ? sourcePanel->jpegQuality() : 80;
    params.sourceType = (m_videoDecoder->isLoaded() && m_videoDecoder->sourceType() == AIViewer::VideoSourceType::LiveStream)
            ? QStringLiteral("remote") : QStringLiteral("local");
    params.sendMode = (sourcePanel && sourcePanel->sendMode() == SourcePanel::SendMode::StreamingWhilePlaying) ? QStringLiteral("stream") : QStringLiteral("current");
    if (m_rightDock && m_rightDock->filterPanel()) {
        params.confThres = m_rightDock->filterPanel()->scoreThreshold();
        params.maxDet = m_rightDock->filterPanel()->maxDetections();
        QSet<QString> enabled = m_rightDock->filterPanel()->enabledClasses();
        if (!enabled.isEmpty())
            params.classFilter = QStringList(enabled.constBegin(), enabled.constEnd());
    }
    if (m_rightDock && m_rightDock->inferencePanel()) {
        params.model = m_rightDock->inferencePanel()->modelName();
        params.device = m_rightDock->inferencePanel()->deviceName();
    }
    m_inferenceCoordinator->requestRemoteInference(params);
}

void MainWindow::onConnectionStateChanged(AIViewer::ConnectionState state) {
    updateConnectionActions();
    updateConnectionDependentUi();
    m_statsModel->setConnectionStatus(state);
    m_rightDock->connectionPanel()->setConnectionState(state);

    if (state == AIViewer::ConnectionState::Connecting) {
        // UI만 갱신 (로그는 connectRequested 람다에서)
    } else if (state == AIViewer::ConnectionState::Connected) {
        m_statsModel->setSendFPS((m_playbackController->fps() > 0) ? m_playbackController->fps() : -1);
        m_statsModel->setReceiveFPS(-1);
        m_statsModel->setDroppedFrames(0);
        m_statsModel->setServerQueueDepth(0);
        m_rightDock->inferencePanel()->setProgress(0, 100);
        m_rightDock->inferencePanel()->setPendingCount(0);
        if (m_rightDock->connectionPanel()->requestCapabilitiesOnConnect())
            sendGetCapabilitiesToServer();
        sendSetConfigToServer();
        log(AIViewer::LogLevel::Info, tr("서버에 연결됨"));
    } else {
        m_playbackController->stopPlayback();
        updatePlayPauseAction();
        m_playbackBar->setPlaying(false);
        m_statsModel->reset();
        if (m_inferenceCoordinator)
            m_inferenceCoordinator->resetRemoteBackpressure();
        log(AIViewer::LogLevel::Info, tr("서버 연결 해제됨"));
    }
}

void MainWindow::onPlayPause() {
    onPlayPauseToggled(!m_playbackController->isPlaying());
}

void MainWindow::onPlayPauseToggled(bool playing) {
    if (!playing) {
        if (m_videoDecoder && m_videoDecoder->isContinuousPlayback())
            m_videoDecoder->setContinuousPlayback(false);
        m_playbackController->stopPlayback();
        log(AIViewer::LogLevel::Info, tr("일시정지"));
        return;
    }
    if (!m_videoDecoder || !m_videoDecoder->isLoaded()) {
        log(AIViewer::LogLevel::Warning, tr("재생할 영상이 없습니다. 영상을 먼저 열어 주세요."));
        return;
    }
    // For live streams, totalFrames is a virtual large number, so don't check it
    if (!isLiveLikeSource() && m_playbackController->totalFrames() <= 0) {
        log(AIViewer::LogLevel::Warning, tr("재생할 영상이 없습니다. 영상을 먼저 열어 주세요."));
        return;
    }
    m_playbackController->setSpeed(m_playbackBar->speed());
    m_playbackController->setCurrentFrame(m_playbackBar->currentFrame());
    m_playbackController->startPlayback();
    // 로컬 파일: 연속 재생 모드 (seek-per-frame 대신 QMediaPlayer 연속 재생)
    if (!m_videoDecoder->isLiveStream())
        m_videoDecoder->setContinuousPlayback(true, m_playbackBar->speed());
    m_statsModel->setSendFPS(m_playbackController->fps());
    m_statsModel->setReceiveFPS(-1);
    log(AIViewer::LogLevel::Info, tr("재생 시작"));
}

void MainWindow::onStep() {
    onStepRequested(1);
}

void MainWindow::onStepRequested(int delta) {
    if (!m_videoDecoder || !m_videoDecoder->isLoaded() || m_playbackController->totalFrames() <= 0) return;
    if (isLiveLikeSource()) return;  // Step not supported for live streams
    int current = m_playbackBar->currentFrame();
    int next = qBound(0, current + delta, qMax(0, m_playbackController->totalFrames() - 1));
    if (next == current) return;
    m_playbackController->setCurrentFrame(next);
    m_playbackBar->setCurrentFrame(next);
    onFrameChanged(next);
}

void MainWindow::onFit() {
    m_viewport->fitToWindow();
}

void MainWindow::onZoom100() {
    m_viewport->zoomToOriginal();
}

void MainWindow::onBoxesToggled(bool on) {
    m_overlaySettings->setBoxesVisible(on);  // changed() → applyOverlaySettings()에서 Viewport·Panel·Toolbar 반영
}

void MainWindow::onFrameChanged(int frame) {
    if (m_suppressFrameRequest) return;
    m_playbackController->setCurrentFrame(frame);
    bool live = isLiveLikeSource();
    m_statsModel->setFrame(frame, live ? 0 : m_playbackController->totalFrames());
    // F-1: 해당 프레임의 저장된 detection이 있으면 DetectionStore에 복원
    if (m_frameDetectionStore && m_detectionStore) {
        QVector<AIViewer::BoundingBox> boxes = m_frameDetectionStore->getDetections(frame);
        m_detectionStore->setBoxes(boxes);
    }
    if (m_videoDecoder && m_videoDecoder->isLoaded() && !live)
        m_videoDecoder->requestFrame(frame);
    // For live streams, frames arrive via the stream automatically
}

void MainWindow::onSpeedChanged(double speed) {
    m_playbackController->setSpeed(speed);
    if (m_videoDecoder && m_videoDecoder->isContinuousPlayback())
        m_videoDecoder->setPlaybackSpeed(speed);
    log(AIViewer::LogLevel::Info, tr("재생 속도: %1x").arg(speed, 0, 'f', 2));
}

void MainWindow::onDetectionDoubleClicked(int index) {
    log(AIViewer::LogLevel::Info, tr("Detection #%1 더블클릭").arg(index));
    if (m_detectionStore) m_detectionStore->setSelection(index);
    if (m_viewport) {
        m_viewport->scrollToBox(index);
        m_viewport->setFocus(Qt::OtherFocusReason);
    }
}

void MainWindow::onDetectionsReceived(const QVector<AIViewer::BoundingBox>& boxes) {
    m_detectionStore->setBoxes(boxes);
}

void MainWindow::onFrameSizeChanged(int width, int height) {
    m_statsModel->setResolution(width, height);
}

void MainWindow::updateConnectionActions() {
    bool disconnected = (m_connectionController->connectionState() == AIViewer::ConnectionState::Disconnected);
    m_actConnect->setEnabled(disconnected);
    m_actDisconnect->setEnabled(!disconnected);
}

void MainWindow::updateConnectionDependentUi() {
    bool connected = (m_connectionController->connectionState() == AIViewer::ConnectionState::Connected);
    bool videoLoaded = m_videoDecoder && m_videoDecoder->isLoaded();
    bool live = isLiveLikeSource();
    bool unknownDuration = m_videoDecoder && m_videoDecoder->isUnknownDuration();

    // B-4: InferencePanel/Filter/Boxes 활성화 = 연결됨 OR Local 모드(연결 없이 로컬 추론 가능)
    bool inferenceUiEnabled = connected
            || (m_rightDock->inferencePanel()->inferenceTarget() == AIViewer::InferenceTarget::Local);
    m_rightDock->inferencePanel()->setEnabled(inferenceUiEnabled);
    m_rightDock->filterPanel()->setEnabled(inferenceUiEnabled);
    if (m_actBoxesOnOff) m_actBoxesOnOff->setEnabled(inferenceUiEnabled);

    // Source panel: ALWAYS enabled so user can select video before connecting
    m_dataManagementDock->sourcePanel()->setEnabled(true);

    // Playback: requires video loaded, but NOT server connection
    bool playbackEnabled = videoLoaded;
    m_playbackBar->setEnabled(playbackEnabled);
    if (m_actPlayPause) m_actPlayPause->setEnabled(playbackEnabled);
    // Step: disabled for live streams and unknown-duration (seek 불가)
    if (m_actStep) m_actStep->setEnabled(playbackEnabled && !live && !unknownDuration);
}

bool MainWindow::isLiveLikeSource() const {
    if (!m_videoDecoder || !m_videoDecoder->isLoaded())
        return false;
    // 소스 타입만 기준: 로컬 파일은 duration이 0이어도(메타데이터 미수신/코덱 이슈) 라이브로 오판하지 않음
    return m_videoDecoder->isLiveStream();
}

bool MainWindow::shouldApplyRemoteDetectionsNow(int frameId) const {
    if (!m_playbackBar) return true;  // 초기화 전 등: 적용 허용
    if (isLiveLikeSource())
        return true;  // Live: PlaybackBar가 0 고정이므로 항상 최신 결과 표시. strict sync는 9-4 버퍼링 필요.
    return frameId == m_playbackBar->currentFrame();
}

void MainWindow::applyOverlaySettings() {
    if (!m_overlaySettings || !m_viewport || !m_rightDock->filterPanel()) return;
    m_viewport->setScoreThreshold(m_overlaySettings->scoreThreshold());
    m_viewport->setEnabledClasses(m_overlaySettings->enabledClasses());
    m_viewport->setMaxDetections(m_overlaySettings->maxDetections());
    m_viewport->setShowOnlySelectedClass(m_overlaySettings->showOnlySelectedClass());
    m_viewport->setSelectedClassName(m_overlaySettings->selectedClassName());
    m_viewport->setLabelFormat(m_overlaySettings->labelFormat());
    m_viewport->setBoxThickness(m_overlaySettings->boxThickness());
    m_viewport->setColorPolicy(m_overlaySettings->colorPolicy());
    m_viewport->setBoxesVisible(m_overlaySettings->boxesVisible());
    m_rightDock->filterPanel()->setScoreThreshold(m_overlaySettings->scoreThreshold());
    m_rightDock->filterPanel()->setEnabledClasses(m_overlaySettings->enabledClasses());
    m_rightDock->filterPanel()->setMaxDetections(m_overlaySettings->maxDetections());
    m_rightDock->filterPanel()->setShowOnlySelectedClass(m_overlaySettings->showOnlySelectedClass());
    m_rightDock->filterPanel()->setLabelFormat(m_overlaySettings->labelFormat());
    m_rightDock->filterPanel()->setBoxThickness(m_overlaySettings->boxThickness());
    m_rightDock->filterPanel()->setColorPolicy(m_overlaySettings->colorPolicy());
    m_rightDock->filterPanel()->setBoxesVisible(m_overlaySettings->boxesVisible());
    m_boxesVisible = m_overlaySettings->boxesVisible();
    if (m_actBoxesOnOff) m_actBoxesOnOff->setChecked(m_boxesVisible);
    if (m_bottomDock && m_bottomDock->resultsTable())
        m_bottomDock->resultsTable()->setDetections(getFilteredDetections());
}

QVector<AIViewer::Detection> MainWindow::getFilteredDetections() const {
    if (!m_detectionStore || !m_overlaySettings) return {};
    auto filtered = DetectionFilter::filterBoxes(
        m_detectionStore->boxes(),
        m_overlaySettings->scoreThreshold(),
        m_overlaySettings->enabledClasses(),
        m_overlaySettings->maxDetections(),
        m_overlaySettings->showOnlySelectedClass(),
        m_overlaySettings->selectedClassName());
    return DetectionFilter::toDetections(filtered);
}

void MainWindow::updatePlayPauseAction() {
    auto* style = QApplication::style();
    if (m_playbackController->isPlaying()) {
        m_actPlayPause->setIcon(style->standardIcon(QStyle::SP_MediaPause));
        m_actPlayPause->setText(tr("Pause"));
        m_actPlayPause->setToolTip(tr("일시정지"));
    } else {
        m_actPlayPause->setIcon(style->standardIcon(QStyle::SP_MediaPlay));
        m_actPlayPause->setText(tr("Play"));
        m_actPlayPause->setToolTip(tr("재생"));
    }
}

void MainWindow::onPlaybackFrameRequested(int frameIndex) {
    bool live = isLiveLikeSource();
    bool continuous = m_videoDecoder && m_videoDecoder->isContinuousPlayback();
    // 연속 재생 중에는 PlaybackBar·Stats 갱신을 frameReady 핸들러에 위임
    if (!continuous) {
        m_suppressFrameRequest = true;
        if (!live) {
            m_playbackBar->setCurrentFrame(frameIndex);
        }
        // For live streams, don't update the playback bar frame counter with the virtual number
        m_suppressFrameRequest = false;
        m_statsModel->setFrame(frameIndex, live ? 0 : m_playbackController->totalFrames());
    }
    if (!continuous && m_videoDecoder && m_videoDecoder->isLoaded())
        m_videoDecoder->requestFrame(frameIndex);
    if (m_autoInferenceController)
        m_autoInferenceController->onFrameReceived(frameIndex);
}

void MainWindow::onPlaybackEnded() {
    // Live streams don't end
    if (isLiveLikeSource()) return;
    if (m_videoDecoder && m_videoDecoder->isContinuousPlayback())
        m_videoDecoder->setContinuousPlayback(false);
    m_statsModel->setSendFPS(-1);
    m_statsModel->setReceiveFPS(-1);
    log(AIViewer::LogLevel::Info, tr("재생 끝"));
}

void MainWindow::onPlaybackPlayingChanged(bool playing) {
    updatePlayPauseAction();
    m_playbackBar->setPlaying(playing);
    if (!playing) {
        m_statsModel->setSendFPS(-1);
        m_statsModel->setReceiveFPS(-1);
    }
    updateAutoInferenceControllerState();
}

void MainWindow::updateAutoInferenceControllerState() {
    if (!m_autoInferenceController) return;
    bool playing = m_playbackController && m_playbackController->isPlaying();
    auto* panel = m_rightDock ? m_rightDock->inferencePanel() : nullptr;
    m_autoInferenceController->setPlaying(playing);
    m_autoInferenceController->setAutoMode(panel && panel->mode() == AIViewer::InferenceMode::Auto);
    m_autoInferenceController->setRateType(panel ? panel->rateType() : AIViewer::RateType::ByFrame);
    m_autoInferenceController->setRate(panel ? panel->rateLimit() : 1);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::loadSettings() {
    SettingsStore store;
    QByteArray layoutState = store.loadLayout();
    if (!layoutState.isEmpty())
        restoreState(layoutState);

    QString serverUrl;
    int timeoutMs;
    bool requestCapabilitiesOnConnect;
    store.loadConnection(&serverUrl, &timeoutMs, &requestCapabilitiesOnConnect);
    if (m_rightDock && m_rightDock->connectionPanel()) {
        m_rightDock->connectionPanel()->setServerUrl(serverUrl);
        m_rightDock->connectionPanel()->setTimeout(timeoutMs);
        m_rightDock->connectionPanel()->setRequestCapabilitiesOnConnect(requestCapabilitiesOnConnect);
    }

    QString lastLocalPath, lastStreamIdOrUrl;
    int sourceTypeIndex, sendModeIndex, resizeIndex, jpegQuality;
    store.loadSource(&lastLocalPath, &lastStreamIdOrUrl, &sourceTypeIndex, &sendModeIndex, &resizeIndex, &jpegQuality);
    if (m_dataManagementDock && m_dataManagementDock->sourcePanel()) {
        auto* sp = m_dataManagementDock->sourcePanel();
        if (!lastLocalPath.isEmpty())
            sp->setLocalVideoPath(lastLocalPath);
        if (!lastStreamIdOrUrl.isEmpty())
            sp->setStreamIdOrUrl(lastStreamIdOrUrl);
        sp->setSourceType(static_cast<SourcePanel::SourceType>(sourceTypeIndex));
        sp->setSendMode(static_cast<SourcePanel::SendMode>(sendModeIndex));
        sp->setResizeBeforeSendIndex(resizeIndex);
        sp->setJpegQuality(jpegQuality);
    }

    int modeIndex, rateTypeIndex, rateLimit, targetIndex;
    QString modelName, deviceName, localModelName;
    store.loadInference(&modeIndex, &rateTypeIndex, &rateLimit, &targetIndex, &modelName, &deviceName, &localModelName);
    if (m_rightDock && m_rightDock->inferencePanel()) {
        auto* ip = m_rightDock->inferencePanel();
        ip->setMode(static_cast<AIViewer::InferenceMode>(modeIndex));
        ip->setRateType(static_cast<AIViewer::RateType>(rateTypeIndex));
        ip->setRateLimit(rateLimit);
        ip->setInferenceTarget(static_cast<AIViewer::InferenceTarget>(targetIndex));
        if (!localModelName.isEmpty())
            ip->setLocalModelName(localModelName);
        if (m_inferenceCoordinator && ip->inferenceTarget() == AIViewer::InferenceTarget::Local)
            m_inferenceCoordinator->loadLocalModel(ip->localModelName());
    }
    updateAutoInferenceControllerState();
}

void MainWindow::saveSettings() {
    SettingsStore store;
    store.saveLayout(saveState());

    if (m_rightDock && m_rightDock->connectionPanel()) {
        auto* cp = m_rightDock->connectionPanel();
        store.saveConnection(cp->serverUrl(), cp->timeout(), cp->requestCapabilitiesOnConnect());
    }

    if (m_dataManagementDock && m_dataManagementDock->sourcePanel()) {
        auto* sp = m_dataManagementDock->sourcePanel();
        store.saveSource(sp->localVideoPath(), sp->streamIdOrUrl(),
                         static_cast<int>(sp->sourceType()), static_cast<int>(sp->sendMode()),
                         sp->resizeBeforeSendIndex(), sp->jpegQuality());
    }

    if (m_rightDock && m_rightDock->inferencePanel()) {
        auto* ip = m_rightDock->inferencePanel();
        store.saveInference(static_cast<int>(ip->mode()), static_cast<int>(ip->rateType()), ip->rateLimit(),
                            static_cast<int>(ip->inferenceTarget()), ip->modelName(), ip->deviceName(), ip->localModelName());
    }
}

void MainWindow::log(AIViewer::LogLevel level, const QString& message) {
    if (m_logService)
        m_logService->log(level, message);
}
