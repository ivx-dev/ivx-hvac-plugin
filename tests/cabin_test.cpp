// The cabin as a service (plugins/cabin_management/core/service.h), with the simulated car: what is asked to move, and what is said of it.
#include "cabin.h"
#include "service.h"
#include "sim.h"

#include <array>
#include <cmath>
#include <cstdio>

using namespace std::chrono_literals;
using cabin::Service;
using Answer = Service::Answer;
using Ways = vehicle::SimCar::Ways;

static int failures = 0;
#define CHECK(what) do { if (!(what)) ++failures, std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what); } while (0)
#define PART(x) system_cabin_management_CabinPart_CabinPart_CABIN_##x
#define WHO(x) system_cabin_management_CabinWho_CabinWho_CABIN_##x
constexpr int Moving = 1, Refused = 2, NotDone = 3;

static const std::string Door = "Vehicle.Cabin.Door.", Roof = "Vehicle.Cabin.Sunroof.", Seat = "Vehicle.Cabin.Seat.Row1.";

enum { NOT_KNOWN, PARKED, READY, DRIVES };
struct Bench {
    std::shared_ptr<vehicle::SimCar> car = std::make_shared<vehicle::SimCar>(vehicle::rowsOf(cabin::rows()));
    Service::Time now = std::chrono::steady_clock::now();
    Service cabin{[this](std::vector<vehicle::Row> rows) { return std::make_unique<vehicle::SimLink>(car, rows); }, false};

    Bench() { stand(PARKED); pass(100); }
    void stand(int motion) { cabin.stand(system_cabin_management_CabinMotion(motion)); }
    void pass(int ms) { for (; ms > 0; ms -= 100) now += 100ms, car->tick(now + 1h), cabin.look(now); }   // what is asked is stamped by the real clock
    Answer move(system_cabin_management_CabinPart part, float to, system_cabin_management_CabinWho who = WHO(NOBODY)) { return cabin.move({part, who, to, false}, now); }
    Answer stop(system_cabin_management_CabinPart part) { return cabin.move({part, WHO(NOBODY), 0, true}, now); }
    float at(const std::string& path) { return car->at(*car->find(path))->value; }
    void hand(const std::string& path, float value, bool at_once = true) { car->hand(path, value, at_once); }
    system_cabin_management_CabinState is() const { return cabin.state(); }
    system_cabin_management_CabinRequest request(system_cabin_management_CabinPart part) const {
        const auto s = is();
        for (size_t i = 0; i < s.requests_count; ++i) if (s.requests[i].part == part) return s.requests[i];
        return {};
    }
};

static void openings() {
    Bench b;
    const std::string left = Door + "Row1.DriverSide.Window.Position", right = Door + "Row1.PassengerSide.Window.Position";
    CHECK(b.is().stand_in && !b.is().requests_count && b.is().can == 0x37feu && b.is().can_driver == 0x800u && b.is().can_passenger == 0x800u);
    CHECK(b.move(PART(LEFT_WINDOW), 60) == Answer::Ok && b.request(PART(LEFT_WINDOW)).phase == Moving && b.request(PART(LEFT_WINDOW)).to == 60);
    b.pass(1000); CHECK(b.request(PART(LEFT_WINDOW)).phase == Moving && b.is().car.left_window[0] > 5 && b.is().car.left_window[0] < 60);
    b.pass(3000); CHECK(b.is().car.left_window[0] == 60 && !b.is().requests_count && b.at(right) == 0);
    // turned round on its way, and stopped on its way
    CHECK(b.move(PART(LEFT_WINDOW), 100) == Answer::Ok); b.pass(700); CHECK(b.move(PART(LEFT_WINDOW), 0) == Answer::Ok); b.pass(5000); CHECK(b.at(left) == 0 && !b.is().requests_count);
    CHECK(b.move(PART(LEFT_WINDOW), 100) == Answer::Ok); b.pass(1500); CHECK(b.stop(PART(LEFT_WINDOW)) == Answer::Ok); b.pass(2000); CHECK(b.at(left) > 10 && b.at(left) < 70);
    // the driver at the right: "left" is the car's left
    b.hand("Vehicle.Cabin.DriverPosition", 2); b.pass(100); CHECK(b.move(PART(LEFT_WINDOW), 30) == Answer::Ok); b.pass(2000); CHECK(b.at(right) == 30);
    CHECK(b.move(PART(FRONT_LEFT_DOOR), 100) == Answer::Ok); b.pass(600); CHECK(b.at(Door + "Row1.PassengerSide.IsOpen") == 1 && b.is().body.front_left_door[0] && !b.is().body.front_right_door[0]);

    // a rear window, by the same rules, and the front one stays
    {
        Bench c;
        const std::string rear = Door + "Row2.DriverSide.Window.", other = Door + "Row2.PassengerSide.Window.";
        CHECK(c.move(PART(REAR_LEFT_WINDOW), 60) == Answer::Ok); c.pass(4000);
        CHECK(c.is().body.rear_left_window[0] == 60 && c.is().body.rear_right_window[0] == 0 && c.is().car.left_window[0] == 0 && !c.is().requests_count);
        const auto before = c.car->log().size();
        CHECK(c.move(PART(REAR_LEFT_WINDOW), 0) == Answer::Ok); c.pass(700); CHECK(c.at(rear + "Switch") == 3); c.pass(4000);
        CHECK(c.at(rear + "Position") == 0 && c.at(rear + "Switch") == 0);
        for (size_t i = before; i < c.car->log().size(); ++i) CHECK(c.car->log()[i].first != rear + "Position");        // shut by the switch alone
        c.hand("Vehicle.Cabin.DriverPosition", 2); c.pass(100); CHECK(c.move(PART(REAR_LEFT_WINDOW), 30) == Answer::Ok); c.pass(2000); CHECK(c.at(other + "Position") == 30 && c.at(rear + "Position") == 0);
        c.stand(DRIVES); CHECK(c.move(PART(REAR_LEFT_WINDOW), 50) == Answer::Ok); c.pass(2000); CHECK(c.at(other + "Position") == 50);
        c.stand(NOT_KNOWN); CHECK(c.move(PART(REAR_LEFT_WINDOW), 90) == Answer::Refused && c.move(PART(REAR_LEFT_WINDOW), 0) == Answer::Ok); c.pass(4000); CHECK(c.at(other + "Position") == 0);
        c.car->unknown(other + "Position", true); c.pass(5000); CHECK(!c.is().body.rear_left_window_count && c.is().body.rear_right_window_count && c.move(PART(REAR_LEFT_WINDOW), 90) == Answer::Refused);
    }

    // the roof by its switch, which is let go at the end
    CHECK(b.move(PART(ROOF), 100) == Answer::Ok); b.pass(600); CHECK(b.at(Roof + "Switch") == 4 && b.request(PART(ROOF)).phase == Moving);
    b.pass(4000); CHECK(b.at(Roof + "Position") == 100 && b.at(Roof + "Switch") == 0 && !b.is().requests_count);
    CHECK(b.move(PART(ROOF), -100) == Answer::Invalid && b.move(PART(ROOF), 50) == Answer::Invalid);
    CHECK(b.move(PART(ROOF), 0) == Answer::Ok); b.pass(1000); CHECK(b.stop(PART(ROOF)) == Answer::Ok); b.pass(1000);
    const float there = b.at(Roof + "Position"); b.pass(1000); CHECK(there > 20 && there < 95 && b.at(Roof + "Position") == there);
    CHECK(b.move(PART(ROOF), 0) == Answer::Ok); b.pass(4000); CHECK(b.at(Roof + "Position") == 0);
    CHECK(b.move(PART(ROOF), -100) == Answer::Ok); b.pass(4500); CHECK(b.at(Roof + "Position") == -100);
    CHECK(b.move(PART(ROOF), 0) == Answer::Ok); b.pass(4500); CHECK(b.at(Roof + "Position") == 0 && b.at(Roof + "Switch") == 0);
}

