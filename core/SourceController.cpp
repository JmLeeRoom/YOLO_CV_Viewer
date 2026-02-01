#include "SourceController.h"
#include "LocalVideoDecoder.h"
#include "../widgets/panels/SourcePanel.h"

#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>

SourceController::SourceController(QObject* parent)
    : QObject(parent)
{
}

SourceController::~SourceController() = default;

void SourceController::setSourcePanel(SourcePanel* panel) {
    if (m_sourcePanel) {
        disconnect(m_sourcePanel, &SourcePanel::openRequested,
                  this, &SourceController::onOpenRequested);
        disconnect(m_sourcePanel, &SourcePanel::subscribeRequested,
                  this, &SourceController::onSubscribeRequested);
        disconnect(m_sourcePanel, &SourcePanel::unsubscribeRequested,
                  this, &SourceController::onUnsubscribeRequested);
        disconnect(m_sourcePanel, &SourcePanel::sendModeChanged, this, nullptr);
        disconnect(m_sourcePanel, &SourcePanel::resizeBeforeSendChanged,
                  this, &SourceController::onResizeBeforeSendChanged);
        disconnect(m_sourcePanel, &SourcePanel::jpegQualityChanged,
                  this, &SourceController::onJpegQualityChanged);
    }
    m_sourcePanel = panel;
    if (m_sourcePanel) {
        connect(m_sourcePanel, &SourcePanel::openRequested,
                this, &SourceController::onOpenRequested);
        connect(m_sourcePanel, &SourcePanel::subscribeRequested,
                this, &SourceController::onSubscribeRequested);
        connect(m_sourcePanel, &SourcePanel::unsubscribeRequested,
                this, &SourceController::onUnsubscribeRequested);
        connect(m_sourcePanel, &SourcePanel::sendModeChanged,
                this, [this](SourcePanel::SendMode mode) { onSendModeChanged(static_cast<int>(mode)); });
        connect(m_sourcePanel, &SourcePanel::resizeBeforeSendChanged,
                this, &SourceController::onResizeBeforeSendChanged);
        connect(m_sourcePanel, &SourcePanel::jpegQualityChanged,
                this, &SourceController::onJpegQualityChanged);
    }
}

void SourceController::setParentWidget(QWidget* parent) {
    m_parentWidget = parent;
}

void SourceController::setVideoDecoder(LocalVideoDecoder* decoder) {
    m_videoDecoder = decoder;
}

void SourceController::requestOpenLocalFile() {
    if (!m_parentWidget || !m_sourcePanel) return;
    QString path = QFileDialog::getOpenFileName(m_parentWidget, SourceController::tr("로컬 영상 선택"), QString(),
                                                SourceController::tr("Video (*.mp4 *.avi *.mkv *.mov);;All Files (*)"));
    if (!path.isEmpty()) {
        m_sourcePanel->setLocalVideoPath(path);
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("영상 로드: %1").arg(path));
        emit needLoadLocalVideo(path);
    }
}

void SourceController::requestOpenUrl() {
    if (!m_parentWidget || !m_sourcePanel) return;
    QString url = QInputDialog::getText(m_parentWidget, SourceController::tr("Open Video URL"),
                                         SourceController::tr("URL (rtsp:// 또는 http://):"),
                                         QLineEdit::Normal, QString(), nullptr, Qt::WindowFlags(), Qt::ImhUrlCharactersOnly);
    url = url.trimmed();
    if (url.isEmpty()) return;
    if (!url.contains("://")) {
        emit needLog(AIViewer::LogLevel::Warning, SourceController::tr("URL 형식이 아닙니다. rtsp:// 또는 http:// 로 시작해야 합니다."));
        return;
    }
    m_sourcePanel->setStreamIdOrUrl(url);
    emit needLog(AIViewer::LogLevel::Info, SourceController::tr("스트림 로드: %1").arg(url));
    emit needLoadStream(url);
}

void SourceController::onOpenRequested() {
    requestOpenLocalFile();
}

void SourceController::onSubscribeRequested() {
    if (!m_sourcePanel) return;
    QString url = m_sourcePanel->streamIdOrUrl().trimmed();
    if (url.contains("://")) {
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("스트림 로드: %1").arg(url));
        emit needLoadStream(url);
    } else if (!url.isEmpty()) {
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("원격 스트림 구독 요청: %1").arg(url));
        emit needSubscribeStream(url);
    }
}

void SourceController::onUnsubscribeRequested() {
    if (m_videoDecoder && m_videoDecoder->path().contains("://")) {
        emit needUnloadStream();
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("스트림 해제됨"));
    } else {
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("원격 스트림 구독 해제"));
        emit needUnsubscribeStream();
    }
}

void SourceController::onSendModeChanged(int modeIndex) {
    auto mode = static_cast<SourcePanel::SendMode>(modeIndex);
    if (mode == SourcePanel::SendMode::CurrentFrameOnly)
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("전송 모드: 현재 프레임만"));
    else
        emit needLog(AIViewer::LogLevel::Info, SourceController::tr("전송 모드: 재생 중 스트리밍"));
}

void SourceController::onResizeBeforeSendChanged(int index) {
    emit needLog(AIViewer::LogLevel::Info, SourceController::tr("전송 전 리사이즈: 인덱스 %1").arg(index));
}

void SourceController::onJpegQualityChanged(int quality) {
    emit needLog(AIViewer::LogLevel::Info, SourceController::tr("JPEG 품질: %1").arg(quality));
}
