// Cabin in the system's rig (ivx-hmi tests/node-plugin): its process, IVI Core's view of it and signals of a simulated vehicle behind
// the real Databroker. That vehicle moves nothing: how a window, a door or a seat moves is tested in the plugin's own repository.
#include "Rig.h"

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    Rig rig(argc, argv);
    auto& cabin = rig.plugin("cabin-management");
    const QByteArray base = "signal Vehicle.Cabin.Door.Row1.DriverSide.Window.Position whole 60\nsignal Vehicle.Cabin.Sunroof.Position signed -100\n"
                            "signal Vehicle.Cabin.Seat.Row1.DriverSide.Position whole 130\nsignal Vehicle.Cabin.Seat.Row1.DriverSide.HeatingCooling signed -50\n"
                            "signal Vehicle.Cabin.Door.Row2.PassengerSide.IsOpen is true\nsignal Vehicle.Body.Trunk.Rear.IsLocked is true\n";
    CHECK(rig.vehicle(base) && rig.start() && rig.show(cabin, "card"));
    auto& core = rig.core;
    const auto of = [&](const char* part) { return core->see("cabin-management")["state"].toObject()[part].toObject(); };
    CHECK(Rig::wait([&] { return of("car")["leftWindow"] == 60 && of("car")["sunroof"] == -100 && of("body")["rearRightDoor"] == true; }, 10000));
    CHECK(qAbs(of("driver")["slide"].toDouble() - 50) < 1 && of("driver")["heatingCooling"] == -50 && of("body")["trunkLocked"] == true);
    CHECK(!of("car").contains("rightWindow") && !of("body").contains("hood") && !of("passenger").contains("slide"));
    CHECK(core->ask("grab cabin-management card") == "ok");
    std::puts("PASS CB-01 what the vehicle reports is there, and nothing that it does not report");

    CHECK(rig.show(cabin, "full") && core->ask("grab cabin-management full") == "ok");
    CHECK(rig.vehicle(QByteArray(base).replace("whole 60", "whole 0").replace("whole 130", "whole 52")));
    CHECK(Rig::wait([&] { return of("car")["leftWindow"] == 0 && qAbs(of("driver")["slide"].toDouble() - 80) < 1; }, 5000));
    std::puts("PASS CB-02 what moves in the car moves here");

    const auto move = [&](const char* what) { return core->ask(QString("call cabin-management move ") + what); };
    CHECK(move(R"({"part":8,"to":100})") == R"({"done":false})" && move(R"({"part":77,"to":1})") == R"({"done":false})" && move(R"({"part":9,"to":100})") == R"({"done":false})");
    CHECK(core->see("cabin-management")["state"].toObject()["motion"].toInt(-1) == 0);      // no State Management runs here: not known, so no door
    CHECK(move(R"({"part":7,"to":0})") == R"({"done":false})" && move(R"({"part":10,"to":0})") == R"({"done":false})");
    const auto said = move(R"({"part":1,"to":30})");        // nobody in this vehicle moves a window: no at once, or refused
    CHECK(said == R"({"done":false})" || Rig::wait([&] { return of("requests")["0.1"].toObject()["phase"] == 2; }, 5000));
    CHECK(of("car")["leftWindow"] == 0);
    std::puts("PASS CB-03 what is not known, is locked, or nobody carries out is not done, and not said to be");
    return 0;
}