static void doors() {
    Bench b;
    CHECK(b.move(PART(HOOD), 100) == Answer::Ok && b.move(PART(TRUNK), 100) == Answer::Ok && b.move(PART(REAR_RIGHT_DOOR), 100) == Answer::Ok); b.pass(600);
    CHECK(b.is().body.hood[0] && b.is().body.trunk[0] && b.is().body.rear_right_door[0] && !b.is().body.rear_left_door[0] && !b.is().requests_count);
    CHECK(b.at("Vehicle.Body.Trunk.Rear.IsOpen") == 1 && b.at(Door + "Row2.PassengerSide.IsOpen") == 1);
    CHECK(b.move(PART(LOCKS), 100) == Answer::Ok && b.request(PART(LOCKS)).phase == Moving && b.is().requests_count == 1); b.pass(600);
    const auto body = b.is().body;
    CHECK(body.front_left_locked[0] && body.front_right_locked[0] && body.rear_left_locked[0] && body.rear_right_locked[0] && body.trunk_locked[0]);
    // locked: it is not opened, and what is open is closed
    CHECK(b.move(PART(FRONT_LEFT_DOOR), 100) == Answer::Refused && b.move(PART(TRUNK), 0) == Answer::Ok && b.move(PART(REAR_RIGHT_DOOR), 0) == Answer::Ok); b.pass(600);
    CHECK(!b.is().body.trunk[0] && b.move(PART(TRUNK), 100) == Answer::Refused);
    CHECK(b.move(PART(LOCKS), 0) == Answer::Ok); b.pass(600); CHECK(b.move(PART(TRUNK), 100) == Answer::Ok);
    CHECK(b.move(PART(HOOD), 50) == Answer::Invalid && b.stop(PART(HOOD)) == Answer::Invalid);
    b.car->unknown("Vehicle.Body.Hood.IsOpen", true); b.pass(100); CHECK(!b.is().body.hood_count && b.move(PART(HOOD), 0) == Answer::Refused && !(b.is().can & 1u << PART(HOOD)));
}

static void seats() {
    Bench b;
    CHECK(b.move(PART(SLIDE), 70, WHO(DRIVER)) == Answer::Ok && b.move(PART(SLIDE), 20, WHO(PASSENGER)) == Answer::Ok && b.is().requests_count == 2);
    b.pass(6000);
    CHECK(!b.is().requests_count && std::abs(b.is().driver.slide[0] - 70) < 1 && std::abs(b.is().passenger.slide[0] - 20) < 1 && b.at(Seat + "DriverSide.Position") == 78);
    // a dial: a notch upon a notch, before the seat is there
    for (int i = 1; i <= 5; ++i) { CHECK(b.move(PART(SLIDE), 70 + 2 * i, WHO(DRIVER)) == Answer::Ok); b.pass(100); }
    b.pass(3000); CHECK(std::abs(b.is().driver.slide[0] - 80) < 1 && !b.is().requests_count);
    CHECK(b.move(PART(SLIDE), 50) == Answer::Invalid && b.move(PART(ROOF), 0, WHO(DRIVER)) == Answer::Invalid);
    // all else of a seat is reported, and nobody may ask for it
    b.hand(Seat + "DriverSide.Backrest.Recline", 30); b.hand(Seat + "PassengerSide.Headrest.Height", 40); b.pass(100);
    CHECK(b.is().driver.recline[0] == 50 && b.is().passenger.headrest[0] == 50);
    int settable = 0;
    for (const auto& one : cabin::rows()) if (one.row.settable) { ++settable; CHECK(one.of == vehicle::Of::Car || std::string_view(one.name) == "slide"); }
    CHECK(settable == 2 * 4 + 1 + 2 * 4 + 5 + 2 * 2 + 2);
}

// What can trap a hand is shut by the car's one-shot switch alone: whatever is asked, no place is written that is lower than where it
// stands, and no "not open".
static void shutting() {
    Bench b;
    const std::string window = Door + "Row1.DriverSide.Window.";
    b.hand(window + "Position", 80); b.pass(100);
    CHECK(b.move(PART(LEFT_WINDOW), 0) == Answer::Ok); b.pass(700); CHECK(b.at(window + "Switch") == 3); b.pass(4000);
    CHECK(b.at(window + "Position") == 0 && b.at(window + "Switch") == 0 && !b.is().requests_count);
    // a part of the way: the switch, let go in time, and what was too far is opened again
    b.hand(window + "Position", 90); b.pass(100); CHECK(b.move(PART(LEFT_WINDOW), 40) == Answer::Ok); b.pass(6000);
    CHECK(std::abs(b.at(window + "Position") - 40) <= 2 && b.at(window + "Switch") == 0 && !b.is().requests_count);
    // turned round while it is being shut: it stands first
    CHECK(b.move(PART(LEFT_WINDOW), 0) == Answer::Ok); b.pass(600); CHECK(b.move(PART(LEFT_WINDOW), 90) == Answer::Ok); b.pass(6000); CHECK(b.at(window + "Position") == 90);
    for (const auto part : {PART(FRONT_LEFT_DOOR), PART(REAR_RIGHT_DOOR), PART(HOOD), PART(TRUNK)}) {
        CHECK(b.move(part, 100) == Answer::Ok); b.pass(700); CHECK(b.move(part, 0) == Answer::Ok); b.pass(1500); CHECK(!b.is().requests_count);
    }
    CHECK(!b.is().body.hood[0] && !b.is().body.trunk[0] && !b.is().body.front_left_door[0] && b.at("Vehicle.Body.Hood.Switch") == 0);
    std::srand(1);
    float place = 0;
    size_t seen = b.car->log().size();
    for (const auto& [path, value] : b.car->log()) CHECK(!(path.ends_with("IsOpen") && value == 0));
    for (int i = 0; i < 4000; ++i) {
        place = b.at(window + "Position");
        if (std::rand() % 8 == 0) b.move(PART(LEFT_WINDOW), float(std::rand() % 101));
        if (std::rand() % 40 == 0) b.stop(PART(LEFT_WINDOW));
        b.pass(100);
        const auto log = b.car->log();
        for (; seen < log.size(); ++seen) if (log[seen].first == window + "Position") CHECK(log[seen].second >= place - 4);      // the window moves up to 3 between two looks
    }
}

