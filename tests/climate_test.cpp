// The climate as a service (plugins/hvac/core/climate.h), with the simulated car: what Nina asks for, and what is said of it.
// The state's rules are state_test's, the vehicle's session_test's.
#include "climate.h"
#include "signals.h"
#include "cabin.h"
#include "sim.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace std::chrono_literals;
using Answer = climate::Climate::Answer;

static int failures = 0;
#define CHECK(what) do { if (!(what)) ++failures, std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what); } while (0)

static const std::string Row1 = "Vehicle.Cabin.HVAC.Station.Row1.";

struct Bench {
    std::shared_ptr<vehicle::SimCar> car;
    climate::Climate::Time now = std::chrono::steady_clock::now();
    std::unique_ptr<climate::Climate> climate;
    std::string store;

    // `fixed`: signals that this car keeps itself, and lets nobody set
    explicit Bench(std::string file = {}, std::vector<std::string_view> fixed = {}) : store(std::move(file)) {
        auto rows = climate::rows();
        const auto more = vehicle::rowsOf(vehicle::carSignals());
        rows.insert(rows.end(), more.begin(), more.end());
        for (auto& row : rows) if (std::ranges::find(fixed, row.path) != fixed.end()) row.settable = false;
        car = std::make_shared<vehicle::SimCar>(rows);
        for (const char* who : {"Driver", "Passenger"}) hand(Row1 + who + ".Temperature", 22), hand(Row1 + who + ".FanSpeed", 43);
        hand("Vehicle.Cabin.HVAC.AmbientAirTemperature", 21.04f), hand("Vehicle.Cabin.HVAC.Station.Row2.Driver.Temperature", 23);
        begin();
    }
    void begin() {
        climate.reset();
        climate = std::make_unique<climate::Climate>([this](std::vector<vehicle::Row> rows) { return std::make_unique<vehicle::SimLink>(car, rows); }, store, false);
        pass(200);
    }
    void hand(const std::string& path, float value) { car->hand(path, value, true); }
    void pass(int ms) { for (; ms > 0; ms -= 100) now += 100ms, car->tick(std::max(now, std::chrono::steady_clock::now() + 1h)), climate->look(now); }
    system_hvac_HvacZone zone(const std::string& name) const {
        const auto state = climate->state();
        for (size_t i = 0; i < state.zones_count; ++i) if (state.zones[i].name == name) return state.zones[i];
        return {};
    }
    Answer key(system_hvac_HvacKey key, float value = 0, system_hvac_HvacSeat seat = system_hvac_HvacSeat_HvacSeat_HVAC_BOTH) { return climate->hand({key, value, seat}, now); }
    // How often the car was asked for `path` since its `from`th request.
    size_t asked(std::string_view path, size_t from = 0) const {
        const auto all = car->log();
        return size_t(std::count_if(all.begin() + std::ptrdiff_t(std::min(from, all.size())), all.end(), [&](const auto& one) { return one.first == path; }));
    }
};

static const std::string Compressor = "Vehicle.Cabin.HVAC.IsAirConditioningActive";

#define PHASE(x) system_hvac_HvacPhase_HvacPhase_HVAC_##x
#define REACH(x) system_hvac_HvacReach_HvacReach_HVAC_##x
#define NOTICE(x) system_hvac_HvacNotice_HvacNotice_HVAC_##x
#define KEY(x) system_hvac_HvacKey_HvacKey_HVAC_KEY_##x
#define FLOW(x) system_hvac_HvacAirFlow_HvacAirFlow_HVAC_##x

