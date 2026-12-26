// Walks the climate's state (presenter/state.h): every state that can be reached on a small vehicle with every event, then
// the real vehicle at random, and checks the invariants of the specification in each; then single rules by example.
#include "state.h"

#include <chrono>
#include <cstdio>
#include <random>
#include <set>
#include <unordered_map>
#include <vector>

using namespace climate;
using E = Event;

static int failures = 0;
#define CHECK(what) do { if (!(what) && ++failures <= 20) std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #what); } while (0)

static Automatic automaticFor(const Vehicle& v, const State& s) {  // fixed for a state: any would do
    Automatic a;
    for (int z = 0; z < Stations; ++z) {
        a.fan[z] = int8_t(1 + (s.temperature[z] + 1) % v.fanSteps);
        a.air[z] = s.temperature[z] ? Floor : Face;
    }
    if (s.sync) a.fan[1] = a.fan[0], a.air[1] = a.air[0];
    a.cooling = s.temperature[0] == 0;
    return a;
}
static bool settingsSame(const State& a, const State& b) {
    return a.temperature == b.temperature && a.fan == b.fan && a.air == b.air && a.cooling == b.cooling && a.recirculation == b.recirculation;
}

static void check(const Vehicle& v, const State& s, const E& e, const State& t, const Outcome& o) {
    const Automatic a = automaticFor(v, s), b = automaticFor(v, t);
    const Asked q = asked(t, b);
    const Effective x = effective(t, b);
    CHECK(o.rule > 0);                                                                                              // I1
    if (!t.power) { CHECK(q.fan[0] == 0 && q.fan[1] == 0 && !q.cooling && !q.recirculation); CHECK(t.mode == Mode::None); }     // I2
    if (t.sync) CHECK(x.temperature[0] == x.temperature[1] && x.fan[0] == x.fan[1] && x.air[0] == x.air[1]);        // I3
    for (int z = 0; z < Stations; ++z) {
        CHECK(t.air[z] && x.air[z]);                                                                                // I4
        CHECK(v.combines || !(t.air[z] & (t.air[z] - 1)));
        CHECK(t.fan[z] >= 1 && t.fan[z] <= v.fanSteps && t.temperature[z] >= 0 && t.temperature[z] <= v.temperatures());
        if (t.mode == Mode::MaxDefrost) CHECK(q.air[z] & Screen);                                                   // I5
    }
    if (t.mode == Mode::MaxDefrost) CHECK(q.front && q.recirculation == false);
    CHECK((t.mode == Mode::None) == (t.modeFan == 0));
    if (t.mode == Mode::None) CHECK(!t.woke && !t.modeCoolingOff);
    if (e.kind == E::MaxCooling || e.kind == E::MaxDefrost || e.kind == E::Power || e.kind == E::Rear || e.kind == E::Front) CHECK(settingsSame(s, t));  // I6
    if (o.refused != Refused::No) CHECK(s == t);
    if (s.mode == Mode::None && (e.kind == E::MaxCooling || e.kind == E::MaxDefrost)) {                             // I7
        State twice = t;
        apply(v, twice, b, e);
        CHECK(twice == s);
    }
    if (e.kind == E::Sync && s.sync) CHECK(effective(t, a) == effective(s, a));                                      // T28: nothing moves
    if (e.kind == E::Auto && o.rule == 24) CHECK(effective(t, a) == effective(s, a) && !t.automatic);                // T24
    if (e.kind == E::Rear) { State u = t; u.rear = s.rear; CHECK(u == s && t.rear != s.rear); }                      // T20
    if (e.kind == E::ToggleAir && v.combines && e.station >= 0 && o.refused == Refused::No)                         // I13
        CHECK((effective(t, a).air[e.station] ^ effective(s, a).air[e.station]) == e.value);
    if (t.mode != Mode::None) CHECK(q.fan[0] == t.modeFan && q.fan[1] == t.modeFan);                                // it covers a station that is off
    if (s.power && (e.kind == E::Cooling || (e.kind == E::Recirculation && o.refused == Refused::No)))               // a lit key goes out
        CHECK(e.kind == E::Cooling ? effective(t, a).cooling != effective(s, a).cooling : effective(t, a).recirculation != effective(s, a).recirculation);
}