// The owner's rule: doors, trunk and locks only while the car does not move. The hood, and a car that is ready or not known: as if it did.
static void driving() {
    Bench b;
    const uint32_t held = 0x7f0;
    CHECK(int(b.is().motion) == PARKED && (b.is().can & held) == held);
    CHECK(b.move(PART(TRUNK), 100) == Answer::Ok); b.pass(600);
    const auto nothing = [&] {
        const auto before = b.car->log().size();
        for (int part = PART(FRONT_LEFT_DOOR); part <= PART(LOCKS); ++part) for (const float to : {0.f, 100.f}) if (b.move(system_cabin_management_CabinPart(part), to) != Answer::Refused) return false;
        b.pass(300);
        return b.car->log().size() == before && !(b.is().can & held);
    };
    b.stand(DRIVES); b.pass(100); CHECK(int(b.is().motion) == DRIVES && nothing() && b.is().body.trunk[0]);
    // what the car's own controls do is shown, and windows, roof and seats go on
    b.hand(Door + "Row1.DriverSide.IsLocked", 1); b.pass(100); CHECK(b.is().body.front_left_locked[0]);
    CHECK(b.move(PART(LEFT_WINDOW), 50) == Answer::Ok && b.move(PART(ROOF), 100) == Answer::Ok && b.move(PART(SLIDE), 60, WHO(DRIVER)) == Answer::Ok); b.pass(5000); CHECK(!b.is().requests_count && b.is().car.left_window[0] == 50);
    b.stand(READY); b.pass(100); CHECK(nothing());
    b.stand(NOT_KNOWN); b.pass(100); CHECK(nothing());
    CHECK(b.move(PART(LEFT_WINDOW), 80) == Answer::Refused && b.request(PART(LEFT_WINDOW)).phase == Refused && b.move(PART(ROOF), -100) == Answer::Invalid);
    CHECK(b.move(PART(LEFT_WINDOW), 0) == Answer::Ok && b.move(PART(ROOF), 0) == Answer::Ok); b.pass(6000); CHECK(b.is().car.left_window[0] == 0 && b.at("Vehicle.Cabin.Sunroof.Position") == 0);
    CHECK(b.move(PART(ROOF), 100) == Answer::Refused && b.move(PART(ROOF), -100) == Answer::Refused); b.pass(5000);
    b.stand(PARKED); b.pass(100); CHECK(b.move(PART(TRUNK), 0) == Answer::Ok); b.pass(1500); CHECK(!b.is().body.trunk[0]);
    // it starts while a door that was being shut waits to be opened again: that is not sent any more
    Bench c;
    CHECK(c.move(PART(HOOD), 100) == Answer::Ok); c.pass(600); CHECK(c.move(PART(HOOD), 0) == Answer::Ok && c.move(PART(HOOD), 100) == Answer::Ok);
    c.stand(DRIVES); const auto opened = [&] { int n = 0; for (const auto& [path, value] : c.car->log()) n += path == "Vehicle.Body.Hood.IsOpen"; return n; };
    c.pass(3000); CHECK(opened() == 1 && !c.is().requests_count);
}

// What Nina may ask for: a window, the roof, a door, the trunk and the hood by name, all the way; each settled by what the car reports of it.
#define DEED(x) int(system_cabin_management_CabinDeed_CabinDeed_CABIN_DEED_##x)
#define REACH(x) int(system_cabin_management_CabinReach_CabinReach_CABIN_##x)
#define STANDS(x) int(system_cabin_management_CabinStands_CabinStands_CABIN_##x)
static system_cabin_management_CabinOpening one(const Bench& b, const std::string& name) {
    const auto all = b.cabin.openings();
    for (size_t i = 0; i < all.openings_count; ++i) if (all.openings[i].name == name) return all.openings[i];
    return {};
}
static int deed(const Bench& b, const std::string& name) { return int(one(b, name).deed); }
static void nina() {
    const std::string left = Door + "Row1.DriverSide.Window.", driver = "driver's window", passenger = "passenger's window", roof = "roof";
    {
        Bench b;
        CHECK(b.cabin.openings().openings_count == 15 && b.cabin.openings().stand_in);
        auto w = one(b, driver);
        CHECK(int(w.stands) == STANDS(CLOSED) && int(w.open_reach) == REACH(FREE) && int(w.close_reach) == REACH(AT_END) && w.open_percent[0] == 0 && deed(b, driver) == DEED(NONE));
        CHECK(b.cabin.open("the door", b.now) == Answer::NoSuch && b.cabin.close("door", b.now) == Answer::NoSuch && b.cabin.open("", b.now) == Answer::NoSuch);
        b.stand(DRIVES);        // windows and the roof move while it drives
        CHECK(b.cabin.open(driver, b.now) == Answer::Ok && deed(b, driver) == DEED(ASKED) && b.cabin.open(roof, b.now) == Answer::Ok && deed(b, roof) == DEED(ASKED) && deed(b, passenger) == DEED(NONE));
        b.pass(1000); CHECK(deed(b, driver) == DEED(ASKED) && int(one(b, driver).stands) == STANDS(OPEN_PARTLY));
        b.pass(5000); w = one(b, driver);
        CHECK(deed(b, driver) == DEED(CONFIRMED) && deed(b, roof) == DEED(CONFIRMED) && int(w.stands) == STANDS(OPEN_WHOLLY) && w.open_percent[0] == 100 && int(w.open_reach) == REACH(AT_END));
        // shut by the one-shot switch, never by a position; and that is let go only when it is wholly shut
        const auto before = b.car->log().size();
        CHECK(b.cabin.close(driver, b.now) == Answer::Ok); b.pass(6000);
        CHECK(deed(b, driver) == DEED(CONFIRMED) && b.at(left + "Position") == 0 && b.at(left + "Switch") == 0);
        for (size_t i = before; i < b.car->log().size(); ++i) CHECK(b.car->log()[i].first != left + "Position");
        // tilted is not closed
        CHECK(b.cabin.close(roof, b.now) == Answer::Ok); b.pass(6000); CHECK(b.move(PART(ROOF), -100) == Answer::Ok); b.pass(6000);
        CHECK(int(one(b, roof).stands) == STANDS(TILTED) && !one(b, roof).open_percent_count && int(one(b, roof).close_reach) == REACH(FREE));
        CHECK(b.cabin.close(roof, b.now) == Answer::Ok); b.pass(6000); CHECK(deed(b, roof) == DEED(CONFIRMED) && int(one(b, roof).stands) == STANDS(CLOSED));
        // a finger on the screen, and a hand on the car's own switch
        CHECK(b.cabin.open(driver, b.now) == Answer::Ok); b.pass(500); CHECK(b.move(PART(LEFT_WINDOW), 40) == Answer::Ok && deed(b, driver) == DEED(OVERTAKEN)); b.pass(5000); CHECK(deed(b, driver) == DEED(OVERTAKEN));
        CHECK(b.cabin.open(driver, b.now) == Answer::Ok); b.pass(500); CHECK(b.stop(PART(LEFT_WINDOW)) == Answer::Ok && deed(b, driver) == DEED(OVERTAKEN)); b.pass(3000);
        // it is known where it stands, or nothing is asked
        b.car->unknown(left + "Position", true); b.pass(100); w = one(b, driver);
        CHECK(int(w.stands) == STANDS(STANDS_NOT_KNOWN) && int(w.open_reach) == REACH(REACH_NOT_KNOWN) && b.cabin.close(driver, b.now) == Answer::Refused && deed(b, driver) == DEED(REFUSED));
    }
    {   // the rear ones by the car's left and right, whoever sits there
        Bench b;
        const std::string mine = Door + "Row2.DriverSide.Window.Position", other = Door + "Row2.PassengerSide.Window.Position";
        CHECK(b.cabin.open("rear left window", b.now) == Answer::Ok); b.pass(5000);
        CHECK(deed(b, "rear left window") == DEED(CONFIRMED) && deed(b, "rear right window") == DEED(NONE) && deed(b, driver) == DEED(NONE) && b.at(mine) == 100 && b.at(other) == 0);
        CHECK(b.cabin.close("rear left window", b.now) == Answer::Ok); b.pass(6000); CHECK(deed(b, "rear left window") == DEED(CONFIRMED) && b.at(mine) == 0);
        b.hand("Vehicle.Cabin.DriverPosition", 2); b.pass(100); CHECK(b.cabin.open("rear left window", b.now) == Answer::Ok); b.pass(5000); CHECK(b.at(other) == 100 && b.at(mine) == 0);
    }
    {   // the car's state is not known: it is shut, and not opened
        Bench b;
        b.hand(left + "Position", 50); b.stand(NOT_KNOWN); b.pass(100);
        CHECK(int(one(b, driver).open_reach) == REACH(BARRED) && int(one(b, driver).close_reach) == REACH(FREE) && int(one(b, roof).open_reach) == REACH(BARRED));
        const auto before = b.car->log().size();
        CHECK(b.cabin.open(driver, b.now) == Answer::Refused && deed(b, driver) == DEED(REFUSED) && b.car->log().size() == before);
        CHECK(b.cabin.close(driver, b.now) == Answer::Ok); b.pass(5000); CHECK(deed(b, driver) == DEED(CONFIRMED));
    }
    {   // the car refuses, or says nothing more
        Bench b;
        b.car->ways(Ways::Refuses); CHECK(b.cabin.open(driver, b.now) == Answer::Ok); b.pass(300); CHECK(deed(b, driver) == DEED(REFUSED));
        b.car->ways(Ways::Silent); CHECK(b.cabin.open(passenger, b.now) == Answer::Ok); b.pass(2000); CHECK(deed(b, passenger) == DEED(ASKED)); b.pass(2000); CHECK(deed(b, passenger) == DEED(NOT_SEEN));
    }
}