static void nina() {
    Bench b;
    auto& c = *b.climate;
    const auto state = c.state();
    CHECK(state.zones_count == 4 && state.stand_in);
    CHECK(b.zone("cabin").celsius_count == 1 && b.zone("cabin").celsius[0] == 21.f && b.zone("cabin").set_reach == REACH(FIXED));
    CHECK(b.zone("rear").set_celsius[0] == 23 && b.zone("rear").set_reach == REACH(FIXED) && !b.zone("rear").fan_percent_count);
    CHECK(b.zone("driver").set_celsius[0] == 22 && b.zone("driver").fan_percent[0] == 43 && b.zone("driver").set_reach == REACH(BETWEEN) && !b.zone("driver").celsius_count);

    // asked before it is answered, done when the vehicle reports it, of that zone and setting alone
    CHECK(c.set("driver", 23.5f, b.now) == Answer::Ok);
    CHECK(b.zone("driver").set_phase == PHASE(ASKED) && b.zone("driver").set_celsius[0] == 22);
    b.pass(600);
    CHECK(b.zone("driver").set_phase == PHASE(CONFIRMED) && b.zone("driver").set_celsius[0] == 23.5f && b.zone("driver").fan_phase == PHASE(NONE) && b.zone("passenger").set_phase == PHASE(NONE));
    // what is so already is done, too, whatever became of the request before
    CHECK(c.set("passenger", 22, b.now) == Answer::Ok && b.zone("passenger").set_phase == PHASE(CONFIRMED));
    CHECK(c.fan("driver", 45, b.now) == Answer::Ok && b.zone("driver").fan_phase == PHASE(CONFIRMED) && b.zone("driver").fan_percent[0] == 43);
    b.hand(Row1 + "Passenger.Temperature", 18); b.pass(200);
    CHECK(b.zone("passenger").set_phase == PHASE(OVERTAKEN) && b.zone("passenger").set_celsius[0] == 18);
    // the passenger's fan is hers to set as well; a fan at 0 is that station's alone
    CHECK(c.fan("passenger", 0, b.now) == Answer::Ok); b.pass(600);
    CHECK(b.zone("passenger").fan_percent[0] == 0 && b.zone("passenger").fan_reach == REACH(LOWEST) && b.zone("driver").fan_percent[0] == 43 && c.panel().power);
    CHECK(c.fan("driver", 0, b.now) == Answer::Ok); b.pass(600); CHECK(!c.panel().power);
    CHECK(c.fan("driver", 100, b.now) == Answer::Ok); b.pass(600);
    CHECK(c.panel().power && b.zone("driver").fan_percent[0] == 100 && b.zone("driver").fan_reach == REACH(HIGHEST));

    // a degree, from what is asked for already, and no further than its end
    CHECK(c.set("driver", 26.5f, b.now) == Answer::Ok && c.warmer("driver", b.now) == Answer::Ok && c.warmer("driver", b.now) == Answer::Ok); b.pass(600);
    CHECK(b.zone("driver").set_celsius[0] == 28 && b.zone("driver").set_reach == REACH(HIGHEST) && c.warmer("driver", b.now) == Answer::Invalid);
    CHECK(c.cooler("driver", b.now) == Answer::Ok); b.pass(600); CHECK(b.zone("driver").set_celsius[0] == 27);

    // what there is not, and what this car keeps itself: no, and nothing changes
    const auto before = c.panel();
    CHECK(c.set("boot", 20, b.now) == Answer::NoSuch && c.set("rear", 20, b.now) == Answer::Refused && c.warmer("cabin", b.now) == Answer::Refused && c.fan("rear", 20, b.now) == Answer::Refused);
    CHECK(c.set("driver", 15.9f, b.now) == Answer::Invalid && c.set("driver", 28.1f, b.now) == Answer::Invalid && c.set("driver", NAN, b.now) == Answer::Invalid && c.fan("driver", 101, b.now) == Answer::Invalid);
    CHECK(c.panel().driver.celsius == before.driver.celsius && c.panel().driver.celsius_is == before.driver.celsius_is);

    // refused, silent
    b.car->ways(vehicle::SimCar::Ways::Refuses);
    CHECK(c.set("driver", 20, b.now) == Answer::Ok); b.pass(200);
    CHECK(b.zone("driver").set_phase == PHASE(REFUSED) && b.zone("driver").set_celsius[0] == 27 && c.panel().notice == NOTICE(CAR_REFUSED) && c.panel().about == 1);
    b.car->ways(vehicle::SimCar::Ways::Silent);
    CHECK(c.fan("driver", 30, b.now) == Answer::Ok); b.pass(3300);
    CHECK(b.zone("driver").fan_phase == PHASE(NOT_SEEN) && c.panel().notice == NOTICE(NOT_DONE) && c.panel().about == 2);
    b.pass(4500); CHECK(c.panel().notice == NOTICE(NO_NOTICE));
    // away: no old number is there
    b.car->ways(vehicle::SimCar::Ways::Away); b.pass(200);
    CHECK(c.state().zones_count == 0 && c.set("driver", 20, b.now) == Answer::NoSuch && c.panel().notice == NOTICE(NO_ANSWER) && c.panel().power_is == system_hvac_HvacShown_HvacShown_HVAC_NOT_KNOWN);
    CHECK(b.key(KEY(POWER)) == Answer::Refused);
}

