#include "session.h"

#include <sstream>

namespace climate {

using namespace std::chrono_literals;

constexpr auto Echo = 3s;

Session::Session(const Vehicle& vehicle, const std::optional<Stored>& stored) : vehicle_(vehicle), comfort_(vehicle), learning_(!stored) {
    if (stored) {
        state_ = stored->state;
        comfort_.restore(stored->automatic);
    } else {
        state_.temperature.fill(0);
        state_.fan.fill(int8_t((vehicle.fanSteps + 1) / 2));
        state_.power = false;
    }
    atWork_ = state_.automatic && state_.power && state_.mode == Mode::None;
    wanted_ = last_ = stored ? stored->asked : asked();
}

Values Session::asked() const {
    const auto q = climate::asked(state_, comfort_.now());
    Values v{q.temperature[0], q.temperature[1], q.fan[0], q.fan[1], q.air[0], q.air[1], q.cooling, {}, q.front, q.rear};
    if (q.recirculation) v[Intake] = *q.recirculation;
    return v;
}

// The state itself holds the signal where it is, so that a vehicle which did not follow does not change a setting.
bool Session::holds(int s) const {
    const uint8_t function = isFan(s) ? FanF : isAir(s) ? AirF : s == Compressor ? CoolingF : s == Intake ? IntakeF : 0;
    if (state_.mode == Mode::MaxCooling && s != FrontHeater && s != RearHeater) return true;
    if (state_.mode == Mode::MaxDefrost && !isTemperature(s) && s != RearHeater && s != Compressor) return true;
    if (!state_.power && (isFan(s) || s == Compressor)) return true;
    if (state_.sync && (s == PassengerTemperature || s == PassengerFan || s == PassengerAir)) return true;
    return state_.automatic & function;
}

Outcome Session::event(const Event& e, Time now) {
    learning_ = false;
    const auto outcome = apply(vehicle_, state_, comfort_.now(), e, cabin_.has_value());
    automatics(now, e.kind == Event::Temperature || e.kind == Event::TemperatureBy);
    ask(now);
    return outcome;
}

// Each signal that must change gets one request; one that stands where it should gets none.
void Session::ask(Time now) {
    const auto q = asked();
    for (int s = 0; s < Signals; ++s) {
        if (!q[s] || (q[s] == wanted_[s] && !again_[s])) continue;
        const bool open = waiting(s);
        if (open && wanted_[s]) earlier_[s].push_back({*wanted_[s], now + Echo});
        wanted_[s] = q[s];
        again_[s] = false;
        std::erase_if(sends_, [&](const Send& one) { return one.signal == s; });
        if (!open && reported_[s] == q[s]) continue;
        const auto is = reported_[s] ? std::optional(float(*reported_[s])) : std::nullopt;
        sends_.push_back({s, requests_.ask(name(s), float(*q[s]), is, now), *q[s]});
        phases_[s] = Phase::Asked;
    }
}

void Session::sent(int s, uint32_t number, bool taken) {
    requests_.sent(name(s), number, taken);
    if (phase(s) == Phase::Refused && phases_[s] != Phase::Refused) failed(s);
}

void Session::failed(int s) {
    phases_[s] = phase(s);
    failures_.push_back({s, phase(s)});
}

void Session::hand(int s, int value) {
    const int station = s % 2;      // of the first six
    const auto is = effective(state_, comfort_.now());
    Event e{};
    if (isTemperature(s)) e = {Event::Temperature, value, station};
    else if (isFan(s)) e = {Event::Fan, value, station};
    else if (isAir(s)) e = {Event::SetAir, value, station};
    else if (s == Compressor) { if (is.cooling == bool(value)) return; e = {Event::Cooling}; }
    else if (s == Intake) { if (is.recirculation == bool(value)) return; e = {Event::Recirculation}; }
    else if (s == FrontHeater) e = {Event::Front, value};
    else { if (state_.rear == bool(value)) return; e = {Event::Rear}; }
    apply(vehicle_, state_, comfort_.now(), e, cabin_.has_value());
}

// The vehicle still comes by a value that we asked for shortly before: it is not a hand.
bool Session::echo(int s, int value, Time now) const {
    return std::ranges::any_of(earlier_[s], [&](const Earlier& one) { return one.value == value && now < one.until; });
}

// B2: nothing is stored, and nobody has touched anything.
void Session::learn(const Values& v) {
    for (int s = 0; s < Signals; ++s) {
        if (!v[s]) continue;
        learned_[s] = true;
        if (isTemperature(s)) state_.temperature[s % 2] = int8_t(*v[s]);
        else if (isFan(s)) { if (*v[s]) state_.fan[s % 2] = int8_t(*v[s]); }
        else if (isAir(s)) state_.air[s % 2] = uint8_t(*v[s]);
        else if (s == Intake) state_.recirculation = *v[s];
        else if (s == FrontHeater) state_.front = *v[s];
        else if (s == RearHeater) state_.rear = *v[s];
        else state_.cooling = *v[s];
    }
    if (v[DriverFan] || v[PassengerFan]) {
        state_.power = v[DriverFan].value_or(0) || v[PassengerFan].value_or(0);
        for (int z = 0; z < Stations; ++z) state_.stationOff[z] = state_.power && v[DriverFan + z] == 0;
    }
    learning_ = !std::ranges::all_of(learned_, [](bool is) { return is; });
    wanted_ = asked();
    last_ = v;
    for (int s = 0; s < Signals; ++s) if (!last_[s]) last_[s] = wanted_[s];
}

void Session::report(const Values& v, std::optional<double> cabin, Time now) {
    if (cabin) cabin_ = cabin, cabinSeen_ = now;
    else if (now - cabinSeen_ > 30s) cabin_.reset();
    const bool was = blind_;
    blind_ = std::ranges::none_of(v, [](const auto& one) { return one.has_value(); });
    reported_ = v;
    if (learning_ && !blind_) return learn(v);

    std::vector<std::pair<std::string, std::optional<float>>> all;
    for (int s = 0; s < Signals; ++s) all.push_back({name(s), v[s] ? std::optional(float(*v[s])) : std::nullopt});
    requests_.settle(all, now);

    std::array<bool, Signals> hands{};
    for (int s = 0; s < Signals; ++s) {
        std::erase_if(earlier_[s], [&](const Earlier& one) { return now >= one.until; });
        if (!v[s]) continue;
        if (was && v[s] == last_[s] && v[s] != wanted_[s] && !waiting(s)) again_[s] = wanted_[s].has_value();   // V4
        if (v[s] == last_[s]) continue;
        if (v[s] != wanted_[s] && echo(s, *v[s], now)) continue;    // looked at again, until it is late for an echo
        last_[s] = v[s];
        hands[s] = !waiting(s);
    }
    for (int s = 0; s < Signals; ++s)
        if (const auto q = asked(); hands[s] && v[s] != (q[s] ? q[s] : std::optional(int(effective(state_, comfort_.now()).recirculation)))) hand(s, *v[s]);
    for (int s = 0; s < Signals; ++s) {
        if (phase(s) == Phase::NotSeen && phases_[s] != Phase::NotSeen) failed(s);
        phases_[s] = phase(s);
    }
    automatics(now, hands[DriverTemperature] || hands[PassengerTemperature]);
    ask(now);
    // R3: what the vehicle did not do, a plain setting takes back. What a layer holds stays, and is shown as missing, until the
    // layer is gone.
    for (int s = 0; s < Signals; ++s)
        if (missing(s) && v[s] && !holds(s) && !echo(s, *v[s], now)) hand(s, *v[s]);
    ask(now);
}

void Session::automatics(Time now, bool hand) {
    const double seconds = std::chrono::duration<double>(now.time_since_epoch()).count();
    if (state_.automatic && !cabin_ && now - cabinSeen_ > 30s && !blind_) {
        leaveAutomatic(state_, comfort_.now(), AllF);
        automaticLost_ = true;
    }
    const bool works = state_.automatic && state_.power && state_.mode == Mode::None;
    if (works && cabin_ && !atWork_) comfort_.begin(state_, *cabin_, seconds), stepped_ = now;
    else if (works && cabin_ && hand) comfort_.hand(state_, *cabin_, seconds), stepped_ = now;
    else if (works && cabin_ && now - stepped_ >= 5s) comfort_.step(state_, *cabin_, seconds), stepped_ = now;
    atWork_ = works;
}

// --- the store
namespace {
template <class F> void fields(Session::Stored& s, F f) {
    for (int z = 0; z < Stations; ++z) {
        const std::string n = z ? ".passenger" : ".driver";
        f("temperature" + n, s.state.temperature[z]); f("fan" + n, s.state.fan[z]); f("air" + n, s.state.air[z]); f("off" + n, s.state.stationOff[z]);
        f("automatic.fan" + n, s.automatic.fan[z]); f("automatic.air" + n, s.automatic.air[z]);
    }
    f("cooling", s.state.cooling); f("recirculation", s.state.recirculation); f("front", s.state.front); f("rear", s.state.rear);
    f("power", s.state.power); f("mode", s.state.mode); f("mode.fan", s.state.modeFan); f("mode.woke", s.state.woke); f("mode.cooling.off", s.state.modeCoolingOff);
    f("sync", s.state.sync); f("automatic", s.state.automatic);
    f("automatic.cooling", s.automatic.cooling); f("automatic.recirculation", s.automatic.recirculation);
}
}  // namespace

std::string write(const Session::Stored& stored) {
    std::ostringstream out;
    auto s = stored;
    fields(s, [&](const std::string& name, auto& value) { out << name << ' ' << int(value) << '\n'; });
    for (int i = 0; i < Signals; ++i) if (s.asked[i]) out << "asked." << i << ' ' << *s.asked[i] << '\n';
    return out.str();
}

std::optional<Session::Stored> read(const std::string& text, const Vehicle& v) {
    std::map<std::string, int> all;
    std::istringstream in(text);
    std::string name;
    for (int value; in >> name >> value;) all[name] = value;
    Session::Stored s;
    bool whole = true;
    fields(s, [&]<class T>(const std::string& name, T& value) {
        const auto one = all.find(name);
        if (one == all.end() || one->second < 0 || one->second > (std::is_same_v<T, bool> ? 1 : 100)) whole = false;
        else value = T(one->second);
    });
    for (int i = 0; i < Signals; ++i) {
        const auto one = all.find("asked." + std::to_string(i));
        const int most = isTemperature(i) ? v.temperatures() : isFan(i) ? v.fanSteps : isAir(i) ? 7 : 1;
        if (one != all.end() && one->second >= isAir(i) && one->second <= most) s.asked[i] = one->second;
        else whole = whole && i == Intake;      // it is not asked for while the power is off
    }
    const auto fits = [&](int fan, int air) { return fan >= 1 && fan <= v.fanSteps && air >= 1 && air <= 7 && (v.combines || !(air & (air - 1))); };
    for (int z = 0; z < Stations; ++z)
        whole = whole && s.state.temperature[z] <= v.temperatures() && fits(s.state.fan[z], s.state.air[z]) && fits(s.automatic.fan[z], s.automatic.air[z]);
    const bool mode = s.state.mode != Mode::None;
    whole = whole && s.state.mode <= Mode::MaxDefrost && s.state.modeFan <= v.fanSteps && mode == (s.state.modeFan > 0) && s.state.automatic <= AllF &&
            (!mode || s.state.power) && (mode || (!s.state.woke && !s.state.modeCoolingOff));
    return whole ? std::optional(s) : std::nullopt;
}

}  // namespace climate