// Her doors, trunk and hood: only while the car is parked and what she asks for is not locked, and why it was not.
static void ninasDoors() {
    const std::string body = "Vehicle.Body.";
    const struct { std::string name, path, lock; } all[] = {
        {"driver's door", Door + "Row1.DriverSide.", Door + "Row1.DriverSide.IsLocked"}, {"passenger's door", Door + "Row1.PassengerSide.", Door + "Row1.PassengerSide.IsLocked"},
        {"rear left door", Door + "Row2.DriverSide.", Door + "Row2.DriverSide.IsLocked"}, {"rear right door", Door + "Row2.PassengerSide.", Door + "Row2.PassengerSide.IsLocked"},
        {"trunk", body + "Trunk.Rear.", body + "Trunk.Rear.IsLocked"}, {"hood", body + "Hood.", ""}};
    for (const auto& d : all) {
        const auto open = [&](Bench& b) { return b.cabin.open(d.name, b.now); };
        const auto close = [&](Bench& b) { return b.cabin.close(d.name, b.now); };
        {   // parked: this one and no other, and shut by the one-shot switch alone
            Bench b;
            auto is = one(b, d.name);
            CHECK(int(is.stands) == STANDS(CLOSED) && !is.open_percent_count && int(is.open_reach) == REACH(FREE) && int(is.close_reach) == REACH(AT_END) && is.locked_count == !d.lock.empty() && !is.locked[0]);
            CHECK(open(b) == Answer::Ok && deed(b, d.name) == DEED(ASKED)); b.pass(600); is = one(b, d.name);
            CHECK(deed(b, d.name) == DEED(CONFIRMED) && int(is.stands) == STANDS(OPEN) && !is.open_percent_count && int(is.open_reach) == REACH(AT_END) && b.at(d.path + "IsOpen") == 1);
            for (const auto& other : all) CHECK(other.name == d.name || (int(one(b, other.name).stands) == STANDS(CLOSED) && deed(b, other.name) == DEED(NONE)));
            const auto before = b.car->log().size();
            CHECK(close(b) == Answer::Ok && deed(b, d.name) == DEED(ASKED)); b.pass(1500);
            CHECK(deed(b, d.name) == DEED(CONFIRMED) && int(one(b, d.name).stands) == STANDS(CLOSED) && b.at(d.path + "Switch") == 0);
            for (size_t i = before; i < b.car->log().size(); ++i) CHECK(b.car->log()[i].first == d.path + "Switch");
        }
        for (const auto& [motion, why] : {std::pair{int(DRIVES), REACH(MOVES)}, {int(READY), REACH(NOT_PARKED)}, {int(NOT_KNOWN), REACH(BARRED)}}) {
            for (const bool is : {false, true}) {       // neither opened nor shut, nothing reaches the car, and how it stands is still said
                Bench b;
                b.hand(d.path + "IsOpen", is); b.stand(motion); b.pass(100);
                const auto before = b.car->log().size();
                CHECK((is ? close(b) : open(b)) == Answer::Refused && deed(b, d.name) == DEED(REFUSED)); b.pass(300);
                const auto now = one(b, d.name);
                CHECK(int(is ? now.close_reach : now.open_reach) == why && int(now.stands) == (is ? STANDS(OPEN) : STANDS(CLOSED)) && b.car->log().size() == before);
            }
        }
        if (!d.lock.empty()) {  // locked: not opened, and shut if it stands open; unlocked by a hand, it opens
            Bench b;
            b.hand(d.lock, 1); b.pass(100);
            const auto before = b.car->log().size();
            CHECK(one(b, d.name).locked[0] && int(one(b, d.name).open_reach) == REACH(LOCKED) && open(b) == Answer::Refused && deed(b, d.name) == DEED(REFUSED) && b.car->log().size() == before);
            b.stand(DRIVES); CHECK(int(one(b, d.name).open_reach) == REACH(MOVES)); b.stand(PARKED);
            b.hand(d.path + "IsOpen", 1); b.pass(100); CHECK(int(one(b, d.name).close_reach) == REACH(FREE) && close(b) == Answer::Ok); b.pass(1500); CHECK(deed(b, d.name) == DEED(CONFIRMED));
            b.hand(d.lock, 0); b.pass(100); CHECK(open(b) == Answer::Ok); b.pass(600); CHECK(deed(b, d.name) == DEED(CONFIRMED));
            // its lock is not told: it may be on, so she leaves it shut; and she shuts it as ever
            b.car->unknown(d.lock, true); b.pass(100); CHECK(!one(b, d.name).locked_count && close(b) == Answer::Ok); b.pass(1500);
            const auto then = b.car->log().size();
            CHECK(deed(b, d.name) == DEED(CONFIRMED) && int(one(b, d.name).open_reach) == REACH(REACH_NOT_KNOWN) && open(b) == Answer::Refused && deed(b, d.name) == DEED(REFUSED) && b.car->log().size() == then);
            // She is asked to open it while it is being shut, and it falls shut in the half second before it is opened again. What comes on in
            // between holds it: a lock always, one that is not told and a child lock for her alone, not for a finger on the page.
            enum { Nothing, Locked, NotTold, ChildLocked };
            const std::string child = d.path + "IsChildLockActive";
            const auto turned = [&](int what, bool hers) {
                Bench c;
                c.hand(d.path + "IsOpen", 1); c.pass(100); CHECK(close(c) == Answer::Ok);      // the simulated door shuts at the next step
                const auto part = d.name == "trunk" ? PART(TRUNK) : d.name == "driver's door" ? PART(FRONT_LEFT_DOOR) : d.name == "passenger's door" ? PART(FRONT_RIGHT_DOOR) : d.name == "rear left door" ? PART(REAR_LEFT_DOOR) : PART(REAR_RIGHT_DOOR);
                CHECK((hers ? open(c) : c.move(part, 100)) == Answer::Ok);
                c.hand(d.path + "IsOpen", 0);
                if (what == NotTold) c.car->unknown(d.lock, true); else if (what) c.hand(what == Locked ? d.lock : child, 1);
                c.pass(3000);
                const bool isOpen = c.at(d.path + "IsOpen") == 1;
                CHECK(!hers || deed(c, d.name) == (isOpen ? DEED(CONFIRMED) : DEED(REFUSED)));
                return isOpen;
            };
            CHECK(turned(Nothing, true) && turned(Nothing, false));
            CHECK(!turned(Locked, true) && !turned(Locked, false));
            CHECK(!turned(NotTold, true) && turned(NotTold, false));
            if (d.path.find("Row2") != std::string::npos) CHECK(!turned(ChildLocked, true) && turned(ChildLocked, false));
        }
        {   // the car refuses, takes it and does nothing, or does not say how it stands
            Bench b;
            b.car->ways(Ways::Refuses); CHECK(open(b) == Answer::Ok); b.pass(300); CHECK(deed(b, d.name) == DEED(REFUSED)); b.pass(5000);
            b.car->ways(Ways::Silent); CHECK(open(b) == Answer::Ok); b.pass(9000); CHECK(deed(b, d.name) == DEED(ASKED)); b.pass(2000);
            CHECK(deed(b, d.name) == DEED(NOT_SEEN) && int(one(b, d.name).stands) == STANDS(CLOSED));
            b.car->ways(Ways::Obeys); b.car->unknown(d.path + "IsOpen", true); b.pass(100);
            CHECK(int(one(b, d.name).stands) == STANDS(STANDS_NOT_KNOWN) && int(one(b, d.name).open_reach) == REACH(REACH_NOT_KNOWN) && open(b) == Answer::Refused);
        }
    }
    {   // a finger on the screen, while hers is on its way
        Bench b;
        CHECK(b.cabin.open("trunk", b.now) == Answer::Ok && b.move(PART(TRUNK), 0) == Answer::Ok && deed(b, "trunk") == DEED(OVERTAKEN));
    }
    {   // the driver at the right: a rear door is the car's left or right, a front one is whose it is
        Bench b;
        b.hand("Vehicle.Cabin.DriverPosition", 2); b.pass(100);
        CHECK(b.cabin.open("rear left door", b.now) == Answer::Ok && b.cabin.open("driver's door", b.now) == Answer::Ok); b.pass(600);
        CHECK(b.at(Door + "Row2.PassengerSide.IsOpen") == 1 && b.at(Door + "Row2.DriverSide.IsOpen") == 0 && b.at(Door + "Row1.DriverSide.IsOpen") == 1);
    }
}

