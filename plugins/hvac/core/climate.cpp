#include "climate.h"

#include "cabin_message.h"
#include "session.h"
#include "signals.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace climate {
namespace {

using namespace std::chrono_literals;

constexpr size_t Inside = Signals, Rear = Signals + 1, CarFrom = Signals + 2;       // in the report, after climate::Signal's

uint32_t about(int s) { return isTemperature(s) ? 1 : isFan(s) ? 2 : isAir(s) ? 4 : s == Compressor ? 8 : s == Intake ? 16 : s == FrontHeater ? 32 : 64; }
float tenth(float celsius) { return std::round(celsius * 10) / 10; }        // the last digit of a sensor is no change

std::string text(const std::string& name) {
    std::ifstream file(name);
    std::stringstream all;
    if (file) all << file.rdbuf();
    return all.str();
}

system_hvac_HvacPhase told(Session::Phase p) {
    using Phase = Session::Phase;
    switch (p) {
        case Phase::Asked: return system_hvac_HvacPhase_HvacPhase_HVAC_ASKED;
        case Phase::Confirmed: return system_hvac_HvacPhase_HvacPhase_HVAC_CONFIRMED;
        case Phase::Refused: return system_hvac_HvacPhase_HvacPhase_HVAC_REFUSED;
        case Phase::NotSeen: return system_hvac_HvacPhase_HvacPhase_HVAC_NOT_SEEN;
        case Phase::Overtaken: return system_hvac_HvacPhase_HvacPhase_HVAC_OVERTAKEN;
        case Phase::None: break;
    }
    return system_hvac_HvacPhase_HvacPhase_HVAC_NONE;
}

}  // namespace

struct Climate::Impl {
    const Vehicle vehicle{};
    const std::vector<vehicle::Shown> car = vehicle::carSignals();
    const bool real;
    const std::string store;
    std::string kept;
    std::shared_ptr<Session> session;
    std::unique_ptr<vehicle::Link> link;
    vehicle::Report report;
    system_hvac_HvacNotice said = system_hvac_HvacNotice_HvacNotice_HVAC_NO_NOTICE;
    uint32_t saidAbout = 0;
    Time quiet{};
    // What Nina asked for and the vehicle had already: nothing is sent, and it is done all the same.
    std::array<std::optional<int>, Signals> already{};
    // What a layer that Nina switched (Switch::Power and the three after it) asked of the vehicle; empty: it was so already, nothing
    // was asked. The compressor is not hers to wait for.
    static constexpr int Layers = 4;
    std::array<std::optional<std::vector<int>>, Layers> layers{};

    Impl(const vehicle::Connect& connect, std::string file, bool is) : real(is), store(std::move(file)) {
        std::optional<Session::Stored> stored;
        if (!store.empty() && !(kept = text(store)).empty()) stored = read(kept, vehicle);
        session = std::make_shared<Session>(vehicle, stored);
        auto all = rows();
        const auto more = vehicle::rowsOf(car);
        all.insert(all.end(), more.begin(), more.end());
        report.resize(all.size());
        if (connect) link = connect(std::move(all));
    }

    // --- the vehicle's numbers and ours
    int index(double degrees) const { return std::clamp(int(std::lround((degrees - vehicle.lowest) / vehicle.degreeStep)), 0, vehicle.temperatures()); }
    Values values() const {
        Values v;
        for (int s = 0; s < Signals; ++s) {
            if (!report[size_t(s)]) continue;
            const float is = report[size_t(s)]->value;
            v[size_t(s)] = isTemperature(s) ? index(is) : isFan(s) ? vehicle.step(int(is)) : int(is) + isAir(s);
        }
        return v;
    }
    float raw(int s, int value) const {
        return isTemperature(s) ? float(vehicle.degrees(value)) : isFan(s) ? float(vehicle.percent(value)) : float(value - isAir(s));
    }

    void look(Time now) {
        if (link) report = link->now();
        session->report(values(), report[Inside] ? std::optional<double>(report[Inside]->value) : std::nullopt, now);
        handOn(now);
    }

