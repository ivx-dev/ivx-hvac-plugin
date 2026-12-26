#include "state.h"

#include <cmath>

namespace climate {
namespace {

int source(const State& s, int z) { return s.sync ? 0 : z; }

void endMode(State& s) {
    s.mode = Mode::None;
    s.modeFan = 0;
    s.woke = s.modeCoolingOff = false;
}
void beginMode(const Vehicle& v, State& s, Mode mode) {     // T30, T32
    if (!s.power) s.power = s.woke = true;
    s.mode = mode;
    s.modeFan = int8_t(v.fanSteps);
    s.modeCoolingOff = false;
}
void leaveSync(State& s) {      // nothing moves: every station keeps what it had from the driver's
    for (int z = 1; z < Stations; ++z) {
        s.temperature[z] = s.temperature[0];
        s.fan[z] = s.fan[0];
        s.air[z] = s.air[0];
    }
    s.sync = false;
}
bool onlyOther(const State& s, int station) { return s.sync && station > 0; }   // a hand on a station that follows

template <class F> void each(const State& s, int station, F f) {
    if (station != Event::Both) return f(source(s, station));
    for (int z = 0; z < (s.sync ? 1 : Stations); ++z) f(z);
}

Outcome temperature(const Vehicle& v, State& s, const Event& e) {
    const bool by = e.kind == Event::TemperatureBy;
    if (!by && (e.value < 0 || e.value > v.temperatures())) return {3, Refused::OutOfRange};
    int rule = 3;
    if (s.mode == Mode::MaxCooling) endMode(s), rule = 1;
    if (onlyOther(s, e.station)) leaveSync(s), rule = 2;
    each(s, e.station, [&](int z) { s.temperature[z] = int8_t(std::clamp(by ? s.temperature[z] + e.value : e.value, 0, v.temperatures())); });
    return {rule};
}

Outcome fan(const Vehicle& v, State& s, const Automatic& a, const Event& e) {
    const bool by = e.kind == Event::FanBy;
    const auto within = [&](int step) { return int8_t(std::clamp(step, 1, v.fanSteps)); };
    const auto stationsOff = [&](bool off) { for (int z = 0; z < Stations; ++z) if (e.station == Event::Both || e.station == z) s.stationOff[z] = off; };
    if (!by && e.value <= 0) {
        if (!s.power) return {8};
        endMode(s);         // inside one no station is off
        stationsOff(true);
        if (std::ranges::all_of(s.stationOff, [](bool off) { return off; })) {
            s.power = false;
            s.stationOff.fill(false);
        }
        return {8};
    }
    int rule = 7;
    if (!s.power) {
        s.power = true;
        stationsOff(false);
        if (by) return {4};     // the first press wakes it, with the fan it had
        rule = 4;
    }
    if (s.mode != Mode::None) {
        s.modeFan = within(by ? s.modeFan + e.value : e.value);
        stationsOff(false);
        return {5};
    }
    if (onlyOther(s, e.station)) leaveSync(s), rule = 6;
    leaveAutomatic(s, a, FanF);
    each(s, e.station, [&](int z) { s.fan[z] = within(by ? s.fan[z] + e.value : e.value); });
    stationsOff(false);
    return {rule};
}

Outcome air(const Vehicle& v, State& s, const Automatic& a, const Event& e) {
    const uint8_t chosen = uint8_t(e.value & (Face | Floor | Screen));
    if (!chosen || (!v.combines && (chosen & (chosen - 1)))) return {12, Refused::OutOfRange};
    // What is shown counts, also where a mode shows it and ends with this (I13). The last direction stays, and so does the mode.
    const auto shown = effective(s, a).air;
    if (e.kind == Event::ToggleAir && v.combines && e.station != Event::Both && shown[e.station] == chosen) return {12, Refused::LastDirection};
    int rule = s.power ? 12 : 9;
    if (s.mode != Mode::None) endMode(s), rule = 10;
    if (onlyOther(s, e.station)) leaveSync(s), rule = rule == 12 ? 11 : rule;
    leaveAutomatic(s, a, AirF);
    each(s, e.station, [&](int z) {
        const uint8_t next = e.kind == Event::SetAir || !v.combines ? chosen : shown[z] ^ chosen;
        if (next) s.air[z] = next;
    });
    return {rule};
}

}  // namespace

void leaveAutomatic(State& s, const Automatic& a, uint8_t functions) {
    functions &= s.automatic;
    for (int z = 0; z < Stations; ++z) {
        if (functions & FanF) s.fan[z] = a.fan[source(s, z)];
        if (functions & AirF) s.air[z] = a.air[source(s, z)];
    }
    if (functions & CoolingF) s.cooling = a.cooling;
    if (functions & IntakeF) s.recirculation = a.recirculation;
    s.automatic &= uint8_t(~functions);
}

Effective effective(const State& s, const Automatic& a) {
    const bool cold = s.mode == Mode::MaxCooling, clear = s.mode == Mode::MaxDefrost, any = cold || clear;
    Effective e{};
    for (int z = 0; z < Stations; ++z) {
        const int from = source(s, z);
        e.temperature[z] = cold ? int8_t(0) : s.temperature[from];
        e.fan[z] = any ? s.modeFan : s.automatic & FanF ? a.fan[from] : s.fan[from];
        e.air[z] = cold ? uint8_t(Face) : clear ? uint8_t(Screen) : s.automatic & AirF ? a.air[from] : s.air[from];
    }
    // Maximum defrost has nothing of the compressor: the car has none to ask for. It stays as it was set (the owner, 26 Dec 2026).
    e.cooling = cold ? !s.modeCoolingOff : s.automatic & CoolingF ? a.cooling : s.cooling;
    e.recirculation = cold || (!clear && (s.automatic & IntakeF ? a.recirculation : s.recirculation));
    e.front = clear || s.front;
    return e;
}

Asked asked(const State& s, const Automatic& a) {
    const Effective e = effective(s, a);
    Asked q{e.temperature, e.fan, e.air, s.power && e.cooling, e.front, s.rear, {}};
    for (int z = 0; z < Stations; ++z)
        if (!s.power || (s.stationOff[z] && s.mode == Mode::None)) q.fan[z] = 0;      // a mode covers it
    if (s.power) q.recirculation = e.recirculation;
    return q;
}

Outcome apply(const Vehicle& v, State& s, const Automatic& a, const Event& e, bool cabinKnown) {
    switch (e.kind) {
    case Event::Temperature:
    case Event::TemperatureBy: return temperature(v, s, e);
    case Event::Fan:
    case Event::FanBy: return fan(v, s, a, e);
    case Event::ToggleAir:
    case Event::SetAir: return air(v, s, a, e);
    case Event::Cooling: {
        // Under maximum defrost the key is the setting's, and the mode stays (L4a is no more: modeCoolingOff stays false).
        if (s.power && s.mode == Mode::MaxDefrost) return leaveAutomatic(s, a, CoolingF), s.cooling = !effective(s, a).cooling, Outcome{15};
        const bool next = !effective(s, a).cooling;     // I13: what is lit goes out
        const int rule = !s.power ? 13 : s.mode == Mode::MaxCooling ? 14 : 16;
        endMode(s);
        leaveAutomatic(s, a, CoolingF);
        s.cooling = next;
        return {rule};
    }
    case Event::Recirculation: {
        if (s.mode == Mode::MaxDefrost) return {17, Refused::FogsTheScreen};
        const bool next = !effective(s, a).recirculation;
        const int rule = s.mode == Mode::MaxCooling ? 18 : 19;
        endMode(s);
        leaveAutomatic(s, a, IntakeF);
        s.recirculation = next;
        return {rule};
    }
    case Event::Rear: return s.rear = !s.rear, Outcome{20};
    case Event::Front: {
        const bool ends = s.mode == Mode::MaxDefrost && !e.value;
        if (ends) endMode(s);
        s.front = e.value;
        return {ends ? 21 : 22};
    }
    case Event::Auto:
        // only an AUTO that is at work is switched off; under a mode or without power the key begins it (T26)
        if (s.automatic == AllF && s.power && s.mode == Mode::None) return leaveAutomatic(s, a, AllF), Outcome{24};
        if (!cabinKnown) return {25, Refused::CabinUnknown};
        endMode(s);
        s.power = true;
        s.stationOff.fill(false);
        s.automatic = AllF;
        return {26};
    case Event::Sync:
        if (s.sync) return leaveSync(s), Outcome{28};
        return s.sync = true, Outcome{27};
    case Event::MaxCooling:
    case Event::MaxDefrost: {
        const Mode mode = e.kind == Event::MaxCooling ? Mode::MaxCooling : Mode::MaxDefrost;
        const int rule = mode == Mode::MaxCooling ? 29 : 31;
        if (s.mode != mode) return beginMode(v, s, mode), Outcome{rule + 1};
        if (s.woke) s.power = false;
        endMode(s);
        return {rule};
    }
    case Event::Power:
        if (s.power) return endMode(s), s.power = false, Outcome{33};
        s.power = true;
        s.stationOff.fill(false);
        return {34};
    }
    return {};
}

// --- automatic, section 8. Its numbers are to be tuned on a vehicle.
namespace {
int fanFor(const Vehicle& v, double d) {
    const double far = std::abs(d);
    const int n = v.fanSteps, middle = (n + 1) / 2;
    return std::clamp(far >= 6 ? n : far >= 4 ? n - 2 : far >= 2 ? middle : far >= 1 ? middle - 1 : 2, 1, n);
}
uint8_t airFor(const Vehicle& v, double d) { return d >= 1 ? Floor : d <= -1 || !v.combines ? Face : Face | Floor; }
// It stays where it is until `d` is more than half a degree out of its band.
template <class T, class F> T held(T is, double d, F rule) { return rule(d - 0.5) == is || rule(d) == is || rule(d + 0.5) == is ? is : T(rule(d)); }
}  // namespace

void Comfort::begin(const State& s, double cabin, double now) {
    now_.cooling = s.cooling;
    now_.recirculation = s.recirculation;
    for (int z = 0; z < Stations; ++z) now_.fan[z] = 0, now_.air[z] = 0;
    changed_.fill(now - 1000);
    step(s, cabin, now);
}

void Comfort::hand(const State& s, double cabin, double now) {
    changed_.fill(now - 1000);
    step(s, cabin, now);
}

void Comfort::step(const State& s, double cabin, double now) {
    auto set = [&, i = 0](auto& value, auto next) mutable {
        double& last = changed_[i++];
        if (value != next && now - last >= 20) value = next, last = now;
    };
    for (int z = 0; z < Stations; ++z) {
        const int t = s.temperature[source(s, z)];
        const double d = vehicle_.degrees(t) - cabin;
        const auto wanted = [&](double x) { return int8_t(fanFor(vehicle_, x)); };
        set(now_.fan[z], t == 0 || t == vehicle_.temperatures() ? int8_t(vehicle_.fanSteps) : now_.fan[z] ? held(now_.fan[z], d, wanted) : wanted(d));
        const auto to = [&](double x) { return airFor(vehicle_, x); };
        set(now_.air[z], now_.air[z] ? held(now_.air[z], d, to) : to(d));
    }
    const double d = vehicle_.degrees(s.temperature[0]) - cabin;    // the cabin has one compressor and one intake: the driver's
    set(now_.cooling, d <= -0.5 || (d < 1 && now_.cooling));
    set(now_.recirculation, d <= -6 || (d <= -4 && now_.recirculation));
}

}  // namespace climate