// A rear door whose child lock is on is not hers to open: a child on the back seat asks her as anybody does. Whoever touches the page sits in front.
static void childLock() {
    const std::string name[] = {"rear left door", "rear right door"}, at[] = {Door + "Row2.DriverSide.", Door + "Row2.PassengerSide."};
    for (const int i : {0, 1}) {
        const auto& mine = name[i];
        const auto& other = name[1 - i];
        Bench b;
        CHECK(int(one(b, mine).open_reach) == REACH(FREE));
        b.hand(at[i] + "IsChildLockActive", 1); b.pass(100);
        const auto before = b.car->log().size();
        CHECK(b.cabin.open(mine, b.now) == Answer::Refused && deed(b, mine) == DEED(REFUSED) && int(one(b, mine).open_reach) == REACH(CHILD_LOCK)); b.pass(600);
        CHECK(b.car->log().size() == before && b.at(at[i] + "IsOpen") == 0 && !b.is().requests_count);
        // the other rear door, a front one, a window and the trunk go as ever
        CHECK(int(one(b, other).open_reach) == REACH(FREE) && b.cabin.open(other, b.now) == Answer::Ok); b.pass(600); CHECK(deed(b, other) == DEED(CONFIRMED) && b.at(at[1 - i] + "IsOpen") == 1);
        for (const std::string one : {"driver's door", "passenger's door", "trunk", "hood", i ? "rear right window" : "rear left window"}) { CHECK(b.cabin.open(one, b.now) == Answer::Ok); b.pass(5000); CHECK(deed(b, one) == DEED(CONFIRMED)); }
        CHECK(b.at(at[i] + "IsOpen") == 0 && b.cabin.open("all doors", b.now) == Answer::NoSuch && int(one(b, "all doors").open_reach) == REACH(FIXED));
        // what bars every door is said before it, and so is the lock
        b.stand(DRIVES); CHECK(int(one(b, mine).open_reach) == REACH(MOVES)); b.stand(PARKED);
        b.hand(at[i] + "IsLocked", 1); b.pass(100); CHECK(int(one(b, mine).open_reach) == REACH(LOCKED) && b.cabin.open(mine, b.now) == Answer::Refused);
        b.hand(at[i] + "IsLocked", 0); b.pass(100); CHECK(int(one(b, mine).open_reach) == REACH(CHILD_LOCK));
        // a touch on the page opens it, and she shuts it
        CHECK(b.is().can & 1u << (i ? PART(REAR_RIGHT_DOOR) : PART(REAR_LEFT_DOOR)));
        CHECK(b.move(i ? PART(REAR_RIGHT_DOOR) : PART(REAR_LEFT_DOOR), 100) == Answer::Ok); b.pass(600); CHECK(b.at(at[i] + "IsOpen") == 1 && int(one(b, mine).open_reach) == REACH(AT_END));
        CHECK(int(one(b, mine).close_reach) == REACH(FREE) && b.cabin.close(mine, b.now) == Answer::Ok); b.pass(1500); CHECK(deed(b, mine) == DEED(CONFIRMED) && b.at(at[i] + "IsOpen") == 0);
        // off, or not said: it opens
        b.hand(at[i] + "IsChildLockActive", 0); b.pass(100); CHECK(b.cabin.open(mine, b.now) == Answer::Ok); b.pass(600); CHECK(deed(b, mine) == DEED(CONFIRMED));
        CHECK(b.cabin.close(mine, b.now) == Answer::Ok); b.pass(1500); b.hand(at[i] + "IsChildLockActive", 1); b.car->unknown(at[i] + "IsChildLockActive", true); b.pass(100);
        CHECK(int(one(b, mine).open_reach) == REACH(FREE) && b.cabin.open(mine, b.now) == Answer::Ok); b.pass(600); CHECK(deed(b, mine) == DEED(CONFIRMED));
    }
    {   // the driver at the right: "left" is the car's, and so is its lock
        Bench b;
        b.hand("Vehicle.Cabin.DriverPosition", 2); b.hand(at[1] + "IsChildLockActive", 1); b.pass(100);
        CHECK(b.cabin.open(name[0], b.now) == Answer::Refused && b.cabin.open(name[1], b.now) == Answer::Ok); b.pass(600); CHECK(b.at(at[0] + "IsOpen") == 1 && b.at(at[1] + "IsOpen") == 0);
    }
    {   // only read
        int read = 0;
        for (const auto& one : cabin::rows()) if (one.row.path.ends_with("IsChildLockActive")) { ++read; CHECK(!one.row.settable && one.row.path.starts_with("Vehicle.Cabin.Door.Row2.")); }
        CHECK(read == 2);
    }
}

