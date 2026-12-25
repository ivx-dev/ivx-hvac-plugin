#include <atomic>
// Both plugins' services through the real Databroker, with the simulated car behind it:  kuksa_test PROGRAM
#include "cabin.h"
#include "climate.h"
#include "kuksa.h"
#include "kuksa_car.h"
#include "service.h"
#include "signals.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <thread>
#include <unistd.h>

using namespace std::chrono_literals;

static int failures = 0;
#define CHECK(what) do { if (!(what)) ++failures, std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what); } while (0)

static const std::string Hvac = "Vehicle.Cabin.HVAC.", Row1 = Hvac + "Station.Row1.", Driver = "Vehicle.Cabin.Seat.Row1.DriverSide.";

struct Bench {
    std::shared_ptr<vehicle::SimCar> car;
    std::unique_ptr<vehicle::KuksaCar> kuksa;
    std::unique_ptr<climate::Climate> climate;
    std::unique_ptr<cabin::Service> cabin;
    system_cabin_management_CabinState seen{};
    std::atomic<ivx::vehicle::Car> stands{ivx::vehicle::Car::Parked};

    Bench(const char* program, const std::string& store) {
        auto rows = climate::rows();
        const auto more = vehicle::rowsOf(cabin::rows());
        rows.insert(rows.end(), more.begin(), more.end());
        car = std::make_shared<vehicle::SimCar>(rows);
        for (const char* who : {"Driver", "Passenger"}) turn("Station.Row1." + std::string(who) + ".Temperature", 22), turn("Station.Row1." + std::string(who) + ".FanSpeed", 43);
        turn("IsAirConditioningActive", 1), turn("AmbientAirTemperature", 24);
        car->hand("Vehicle.Cabin.Light.AmbientLight.Row1.DriverSide.Color", std::string("#d97757"));
        kuksa = std::make_unique<vehicle::KuksaCar>(car, program);
        const auto connect = vehicle::kuksa({kuksa->address(), {}, {}, {}, kuksa->token(), [this] { return stands.load(); }});
        climate = std::make_unique<climate::Climate>(connect, store, false);
        cabin = std::make_unique<cabin::Service>(connect, false);
        cabin->stand(system_cabin_management_CabinMotion_CabinMotion_CABIN_PARKED);
    }
    void turn(const std::string& signal, float value) { car->hand(Hvac + signal, value); }
    float says(const std::string& signal) const { return car->at(*car->find(Hvac + signal))->value; }
    template <class F> bool within(int ms, F f) {
        for (const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);; std::this_thread::sleep_for(20ms)) {
            const auto now = std::chrono::steady_clock::now();
            car->tick(now), climate->look(now), cabin->look(now), seen = cabin->state();
            if (f()) return true;
            if (now > end) return false;
        }
    }
    void key(system_hvac_HvacKey key, float value = 0, system_hvac_HvacSeat seat = system_hvac_HvacSeat_HvacSeat_HVAC_BOTH) { climate->hand({key, value, seat}, std::chrono::steady_clock::now()); }
};
#define SOON(what) CHECK(b.within(8000, [&] { const auto p = b.climate->panel(); return what; }))
#define KEY(x) system_hvac_HvacKey_HvacKey_HVAC_KEY_##x

