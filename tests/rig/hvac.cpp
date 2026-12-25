// Climate in the system's rig (ivx-hmi tests/node-plugin): its process, IVI Core's view of it and a simulated vehicle behind the real
// Databroker. That vehicle carries out both temperatures and the driver's fan; the rules are tested in the plugin's own repository.
#include "Rig.h"
#include <QImage>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (qEnvironmentVariableIsEmpty("IVX_CABIN_PICTURE")) {      // a car's own cabin, for CL-07
        const auto folder = qEnvironmentVariable("TEST_TMPDIR") + "/cabin";
        QImage one(8, 3, QImage::Format_RGB32);
        one.fill(Qt::darkGray);
        Rig::need(QDir().mkpath(folder) && one.save(folder + "/cabin.png"));
        qputenv("IVX_CABIN_PICTURE", folder.toUtf8());
    }
    Rig rig(argc, argv);
    auto& hvac = rig.plugin("hvac");
    const QByteArray air = "signal Vehicle.Cabin.HVAC.Station.Row1.Driver.AirDistribution word MIDDLE\nsignal Vehicle.Cabin.HVAC.IsAirConditioningActive is true\n";
    CHECK(rig.vehicle("air cabin 21 - -\nair driver - 21 43\nair passenger - 20 -\nair rear - 22 -\n" + air) && rig.start() && rig.show(hvac, "card"));
    auto& core = rig.core;
    const auto state = [&] { return core->see("hvac")["state"].toObject(); };
    const auto driver = [&](const char* key) { return state()["driver"].toObject().value(key); };
    const auto becomes = [&](const char* key, double is, int how, int ms = 8000) {      // how: Presenter.Is
        const bool ok = Rig::wait([&] { return driver(key).toDouble(-1) == is && driver((QByteArray(key) + "Is").constData()).toInt(-1) == how; }, ms);
        if (!ok) qCritical() << key << is << how << "but" << state();
        return ok;
    };
    const auto hand = [&](int key, double value, int seat) {
        return core->ask(QString("call hvac hand {\"key\":%1,\"value\":%2,\"seat\":%3}").arg(key).arg(value).arg(seat));
    };
    CHECK(becomes("temperature", 21, 0) && becomes("fan", 3, 0) && state()["standIn"] == true && state()["power"] == true);
    CHECK(state()["passenger"].toObject()["temperature"] == 20 && state()["passenger"].toObject()["fanIs"] == 2);       // it does not say
    CHECK(core->ask("grab hvac card") == "ok");
    std::puts("PASS CL-01 what the vehicle reports is in the card, and what it does not say is not known");

    CHECK(rig.show(hvac, "full") && hand(1, 23.5, 1) == R"({"done":true})" && driver("temperature") == 23.5 && driver("temperatureIs") == 1);
    CHECK(becomes("temperature", 23.5, 0) && state()["passenger"].toObject()["temperature"] == 20);
    CHECK(hand(3, 5, 1) == R"({"done":true})" && becomes("fan", 5, 0) && core->ask("grab hvac full") == "ok");
    CHECK(hand(99, 0, 0) == R"({"done":false})" && hand(1, 23.5, 7) == R"({"done":false})" && core->ask("call hvac set {}") == R"({"done":false})");
    std::puts("PASS CL-02 asked, on its way, done when the vehicle reports it; what is no request is none");

    CHECK(state()["picture"].toString() == QUrl::fromLocalFile(qEnvironmentVariable("IVX_CABIN_PICTURE")).toString());
    std::puts("PASS CL-07 the image's own picture of the cabin is found");

    CHECK(rig.vehicle("air driver - 19 100\nair passenger - 20 -\n" + air) && becomes("temperature", 19, 0) && becomes("fan", 7, 0));
    std::puts("PASS CL-03 a hand on the car's own controls counts");

    CHECK(rig.kill(hvac) && becomes("temperature", 19, 0) && QFile::exists(rig.root + "/state/hvac/climate"));
    std::puts("PASS CL-04 its process is killed: the next one has what was set");

    CHECK(rig.vehicle("air driver - 19 100\ngateway silent\n" + air));
    QTest::qWait(500);
    CHECK(hand(1, 25, 1) == R"({"done":true})" && Rig::wait([&] { return state()["notice"].toInt() == 3; }, 8000) && driver("temperature") == 19);
    std::puts("PASS CL-05 the vehicle does nothing: it is said, and the old number is there again");

    const int databroker = rig.databrokerPid();
    CHECK(databroker && ::kill(databroker, SIGSTOP) == 0 && Rig::wait([&] { return driver("temperatureIs") == 2 && state()["notice"].toInt() == 1; }, 12000));
    CHECK(::kill(databroker, SIGKILL) == 0 && Rig::wait([&] { return driver("temperatureIs") == 0; }, 25000));
    std::puts("PASS CL-06 the Databroker hangs: nothing is known; and with the next one again");
    return 0;
}