    Outcome send(const Event& event, Time now) {
        const auto outcome = session->event(event, now);
        switch (outcome.refused) {
            case Refused::FogsTheScreen: say(system_hvac_HvacNotice_HvacNotice_HVAC_WOULD_FOG, 0, now); break;
            case Refused::LastDirection: say(system_hvac_HvacNotice_HvacNotice_HVAC_LAST_DIRECTION, 0, now); break;
            case Refused::CabinUnknown: say(system_hvac_HvacNotice_HvacNotice_HVAC_AUTO_NEEDS_CABIN, 0, now); break;
            default: break;
        }
        handOn(now);
        return outcome;
    }
    static Answer answer(Refused refused) { return refused == Refused::No ? Answer::Ok : refused == Refused::OutOfRange ? Answer::Invalid : Answer::Refused; }

    void handOn(Time now) {
        if (!link) return;
        for (const auto& one : session->take()) {
            already[size_t(one.signal)].reset();
            link->set(size_t(one.signal), raw(one.signal, one.value), [of = std::weak_ptr(session), one](vehicle::Sent sent) {
                if (const auto session = of.lock()) session->sent(one.signal, one.number, sent == vehicle::Sent::Taken);
            });
        }
        uint32_t which = 0;
        bool late = false;
        for (const auto& one : session->failures()) which |= about(one.signal), late = late || one.phase == Session::Phase::NotSeen;
        if (which) say(late ? system_hvac_HvacNotice_HvacNotice_HVAC_NOT_DONE : system_hvac_HvacNotice_HvacNotice_HVAC_CAR_REFUSED, which, now);
        if (session->automaticLost()) say(system_hvac_HvacNotice_HvacNotice_HVAC_AUTO_ENDED, 0, now);
        if (now >= quiet) said = system_hvac_HvacNotice_HvacNotice_HVAC_NO_NOTICE, saidAbout = 0;
        keep();
    }
    void say(system_hvac_HvacNotice notice, uint32_t which, Time now) { said = notice, saidAbout = which, quiet = now + 4s; }

    void keep() {       // whole or not at all
        if (store.empty() || session->blind()) return;
        const auto now = write(session->stored());
        if (now == kept) return;
        const auto next = store + ".new";
        std::ofstream file(next, std::ios::trunc);
        file << now;
        file.close();
        std::error_code failed;
        if (file) std::filesystem::rename(next, store, failed);
        if (file && !failed) kept = now;
    }

    // --- for Nina: a zone by the car's own word
    std::optional<int> station(std::string_view zone) const { return zone == "driver" ? std::optional(0) : zone == "passenger" ? std::optional(1) : std::nullopt; }
    bool there(std::string_view zone) const {
        const auto is = [&](size_t row) { return report[row].has_value(); };
        return zone == "cabin" ? is(Inside) || !session->blind() : zone == "rear" ? is(Rear) : zone == "driver" ? is(DriverTemperature) || is(DriverFan) : zone == "passenger" && (is(PassengerTemperature) || is(PassengerFan));
    }
    // What the car keeps itself, and what it says nothing of, is not asked for.
    std::optional<Answer> cannot(std::string_view zone, int first) const {
        if (!there(zone)) return Answer::NoSuch;
        const auto z = station(zone);
        return z && link->settable(size_t(first + *z)) && session->known(first + *z) ? std::nullopt : std::optional(Answer::Refused);
    }
    Answer deed(std::string_view zone, int first, Event event, Time now) {
        event.station = *station(zone);
        const int signal = first + event.station;
        const auto outcome = send(event, now);
        if (outcome.refused == Refused::No && !session->waiting(signal)) already[size_t(signal)] = session->shown(signal);
        return answer(outcome.refused);
    }
    system_hvac_HvacPhase phase(int s) const {
        if (const auto& is = already[size_t(s)]; is && !session->waiting(s) && session->known(s))
            return session->shown(s) == is ? system_hvac_HvacPhase_HvacPhase_HVAC_CONFIRMED : system_hvac_HvacPhase_HvacPhase_HVAC_OVERTAKEN;
        return told(session->phase(s));
    }
    // How far one setting can be moved: our token says what may be set at all, the vehicle where it is.
    system_hvac_HvacReach reach(int s, float least, float most) const {
        const auto& is = report[size_t(s)];
        return !link || !link->settable(size_t(s)) ? system_hvac_HvacReach_HvacReach_HVAC_FIXED : !is ? system_hvac_HvacReach_HvacReach_HVAC_REACH_UNKNOWN
             : is->value <= least ? system_hvac_HvacReach_HvacReach_HVAC_LOWEST : is->value >= most ? system_hvac_HvacReach_HvacReach_HVAC_HIGHEST : system_hvac_HvacReach_HvacReach_HVAC_BETWEEN;
    }

