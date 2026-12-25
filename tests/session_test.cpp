// The climate with a vehicle (plugins/hvac/core/session.h): the rules R, V and B by example, then a car that obeys, refuses, is silent
// or goes away, with fingers and hands at random. The time is made here.
#include "session.h"
#include "sim.h"
#include "signals.h"

#include <cstdio>
#include <random>

using namespace climate;
using namespace std::chrono_literals;
using E = Event;
using Ways = vehicle::SimCar::Ways;

static int failures = 0;
#define CHECK(what) do { if (!(what) && ++failures <= 20) std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what); } while (0)

struct Drive {
    Vehicle v;
    vehicle::SimCar car{climate::rows()};
    Session s;
    Session::Time now{1000s};
    int sends = 0;
    int slow = 0;       // ticks until a Databroker's answer
    std::vector<std::pair<int, Session::Send>> answers;

    explicit Drive(std::optional<Session::Stored> stored = {}, State is = {}) : s(v, stored) {
        const auto q = asked(is, {});
        for (int z = 0; z < 2; ++z) set(z, q.temperature[z]), set(2 + z, q.fan[z]), set(4 + z, q.air[z]);
        set(Compressor, q.cooling), set(Intake, effective(is, {}).recirculation), set(FrontHeater, q.front), set(RearHeater, q.rear);
        car.hand("Vehicle.Cabin.HVAC.AmbientAirTemperature", 24);
        run(1);
    }
    float raw(int i, int value) const { return isTemperature(i) ? float(v.degrees(value)) : isFan(i) ? float(v.percent(value)) : isAir(i) ? float(value - 1) : float(value); }
    void set(int i, int value) { car.hand(car.row(size_t(i)).path, raw(i, value)); }   // a hand in the car
    void run(int ticks) {
        for (; ticks > 0; --ticks) {
            now += 100ms;
            car.tick(now);
            Values values;
            for (int i = 0; i < Signals; ++i)
                if (const auto r = car.at(size_t(i)))
                    values[size_t(i)] = isTemperature(i) ? int(std::lround((r->value - v.lowest) / v.degreeStep)) : isFan(i) ? v.step(int(r->value)) : int(r->value) + isAir(i);
            const auto inside = car.at(Signals);
            s.report(values, inside ? std::optional<double>(inside->value) : std::nullopt, now);
            hand();
        }
    }
    void hand() {
        for (auto& [left, one] : answers) if (left-- <= 0) s.sent(one.signal, one.number, car.ask(size_t(one.signal), raw(one.signal, one.value), now) == vehicle::Sent::Taken);
        std::erase_if(answers, [](const auto& one) { return one.first < 0; });
        for (const auto& one : s.take()) ++sends, answers.push_back({slow, one});
    }
    Outcome press(E e, int ticks = 0) { const auto o = s.event(e, now); hand(); run(ticks); return o; }
    bool followed() const { for (int i = 0; i < Signals; ++i) if (s.missing(i) || s.waiting(i)) return false; return true; }
};

static State some() {
    State s;
    s.temperature = {10, 16};
    s.fan = {2, 5};
    s.air = {Face, Floor};
    s.cooling = true;
    return s;
}

static Session::Stored kept(const State& s, const Automatic& a = {}) {
    const auto q = asked(s, a);
    return {s, a, {q.temperature[0], q.temperature[1], q.fan[0], q.fan[1], q.air[0], q.air[1], q.cooling, q.recirculation, q.front, q.rear}};
}