// What the screen sets, Nina sets as well: where the air goes, and the cabin's switches.
static void ninaAll() {
    using Switch = climate::Climate::Switch;
    const std::string Hvac = "Vehicle.Cabin.HVAC.";
    Bench b;
    auto& c = *b.climate;
    const auto cabin = [&] { return b.zone("cabin"); };
    const auto sent = [&] { return b.car->log().size(); };
    CHECK(b.zone("driver").air_flow == FLOW(TO_FACE) && b.zone("driver").air_flow_reach == REACH(BETWEEN) && b.zone("driver").air_flow_phase == PHASE(NONE));
    CHECK(cabin().air_flow == FLOW(FLOW_NOT_KNOWN) && cabin().air_flow_reach == REACH(FIXED) && b.zone("rear").recirculation_reach == REACH(FIXED));
    CHECK(cabin().recirculation_count == 1 && !cabin().recirculation[0] && cabin().recirculation_reach == REACH(LOWEST) && cabin().front_defroster_count == 1);
    CHECK(cabin().power_count == 1 && cabin().power[0] && cabin().automatic_count == 1 && !cabin().automatic[0] && !cabin().sync[0] && !cabin().max_defrost[0]);
    CHECK(cabin().modes_reach == REACH(BETWEEN) && !b.zone("driver").power_count && !b.zone("driver").recirculation_count && b.zone("driver").modes_reach == REACH(FIXED));

    // air flow: asked, done when the car reports it, so already, overtaken by a hand at the car
    CHECK(c.airFlow("driver", 3, b.now) == Answer::Ok && b.zone("driver").air_flow_phase == PHASE(ASKED) && b.zone("driver").air_flow == FLOW(TO_FACE));
    b.pass(600);
    CHECK(b.zone("driver").air_flow_phase == PHASE(CONFIRMED) && b.zone("driver").air_flow == FLOW(TO_FACE_AND_FLOOR) && b.zone("passenger").air_flow == FLOW(TO_FACE));
    auto before = sent();
    CHECK(c.airFlow("driver", 3, b.now) == Answer::Ok && b.zone("driver").air_flow_phase == PHASE(CONFIRMED) && sent() == before);
    b.hand(Row1 + "Driver.AirDistribution", 3); b.pass(200);        // "UP": to the windscreen
    CHECK(b.zone("driver").air_flow_phase == PHASE(OVERTAKEN) && b.zone("driver").air_flow == FLOW(TO_WINDSCREEN));
    CHECK(c.airFlow("driver", 0, b.now) == Answer::Invalid && c.airFlow("driver", 8, b.now) == Answer::Invalid);
    CHECK(c.airFlow("cabin", 1, b.now) == Answer::Refused && c.airFlow("boot", 1, b.now) == Answer::NoSuch);

    // the cabin's switches, each its own signal
    CHECK(c.turn(Switch::Recirculation, "cabin", true, b.now) == Answer::Ok && cabin().recirculation_phase == PHASE(ASKED) && !cabin().recirculation[0]);
    b.pass(600);
    CHECK(cabin().recirculation_phase == PHASE(CONFIRMED) && cabin().recirculation[0] && cabin().recirculation_reach == REACH(HIGHEST) && c.panel().recirculation);
    before = sent();
    CHECK(c.turn(Switch::Recirculation, "cabin", true, b.now) == Answer::Ok && cabin().recirculation_phase == PHASE(CONFIRMED) && sent() == before);
    b.hand(Hvac + "IsRecirculationActive", 0); b.pass(200);
    CHECK(cabin().recirculation_phase == PHASE(OVERTAKEN) && !cabin().recirculation[0] && !c.panel().recirculation);
    CHECK(c.turn(Switch::Recirculation, "driver", true, b.now) == Answer::Refused && c.turn(Switch::Recirculation, "boot", true, b.now) == Answer::NoSuch);
    CHECK(c.turn(Switch::FrontDefroster, "cabin", true, b.now) == Answer::Ok && cabin().front_defroster_phase == PHASE(ASKED)); b.pass(600);
    CHECK(cabin().front_defroster_phase == PHASE(CONFIRMED) && cabin().front_defroster[0]);
    CHECK(c.turn(Switch::FrontDefroster, "cabin", false, b.now) == Answer::Ok); b.pass(600);
    CHECK(cabin().front_defroster_phase == PHASE(CONFIRMED) && !cabin().front_defroster[0]);
    CHECK(c.turn(Switch::RearDefroster, "cabin", true, b.now) == Answer::Ok && cabin().rear_defroster_phase == PHASE(ASKED)); b.pass(600);
    CHECK(cabin().rear_defroster_phase == PHASE(CONFIRMED) && cabin().rear_defroster[0] && c.panel().rear_defroster);
    before = sent();
    CHECK(c.turn(Switch::RearDefroster, "cabin", true, b.now) == Answer::Ok && sent() == before && cabin().rear_defroster_phase == PHASE(CONFIRMED));

    // the layers: done when all they ask is reported
    CHECK(c.turn(Switch::Power, "cabin", false, b.now) == Answer::Ok && cabin().power_phase == PHASE(ASKED)); b.pass(600);
    CHECK(cabin().power_phase == PHASE(CONFIRMED) && !cabin().power[0] && !c.panel().power && b.zone("driver").fan_percent[0] == 0);
    before = sent();
    CHECK(c.turn(Switch::Power, "cabin", false, b.now) == Answer::Ok && cabin().power_phase == PHASE(CONFIRMED) && sent() == before);
    CHECK(c.turn(Switch::Recirculation, "cabin", true, b.now) == Answer::Refused && !c.panel().recirculation);     // off, nothing of the intake is asked
    CHECK(c.turn(Switch::Power, "cabin", true, b.now) == Answer::Ok && cabin().power_phase == PHASE(ASKED)); b.pass(600);
    CHECK(cabin().power_phase == PHASE(CONFIRMED) && cabin().power[0] && b.zone("driver").fan_percent[0] == 43);
    CHECK(c.set("passenger", 25, b.now) == Answer::Ok); b.pass(600);
    CHECK(c.turn(Switch::Sync, "cabin", true, b.now) == Answer::Ok && cabin().sync_phase == PHASE(ASKED) && cabin().sync[0]); b.pass(600);
    CHECK(cabin().sync_phase == PHASE(CONFIRMED) && b.zone("passenger").set_celsius[0] == b.zone("driver").set_celsius[0]);
    CHECK(c.turn(Switch::Sync, "cabin", false, b.now) == Answer::Ok && cabin().sync_phase == PHASE(CONFIRMED) && !cabin().sync[0]);    // nothing moves
    auto from = sent();
    CHECK(c.turn(Switch::MaxDefrost, "cabin", true, b.now) == Answer::Ok && cabin().max_defrost_phase == PHASE(ASKED)); b.pass(600);
    CHECK(cabin().max_defrost_phase == PHASE(CONFIRMED) && cabin().max_defrost[0] && b.zone("driver").air_flow == FLOW(TO_WINDSCREEN) && b.zone("driver").fan_percent[0] == 100);
    CHECK(c.turn(Switch::Recirculation, "cabin", true, b.now) == Answer::Refused && c.panel().notice == NOTICE(WOULD_FOG));
    CHECK(c.turn(Switch::MaxDefrost, "cabin", false, b.now) == Answer::Ok); b.pass(600);
    CHECK(cabin().max_defrost_phase == PHASE(CONFIRMED) && !cabin().max_defrost[0] && b.zone("driver").fan_percent[0] == 43);
    CHECK(b.asked(Compressor, from) == 0 && b.asked(Row1 + "Driver.FanSpeed", from) == 2 && b.asked("Vehicle.Cabin.HVAC.IsFrontDefrosterActive", from) == 2);
    CHECK(c.turn(Switch::Automatic, "cabin", true, b.now) == Answer::Ok && cabin().automatic[0]); b.pass(600);
    CHECK(cabin().automatic_phase == PHASE(CONFIRMED) && c.panel().automatic);
    before = sent();
    CHECK(c.turn(Switch::Automatic, "cabin", true, b.now) == Answer::Ok && sent() == before && cabin().automatic_phase == PHASE(CONFIRMED));
    CHECK(c.turn(Switch::Automatic, "cabin", false, b.now) == Answer::Ok && !cabin().automatic[0]);
    CHECK(c.turn(Switch::Power, "driver", false, b.now) == Answer::Refused && c.turn(Switch::Sync, "boot", true, b.now) == Answer::NoSuch);

    // the car refuses, or takes it and does nothing
    b.car->ways(vehicle::SimCar::Ways::Refuses);
    CHECK(c.turn(Switch::RearDefroster, "cabin", false, b.now) == Answer::Ok); b.pass(200);
    CHECK(cabin().rear_defroster_phase == PHASE(REFUSED) && cabin().rear_defroster[0]);
    CHECK(c.turn(Switch::Power, "cabin", false, b.now) == Answer::Ok); b.pass(200);
    CHECK(cabin().power_phase == PHASE(REFUSED) && cabin().power[0]);
    b.car->ways(vehicle::SimCar::Ways::Silent);
    CHECK(c.airFlow("passenger", 2, b.now) == Answer::Ok); b.pass(3300);
    CHECK(b.zone("passenger").air_flow_phase == PHASE(NOT_SEEN));
    b.car->ways(vehicle::SimCar::Ways::Obeys);
    // the car says nothing of it: not known, and not asked
    b.car->unknown(Hvac + "IsFrontDefrosterActive", true); b.pass(200);
    CHECK(!cabin().front_defroster_count && cabin().front_defroster_reach == REACH(REACH_UNKNOWN) && c.turn(Switch::FrontDefroster, "cabin", true, b.now) == Answer::Refused);
    // no air inside is known: automatic cannot begin
    b.car->unknown(Hvac + "AmbientAirTemperature", true); b.pass(31000);
    CHECK(!cabin().celsius_count && b.zone("cabin").name[0] && c.turn(Switch::Automatic, "cabin", true, b.now) == Answer::Refused && !cabin().automatic[0]);
    // away: nothing is there to be asked
    b.car->ways(vehicle::SimCar::Ways::Away); b.pass(200);
    CHECK(c.turn(Switch::Power, "cabin", true, b.now) == Answer::NoSuch && c.airFlow("driver", 1, b.now) == Answer::NoSuch);

    // what this car keeps itself is read and never asked
    Bench kept({}, {"Vehicle.Cabin.HVAC.IsRecirculationActive", "Vehicle.Cabin.HVAC.Station.Row1.Driver.FanSpeed", "Vehicle.Cabin.HVAC.Station.Row1.Driver.AirDistribution"});
    auto& k = *kept.climate;
    const auto keeps = kept.zone("cabin");
    CHECK(keeps.recirculation_count == 1 && keeps.recirculation_reach == REACH(FIXED) && keeps.modes_reach == REACH(FIXED) && kept.zone("driver").air_flow_reach == REACH(FIXED));
    before = kept.car->log().size();
    CHECK(k.turn(Switch::Recirculation, "cabin", true, kept.now) == Answer::Refused && k.turn(Switch::Power, "cabin", false, kept.now) == Answer::Refused);
    CHECK(k.turn(Switch::Sync, "cabin", true, kept.now) == Answer::Refused && k.airFlow("driver", 2, kept.now) == Answer::Refused && kept.car->log().size() == before);
    CHECK(k.airFlow("passenger", 2, kept.now) == Answer::Ok);
}