static constexpr auto Reported = system_hvac_HvacShown_HvacShown_HVAC_REPORTED, NotKnown = system_hvac_HvacShown_HvacShown_HVAC_NOT_KNOWN;

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto store = (std::filesystem::temp_directory_path() / ("kuksa_test." + std::to_string(::getpid()))).string();
    {
        Bench b(argv[1], store);
        CHECK(b.climate->panel().driver.celsius_is == NotKnown && b.climate->panel().notice == system_hvac_HvacNotice_HvacNotice_HVAC_NO_ANSWER);
        SOON(p.driver.celsius_is == Reported && p.power && p.driver.fan == 3 && p.cooling);
        SOON(p.recirculation_is == Reported && p.passenger.air_is == Reported);
        // asked, on its way, done
        b.key(KEY(TEMPERATURE_BY), 1, system_hvac_HvacSeat_HvacSeat_HVAC_DRIVER);
        CHECK(b.climate->panel().driver.celsius == 22.5f && b.climate->panel().driver.celsius_is == system_hvac_HvacShown_HvacShown_HVAC_ON_ITS_WAY);
        SOON(p.driver.celsius_is == Reported && p.driver.celsius == 22.5f && b.says("Station.Row1.Driver.Temperature") == 22.5f);
        // every kind of signal arrives as what it was
        b.key(KEY(AIR), 7, system_hvac_HvacSeat_HvacSeat_HVAC_PASSENGER); SOON(b.says("Station.Row1.Passenger.AirDistribution") == 6);
        b.key(KEY(MAX_DEFROST));
        SOON(b.says("IsFrontDefrosterActive") == 1 && b.says("Station.Row1.Driver.FanSpeed") == 100 && b.says("Station.Row1.Driver.AirDistribution") == 3);
        SOON(p.driver.fan_is == Reported && p.notice == system_hvac_HvacNotice_HvacNotice_HVAC_NO_NOTICE);
        b.key(KEY(MAX_DEFROST)); SOON(b.says("IsFrontDefrosterActive") == 0 && b.says("Station.Row1.Driver.FanSpeed") == 43 && p.driver.fan_is == Reported);
        // a hand in the car
        b.key(KEY(MAX_COOLING)); SOON(p.driver.celsius == 16 && p.driver.celsius_is == Reported && p.recirculation_is == Reported && p.driver.air_is == Reported && p.mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_COOLING);
        b.turn("Station.Row1.Driver.Temperature", 20); SOON(p.mode == system_hvac_HvacMode_HvacMode_HVAC_NO_MODE && p.driver.celsius == 20 && p.driver.fan == 3);
        SOON(p.driver.fan_is == Reported && p.recirculation_is == Reported);
        // refused: nobody provides
        b.car->ways(vehicle::SimCar::Ways::Refuses); b.within(500, [] { return false; });
        b.key(KEY(TEMPERATURE_BY), 1, system_hvac_HvacSeat_HvacSeat_HVAC_DRIVER); SOON(p.notice == system_hvac_HvacNotice_HvacNotice_HVAC_CAR_REFUSED && p.driver.celsius == 20);
        b.car->ways(vehicle::SimCar::Ways::Obeys); b.within(500, [] { return false; });
        // the cabin, in both plugins
        const auto& car = b.seen.car;
        SOON(car.left_window_count && car.left_window[0] == 0 && p.car.left_window_count);
        b.car->hand("Vehicle.Cabin.Door.Row1.DriverSide.Window.Position", 50); SOON(car.left_window[0] == 50 && p.car.left_window[0] == 50);
        b.car->hand("Vehicle.Body.Windshield.Front.Wiping.System.IsWiping", 1); SOON(car.wiping[0] && p.car.wiping[0]);
        b.car->hand("Vehicle.Cabin.Sunroof.Position", -100); SOON(car.sunroof[0] == -100 && p.car.sunroof[0] == -100);
        b.car->hand("Vehicle.Cabin.Light.AmbientLight.Row1.DriverSide.Color", std::string("#3366ff")); SOON(std::string(car.ambient) == "#3366ff");
        b.car->hand(Driver + "Backrest.Recline", 48); SOON(std::abs(b.seen.driver.recline[0] - 80) < 1);
        b.car->hand(Driver + "HeatingCooling", -50); SOON(b.seen.driver.heating_cooling[0] == -50);
        b.car->hand("Vehicle.Cabin.DriverPosition", 2); SOON(car.driver_right && car.right_window[0] == 50 && car.left_window[0] == 0);
        b.car->unknown("Vehicle.Cabin.Door.Row1.DriverSide.Window.Position", true); SOON(!car.right_window_count);
        // the windows and the roof are moved: by its place the one, by its switch the other
        const auto move = [&](int part, float to, int who = 0) { return b.cabin->move({system_cabin_management_CabinPart(part), system_cabin_management_CabinWho(who), to, false}, std::chrono::steady_clock::now()); };
        CHECK(move(1, 40) == cabin::Service::Answer::Ok); SOON(car.left_window[0] == 40 && !b.seen.requests_count);
        CHECK(move(2, 40) == cabin::Service::Answer::Refused);      // nobody knows where it stands
        CHECK(move(3, 0) == cabin::Service::Answer::Ok); SOON(car.sunroof[0] == 0 && !b.seen.requests_count);
        CHECK(move(6, 100) == cabin::Service::Answer::Ok); SOON(b.seen.body.rear_right_door_count && b.seen.body.rear_left_door[0]);
        // the library holds everybody to the car's state, also a service that has not heard yet that it drives
        b.stands = ivx::vehicle::Car::Driving; CHECK(move(9, 100) == cabin::Service::Answer::Ok); SOON(b.seen.requests_count && b.seen.requests[0].phase == system_cabin_management_CabinPhase_CabinPhase_CABIN_REFUSED);
        CHECK(!b.seen.body.trunk[0]); b.stands = ivx::vehicle::Car::Parked;
        CHECK(move(11, 20, 1) == cabin::Service::Answer::Ok); SOON(std::abs(b.seen.driver.slide[0] - 20) < 1 && !b.seen.requests_count);
        // the Databroker hangs, and goes on
        b.kuksa->hang(true); SOON(p.power_is == NotKnown && !car.wiping_count && !p.car.wiping_count);
        CHECK(b.climate->panel().driver.celsius == 20);
        b.kuksa->hang(false); SOON(p.driver.celsius_is == Reported && p.driver.celsius == 20 && p.power);
        b.key(KEY(SYNC)); SOON(p.passenger.celsius == 20 && p.passenger.celsius_is == Reported);
    }
    {   // the store: the car stands as it did, and so do we
        Bench b(argv[1], store);
        CHECK(b.climate->panel().sync);
        for (const char* who : {"Driver", "Passenger"}) b.turn("Station.Row1." + std::string(who) + ".Temperature", 20);
        SOON(p.driver.celsius_is == Reported);
    }
    std::error_code none;
    std::filesystem::remove(store, none);
    std::printf("%s, %d failures\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}