static void examples() {
    {   // B2: the vehicle's report is the setting, and nothing is asked
        Drive d({}, some());
        CHECK(d.s.state() == some() && d.sends == 0);
        d.press({E::TemperatureBy, 1, 0});
        CHECK(d.s.waiting(0) && d.s.shown(0) == 11);        // R1: on its way
        d.run(5);
        CHECK(!d.s.waiting(0) && d.s.shown(0) == 11 && d.sends == 1 && d.followed());
    }
    {   // B2: the climate is off, or one station
        State off = some(); off.power = false;
        Drive d({}, off);
        CHECK(!d.s.state().power && d.s.state().fan[0] == 4 && d.s.state().temperature == off.temperature);
        State one = some(); one.stationOff[1] = true;
        Drive e({}, one);
        CHECK(e.s.state().power && e.s.state().stationOff[1] && e.followed() && e.sends == 0);
    }
    {   // B1: as it was stored; a hand meanwhile wins, and ends a mode by the ordinary rules
        const Vehicle v; State mode = some();
        apply(v, mode, {}, {E::MaxCooling});
        Drive same(kept(mode), mode);
        CHECK(same.s.state() == mode && same.sends == 0);
        same.press({E::MaxCooling}, 10);
        CHECK(same.s.state() == some() && same.followed());
        State turned = mode; turned.mode = Mode::None; turned = some(); turned.temperature[0] = 12;
        Drive d(kept(mode), turned);
        CHECK(d.s.state().mode == Mode::None && d.s.state().temperature[0] == 12 && d.s.state().fan == some().fan);
    }
    {   // B1: automatic goes on where it was
        State s = some(); s.automatic = AllF;
        const Automatic a{{5, 4}, {Face, Face}, true, false};
        State car = some(); car.fan = {5, 4}; car.air = {Face, Face};
        Drive d(kept(s, a), car);
        CHECK(d.s.state().automatic == AllF);
    }
    {   // R3: refused, and not seen: the setting is the reported one again; nothing is asked again
        Drive d({}, some());
        d.car.ways(Ways::Refuses);
        d.press({E::TemperatureBy, 1, 0}, 2);
        const auto f = d.s.failures();
        CHECK(f.size() == 1 && f[0].phase == Session::Phase::Refused && d.s.state() == some() && d.sends == 1);
        d.car.ways(Ways::Silent);
        d.press({E::FanBy, 1, 1}, 25); CHECK(d.s.waiting(PassengerFan) && d.s.shown(PassengerFan) == 6);
        d.run(10); CHECK(!d.s.waiting(PassengerFan) && d.s.state() == some() && d.sends == 2);
        CHECK(d.s.failures().size() == 1);
        d.press({E::Power}, 40); CHECK(!d.s.state().power && d.s.missing(DriverFan) && d.s.missing(Compressor));      // R5
    }
    {   // SYNC, which the passenger's side did not follow (R5); as it ends, that side is what it is
        Drive d({}, some());
        d.car.ways(Ways::Refuses);
        d.press({E::Sync}, 5); CHECK(d.s.state().sync && d.s.missing(PassengerTemperature) && !d.s.missing(DriverTemperature));
        d.press({E::Sync}, 5); CHECK(!d.s.state().sync && d.s.state() == some() && d.followed());
    }
    {   // R4: a mode stays, and says what did not follow; its key ends it
        Drive d({}, some());
        d.car.ways(Ways::Refuses);
        d.press({E::MaxDefrost}, 40);
        CHECK(d.s.state().mode == Mode::MaxDefrost && d.s.missing(FrontHeater) && d.sends == 5);        // the compressor was on, the intake open
        d.car.ways(Ways::Obeys);
        d.press({E::MaxDefrost}, 10);
        CHECK(d.s.state() == some() && d.followed());
    }
    {   // V1: a hand in the car is the event that a finger would be
        Drive d({}, some());
        d.press({E::MaxCooling}, 10); CHECK(d.followed());
        d.set(DriverTemperature, 12); d.run(10);
        CHECK(d.s.state().mode == Mode::None && d.s.state().temperature == (std::array<int8_t, 2>{12, 16}) && d.followed());
        d.press({E::Sync}, 10); d.set(PassengerFan, 6); d.run(10);
        CHECK(!d.s.state().sync && d.s.state().fan == (std::array<int8_t, 2>{2, 6}) && d.followed());
        d.set(DriverFan, 0); d.set(PassengerFan, 0); d.run(10); CHECK(!d.s.state().power);
        d.set(DriverFan, 3); d.run(10); CHECK(d.s.state().power && d.s.state().fan[0] == 3 && d.followed());
        d.set(FrontHeater, 1); d.run(3); CHECK(d.s.state().front && d.s.state().mode == Mode::None);
    }
    {   // its own key for the compressor while the climate is off: one hand, not one a tick (gap 8)
        Drive d({}, some());
        d.press({E::Power}, 10);
        const int before = d.sends; const bool was = d.s.state().cooling;
        d.set(Compressor, 1); d.run(50);
        CHECK(d.sends == before && d.s.state().cooling == was && !d.s.state().power);
    }
    for (int slow : {0, 1, 4}) {   // fast there and back: the vehicle comes by our own values, and none is a hand
        Drive d({}, some());
        d.slow = slow;
        for (int i = 0; i < 3; ++i) d.press({E::MaxCooling}, 1);
        d.run(50); CHECK(d.s.state().mode == Mode::MaxCooling && d.followed());
        for (int i = 0; i < 3; ++i) d.press({E::MaxCooling}, 2);
        d.run(50); CHECK(d.s.state() == some() && d.followed());
        for (int i = 0; i < 5; ++i) d.press({E::TemperatureBy, 1, 0});
        d.run(50); CHECK(d.s.state().temperature[0] == 15 && d.followed());
    }
    {   // V3, V4: gone and back
        Drive d({}, some());
        d.car.ways(Ways::Away); d.run(20);
        CHECK(d.s.blind() && d.s.state() == some());
        d.car.ways(Ways::Silent); d.run(2); d.press({E::MaxCooling}, 40); CHECK(d.s.missing(DriverFan));
        d.car.ways(Ways::Away); d.run(5); d.car.ways(Ways::Obeys);
        d.run(15); CHECK(d.s.state().mode == Mode::MaxCooling && d.followed());
    }
    {   // automatic: it needs the air inside, and ends without it, where it stands
        Drive d({}, some());
        d.press({E::Auto}, 20); CHECK(d.s.state().automatic == AllF && d.followed());
        const auto fan = d.s.shown(DriverFan);
        d.car.unknown("Vehicle.Cabin.HVAC.AmbientAirTemperature", true);
        d.run(250); CHECK(d.s.state().automatic == AllF);
        d.run(80); CHECK(!d.s.state().automatic && d.s.automaticLost() && d.s.state().fan[0] == fan);
        CHECK(d.press({E::Auto}).refused == Refused::CabinUnknown);
    }
    {   // the store
        const Vehicle v; const Automatic a{{5, 4}, {Floor, Face}, true, true};
        State state = some();
        apply(v, state, a, {E::MaxDefrost});
        const auto s = kept(state, a);
        const auto back = read(write(s), v);
        CHECK(back && back->state == s.state && back->automatic == s.automatic && back->asked == s.asked);
        for (const char* bad : {"", "power", "fan.driver 9\n", "garbage 1 2 3"}) CHECK(!read(bad, v));
        auto text = write(s); text += "fan.driver 0\n"; CHECK(!read(text, v));
        text = write(s) + "power 0\n"; CHECK(!read(text, v));       // a mode without power
    }
}