    // --- for Nina: the cabin's switches, as the screen's keys turn them
    // `lit`: what the setting is now, for a key that turns round what it shows; none: the event says on or off itself.
    Answer toggle(int signal, bool on, std::optional<bool> lit, Event event, Time now) {
        if (!link->settable(size_t(signal)) || !session->known(signal)) return Answer::Refused;
        if (session->shown(signal) == int(on)) {
            if (!session->waiting(signal)) already[size_t(signal)] = int(on);
            return Answer::Ok;
        }
        // The setting is so and the vehicle did not follow it: the key would turn it the other way.
        if (lit == on) return Answer::Refused;
        if (signal == Intake && !session->state().power) return Answer::Refused;     // off, the intake is not asked for
        const auto outcome = send(event, now);
        if (outcome.refused != Refused::No) return answer(outcome.refused);
        if (session->waiting(signal)) return Answer::Ok;
        if (session->shown(signal) == int(on)) return already[size_t(signal)] = int(on), Answer::Ok;
        return Answer::Refused;
    }
    bool layerIs(int k) const {
        const State& s = session->state();
        return k == 0 ? s.power : k == 1 ? s.automatic == AllF && s.power && s.mode == Mode::None : k == 2 ? s.sync : s.mode == Mode::MaxDefrost;
    }
    Answer layer(int k, bool on, Event event, Time now) {
        if (!link->settable(DriverFan)) return Answer::Refused;     // what a layer asks of the vehicle first are the fans
        if (layerIs(k) == on) return layers[size_t(k)] = std::vector<int>{}, Answer::Ok;
        Values before{};
        std::array<bool, Signals> open{};
        for (int s = 0; s < Signals; ++s) before[size_t(s)] = session->wanted(s), open[size_t(s)] = session->waiting(s);
        const auto outcome = send(event, now);
        if (outcome.refused != Refused::No) return answer(outcome.refused);
        if (layerIs(k) != on) return Answer::Refused;
        std::vector<int> asked;
        for (int s = 0; s < Signals; ++s)
            if (s != Compressor && session->waiting(s) && (session->wanted(s) != before[size_t(s)] || !open[size_t(s)])) asked.push_back(s);
        layers[size_t(k)] = std::move(asked);
        return Answer::Ok;
    }
    // A layer's end is that of all it asked: open while one is, else the first that did not come about.
    system_hvac_HvacPhase layerPhase(int k) const {
        const auto& asked = layers[size_t(k)];
        if (!asked) return system_hvac_HvacPhase_HvacPhase_HVAC_NONE;
        std::vector<system_hvac_HvacPhase> all;
        for (const int s : *asked) all.push_back(phase(s));
        for (const auto p : {system_hvac_HvacPhase_HvacPhase_HVAC_ASKED, system_hvac_HvacPhase_HvacPhase_HVAC_REFUSED, system_hvac_HvacPhase_HvacPhase_HVAC_NOT_SEEN,
                             system_hvac_HvacPhase_HvacPhase_HVAC_OVERTAKEN})
            if (std::ranges::find(all, p) != all.end()) return p;
        return system_hvac_HvacPhase_HvacPhase_HVAC_CONFIRMED;
    }
    void cabin(system_hvac_HvacZone& one) const {
        const auto put = [&](int s, bool (&to)[1], pb_size_t& count, system_hvac_HvacReach& r, system_hvac_HvacPhase& p) {
            if (report[size_t(s)]) to[count++] = report[size_t(s)]->value != 0;
            r = reach(s, 0, 1);
            p = phase(s);
        };
        put(Intake, one.recirculation, one.recirculation_count, one.recirculation_reach, one.recirculation_phase);
        put(FrontHeater, one.front_defroster, one.front_defroster_count, one.front_defroster_reach, one.front_defroster_phase);
        put(RearHeater, one.rear_defroster, one.rear_defroster_count, one.rear_defroster_reach, one.rear_defroster_phase);
        const auto blows = [&](int s) { return report[size_t(s)] && report[size_t(s)]->value > 0; };
        if (report[DriverFan] || report[PassengerFan]) one.power[one.power_count++] = blows(DriverFan) || blows(PassengerFan);
        if (!session->blind()) {        // the layers are ours: known while the vehicle answers at all
            one.automatic[one.automatic_count++] = layerIs(1);
            one.sync[one.sync_count++] = layerIs(2);
            one.max_defrost[one.max_defrost_count++] = layerIs(3);
        }
        one.modes_reach = !link || !link->settable(DriverFan) ? system_hvac_HvacReach_HvacReach_HVAC_FIXED
                        : session->blind() ? system_hvac_HvacReach_HvacReach_HVAC_REACH_UNKNOWN : system_hvac_HvacReach_HvacReach_HVAC_BETWEEN;
        one.power_phase = layerPhase(0);
        one.automatic_phase = layerPhase(1);
        one.sync_phase = layerPhase(2);
        one.max_defrost_phase = layerPhase(3);
    }
};