static std::vector<E> events(const Vehicle& v, bool screenOnly) {
    std::vector<E> all;
    for (int z : {0, 1, E::Both}) {
        for (int by : {-1, 1}) all.push_back({E::TemperatureBy, by, z}), all.push_back({E::FanBy, by, z});
        for (int k = 1; k <= v.fanSteps; ++k) all.push_back({E::Fan, k, z});
        for (int d : {Face, Floor, Screen}) if (z != E::Both) all.push_back({E::ToggleAir, d, z});
        if (!screenOnly) all.push_back({E::Fan, 0, z}), all.push_back({E::Temperature, 0, z}), all.push_back({E::SetAir, Screen, z}), all.push_back({E::ToggleAir, Floor, z});
    }
    for (auto k : {E::Cooling, E::Recirculation, E::Rear, E::Auto, E::Sync, E::MaxCooling, E::MaxDefrost, E::Power}) all.push_back({k});
    if (!screenOnly) all.push_back({E::Front, 0}), all.push_back({E::Front, 1});
    return all;
}

static uint64_t key(const State& s) {
    uint64_t k = 0;
    const auto put = [&](unsigned value, int bits) { k = k << bits | value; };
    for (int z = 0; z < Stations; ++z) put(s.temperature[z], 5), put(s.fan[z], 3), put(s.air[z], 3), put(s.stationOff[z], 1);
    put(s.cooling, 1); put(s.recirculation, 1); put(s.front, 1); put(s.rear, 1); put(s.power, 1); put(unsigned(s.mode), 2); put(s.modeFan, 3);
    put(s.woke, 1); put(s.modeCoolingOff, 1); put(s.sync, 1); put(s.automatic, 4);
    return k;
}

static void walkAll() {
    const Vehicle v{2, 0, 1, 1, false};
    State first;
    first.temperature = {0, 0};
    first.fan = {1, 1};
    const auto reach = [&](const std::vector<E>& can, bool checking, std::vector<State>& found, std::unordered_map<uint64_t, uint32_t>& index, size_t& steps) {
        found = {first};
        index = {{key(first), 0}};
        for (size_t i = 0; i < found.size(); ++i)
            for (const E& e : can) {
                State t = found[i];
                const Outcome o = apply(v, t, automaticFor(v, t), e);
                if (checking) check(v, found[i], e, t, o);
                ++steps;
                if (index.emplace(key(t), uint32_t(found.size())).second) found.push_back(t);
            }
    };
    std::vector<State> all, screen;
    std::unordered_map<uint64_t, uint32_t> inAll, inScreen;
    size_t steps = 0, unused = 0;
    reach(events(v, false), true, all, inAll, steps);
    reach(events(v, true), false, screen, inScreen, unused);
    // I8: keys alone lead to every state that has no part only a voice or the car can ask for ...
    size_t missing = 0;
    for (const State& s : all) missing += !s.front && !s.stationOff[0] && !s.stationOff[1] && !inScreen.count(key(s));
    CHECK(missing == 0);
    // ... and from every state back to the first, but for the front defroster by itself, which has no key
    std::vector<char> home(all.size());
    for (size_t i = 0; i < all.size(); ++i) { State s = all[i]; s.front = false; home[i] = s == first; }
    const auto keys = events(v, true);
    size_t away = 0;
    for (bool more = true; more;) {
        more = false;
        away = 0;
        for (size_t i = all.size(); i--;) {
            for (size_t k = 0; k < keys.size() && !home[i]; ++k) {
                State t = all[i];
                apply(v, t, automaticFor(v, t), keys[k]);
                if (home[inAll.at(key(t))]) home[i] = more = true;
            }
            away += !home[i];
        }
    }
    CHECK(away == 0);
    std::printf("small vehicle: %zu states, %zu state-event pairs, all; %zu by keys alone\n", all.size(), steps, screen.size());
}

