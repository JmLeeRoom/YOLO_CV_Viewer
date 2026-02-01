#include "ServerMessageParser.h"
#include "ProtocolConstants.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace {

using namespace ProtocolConstants;

ServerMessageParser::ParsedMessage parseOne(const QJsonObject& obj) {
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
            double cx = bbox.at(0).toDouble();
            double cy = bbox.at(1).toDouble();
            double w = bbox.at(2).toDouble();
            double h = bbox.at(3).toDouble();
            double x = cx - w / 2.0;
            double y = cy - h / 2.0;
            res.detections.append({
                QRectF(x, y, w, h),
                d.value(ClassName).toString(),
                d.value(Conf).toDouble(0.0),
                d.value(TrackId).toInt(-1),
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
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return std::monostate{};
    return parseOne(doc.object());
}