// Several in one deed of hers: each by its own rules and by its own way, and what became of each is said.
// "Open the window a bit", "10%", "halfway" (the owner, 31 December 2026): how far open it stands at the end, whichever way that is.
static void partway() {
    const std::string driver = "driver's window", rear = "rear left window", windows = "all windows";
    const std::string at[] = {Door + "Row1.DriverSide.Window.", Door + "Row1.PassengerSide.Window.", Door + "Row2.DriverSide.Window.", Door + "Row2.PassengerSide.Window."};
    for (const int motion : {PARKED, DRIVES}) {
        Bench b;
        b.stand(motion);
        CHECK(b.cabin.open(rear, b.now, 10) == Answer::Ok && deed(b, rear) == DEED(ASKED)); b.pass(6000);
        CHECK(deed(b, rear) == DEED(CONFIRMED) && b.at(at[2] + "Position") == 10 && int(one(b, rear).stands) == STANDS(OPEN_PARTLY) && one(b, rear).open_percent[0] == 10);
        CHECK(b.at(at[0] + "Position") == 0 && deed(b, driver) == DEED(NONE));
        CHECK(b.cabin.open(rear, b.now, 10) == Answer::Ok); b.pass(300); CHECK(deed(b, rear) == DEED(CONFIRMED));     // it is there
        CHECK(b.cabin.open(rear, b.now, 50) == Answer::Ok); b.pass(6000); CHECK(deed(b, rear) == DEED(CONFIRMED) && b.at(at[2] + "Position") == 50);
        // less open than it is: by the switch that the car's protection works on, never by a position, whichever tool was called
        for (const bool byOpen : {false, true}) {
            b.hand(at[2] + "Position", 80); b.pass(100);
            const auto before = b.car->log().size();
            CHECK((byOpen ? b.cabin.open(rear, b.now, 30) : b.cabin.close(rear, b.now, 30)) == Answer::Ok && deed(b, rear) == DEED(ASKED)); b.pass(8000);
            CHECK(deed(b, rear) == DEED(CONFIRMED) && std::abs(b.at(at[2] + "Position") - 30) <= 2.5f && b.at(at[2] + "Switch") == 0);
            bool shut = false;
            for (size_t i = before; i < b.car->log().size(); ++i) {
                shut |= b.car->log()[i].first == at[2] + "Switch" && b.car->log()[i].second == 3;
                CHECK(b.car->log()[i].first != at[2] + "Position" || (shut && b.car->log()[i].second == 30));      // only to open what it went too far
            }
            CHECK(shut);
        }
        CHECK(b.cabin.close(rear, b.now) == Answer::Ok); b.pass(6000); CHECK(b.at(at[2] + "Position") == 0 && deed(b, rear) == DEED(CONFIRMED));
    }
    {   // several at once, each from where it stands
        Bench b;
        b.hand(at[0] + "Position", 90); b.hand(at[1] + "Position", 20); b.pass(100);
        CHECK(b.cabin.open(windows, b.now, 20) == Answer::Ok); b.pass(8000); CHECK(deed(b, windows) == DEED(CONFIRMED) && int(one(b, windows).stands) == STANDS(OPEN_PARTLY));
        for (const auto& path : at) CHECK(std::abs(b.at(path + "Position") - 20) <= 2.5f);
        // another place asked on the screen overtakes it
        CHECK(b.cabin.open(driver, b.now, 60) == Answer::Ok); b.pass(300); CHECK(b.move(PART(LEFT_WINDOW), 40) == Answer::Ok && deed(b, driver) == DEED(OVERTAKEN));
    }
    {   // a window only, and a place there is
        Bench b;
        const auto before = b.car->log().size();
        for (const std::string other : {"roof", "driver's door", "rear left door", "trunk", "hood", "all doors"}) CHECK(b.cabin.open(other, b.now, 10) == Answer::Invalid && b.cabin.close(other, b.now, 10) == Answer::Invalid);
        CHECK(b.cabin.open(driver, b.now, 101) == Answer::Invalid && b.cabin.close(driver, b.now, 100) == Answer::Invalid && deed(b, driver) == DEED(NONE) && b.car->log().size() == before);
        CHECK(b.cabin.open(driver, b.now, 100) == Answer::Ok); b.pass(6000); CHECK(b.at(at[0] + "Position") == 100);     // all the way, by its number
        // CONTROL: not known where the car stands, nothing is opened, a little neither; it is closed as ever
        b.stand(NOT_KNOWN); CHECK(b.cabin.open("passenger's window", b.now, 10) == Answer::Refused && b.at(at[1] + "Position") == 0);
        CHECK(b.cabin.close("passenger's window", b.now, 10) == Answer::Refused && b.at(at[1] + "Position") == 0);      // that opens it, whatever the tool is called
        const auto then = b.car->log().size();
        CHECK(b.cabin.close(driver, b.now, 40) == Answer::Ok); b.pass(8000); CHECK(b.at(at[0] + "Position") <= 42.5f && b.at(at[0] + "Position") > 20);
        for (size_t i = then; i < b.car->log().size(); ++i) CHECK(b.car->log()[i].first != at[0] + "Position");       // it went a little too far, and that is not opened now
        b.car->unknown(at[0] + "Position", true); b.pass(100); CHECK(b.cabin.open(driver, b.now, 50) == Answer::Refused);
    }
}