static void screen() {
    Bench b;
    auto& c = *b.climate;
    CHECK(c.panel().fan_steps == 7 && c.panel().lowest == 16 && c.panel().driver.fan == 3 && c.panel().driver.blows && c.panel().mode == system_hvac_HvacMode_HvacMode_HVAC_NO_MODE);
    CHECK(b.key(KEY(TEMPERATURE), 24.5f, system_hvac_HvacSeat_HvacSeat_HVAC_PASSENGER) == Answer::Ok && c.panel().passenger.celsius == 24.5f && c.panel().driver.celsius == 22);
    CHECK(c.panel().passenger.celsius_is == system_hvac_HvacShown_HvacShown_HVAC_ON_ITS_WAY); b.pass(600); CHECK(c.panel().passenger.celsius_is == system_hvac_HvacShown_HvacShown_HVAC_REPORTED);
    auto from = b.car->log().size();
    CHECK(b.key(KEY(MAX_DEFROST)) == Answer::Ok); b.pass(600); CHECK(c.panel().mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_DEFROST && c.panel().driver.air == 4 && c.panel().driver.fan == 7);
    CHECK(c.panel().notice == NOTICE(NO_NOTICE) && !c.panel().cooling);        // complete without the compressor
    CHECK(b.key(KEY(RECIRCULATION)) == Answer::Refused && c.panel().notice == NOTICE(WOULD_FOG));
    CHECK(b.key(KEY(MAX_DEFROST)) == Answer::Ok); b.pass(600); CHECK(c.panel().driver.air == 1 && c.panel().driver.fan == 3);
    CHECK(b.asked(Compressor, from) == 0 && b.asked("Vehicle.Cabin.HVAC.IsFrontDefrosterActive", from) == 2);
    // the compressor on before: maximum defrost leaves it so, on and off, and its key still works inside the mode
    CHECK(b.key(KEY(COOLING)) == Answer::Ok); b.pass(600); CHECK(c.panel().cooling);
    from = b.car->log().size();
    CHECK(b.key(KEY(MAX_DEFROST)) == Answer::Ok); b.pass(600); CHECK(c.panel().cooling && c.panel().mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_DEFROST);
    CHECK(b.key(KEY(MAX_DEFROST)) == Answer::Ok); b.pass(600); CHECK(c.panel().cooling && b.asked(Compressor, from) == 0);
    CHECK(b.key(KEY(MAX_DEFROST)) == Answer::Ok && b.key(KEY(COOLING)) == Answer::Ok); b.pass(600);
    CHECK(!c.panel().cooling && c.panel().mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_DEFROST && b.asked(Compressor, from) == 1);
    CHECK(b.key(KEY(MAX_DEFROST)) == Answer::Ok); b.pass(600); CHECK(!c.panel().cooling && b.asked(Compressor, from) == 1);
    CHECK(b.key(KEY(AIR_TOGGLE), 1, system_hvac_HvacSeat_HvacSeat_HVAC_DRIVER) == Answer::Refused && c.panel().notice == NOTICE(LAST_DIRECTION));
    CHECK(b.key(KEY(AUTO)) == Answer::Ok && c.panel().automatic);
    for (const auto& [key, value] : std::initializer_list<std::pair<system_hvac_HvacKey, float>>{{KEY(NONE), 0}, {system_hvac_HvacKey(99), 0}, {KEY(AIR), 0}, {KEY(AIR), 8}, {KEY(FAN), 8}, {KEY(FAN), -1}, {KEY(TEMPERATURE), NAN}, {KEY(FAN_BY), INFINITY}})
        CHECK(b.key(key, value) == Answer::Invalid);
    // the cabin with it, by the car's own sides
    b.hand("Vehicle.Cabin.Door.Row1.DriverSide.Window.Position", 60); b.pass(100);
    CHECK(c.panel().car.left_window[0] == 60 && c.panel().car.right_window[0] == 0 && c.panel().car.wiping_count == 1);
    b.hand("Vehicle.Cabin.DriverPosition", 2); b.car->unknown("Vehicle.Cabin.Sunroof.Position", true); b.pass(100);
    CHECK(c.panel().car.driver_right && c.panel().car.right_window[0] == 60 && c.panel().car.sunroof_count == 0);
}

