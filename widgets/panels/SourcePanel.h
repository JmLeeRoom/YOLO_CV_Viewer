#pragma once

// Step 4) 입력 소스 UI — Process.md 89–117
// 방식 A: Local Video File (Open, Send mode, Resize, JPEG Quality)
// 방식 B: Remote Stream (Stream ID/URL, Subscribe/Unsubscribe)

#include <QGroupBox>
#include <QString>

class QComboBox;
class QPushButton;
class QSlider;
class QLabel;
class QStackedWidget;
class QWidget;

class SourcePanel : public QGroupBox {
    Q_OBJECT
public:
    enum class SourceType { LocalVideoFile, RemoteStream };
    enum class SendMode { CurrentFrameOnly, StreamingWhilePlaying };

    explicit SourcePanel(QWidget* parent = nullptr);

    // 소스 타입 (방식 A / B)
    SourceType sourceType() const;
    void setSourceType(SourceType type);

    // 방식 A: 로컬 영상
    QString localVideoPath() const;  // Open으로 선택한 경로 (표시용, 읽기 전용)
    SendMode sendMode() const;
    int resizeBeforeSendIndex() const;   // 0=원본, 1=640, 2=960, 3=1280
    int jpegQuality() const;            // 1–100
    void setLocalVideoPath(const QString& path);
    void setSendMode(SendMode mode);
    void setResizeBeforeSendIndex(int index);
    void setJpegQuality(int quality);

    // 방식 B: 원격 스트림
    QString streamIdOrUrl() const;
    void setStreamIdOrUrl(const QString& idOrUrl);

signals:
    void openRequested();           // 방식 A: Open 버튼
    void subscribeRequested();      // 방식 B: Subscribe
    void unsubscribeRequested();   // 방식 B: Unsubscribe
    void sourceTypeChanged(SourceType type);
    void sendModeChanged(SendMode mode);
    void resizeBeforeSendChanged(int index);
    void jpegQualityChanged(int quality);
    void streamIdOrUrlChanged(const QString& idOrUrl);

private slots:
    void onSourceTypeChanged(int index);
    void onOpenClicked();
    void onSendModeChanged(int index);
    void onResizeBeforeSendChanged(int index);
    void onJpegQualityChanged(int value);
    void onSubscribeClicked();
    void onUnsubscribeClicked();
    void onStreamComboEdited();

private:
    void setupUi();
    void buildLocalVideoPage(QWidget* page);
    void buildRemoteStreamPage(QWidget* page);
    void updateStack();

    QComboBox* m_sourceTypeCombo = nullptr;
    QStackedWidget* m_stack = nullptr;
    QWidget* m_localPage = nullptr;
    QWidget* m_remotePage = nullptr;

    // 방식 A 위젯
    QPushButton* m_btnOpen = nullptr;
    QLabel* m_localPathLabel = nullptr;
    QComboBox* m_sendModeCombo = nullptr;
    QComboBox* m_resizeCombo = nullptr;
    QSlider* m_jpegQualitySlider = nullptr;
    QLabel* m_jpegQualityValue = nullptr;
    QString m_localVideoPath;

    // 방식 B 위젯
    QComboBox* m_streamIdCombo = nullptr;
    QPushButton* m_btnSubscribe = nullptr;
    QPushButton* m_btnUnsubscribe = nullptr;
};