static void ninasFour() {
    const std::string windows = "all windows", doors = "all doors";
    const std::string window[] = {"driver's window", "passenger's window", "rear left window", "rear right window"}, door[] = {"driver's door", "passenger's door", "rear left door", "rear right door"};
    const std::string at[] = {Door + "Row1.DriverSide.", Door + "Row1.PassengerSide.", Door + "Row2.DriverSide.", Door + "Row2.PassengerSide."};
    const auto deeds = [](const Bench& b, const std::string (&names)[4], std::array<int, 4> are) { for (int i = 0; i < 4; ++i) if (deed(b, names[i]) != are[i]) return false; return true; };
    const auto stand = [&](Bench& b, std::array<float, 4> are) { for (int i = 0; i < 4; ++i) b.hand(at[i] + "Window.Position", are[i]); b.pass(100); };
    const auto asked = [](const Bench& b, size_t from) { std::vector<std::string> paths; for (size_t i = from; i < b.car->log().size(); ++i) paths.push_back(b.car->log()[i].first); return paths; };
    {   // all four by one call, by the switch alone, and nothing else moves; and opened by one
        Bench b;
        stand(b, {60, 100, 30, 100});
        CHECK(int(one(b, windows).stands) == STANDS(OPEN_PARTLY) && int(one(b, windows).close_reach) == REACH(FREE) && !one(b, windows).open_percent_count && deed(b, windows) == DEED(NONE));
        const auto before = b.car->log().size();
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok && deed(b, windows) == DEED(ASKED) && deeds(b, window, {DEED(ASKED), DEED(ASKED), DEED(ASKED), DEED(ASKED)}));
        b.pass(1500); CHECK(deed(b, window[2]) == DEED(CONFIRMED) && deed(b, windows) == DEED(ASKED));      // not before the last
        b.pass(5000);
        CHECK(deed(b, windows) == DEED(CONFIRMED) && deeds(b, window, {DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED)}) && int(one(b, windows).stands) == STANDS(CLOSED) && int(one(b, windows).close_reach) == REACH(AT_END));
        for (const auto& path : asked(b, before)) CHECK(path.ends_with(".Window.Switch"));
        CHECK(deed(b, "roof") == DEED(NONE));
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok && deed(b, windows) == DEED(CONFIRMED));       // they are there
        b.stand(DRIVES); CHECK(b.cabin.open(windows, b.now) == Answer::Ok); b.pass(6000);
        CHECK(deed(b, windows) == DEED(CONFIRMED) && int(one(b, windows).stands) == STANDS(OPEN_WHOLLY) && int(one(b, windows).open_reach) == REACH(AT_END));
    }
    {   // one stands closed: the car is not asked for it
        Bench b;
        stand(b, {60, 0, 30, 100});
        const auto before = b.car->log().size();
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok && deeds(b, window, {DEED(ASKED), DEED(CONFIRMED), DEED(ASKED), DEED(ASKED)}) && deed(b, windows) == DEED(ASKED));
        b.pass(6000); CHECK(deed(b, windows) == DEED(CONFIRMED));
        for (const auto& path : asked(b, before)) CHECK(!path.starts_with(at[1]));
    }
    {   // one is refused among good ones: they close, that one is left, and the four are not said to be done
        Bench b;
        stand(b, {60, 0, 30, 100}); b.car->unknown(at[3] + "Window.Position", true); b.pass(100);
        const auto before = b.car->log().size();
        CHECK(int(one(b, windows).stands) == STANDS(STANDS_NOT_KNOWN) && int(one(b, windows).close_reach) == REACH(FREE));
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok && deeds(b, window, {DEED(ASKED), DEED(CONFIRMED), DEED(ASKED), DEED(REFUSED)}) && deed(b, windows) == DEED(ASKED));
        CHECK(int(one(b, window[3]).close_reach) == REACH(REACH_NOT_KNOWN));
        b.pass(6000);
        CHECK(deed(b, windows) == DEED(REFUSED) && deeds(b, window, {DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED), DEED(REFUSED)}) && int(one(b, windows).close_reach) == REACH(REACH_NOT_KNOWN));
        for (const auto& path : asked(b, before)) CHECK(!path.starts_with(at[3]));
        const auto then = b.car->log().size();      // and now none of them can go
        CHECK(b.cabin.close(windows, b.now) == Answer::Refused && deed(b, windows) == DEED(REFUSED) && b.car->log().size() == then);
    }
    {   // the car's state is not known: none is opened, and they are shut
        Bench b;
        stand(b, {60, 0, 30, 100}); b.stand(NOT_KNOWN);
        const auto before = b.car->log().size();
        CHECK(int(one(b, windows).open_reach) == REACH(BARRED) && b.cabin.open(windows, b.now) == Answer::Refused && deed(b, windows) == DEED(REFUSED) && b.car->log().size() == before);
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok); b.pass(6000); CHECK(deed(b, windows) == DEED(CONFIRMED));
    }
    {   // a finger on one, and a later deed of hers on one: they are not hers any more, and a silent car did nothing that was seen
        Bench b;
        CHECK(b.cabin.open(windows, b.now) == Answer::Ok); b.pass(500); CHECK(b.move(PART(LEFT_WINDOW), 40) == Answer::Ok); b.pass(6000);
        CHECK(deed(b, windows) == DEED(OVERTAKEN) && deeds(b, window, {DEED(OVERTAKEN), DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED)}));
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok); b.pass(500); CHECK(b.cabin.open(window[1], b.now) == Answer::Ok); b.pass(6000);
        CHECK(deed(b, windows) == DEED(OVERTAKEN) && deed(b, window[1]) == DEED(CONFIRMED) && int(one(b, window[1]).stands) == STANDS(OPEN_WHOLLY) && int(one(b, window[0]).stands) == STANDS(CLOSED));
        b.car->ways(Ways::Silent); CHECK(b.cabin.open(windows, b.now) == Answer::Ok); b.pass(5000); CHECK(deed(b, windows) == DEED(NOT_SEEN) && deed(b, window[1]) == DEED(CONFIRMED));
    }
    // A pair is as all four are: these two and no other.
    for (const int first : {0, 2}) {
        const std::string pair = first ? "rear windows" : "front windows", rest = first ? "front windows" : "rear windows";
        Bench b;
        stand(b, {60, 100, 30, 100});
        CHECK(int(one(b, pair).close_reach) == REACH(FREE) && int(one(b, pair).stands) == STANDS(OPEN_PARTLY));
        auto before = b.car->log().size();
        CHECK(b.cabin.close(pair, b.now) == Answer::Ok && deed(b, pair) == DEED(ASKED) && deed(b, rest) == DEED(NONE) && deed(b, windows) == DEED(NONE)); b.pass(6000);
        CHECK(deed(b, pair) == DEED(CONFIRMED) && deed(b, window[first]) == DEED(CONFIRMED) && deed(b, window[first + 1]) == DEED(CONFIRMED) && deed(b, window[2 - first]) == DEED(NONE) && deed(b, window[3 - first]) == DEED(NONE));
        CHECK(int(one(b, pair).stands) == STANDS(CLOSED) && int(one(b, pair).close_reach) == REACH(AT_END) && int(one(b, windows).stands) == STANDS(OPEN_PARTLY));
        CHECK(b.car->log().size() > before);
        for (const auto& path : asked(b, before)) CHECK((path == at[first] + "Window.Switch" || path == at[first + 1] + "Window.Switch"));
        CHECK(b.cabin.open(pair, b.now) == Answer::Ok); b.pass(6000); CHECK(deed(b, pair) == DEED(CONFIRMED) && int(one(b, pair).stands) == STANDS(OPEN_WHOLLY));
        b.car->unknown(at[first] + "Window.Position", true); b.pass(100);       // one is not known: the other goes, and the pair is not said to be done
        CHECK(b.cabin.close(pair, b.now) == Answer::Ok && deed(b, window[first]) == DEED(REFUSED)); b.pass(6000); CHECK(deed(b, pair) == DEED(REFUSED) && deed(b, window[first + 1]) == DEED(CONFIRMED));
        b.stand(NOT_KNOWN); before = b.car->log().size();
        CHECK(b.cabin.open(pair, b.now) == Answer::Refused && deed(b, pair) == DEED(REFUSED) && b.car->log().size() == before);
    }
    {   // all are being closed, and the front ones are to open: the front ones are of the later deed, and the rear ones go on
        Bench b;
        stand(b, {80, 80, 80, 80});
        CHECK(b.cabin.close(windows, b.now) == Answer::Ok); b.pass(700);
        CHECK(b.cabin.open("front windows", b.now) == Answer::Ok && deed(b, "front windows") == DEED(ASKED)); b.pass(100);
        CHECK(deed(b, windows) == DEED(ASKED));     // for the rear ones
        b.pass(8000);
        CHECK(deed(b, windows) == DEED(OVERTAKEN) && deed(b, "front windows") == DEED(CONFIRMED) && deeds(b, window, {DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED)}));
        CHECK(int(one(b, "front windows").stands) == STANDS(OPEN_WHOLLY) && int(one(b, "rear windows").stands) == STANDS(CLOSED) && deed(b, "rear windows") == DEED(NONE));
        // and the other way round: all of them after a pair
        CHECK(b.cabin.open("rear windows", b.now) == Answer::Ok); b.pass(700); CHECK(b.cabin.close(windows, b.now) == Answer::Ok); b.pass(100); CHECK(deed(b, "rear windows") == DEED(OVERTAKEN)); b.pass(8000);
        CHECK(deed(b, windows) == DEED(CONFIRMED) && int(one(b, windows).stands) == STANDS(CLOSED));
    }
    // The doors: parked only, never opened together, and neither the trunk nor the hood is one of them.
    const std::string others[] = {"Vehicle.Body.Trunk.Rear.", "Vehicle.Body.Hood."};
    const auto open = [&](Bench& b) { for (const auto& path : at) b.hand(path + "IsOpen", 1); for (const auto& path : others) b.hand(path + "IsOpen", 1); b.pass(100); };
    {
        Bench b;
        open(b); b.hand(at[2] + "IsOpen", 0); b.hand(at[0] + "IsLocked", 1); b.pass(100);     // one is closed, and what is locked is shut all the same
        const auto before = b.car->log().size();
        CHECK(int(one(b, doors).stands) == STANDS(OPEN_PARTLY) && int(one(b, doors).close_reach) == REACH(FREE) && int(one(b, doors).open_reach) == REACH(FIXED) && !one(b, doors).locked_count);
        CHECK(b.cabin.close(doors, b.now) == Answer::Ok && deed(b, doors) == DEED(ASKED) && deeds(b, door, {DEED(ASKED), DEED(ASKED), DEED(CONFIRMED), DEED(ASKED)})); b.pass(2000);
        CHECK(deeds(b, door, {DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED), DEED(CONFIRMED)}) && b.at(others[0] + "IsOpen") == 1 && b.at(others[1] + "IsOpen") == 1 && deed(b, "trunk") == DEED(NONE) && deed(b, "hood") == DEED(NONE));
        CHECK(deed(b, doors) == DEED(CONFIRMED) && int(one(b, doors).stands) == STANDS(CLOSED) && int(one(b, doors).close_reach) == REACH(AT_END) && int(one(b, doors).open_reach) == REACH(FIXED));
        for (const auto& path : asked(b, before)) CHECK(path.starts_with(Door) && path.ends_with("Side.Switch") && !path.starts_with(at[2]));
        const auto then = b.car->log().size();
        CHECK(b.cabin.open(doors, b.now) == Answer::NoSuch && b.car->log().size() == then && deed(b, door[0]) == DEED(CONFIRMED));
    }
    for (const auto& [motion, why] : {std::pair{int(DRIVES), REACH(MOVES)}, {int(READY), REACH(NOT_PARKED)}, {int(NOT_KNOWN), REACH(BARRED)}}) {     // a moving car: none of them, and why
        Bench b;
        open(b); b.stand(motion); b.pass(100);
        const auto before = b.car->log().size();
        CHECK(b.cabin.close(doors, b.now) == Answer::Refused && deeds(b, door, {DEED(REFUSED), DEED(REFUSED), DEED(REFUSED), DEED(REFUSED)}) && b.car->log().size() == before);
        for (const auto& name : door) CHECK(int(one(b, name).close_reach) == why);
        CHECK(int(one(b, doors).close_reach) == why && int(one(b, doors).open_reach) == REACH(FIXED) && int(one(b, doors).stands) == STANDS(OPEN) && deed(b, doors) == DEED(REFUSED));
    }
}