static void store() {
    const auto file = (std::filesystem::temp_directory_path() / ("climate_test." + std::to_string(::getpid()))).string();
    std::error_code none;
    std::filesystem::remove(file, none);
    {
        Bench b(file);
        b.key(KEY(SYNC)); b.key(KEY(TEMPERATURE), 19); b.key(KEY(MAX_COOLING)); b.pass(600);
        b.begin();      // the process ends and another begins, with the car as it stands
        CHECK(b.climate->panel().sync && b.climate->panel().mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_COOLING && b.climate->panel().notice == NOTICE(NO_NOTICE));
        b.key(KEY(MAX_COOLING)); b.pass(600); CHECK(b.climate->panel().driver.celsius == 19);
        std::ofstream(file) << "temperature.driver what\n";
        b.begin(); CHECK(!b.climate->panel().sync && b.climate->panel().driver.celsius == 19);      // a broken file: what the car reports
        CHECK(!std::filesystem::exists(file + ".new"));
    }
    std::filesystem::remove(file, none);
    climate::Climate nothing({}, "/no/such/folder/climate", true);
    nothing.look(std::chrono::steady_clock::now());
    CHECK(!nothing.panel().stand_in && nothing.panel().notice == NOTICE(NO_ANSWER) && nothing.state().zones_count == 0);
    CHECK(nothing.set("driver", 20, {}) == Answer::NoSuch && nothing.hand({KEY(POWER), 0, {}}, {}) == Answer::Refused);
}

int main() {
    nina();
    ninaAll();
    screen();
    store();
    std::printf("%s, %d failures\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}
