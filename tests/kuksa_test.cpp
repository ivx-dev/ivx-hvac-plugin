// Both presenters through the real Databroker, with the simulated car behind it:  kuksa_test PROGRAM
#include "kuksa.h"
#include "kuksa_car.h"
#include "stand_in.h"

#include <QElapsedTimer>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <cmath>
#include <cstdio>

static int failures = 0;
#define CHECK(what) do { if (!(what)) ++failures, std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what); } while (0)
template <class F> static bool within(int ms, F f) {
    for (QElapsedTimer t = [] { QElapsedTimer t; t.start(); return t; }(); t.elapsed() < ms; QCoreApplication::processEvents(QEventLoop::AllEvents, 10)) if (f()) return true;
    return f();
}
#define SOON(what) CHECK(within(8000, [&] { return what; }))

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    QTemporaryDir folder;
    const QString store = folder.filePath("climate");
    const auto run = [&](auto test) {
        QQmlEngine engine;
        auto& car = *engine.singletonInstance<Car*>("ClimateHost", "Car");
        vehicle::KuksaCar kuksa(car.car(), argv[1]);
        car.drive(&engine, vehicle::kuksa({kuksa.address(), {}, {}, {}, kuksa.token()}), store);
        test(engine, car, kuksa, *engine.singletonInstance<Presenter*>("Climate", "Presenter"), *engine.singletonInstance<CabinReport*>("CabinScene", "CabinReport"));
    };
    run([&](QQmlEngine& engine, Car& car, vehicle::KuksaCar& kuksa, Presenter& p, CabinReport& report) {
        CHECK(p.left()->temperatureIs == Presenter::NotKnown && !p.notice().isEmpty());
        SOON(p.left()->temperatureIs == Presenter::Reported && p.power() && p.left()->fan == 3 && p.cooling());
        SOON(p.recirculationIs() == Presenter::Reported && p.right()->airIs == Presenter::Reported);
        // asked, on its way, done
        p.stepTemperature(p.left(), 1);
        CHECK(p.left()->temperature == 22.5 && p.left()->temperatureIs == Presenter::OnItsWay);
        SOON(p.left()->temperatureIs == Presenter::Reported);
        CHECK(p.left()->temperature == 22.5 && car.says("Station.Row1.Driver.Temperature") == 22.5);
        // every kind of signal arrives as what it was
        p.setAir(p.right(), 7); SOON(car.says("Station.Row1.Passenger.AirDistribution") == 6);
        p.toggleMaxDefrost();
        SOON(car.says("IsFrontDefrosterActive") == 1 && car.says("Station.Row1.Driver.FanSpeed") == 100 && car.says("Station.Row1.Driver.AirDistribution") == 3);
        SOON(p.left()->fanIs == Presenter::Reported && p.notice().isEmpty());
        p.toggleMaxDefrost(); SOON(car.says("IsFrontDefrosterActive") == 0 && car.says("Station.Row1.Driver.FanSpeed") == 43 && p.left()->fanIs == Presenter::Reported);
        // a hand in the car
        p.toggleMaxCooling(); SOON(p.left()->temperature == 16 && p.left()->temperatureIs == Presenter::Reported && p.recirculationIs() == Presenter::Reported && p.left()->airIs == Presenter::Reported);
        CHECK(p.maxCooling());
        car.turn("Station.Row1.Driver.Temperature", 20); SOON(!p.maxCooling() && p.left()->temperature == 20 && p.left()->fan == 3);
        SOON(p.left()->fanIs == Presenter::Reported && p.recirculationIs() == Presenter::Reported);
        // refused: nobody provides
        car.setWays(Car::Refuses); within(500, [] { return false; });
        p.stepTemperature(p.left(), 1); SOON(p.notice().contains("refused")); CHECK(p.left()->temperature == 20);
        car.setWays(Car::Obeys); within(500, [] { return false; });
        // the cabin
        QObject* scene = nullptr;
        QQmlComponent live(&engine); live.setData("import CabinScene\nLiveCar {}", {});
        scene = live.create(); CHECK(scene);
        report.setCar(scene);
        SOON(scene->property("leftWindow").toDouble() == 0);
        car.set("leftWindow", 50); SOON(std::abs(scene->property("leftWindow").toDouble() - 50) < 1);
        car.set("wiping", true); SOON(scene->property("wiping").toBool());
        car.set("sunroof", -100); SOON(std::abs(scene->property("sunroof").toDouble() + 100) < 1);
        car.set("ambient", "#3366ff"); SOON(scene->property("ambient").toString() == "#3366ff");
        car.set("leftWindow", qQNaN()); SOON(std::isnan(scene->property("leftWindow").toDouble()));
        CHECK(scene->property("unknown").toStringList().contains("leftWindow"));
        // the Databroker hangs, and goes on
        kuksa.hang(true); SOON(p.powerIs() == Presenter::NotKnown && scene->property("unknown").toStringList().contains("wiping"));
        CHECK(p.left()->temperature == 20);
        kuksa.hang(false); SOON(p.left()->temperatureIs == Presenter::Reported && p.left()->temperature == 20 && p.power());
        p.toggleSync(); SOON(p.right()->temperature == 20 && p.right()->temperatureIs == Presenter::Reported);
        report.setCar(nullptr);
        delete scene;
    });
    run([&](QQmlEngine&, Car& car, vehicle::KuksaCar&, Presenter& p, CabinReport&) {    // the store: the car stands as it did, and so do we
        CHECK(p.sync());
        for (const char* who : {"Driver", "Passenger"}) car.turn(QStringLiteral("Station.Row1.%1.Temperature").arg(who), 20), car.turn(QStringLiteral("Station.Row1.%1.AirDistribution").arg(who), 0);
        SOON(p.left()->temperatureIs == Presenter::Reported);
    });
    std::printf("%s, %d failures\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}