static void anyhow() {
    std::mt19937 random(7);
    const auto one_of = [&](int n) { return int(random() % unsigned(n)); };
    long events = 0, hands = 0;
    int shown = 0;
    for (int trip = 0; trip < 3000; ++trip) {
        Drive d(one_of(2) ? std::optional(kept(some())) : std::nullopt, some());
        d.slow = one_of(4);
        for (int i = 0; i < 40; ++i) {
            const int what = one_of(20);
            if (what < 12) {
                const auto kind = E::Kind(one_of(E::Power + 1));
                const int station = one_of(3) - 1;
                const int value = kind == E::TemperatureBy || kind == E::FanBy ? (one_of(2) ? 1 : -1) : kind == E::Temperature ? one_of(25) : kind == E::Fan ? one_of(8)
                                : kind == E::ToggleAir ? 1 << one_of(3) : kind == E::SetAir ? 1 + one_of(7) : one_of(2);
                if (kind == E::ToggleAir && station < 0) continue;
                d.press({kind, value, station}, one_of(8));
                ++events;
            } else if (what < 16) {
                const int s = one_of(Signals);
                d.set(s, isTemperature(s) ? one_of(25) : isFan(s) ? one_of(8) : isAir(s) ? 1 + one_of(7) : one_of(2));
                d.run(one_of(8));
                ++hands;
            } else if (what < 18) d.car.ways(Ways(one_of(4)));
            else d.run(one_of(45));
            CHECK(d.s.state().power || d.s.state().mode == Mode::None);
            CHECK(d.s.state().air[0] && d.s.state().air[1] && d.s.state().fan[0] >= 1 && d.s.state().fan[1] >= 1);
            CHECK(read(write(d.s.stored()), d.v));
        }
        // it comes to rest: nothing is on its way, nothing is asked any more
        d.run(80);
        if (d.s.state().automatic) continue;    // it goes on by itself
        const int sends = d.sends;
        const State rest = d.s.state();
        d.run(100);
        CHECK(d.sends == sends && d.s.state() == rest);
        // and with a car that obeys, a press of each brings all of it together
        d.car.ways(Ways::Obeys);
        d.run(20);
        d.press({E::Power}, 80); d.press({E::Power}, 80);
        d.press({E::MaxDefrost}, 80); d.press({E::MaxDefrost}, 80);
        if (!d.s.state().automatic) for (int s = 0; s < Signals; ++s) if (s != RearHeater && s != Intake && !(d.s.state().sync && s < Compressor && s % 2) && d.s.missing(s) && ++shown < 6) std::printf("trip %d signal %d wanted %d reported %d phase %d mode %d power %d sync %d\n", trip, s, *d.s.wanted(s), d.s.shown(s).value_or(-9), int(d.s.phase(s)), int(d.s.state().mode), d.s.state().power, d.s.state().sync), ++failures;
    }
    std::printf("3000 trips, %ld fingers, %ld hands\n", events, hands);
}

int main() {
    examples();
    anyhow();
    std::printf("%s, %d failures\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}
