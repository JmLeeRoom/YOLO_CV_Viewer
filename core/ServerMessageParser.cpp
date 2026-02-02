#include "ServerMessageParser.h"
#include "ProtocolConstants.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace {

using namespace ProtocolConstants;

/// C-ISSUE-2: 서버 스키마 변형 — 점수 키 우선순위 conf > score > confidence > prob
static double readScore(const QJsonObject& d) {
    if (d.contains(Conf)) return d.value(Conf).toDouble(0.0);
    if (d.contains(Score)) return d.value(Score).toDouble(0.0);
    if (d.contains(Confidence)) return d.value(Confidence).toDouble(0.0);
    if (d.contains(Prob)) return d.value(Prob).toDouble(0.0);
    return 0.0;
}

/// C-ISSUE-2: 클래스명 키 우선순위 class_name > class (class_id는 숫자만 오면 문자열로 변환)
static QString readClassName(const QJsonObject& d) {
    if (d.contains(ClassName)) return d.value(ClassName).toString();
    if (d.contains(Class)) return d.value(Class).toString();
    if (d.contains(QStringLiteral("class_id"))) return QString::number(d.value(QStringLiteral("class_id")).toInt());
    return QString();
}

ServerMessageParser::ParsedMessage parseOne(const QJsonObject& obj, const ServerMessageParser::ParseOptions& opts) {
    QString type = obj.value(Type).toString();

    if (type == Capabilities) {
        ServerMessageParser::ParsedCapabilities cap;
        for (const QJsonValue& v : obj.value(Models).toArray())
            cap.models.append(v.toString());
        for (const QJsonValue& v : obj.value(Devices).toArray())
            cap.devices.append(v.toString());
        return cap;
    }

    if (type == Result) {
        ServerMessageParser::ParsedResult res;
        res.frameId = obj.value(FrameId).toInt(0);
        res.latencyMs = obj.value(LatencyMs).toInt(0);
        res.queueDepth = obj.value(QueueDepth).toInt(0);
        res.droppedFrames = obj.value(DroppedFrames).toInt(0);
        QJsonArray detArr = obj.value(Detections).toArray();
        for (const QJsonValue& v : detArr) {
            QJsonObject d = v.toObject();
            QJsonArray bbox = d.value(Bbox).toArray();
            if (bbox.size() != 4)
                continue;
            double x, y, w, h;
            if (opts.bboxFormat == ServerMessageParser::BboxFormat::XyxyNormalized) {
                double x1 = bbox.at(0).toDouble();
                double y1 = bbox.at(1).toDouble();
                double x2 = bbox.at(2).toDouble();
                double y2 = bbox.at(3).toDouble();
                x = x1;
                y = y1;
                w = x2 - x1;
                h = y2 - y1;
            } else {
                double cx = bbox.at(0).toDouble();
                double cy = bbox.at(1).toDouble();
                w = bbox.at(2).toDouble();
                h = bbox.at(3).toDouble();
                x = cx - w / 2.0;
                y = cy - h / 2.0;
            }
            int trackId = d.value(TrackId).toInt(-1);
            res.detections.append({
                QRectF(x, y, w, h),
                readClassName(d),
                readScore(d),
                trackId,
                QColor(),
                false
            });
        }
        return res;
    }

    if (type == Progress) {
        ServerMessageParser::ParsedProgress prog;
        prog.pending = obj.value(Pending).toInt(0);
        prog.queueDepth = obj.value(QueueDepth).toInt(0);
        return prog;
    }

    if (type == Stats) {
        ServerMessageParser::ParsedStats st;
        st.rttMs = static_cast<int>(obj.value(RttMs).toDouble(0.0));
        st.receiveFps = obj.value(ReceiveFps).toDouble(0.0);
        st.latencyMs = obj.value(LatencyMs).toInt(0);
        st.droppedFrames = obj.value(DroppedFrames).toInt(0);
        st.serverQueueDepth = obj.value(ServerQueueDepth).toInt(0);
        return st;
    }

    if (type == Error) {
        ServerMessageParser::ParsedError err;
        err.code = obj.value(Code).toString();
        err.message = obj.value(Message).toString();
        err.frameId = obj.value(FrameId).toInt(-1);
        return err;
    }

    return std::monostate{};
}

} // namespace

ServerMessageParser::ParsedMessage ServerMessageParser::parse(const QString& text) {
    return parse(text, ParseOptions());
}

ServerMessageParser::ParsedMessage ServerMessageParser::parse(const QString& text, const ParseOptions& opts) {
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return std::monostate{};
    return parseOne(doc.object(), opts);
}