Climate::Climate(const vehicle::Connect& connect, std::string store, bool real) : impl_(std::make_unique<Impl>(connect, std::move(store), real)) {}
Climate::~Climate() = default;

void Climate::look(Time now) { impl_->look(now); }

Climate::Answer Climate::hand(const system_hvac_HvacHand& m, Time now) {
    auto& s = *impl_;
    if (!std::isfinite(m.value) || std::abs(m.value) > 1000 || unsigned(m.seat) > system_hvac_HvacSeat_HvacSeat_HVAC_PASSENGER) return Answer::Invalid;
    if (!s.link || s.session->blind()) return Answer::Refused;      // the notice says so, as long as it is so
    const int whole = int(std::lround(m.value));
    const int seat = m.seat == system_hvac_HvacSeat_HvacSeat_HVAC_DRIVER ? 0 : m.seat == system_hvac_HvacSeat_HvacSeat_HVAC_PASSENGER ? 1 : Event::Both;
    const auto send = [&](Event::Kind kind, int value = 0) { return Impl::answer(s.send({kind, value, seat}, now).refused); };
    switch (m.key) {
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_TEMPERATURE: return send(Event::Temperature, s.index(m.value));
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_TEMPERATURE_BY: return send(Event::TemperatureBy, whole);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_FAN: return whole < 0 || whole > s.vehicle.fanSteps ? Answer::Invalid : send(Event::Fan, whole);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_FAN_BY: return send(Event::FanBy, whole);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_AIR: return whole < 1 || whole > 7 ? Answer::Invalid : send(Event::SetAir, whole);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_AIR_TOGGLE: return whole < 1 || whole > 7 ? Answer::Invalid : send(Event::ToggleAir, whole);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_POWER: return send(Event::Power);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_AUTO: return send(Event::Auto);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_SYNC: return send(Event::Sync);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_COOLING: return send(Event::Cooling);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_RECIRCULATION: return send(Event::Recirculation);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_MAX_COOLING: return send(Event::MaxCooling);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_MAX_DEFROST: return send(Event::MaxDefrost);
        case system_hvac_HvacKey_HvacKey_HVAC_KEY_REAR_DEFROSTER: return send(Event::Rear);
        default: return Answer::Invalid;
    }
}

