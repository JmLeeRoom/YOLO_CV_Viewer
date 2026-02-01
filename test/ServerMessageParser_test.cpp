#include "../core/ServerMessageParser.h"

#include <QtTest/QtTest>

class ServerMessageParserTest : public QObject {
    Q_OBJECT
private slots:
    void parseEmptyReturnsMonostate();
    void parseInvalidJsonReturnsMonostate();
    void parseCapabilities();
    void parseResult();
    void parseProgress();
    void parseStats();
    void parseError();
    void parseUnknownTypeReturnsMonostate();
};

void ServerMessageParserTest::parseEmptyReturnsMonostate() {
    auto msg = ServerMessageParser::parse(QString());
    QVERIFY(std::holds_alternative<std::monostate>(msg));
}

void ServerMessageParserTest::parseInvalidJsonReturnsMonostate() {
    auto msg = ServerMessageParser::parse(QStringLiteral("{ invalid }"));
    QVERIFY(std::holds_alternative<std::monostate>(msg));
}

void ServerMessageParserTest::parseCapabilities() {
    auto msg = ServerMessageParser::parse(
        QStringLiteral(R"({"type":"capabilities","models":["yolo8n","yolo8s"],"devices":["cpu","cuda"]})"));
    QVERIFY(std::holds_alternative<ServerMessageParser::ParsedCapabilities>(msg));
    const auto& cap = std::get<ServerMessageParser::ParsedCapabilities>(msg);
    QCOMPARE(cap.models.size(), 2);
    QCOMPARE(cap.models[0], QStringLiteral("yolo8n"));
    QCOMPARE(cap.models[1], QStringLiteral("yolo8s"));
    QCOMPARE(cap.devices.size(), 2);
    QCOMPARE(cap.devices[0], QStringLiteral("cpu"));
    QCOMPARE(cap.devices[1], QStringLiteral("cuda"));
}

void ServerMessageParserTest::parseResult() {
    auto msg = ServerMessageParser::parse(
        QStringLiteral(R"({
            "type":"result",
            "frame_id":42,
            "detections":[
                {"bbox":[0.5,0.5,0.2,0.3],"class_name":"person","conf":0.95,"track_id":-1}
            ],
            "latency_ms":50,
            "queue_depth":0,
            "dropped_frames":0
        })"));
    QVERIFY(std::holds_alternative<ServerMessageParser::ParsedResult>(msg));
    const auto& res = std::get<ServerMessageParser::ParsedResult>(msg);
    QCOMPARE(res.frameId, 42);
    QCOMPARE(res.detections.size(), 1);
    QCOMPARE(res.detections[0].className, QStringLiteral("person"));
    QCOMPARE(res.detections[0].score, 0.95);
    QCOMPARE(res.latencyMs, 50);
    QCOMPARE(res.queueDepth, 0);
    QCOMPARE(res.droppedFrames, 0);
}

void ServerMessageParserTest::parseProgress() {
    auto msg = ServerMessageParser::parse(
        QStringLiteral(R"({"type":"progress","pending":2,"queue_depth":1})"));
    QVERIFY(std::holds_alternative<ServerMessageParser::ParsedProgress>(msg));
    const auto& prog = std::get<ServerMessageParser::ParsedProgress>(msg);
    QCOMPARE(prog.pending, 2);
    QCOMPARE(prog.queueDepth, 1);
}

void ServerMessageParserTest::parseStats() {
    auto msg = ServerMessageParser::parse(
        QStringLiteral(R"({
            "type":"stats",
            "rtt_ms":10,
            "receive_fps":15.5,
            "latency_ms":60,
            "dropped_frames":1,
            "server_queue_depth":2
        })"));
    QVERIFY(std::holds_alternative<ServerMessageParser::ParsedStats>(msg));
    const auto& st = std::get<ServerMessageParser::ParsedStats>(msg);
    QCOMPARE(st.rttMs, 10);
    QCOMPARE(st.receiveFps, 15.5);
    QCOMPARE(st.latencyMs, 60);
    QCOMPARE(st.droppedFrames, 1);
    QCOMPARE(st.serverQueueDepth, 2);
}

void ServerMessageParserTest::parseError() {
    auto msg = ServerMessageParser::parse(
        QStringLiteral(R"({"type":"error","code":"ERR_MODEL","message":"Model not found","frame_id":10})"));
    QVERIFY(std::holds_alternative<ServerMessageParser::ParsedError>(msg));
    const auto& err = std::get<ServerMessageParser::ParsedError>(msg);
    QCOMPARE(err.code, QStringLiteral("ERR_MODEL"));
    QCOMPARE(err.message, QStringLiteral("Model not found"));
    QCOMPARE(err.frameId, 10);
}

void ServerMessageParserTest::parseUnknownTypeReturnsMonostate() {
    auto msg = ServerMessageParser::parse(
        QStringLiteral(R"({"type":"pong","ts":12345})"));
    QVERIFY(std::holds_alternative<std::monostate>(msg));
}

QTEST_MAIN(ServerMessageParserTest)
