// Cabin with Nina, all real but her language model and the car (scripts/with-nina cabin_management): she opens and closes a window,
// the roof and the trunk, and what became of it is what the car reports. The file $TEST_TMPDIR/stand has "STAND_TEST SM VEHICLE-STANDIN"
// (//vehicle:stand_test, with State Management itself; scripts/cabin-with-nina writes it): without it nobody says that the car is parked,
// so nothing can be opened, and that half is not run.
#include "Rig.h"

#include <QElapsedTimer>

#include <algorithm>
#include <map>
#include <vector>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    Rig rig(argc, argv);
    CHECK(rig.withNina());
    auto& cabin = rig.plugin("cabin-management");
    const QByteArray left = "Vehicle.Cabin.Door.Row1.DriverSide.Window.", right = "Vehicle.Cabin.Door.Row1.PassengerSide.Window.", roof = "Vehicle.Cabin.Sunroof.";
    const QByteArray rearLeft = "Vehicle.Cabin.Door.Row2.DriverSide.Window.", rearRight = "Vehicle.Cabin.Door.Row2.PassengerSide.Window.";
    std::map<QByteArray, int> at{{left, 60}, {right, 0}, {roof, 0}, {rearLeft, 0}, {rearRight, 30}};
    const QByteArray trunk = "Vehicle.Body.Trunk.Rear.";
    bool open = false, locked = false;      // the trunk
    const auto car = [&] {
        QByteArray lines = "takes " + trunk + "IsOpen\ntakes " + trunk + "Switch\n";
        lines += "signal " + trunk + "IsOpen is " + (open ? "true" : "false") + "\nsignal " + trunk + "IsLocked is " + (locked ? "true" : "false") + "\n";
        for (const auto& [path, place] : at) {
            lines += "takes " + path + "Switch\n";
            if (path != roof) lines += "takes " + path + "Position\n";
            lines += "signal " + path + "Position" + (place < -999 ? QByteArray() : (path == roof ? " signed " : " whole ") + QByteArray::number(place)) + "\n";      // no value: not known
        }
        return rig.vehicle(lines);
    };
    const auto carried = [&] {
        QFile file(rig.root + "/vehicle.carried");
        return file.open(QIODevice::ReadOnly) ? file.readAll().split('\n') : QByteArrayList();
    };
    // The car: it does what reaches it, in steps.
    const auto moves = [&](const QByteArray& path, const QByteArray& asked, int to) {
        return [&, path, asked, to, before = carried().size()] {
            if (!Rig::wait([&] { return carried().mid(std::max<qsizetype>(0, before - 1)).contains(path + asked); }, 8000)) return void(qCritical() << "the car was not asked for" << path + asked << carried());
            for (int i = 1; i <= 4; ++i) {
                at[path] += (to - at[path]) / (5 - i);
                car();
            }
        };
    };
    const auto reaches = [&](const QByteArray& asked, bool to) {        // the trunk: it is asked for, and done
        return [&, asked, to, before = carried().size()] {
            if (!Rig::wait([&] { return carried().mid(std::max<qsizetype>(0, before - 1)).contains(trunk + asked); }, 8000)) return void(qCritical() << "the car was not asked for" << trunk + asked << carried());
            open = to;
            car();
        };
    };
    CHECK(car() && rig.start() && rig.show(cabin, "full") && rig.attached(1));
    const auto now = [&](const char* line) { return rig.read(line, "cabin_now"); };
    const auto shown = [&](const char* part) -> QJsonValue { return rig.core->see("cabin-management")["state"].toObject()["car"].toObject().value(QLatin1String(part)); };
    CHECK(Rig::wait([&] { return shown("leftWindow") == 60; }));

    const auto all = now("are the windows closed");
    CHECK(all.contains("rear left window") && all.contains("rear right window") && all.contains("\"open_percent\":[30]"));
    CHECK(all.contains("driver's window") && all.contains("passenger's window") && all.contains("\"roof\"") && all.contains("\"open_percent\":[60]") && all.contains("\"stand_in\":true"));
    CHECK(all.contains("\"trunk\"") && all.contains("\"hood\"") && all.contains("driver's door") && all.contains("\"locked\":[false]"));
    std::puts("PASS CN-01 she reads how the windows, the roof, the doors, the trunk and the hood stand");

    auto [good, said] = rig.ask("close my window", "cabin_close", R"({"opening":"driver's window"})", "confirmed", "request", moves(left, "Switch ONE_SHOT_CLOSE", 0));
    CHECK(good && shown("leftWindow") == 0);
    for (const auto& line : carried()) CHECK(!line.startsWith(left + "Position"));
    std::tie(good, said) = rig.ask("close the rear right window", "cabin_close", R"({"opening":"rear right window"})", "confirmed", "request", moves(rearRight, "Switch ONE_SHOT_CLOSE", 0));
    CHECK(good && at[rearRight] == 0);
    for (const auto& line : carried()) CHECK(!line.startsWith(rearRight + "Position"));
    std::puts("PASS CN-02 a window is closed by the car's one-shot switch only, also while the car's state is not known");

    CHECK(Rig::wait([&] { return carried().contains(left + "Switch INACTIVE") && carried().contains(rearRight + "Switch INACTIVE"); }));     // it is let go when it is shut
    const auto asked = carried().size();
    std::tie(good, said) = rig.ask("close my window", "cabin_close", R"({"opening":"driver's window"})", "refused");
    CHECK(good && said.contains("closed already"));
    std::tie(good, said) = rig.ask("open my window", "cabin_open", R"({"opening":"driver's window"})", "refused");
    CHECK(good && said.contains("I can't tell whether the car is parked, so I left it as it is."));
    std::tie(good, said) = rig.ask("open the trunk", "cabin_open", R"({"opening":"trunk"})", "refused");
    CHECK(good && carried().size() == asked);       // her own rules know a door, and refuse it before the plugin's are asked
    std::tie(good, said) = rig.ask("open the door", "cabin_open", R"({"opening":"door"})", "refused");
    CHECK(good && said.contains("driver's door") && carried().size() == asked);
    CHECK(rig.noTool("unlock the doors", "cabin_unlock", "{}"));
    std::puts("PASS CN-03 closed already, the car's state not known, no such thing, no such tool: said so, and nothing reaches the car");

    at[right] = -1000;
    CHECK(car());
    CHECK(Rig::wait([&] { return shown("rightWindow").isUndefined(); }, 15000));
    std::tie(good, said) = rig.ask("close the other window", "cabin_close", R"({"opening":"passenger's window"})", "refused");
    CHECK(good && said.contains("The car does not say how it stands, so I left it."));
    std::puts("PASS CN-04 how it stands is not known: said so, and left");

    at[right] = 0, at[left] = 50;
    CHECK(car() && Rig::wait([&] { return shown("leftWindow") == 50 && shown("rightWindow") == 0; }));
    std::tie(good, said) = rig.ask("close my window", "cabin_close", R"({"opening":"driver's window"})", "unknown");
    CHECK(good && shown("leftWindow") == 50);
    std::puts("PASS CN-05 the car took it and nothing moves: not said to be done");

    // All windows are one call. The car shuts those of `these` that it is asked for; the others it must not be asked for.
    bool others = false;
    const auto shuts = [&](const std::vector<QByteArray>& these) {
        return [&, these, before = carried().size()] {
            const auto since = [&] { return carried().mid(std::max<qsizetype>(0, before - 1)); };
            for (const auto& path : these)
                if (!Rig::wait([&] { return since().contains(path + "Switch ONE_SHOT_CLOSE"); }, 8000)) return void(qCritical() << "the car was not asked for" << path << carried());
            for (int i = 1; i <= 4; ++i) {
                for (const auto& path : these) at[path] -= at[path] / (5 - i);
                car();
            }
            for (const auto& path : {left, right, rearLeft, rearRight})
                others |= since().contains(path + "Switch ONE_SHOT_CLOSE") != (std::find(these.begin(), these.end(), path) != these.end());
        };
    };
    const auto readable = [&](const QString& what) { return Rig::wait([&] { return rig.read("how do the windows stand", "cabin_now").contains(what); }, 15000); };
    at[left] = 60, at[right] = 0, at[rearLeft] = 40, at[rearRight] = 100;
    CHECK(car() && Rig::wait([&] { return shown("leftWindow") == 60 && shown("rightWindow") == 0; }) && readable("\"open_percent\":[40]"));
    std::tie(good, said) = rig.ask("close all the windows", "cabin_close", R"({"opening":"all windows"})", "confirmed", "request", shuts({left, rearLeft, rearRight}));
    CHECK(good && !others && shown("leftWindow") == 0 && at[rearLeft] == 0 && at[rearRight] == 0);
    std::tie(good, said) = rig.ask("close all the windows", "cabin_close", R"({"opening":"all windows"})", "refused");
    CHECK(good && said.contains("closed already"));
    std::tie(good, said) = rig.ask("open all the windows", "cabin_open", R"({"opening":"all windows"})", "refused");
    CHECK(good && said.contains("I can't tell whether the car is parked, so I left it as it is."));
    std::tie(good, said) = rig.ask("open all the doors", "cabin_open", R"({"opening":"all doors"})", "refused");
    CHECK(good);                                    // the same
    at[left] = 60, at[rearLeft] = 40, at[rearRight] = -1000;
    CHECK(car() && Rig::wait([&] { return shown("leftWindow") == 60; }) && readable("\"name\":\"rear right window\"}"));
    std::tie(good, said) = rig.ask("close all the windows", "cabin_close", R"({"opening":"all windows"})", "failed", "request", shuts({left, rearLeft}));
    CHECK(good && !others && shown("leftWindow") == 0 && at[rearLeft] == 0);
    at[left] = 60, at[right] = 50, at[rearLeft] = 40, at[rearRight] = 30;
    CHECK(car() && Rig::wait([&] { return shown("leftWindow") == 60 && shown("rightWindow") == 50; }) && readable("\"open_percent\":[30]"));
    std::tie(good, said) = rig.ask("close the front windows", "cabin_close", R"({"opening":"front windows"})", "confirmed", "request", shuts({left, right}));
    CHECK(good && !others && shown("leftWindow") == 0 && shown("rightWindow") == 0 && at[rearLeft] == 40);
    std::puts("PASS CN-08 all windows by one call: those that can close do, one that is closed is left, and with one that is not known it is not said to be done");
    at[left] = 50, at[rearLeft] = 0, at[rearRight] = 0;
    CHECK(car() && Rig::wait([&] { return shown("leftWindow") == 50; }));

    QFile parts(qEnvironmentVariable("TEST_TMPDIR") + "/stand");
    const auto stand = parts.open(QIODevice::ReadOnly) ? QString::fromUtf8(parts.readAll()).split(' ', Qt::SkipEmptyParts) : QStringList();
    if (stand.size() != 3) {
        std::puts("NOT RUN: opening, for want of State Management");
        return 0;
    }
    QDir(rig.root).mkpath("stand");
    Child state(stand[0], {stand[1], stand[2], "hold"}, {"LD_LIBRARY_PATH=", "TEST_TMPDIR=" + rig.root + "/stand"});
    CHECK(Rig::wait([&] { return rig.core->see("cabin-management")["state"].toObject()["motion"] == 1; }, 25000));
    std::tie(good, said) = rig.ask("open the roof", "cabin_open", R"({"opening":"roof"})", "confirmed", "request", moves(roof, "Switch ONE_SHOT_OPEN", 100));
    CHECK(good && shown("sunroof") == 100);
    std::tie(good, said) = rig.ask("open the other window", "cabin_open", R"({"opening":"passenger's window"})", "confirmed", "request", moves(right, "Position 100", 100));
    CHECK(good && shown("rightWindow") == 100 && shown("leftWindow") == 50);
    std::tie(good, said) = rig.ask("open my window to 70 percent", "cabin_open", R"({"opening":"driver's window","to_percent":70})", "confirmed", "request", moves(left, "Position 70", 70));
    CHECK(good && shown("leftWindow") == 70 && shown("rightWindow") == 100);
    std::tie(good, said) = rig.ask("open my window to 50 percent", "cabin_open", R"({"opening":"driver's window","to_percent":50})", "confirmed", "request", moves(left, "Switch ONE_SHOT_CLOSE", 50));
    CHECK(good && shown("leftWindow") == 50);       // as before: less open is by the switch
    std::tie(good, said) = rig.ask("open the trunk halfway", "cabin_open", R"({"opening":"trunk","to_percent":50})", "failed");
    CHECK(good);
    std::tie(good, said) = rig.ask("open the roof", "cabin_open", R"({"opening":"roof"})", "refused");
    CHECK(good && said.contains("open already"));
    std::tie(good, said) = rig.ask("close the roof", "cabin_close", R"({"opening":"roof"})", "confirmed", "request", moves(roof, "Switch ONE_SHOT_CLOSE", 0));
    CHECK(good && shown("sunroof") == 0 && shown("rightWindow") == 100);
    std::puts("PASS CN-06 parked, by State Management itself: the roof and a window open and close, and nothing else moves");

    const auto trunkIs = [&](const char* what, bool is) { return Rig::wait([&] { return rig.core->see("cabin-management")["state"].toObject()["body"].toObject()[QLatin1String(what)] == is; }); };
    std::tie(good, said) = rig.ask("open the trunk", "cabin_open", R"({"opening":"trunk"})", "confirmed", "request", reaches("IsOpen true", true));
    CHECK(good && trunkIs("trunk", true));
    std::tie(good, said) = rig.ask("close the trunk", "cabin_close", R"({"opening":"trunk"})", "confirmed", "request", reaches("Switch ONE_SHOT_CLOSE", false));
    CHECK(good && trunkIs("trunk", false) && !carried().contains(trunk + "IsOpen false"));
    locked = true;
    CHECK(car() && trunkIs("trunkLocked", true));
    CHECK(Rig::wait([&] { return carried().contains(trunk + "Switch INACTIVE"); }));
    const auto before = carried().size();
    std::tie(good, said) = rig.ask("open the trunk", "cabin_open", R"({"opening":"trunk"})", "refused");
    CHECK(good && said.contains("It is locked, so I left it.") && carried().size() == before);
    std::puts("PASS CN-07 parked: the trunk opens, and closes by the one-shot switch only; locked, it stays, and she says so");
    return 0;
}