Climate::Answer Climate::set(std::string_view zone, float celsius, Time now) {
    if (const auto no = impl_->cannot(zone, DriverTemperature)) return *no;
    if (!(celsius >= impl_->vehicle.lowest && celsius <= impl_->vehicle.highest)) return Answer::Invalid;
    return impl_->deed(zone, DriverTemperature, {Event::Temperature, impl_->index(celsius)}, now);
}
Climate::Answer Climate::warmer(std::string_view zone, Time now) {
    if (const auto no = impl_->cannot(zone, DriverTemperature)) return *no;
    if (impl_->session->shown(DriverTemperature + *impl_->station(zone)) >= impl_->vehicle.temperatures()) return Answer::Invalid;
    return impl_->deed(zone, DriverTemperature, {Event::TemperatureBy, int(std::lround(1 / impl_->vehicle.degreeStep))}, now);     // a degree
}
Climate::Answer Climate::cooler(std::string_view zone, Time now) {
    if (const auto no = impl_->cannot(zone, DriverTemperature)) return *no;
    if (impl_->session->shown(DriverTemperature + *impl_->station(zone)) <= 0) return Answer::Invalid;
    return impl_->deed(zone, DriverTemperature, {Event::TemperatureBy, -int(std::lround(1 / impl_->vehicle.degreeStep))}, now);
}
Climate::Answer Climate::fan(std::string_view zone, uint32_t percent, Time now) {
    if (const auto no = impl_->cannot(zone, DriverFan)) return *no;
    if (percent > 100) return Answer::Invalid;
    return impl_->deed(zone, DriverFan, {Event::Fan, impl_->vehicle.step(int(percent))}, now);
}

Climate::Answer Climate::airFlow(std::string_view zone, uint32_t to, Time now) {
    if (const auto no = impl_->cannot(zone, DriverAir)) return *no;
    if (to < 1 || to > 7) return Answer::Invalid;
    return impl_->deed(zone, DriverAir, {Event::SetAir, int(to)}, now);
}
Climate::Answer Climate::turn(Switch which, std::string_view zone, bool on, Time now) {
    auto& s = *impl_;
    if (!s.there(zone)) return Answer::NoSuch;
    if (zone != "cabin" || s.session->blind()) return Answer::Refused;
    const State& state = s.session->state();
    switch (which) {
        case Switch::Recirculation: return s.toggle(Intake, on, effective(state, s.session->automatic()).recirculation, {Event::Recirculation}, now);
        case Switch::FrontDefroster: return s.toggle(FrontHeater, on, std::nullopt, {Event::Front, on}, now);
        case Switch::RearDefroster: return s.toggle(RearHeater, on, state.rear, {Event::Rear}, now);
        case Switch::Power: return s.layer(0, on, {Event::Power}, now);
        case Switch::Automatic: return s.layer(1, on, {Event::Auto}, now);
        case Switch::Sync: return s.layer(2, on, {Event::Sync}, now);
        case Switch::MaxDefrost: return s.layer(3, on, {Event::MaxDefrost}, now);
    }
    return Answer::Invalid;
}

system_hvac_HvacPanel Climate::panel() const {
    const auto& session = *impl_->session;
    const auto& vehicle = impl_->vehicle;
    const State& state = session.state();
    const Effective e = effective(state, session.automatic());
    const auto is = [&](int s) {
        return session.waiting(s) ? system_hvac_HvacShown_HvacShown_HVAC_ON_ITS_WAY : session.known(s) ? system_hvac_HvacShown_HvacShown_HVAC_REPORTED : system_hvac_HvacShown_HvacShown_HVAC_NOT_KNOWN;
    };
    system_hvac_HvacPanel m{};
    m.stand_in = !impl_->real;
    m.lowest = float(vehicle.lowest);
    m.highest = float(vehicle.highest);
    m.degree_step = float(vehicle.degreeStep);
    m.fan_steps = uint32_t(vehicle.fanSteps);
    m.has_driver = m.has_passenger = m.has_car = true;
    for (int z = 0; z < Stations; ++z) {
        auto& one = z ? m.passenger : m.driver;
        const int fan = session.shown(DriverFan + z).value_or(0);
        one.celsius = float(vehicle.degrees(session.shown(DriverTemperature + z).value_or(e.temperature[z])));
        one.blows = state.power && fan > 0;
        one.fan = uint32_t(one.blows ? fan : e.fan[z]);
        one.air = uint32_t(session.shown(DriverAir + z).value_or(e.air[z]));
        one.celsius_is = is(DriverTemperature + z);
        one.fan_is = is(DriverFan + z);
        one.air_is = is(DriverAir + z);
    }
    m.power = state.power;
    // Under a maximum mode automatic rests; without power nothing of it is at work.
    m.automatic = state.automatic == AllF && state.power && state.mode == Mode::None;
    m.sync = state.sync;
    m.mode = state.mode == Mode::MaxCooling ? system_hvac_HvacMode_HvacMode_HVAC_MAX_COOLING : state.mode == Mode::MaxDefrost ? system_hvac_HvacMode_HvacMode_HVAC_MAX_DEFROST : system_hvac_HvacMode_HvacMode_HVAC_NO_MODE;
    // Off, the compressor and the intake are not asked for: their keys show the setting.
    m.cooling = state.power ? session.shown(Compressor).value_or(0) != 0 : e.cooling;
    m.recirculation = state.power ? session.shown(Intake).value_or(0) != 0 : e.recirculation;
    m.rear_defroster = session.shown(RearHeater).value_or(0) != 0;
    m.power_is = session.blind() ? system_hvac_HvacShown_HvacShown_HVAC_NOT_KNOWN : system_hvac_HvacShown_HvacShown_HVAC_REPORTED;
    m.cooling_is = is(Compressor);
    m.recirculation_is = is(Intake);
    m.rear_defroster_is = is(RearHeater);
    // What stays true is said as long as it is: a layer that the vehicle did not follow (R4, R5).
    uint32_t missing = 0;
    if (!session.blind() && (state.mode != Mode::None || !state.power || state.sync))
        for (int s = 0; s < Signals; ++s) if (session.missing(s)) missing |= about(s);
    m.notice = impl_->said;
    m.about = impl_->saidAbout;
    if (m.notice == system_hvac_HvacNotice_HvacNotice_HVAC_NO_NOTICE) {
        if (session.blind()) m.notice = system_hvac_HvacNotice_HvacNotice_HVAC_NO_ANSWER;
        else if (missing) m.notice = system_hvac_HvacNotice_HvacNotice_HVAC_NOT_COMPLETE, m.about = missing;
    }
    vehicle::Cabin(impl_->car, impl_->report, CarFrom).put(m.car);
    return m;
}

