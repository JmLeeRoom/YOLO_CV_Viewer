#include "MainWindow.h"
#include <QApplication>
#include <QByteArray>

int main(int argc, char *argv[]) {
    // MP4 duration 등 메타데이터 정상 인식을 위해 Qt Multimedia FFmpeg 백엔드 강제
    // (windeployqt만으로는 multimedia 플러그인 미배포 시 WMF로 떨어져 duration=0 발생)
    qputenv("QT_MEDIA_BACKEND", QByteArrayLiteral("ffmpeg"));

    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return QApplication::exec();
}