static void walkReal() {
    const Vehicle v;
    auto can = events(v, false);
    for (int t = 0; t <= v.temperatures(); ++t) can.push_back({E::Temperature, t, t % 3 - 1});
    for (int d = 1; d < 8; ++d) can.push_back({E::SetAir, d, d % 3 - 1});
    std::mt19937 random(1);
    State s;
    std::set<int> rules;
    const int steps = 5'000'000;
    for (int i = 0; i < steps; ++i) {
        const E e = can[random() % can.size()];
        const State before = s;
        const Outcome o = apply(v, s, automaticFor(v, s), e);
        rules.insert(o.rule);
        check(v, before, e, s, o);
    }
    for (int rule = 1; rule <= 34; ++rule) CHECK(rule == 23 || rule == 25 || rules.count(rule));    // 23 is no rule, 25 below
    std::printf("real vehicle: %d random steps, %zu rules met\n", steps, rules.size());
}

static void examples() {
    const Vehicle v;
    const Automatic a;
    const auto after = [&](State s, std::initializer_list<E> all) { for (const E& e : all) apply(v, s, a, e); return s; };
    const State set = after({}, {{E::Temperature, 10, 0}, {E::Temperature, 16, 1}, {E::Fan, 2, 0}, {E::Fan, 5, 1}});
    // power: off is every fan 0 and the compressor off; what was set is there again
    CHECK(after(set, {{E::Power}, {E::Power}}) == set);
    // the owner's six choices
    const State automatic = after(set, {{E::Auto}});
    CHECK(automatic.automatic == AllF);
    CHECK(after(automatic, {{E::FanBy, 1, 1}}).automatic == (AllF & ~FanF));
    CHECK(after(automatic, {{E::FanBy, 1, 1}}).fan == (std::array<int8_t, 2>{a.fan[0], int8_t(a.fan[1] + 1)}));
    const State together = after(set, {{E::Sync}});
    CHECK(effective(together, a).temperature[1] == 10);
    const State own = after(together, {{E::TemperatureBy, 1, 1}});
    CHECK(!own.sync && own.temperature[0] == 10 && own.temperature[1] == 11 && own.fan[1] == 2);
    CHECK(after(set, {{E::TemperatureBy, 1}}).temperature == (std::array<int8_t, 2>{11, 17}));
    CHECK(after(set, {{E::Temperature, 4}}).temperature == (std::array<int8_t, 2>{4, 4}));
    const State cold = after(set, {{E::MaxCooling}});
    CHECK(effective(cold, a).temperature[1] == 0 && effective(cold, a).fan[0] == 7 && effective(cold, a).recirculation);
    CHECK(after(cold, {{E::TemperatureBy, 1, 0}}) == after(set, {{E::TemperatureBy, 1, 0}}));
    CHECK(after(cold, {{E::Fan, 3, 0}}).mode == Mode::MaxCooling && effective(after(cold, {{E::Fan, 3, 0}}), a).fan[1] == 3);
    const State clear = after(set, {{E::MaxDefrost}});
    CHECK(after(clear, {{E::TemperatureBy, 1, 0}}).mode == Mode::MaxDefrost);
    CHECK(after(clear, {{E::Cooling}}).mode == Mode::MaxDefrost && effective(after(clear, {{E::Cooling}}), a).cooling != effective(clear, a).cooling);
    CHECK(effective(clear, a).cooling == effective(set, a).cooling && asked(clear, a).cooling == asked(set, a).cooling);    // the compressor is not the mode's
    CHECK(asked(after(set, {{E::Cooling}, {E::MaxDefrost}}), a).cooling == asked(after(set, {{E::Cooling}}), a).cooling);
    CHECK(after(clear, {{E::Recirculation}}) == clear);
    CHECK(after(clear, {{E::ToggleAir, Floor, 0}}).air[0] == (Screen | Floor) && after(clear, {{E::ToggleAir, Screen, 0}}) == clear);
    CHECK(after(clear, {{E::Fan, 0, 1}}).mode == Mode::None && asked(after(clear, {{E::Fan, 0, 1}}), a).fan == (std::array<int8_t, 2>{2, 0}));
    CHECK(after(set, {{E::Fan, 0, 1}, {E::MaxCooling}, {E::MaxCooling}}) == after(set, {{E::Fan, 0, 1}}));
    CHECK(after(automatic, {{E::MaxDefrost}, {E::Power}, {E::Power}}) == automatic);
    const State off = after(set, {{E::Power}});
    CHECK(after(off, {{E::FanBy, 1, 0}}) == set);                                           // the first press only wakes it
    CHECK(after(off, {{E::Fan, 6, 0}}).power && after(off, {{E::Fan, 6, 0}}).fan[0] == 6);
    for (auto k : {E::Auto, E::MaxCooling, E::MaxDefrost}) CHECK(after(off, {{k}}).power);
    for (const E& e : {E{E::Rear}, E{E::Cooling}, E{E::Recirculation}, E{E::TemperatureBy, 1, 0}, E{E::ToggleAir, Floor, 0}, E{E::Sync}}) CHECK(!after(off, {e}).power && after(off, {e}) != off);
    // a mode over another; one that woke the climate
    CHECK(after(set, {{E::MaxCooling}, {E::MaxDefrost}, {E::MaxDefrost}}) == set);
    CHECK(after(off, {{E::MaxDefrost}, {E::MaxDefrost}}) == off);
    CHECK(after(off, {{E::MaxDefrost}, {E::MaxCooling}, {E::MaxCooling}}) == off);
    CHECK(after(off, {{E::MaxCooling}, {E::TemperatureBy, 1, 0}}).power);
    // unequal zones, a mode, SYNC, the mode's end: the prototype put the unequal ones back
    const State fault = after(set, {{E::MaxCooling}, {E::Sync}, {E::MaxCooling}});
    CHECK(fault.sync && effective(fault, a).temperature[0] == effective(fault, a).temperature[1]);
    // a station off by itself; all of them
    CHECK(asked(after(set, {{E::Fan, 0, 1}}), a).fan == (std::array<int8_t, 2>{2, 0}));
    CHECK(!after(set, {{E::Fan, 0, 1}, {E::Fan, 0, 0}}).power);
    // refused
    State s = set;
    CHECK(apply(v, s, a, {E::Auto}, false).refused == Refused::CabinUnknown && s == set);
    CHECK(apply(v, s, a, {E::ToggleAir, Face, 0}).refused == Refused::LastDirection && s == set);
    CHECK(apply(v, s, a, {E::Temperature, 25, 0}).refused == Refused::OutOfRange && s == set);
    // percent and steps, there and back
    for (int k = 0; k <= v.fanSteps; ++k) CHECK(v.step(v.percent(k)) == k);
    CHECK(v.percent(7) == 100 && v.percent(1) == 14 && v.step(1) == 1 && v.degrees(12) == 22);
}