system_hvac_HvacState Climate::state() const {
    const auto& report = impl_->report;
    system_hvac_HvacState m{};
    m.stand_in = !impl_->real;
    for (const std::string_view name : {"cabin", "driver", "passenger", "rear"}) {
        if (!impl_->there(name)) continue;      // a zone of which nothing is reported is not there
        auto& one = m.zones[m.zones_count++];
        name.copy(one.name, sizeof one.name - 1);
        one.set_reach = one.fan_reach = one.air_flow_reach = system_hvac_HvacReach_HvacReach_HVAC_FIXED;
        one.recirculation_reach = one.front_defroster_reach = one.rear_defroster_reach = one.modes_reach = system_hvac_HvacReach_HvacReach_HVAC_FIXED;
        if (name == "cabin") impl_->cabin(one);
        if (name == "cabin" && report[Inside]) one.celsius[one.celsius_count++] = tenth(report[Inside]->value);
        if (name == "rear") one.set_celsius[one.set_celsius_count++] = tenth(report[Rear]->value);
        const auto z = impl_->station(name);
        if (!z) continue;
        const auto reach = [&](int s, float least, float most) { return impl_->reach(s, least, most); };
        const int degrees = DriverTemperature + *z, fan = DriverFan + *z, air = DriverAir + *z;
        if (report[size_t(degrees)]) one.set_celsius[one.set_celsius_count++] = tenth(report[size_t(degrees)]->value);
        if (report[size_t(fan)]) one.fan_percent[one.fan_percent_count++] = uint32_t(report[size_t(fan)]->value);
        one.set_reach = reach(degrees, float(impl_->vehicle.lowest), float(impl_->vehicle.highest));
        one.fan_reach = reach(fan, 0, 100);
        one.set_phase = impl_->phase(degrees);
        one.fan_phase = impl_->phase(fan);
        if (report[size_t(air)]) one.air_flow = system_hvac_HvacAirFlow(int(report[size_t(air)]->value) + 1);   // the word's place, as Air's bits
        const auto flows = reach(air, 0, 0);       // where it goes has no end
        one.air_flow_reach = flows == system_hvac_HvacReach_HvacReach_HVAC_FIXED || flows == system_hvac_HvacReach_HvacReach_HVAC_REACH_UNKNOWN ? flows : system_hvac_HvacReach_HvacReach_HVAC_BETWEEN;
        one.air_flow_phase = impl_->phase(air);
    }
    return m;
}

}  // namespace climate
