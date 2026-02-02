#pragma once

#include <QImage>
#include <QString>
#include <QStringList>
#include "RemoteInferenceClient.h"

/**
 * Upgrade.md B-1: UI에서 전달한 요청 파라미터를 RemoteInferenceClient::RequestOptions로 조립.
 * MainWindow는 파라미터만 전달하고, 조립 로직은 여기서만 수행.
 */
class InferenceRequestBuilder {
public:
    /// UI에서 수집한 요청 파라미터 (Panel/상태에서 읽은 값만 전달)
    struct RequestParams {
        QImage frame;
        int frameId = 0;
        int resizeIndex = 0;   // 0=원본, 1=640, 2=960, 3=1280
        int jpegQuality = 80;
        QString model;
        QString device;
        QString sourceType;   // "local" | "remote"
        QString sendMode;     // "current" | "stream"
        double confThres = 0.25;
        int maxDet = 100;
        QStringList classFilter;  // 비어 있으면 전체, 서버로 class_filter 로 전달
    };

    /// RequestParams → RequestOptions 변환 (resizeIndex → resizeWidth 매핑 등)
    static RemoteInferenceClient::RequestOptions build(const RequestParams& params);
};