static void comfort() {
    const Vehicle v;
    Comfort c(v);
    State s;    // 22 degrees
    c.begin(s, 30, 0);
    CHECK(c.now().fan[0] == 7 && c.now().air[0] == Face && c.now().cooling && c.now().recirculation);
    c.step(s, 27.6, 5);
    CHECK(c.now().fan[0] == 7);     // too soon
    c.step(s, 27.4, 20);
    CHECK(c.now().fan[0] == 5 && c.now().recirculation);
    c.step(s, 27.9, 45);
    CHECK(c.now().fan[0] == 5);     // no hunting about the border
    c.step(s, 22, 70);
    CHECK(c.now().fan[0] == 2 && c.now().air[0] == (Face | Floor) && !c.now().recirculation);
    c.begin(s, 10, 100);
    CHECK(c.now().fan[0] == 7 && c.now().air[0] == Floor && !c.now().cooling);
    s.temperature[0] = 20; c.hand(s, 10, 101);
    CHECK(c.now().fan[0] == 7);
    s.temperature[0] = 0; c.begin(s, 20, 150); s.temperature[0] = 8; c.hand(s, 20, 151);
    CHECK(c.now().fan[0] == 2);     // a person is not made to wait
    s.temperature[0] = 12;
    // the cabin swings by 0.4 about a border: nothing follows it
    c.begin(s, 24.1, 200);
    const Automatic is = c.now();
    for (int i = 0; i < 100; ++i) { c.step(s, 24.1 + (i % 2 ? 0.2 : -0.2), 205 + 5 * i); CHECK(c.now() == is); }
}

int main(int argc, char**) {
    const auto start = std::chrono::steady_clock::now();
    examples();
    comfort();
    walkReal();
    if (argc > 1) walkAll();        // "all": over a minute
    std::printf("%s, %d failures, %.1f s\n", failures ? "FAILED" : "passed", failures, std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    return failures ? 1 : 0;
}
