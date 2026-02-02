#include "InferenceRequestBuilder.h"

namespace {
const int ResizeWidths[] = {0, 640, 960, 1280};
}

RemoteInferenceClient::RequestOptions InferenceRequestBuilder::build(const RequestParams& params) {
    RemoteInferenceClient::RequestOptions opts;
    opts.frame = params.frame;
    opts.frameId = params.frameId;
    opts.resizeWidth = (params.resizeIndex > 0 && params.resizeIndex <= 3) ? ResizeWidths[params.resizeIndex] : 0;
    opts.jpegQuality = params.jpegQuality;
    opts.model = params.model;
    opts.device = params.device;
    opts.sourceType = params.sourceType;
    opts.sendMode = params.sendMode;
    opts.confThres = params.confThres;
    opts.maxDet = params.maxDet;
    opts.classFilter = params.classFilter;
    return opts;
}
