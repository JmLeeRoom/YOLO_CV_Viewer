#pragma once

#include <QObject>
#include <QImage>
#include <QString>
#include <QVector>
#include "../common/Types.h"

/**
 * 로컬 추론 엔진 추상 인터페이스 (AI.md Phase 2).
 * 이미지 입력 → BoundingBox 목록(정규화 좌표) 비동기 반환.
 * 구현체: LocalInferenceOnnx (ONNX Runtime, Tiny 모델).
 */
class LocalInferenceEngine : public QObject {
    Q_OBJECT
public:
    explicit LocalInferenceEngine(QObject* parent = nullptr) : QObject(parent) {}

    /// 모델 로드. modelPathOrId: "Tiny" 또는 .onnx 파일 경로.
    virtual bool loadModel(const QString& modelPathOrId) = 0;
    virtual bool isLoaded() const = 0;

    /// 비동기 추론 시작. 완료 시 inferenceFinished(boxes) 또는 inferenceError(message) 발생.
    virtual void inferAsync(const QImage& image) = 0;

signals:
    void inferenceFinished(const QVector<AIViewer::BoundingBox>& boxes);
    void inferenceError(const QString& message);
};
