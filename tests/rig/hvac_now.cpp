// ivx-hvac-now against Climate's own process in the system's rig, with the played car behind the real Databroker: it prints what
// the car reports, leaves out what it does not say, and follows a request. scripts/in-hmi makes //tests/node-plugin:hvac_now_test of it.
#include "Rig.h"

#include <QJsonArray>
#include <QJsonDocument>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QString reader = QFileInfo(argv[argc - 1]).canonicalFilePath();     // the last: the reader; before it the rig's own
    int rigs = argc - 1;
    const auto now = [&](int* code = nullptr) {
        const auto [exit, out] = Rig::run(reader, {});
        if (code) *code = exit;
        return QJsonDocument::fromJson(out.toUtf8()).object();
    };
    int code = 0;
    CHECK(now(&code).isEmpty() && code == 3);
    std::puts("PASS NOW-01 no Climate: it says so and prints nothing");

    Rig rig(rigs, argv);
    const QByteArray air = "signal Vehicle.Cabin.HVAC.Station.Row1.Driver.AirDistribution word MIDDLE\nsignal Vehicle.Cabin.HVAC.IsRecirculationActive is false\n";
    CHECK(rig.vehicle("air cabin 21 - -\nair driver - 21 43\nair passenger - 20 -\nair rear - 22 -\n" + air) && rig.start());
    const auto zone = [&](const QJsonObject& all, const char* name) {
        for (const auto& one : all["zones"].toArray()) if (one.toObject()["name"] == name) return one.toObject();
        return QJsonObject();
    };
    QJsonObject state;
    CHECK(Rig::wait([&] { state = now(&code); return code == 0 && zone(state, "driver")["fan_percent"] == 43; }, 15000));
    qInfo().noquote() << QJsonDocument(state).toJson(QJsonDocument::Compact);
    const auto driver = zone(state, "driver"), passenger = zone(state, "passenger"), cabin = zone(state, "cabin");
    CHECK(state["stand_in"] == true && state.contains("revision") && state["zones"].toArray().size() == 4);
    CHECK(cabin["celsius"] == 21 && cabin["recirculation"] == false && cabin["set_reach"] == "FIXED" && !cabin.contains("fan_percent"));
    CHECK(driver["set_celsius"] == 21 && driver["air_flow"] == "TO_FACE" && driver["set_reach"] == "BETWEEN" && !driver.contains("celsius"));
    CHECK(passenger["set_celsius"] == 20 && !passenger.contains("fan_percent") && !passenger.contains("air_flow") && !passenger.contains("celsius"));
    std::puts("PASS NOW-02 what the car reports, typed, and what it does not say is not there");

    CHECK(rig.show(rig.plugin("hvac"), "full"));
    const auto hand = rig.core->ask(R"(call hvac hand {"key":1,"value":23.5,"seat":1})");
    CHECK(hand == R"({"done":true})");
    CHECK(Rig::wait([&] { const auto d = zone(now(), "driver"); return d["set_celsius"] == 23.5 && d["set_phase"] == "CONFIRMED"; }, 10000));
    std::puts("PASS NOW-03 a request, done when the car reports it");
    return 0;
}