// Charging is read, and nobody can ask for it.
static void charging() {
    Bench b;
    for (const auto& one : cabin::rows()) if (one.row.path.starts_with("Vehicle.Powertrain.")) CHECK(!one.row.settable);
    const std::string battery = "Vehicle.Powertrain.TractionBattery.";
    b.hand(battery + "StateOfCharge.Displayed", 63.6f); b.hand(battery + "Charging.ChargeLimit", 80); b.hand(battery + "Charging.TimeToComplete", 86400); b.hand(battery + "Charging.Timer.Mode", 1);
    b.car->hand(battery + "Charging.Timer.Time", std::string("2026-12-26T05:00:00+00:00")); b.pass(100);
    auto c = b.is().charge;
    CHECK(c.percent[0] == 64 && c.limit[0] == 80 && c.seconds_left[0] == 86400 && c.timer == 2 && std::string(c.time) == "2026-12-26T05:00:00+00:00" && c.cable_count && !c.cable[0]);
    b.car->unknown(battery + "Charging.Timer.Mode", true); b.car->unknown(battery + "Charging.ChargeLimit", true); b.pass(100); c = b.is().charge;
    CHECK(c.timer == 0 && !c.limit_count && c.percent_count);
}

static void failing() {
    Bench b;
    const std::string left = Door + "Row1.DriverSide.Window.Position";
    for (const float to : {-1.f, 101.f, NAN, INFINITY}) CHECK(b.move(PART(LEFT_WINDOW), to) == Answer::Invalid);
    CHECK(b.move(PART(NO_PART), 0) == Answer::Invalid && b.move(system_cabin_management_CabinPart(77), 0) == Answer::Invalid);
    b.car->ways(Ways::Refuses); CHECK(b.move(PART(LEFT_WINDOW), 50) == Answer::Ok); b.pass(200); CHECK(b.request(PART(LEFT_WINDOW)).phase == Refused);
    b.pass(5000); CHECK(!b.is().requests_count);
    b.car->ways(Ways::Silent); CHECK(b.move(PART(LEFT_WINDOW), 50) == Answer::Ok && b.move(PART(HOOD), 100) == Answer::Ok); b.pass(3300);
    CHECK(b.request(PART(LEFT_WINDOW)).phase == NotDone && b.request(PART(HOOD)).phase == Moving); b.pass(7000); CHECK(b.request(PART(HOOD)).phase == NotDone); b.pass(4300); CHECK(!b.is().requests_count);
    b.car->ways(Ways::Obeys);
    // a hand on the car's own switch, the other way
    b.hand(left, 50); b.pass(100); CHECK(b.move(PART(LEFT_WINDOW), 100) == Answer::Ok); b.pass(1000); b.hand(left, 0, false); b.pass(1500); CHECK(!b.is().requests_count); b.pass(2500); CHECK(b.at(left) == 0);
    b.car->ways(Ways::Away); b.pass(100); CHECK(!b.is().can && !b.is().body.hood_count && b.move(PART(LEFT_WINDOW), 50) == Answer::Refused);
    Service nothing({}, true); nothing.look(b.now); CHECK(!nothing.state().stand_in && !nothing.state().can && nothing.move({PART(HOOD), WHO(NOBODY), 100, false}, b.now) == Answer::Refused);
}

int main() {
    openings();
    doors();
    seats();
    shutting();
    driving();
    charging();
    nina();
    ninasDoors();
    childLock();
    ninasFour();
    partway();
    failing();
    std::printf("%s, %d failures\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}
