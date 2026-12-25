#include "service.h"

#include "Conditions.h"
#include "cabin_message.h"

namespace cabin {

using namespace std::chrono_literals;
using vehicle::Kind, vehicle::Of, vehicle::Row, vehicle::Side;
using Part = system_cabin_management_CabinPart;
using Phase = system_cabin_management_CabinPhase;

constexpr auto Said = 4s;           // that it was not done is said for so long
constexpr auto Turning = 1500ms;    // after a request it may still go where it went before
constexpr auto Settling = 500ms;    // the switch is let go: it stands when it has not moved for so long

#define PHASE(x) system_cabin_management_CabinPhase_CabinPhase_CABIN_##x
#define PART(x) system_cabin_management_CabinPart_CabinPart_CABIN_##x
enum Word { Inactive, Close, Open, OneShotClose, OneShotOpen, TiltUp, TiltDown };

static_assert(int(ivx::vehicle::Car::Parked) == system_cabin_management_CabinMotion_CabinMotion_CABIN_PARKED && int(ivx::vehicle::Car::Driving) == system_cabin_management_CabinMotion_CabinMotion_CABIN_DRIVES);

namespace {

// Whatever can trap a hand is shut by the car's own one-shot switch and by nothing else, because the car's protection works on that:
// never by writing a place or "not open", a part of the way neither. It is opened by its place; the roof by its switch as well.
//
// What can be moved, by the names of the signals. For the driver's side and the other one there are two of a part with a left and
// a right; the locks are one part with five signals.
struct Movable { Part left, right; const char* place; const char* by = nullptr; };
constexpr Movable Seat{PART(SLIDE), PART(SLIDE), "slide"};
constexpr Movable Sided[] = {{PART(LEFT_WINDOW), PART(RIGHT_WINDOW), "Window", "WindowSwitch"}, {PART(FRONT_LEFT_DOOR), PART(FRONT_RIGHT_DOOR), "FrontDoor", "FrontDoorSwitch"},
    {PART(REAR_LEFT_DOOR), PART(REAR_RIGHT_DOOR), "RearDoor", "RearDoorSwitch"}, {PART(LOCKS), PART(LOCKS), "FrontLocked"}, {PART(LOCKS), PART(LOCKS), "RearLocked"}};
constexpr Movable Body[] = {{PART(ROOF), PART(ROOF), "sunroof", "sunroofSwitch"}, {PART(HOOD), PART(HOOD), "hood", "hoodSwitch"}, {PART(TRUNK), PART(TRUNK), "trunk", "trunkSwitch"}, {PART(LOCKS), PART(LOCKS), "trunkLocked"}};

}  // namespace

std::vector<vehicle::Shown> rows() {
    auto all = vehicle::cabinSignals();
    for (auto& one : all) {
        const std::string_view name = one.name;
        one.row.settable = name == "Window" || name == Seat.place;
    }
    const auto add = [&](Of of, Side side, const char* name, std::string_view path, float at1 = 0.01f) { all.push_back({of, side, name, {path, Kind::Switch, 0, 1, true}, 0, at1}); };
    add(Of::Car, Side::Driver, "FrontDoor", "Vehicle.Cabin.Door.Row1.DriverSide.IsOpen");           // open is 100 of 100
    add(Of::Car, Side::Passenger, "FrontDoor", "Vehicle.Cabin.Door.Row1.PassengerSide.IsOpen");
    add(Of::Car, Side::Driver, "RearDoor", "Vehicle.Cabin.Door.Row2.DriverSide.IsOpen");
    add(Of::Car, Side::Passenger, "RearDoor", "Vehicle.Cabin.Door.Row2.PassengerSide.IsOpen");
    add(Of::Car, Side::Driver, "FrontLocked", "Vehicle.Cabin.Door.Row1.DriverSide.IsLocked");
    add(Of::Car, Side::Passenger, "FrontLocked", "Vehicle.Cabin.Door.Row1.PassengerSide.IsLocked");
    add(Of::Car, Side::Driver, "RearLocked", "Vehicle.Cabin.Door.Row2.DriverSide.IsLocked");
    add(Of::Car, Side::Passenger, "RearLocked", "Vehicle.Cabin.Door.Row2.PassengerSide.IsLocked");
    add(Of::Car, Side::None, "trunk", "Vehicle.Body.Trunk.Rear.IsOpen");
    add(Of::Car, Side::None, "trunkLocked", "Vehicle.Body.Trunk.Rear.IsLocked");
    add(Of::Car, Side::None, "hood", "Vehicle.Body.Hood.IsOpen");
    static const std::vector<std::string_view> words{"INACTIVE", "CLOSE", "OPEN", "ONE_SHOT_CLOSE", "ONE_SHOT_OPEN", "TILT_UP", "TILT_DOWN"};
    all.push_back({Of::Car, Side::None, "sunroofSwitch", {"Vehicle.Cabin.Sunroof.Switch", Kind::Word, 0, 6, true, words}});
    static const std::vector<std::string_view> fewer(words.begin(), words.begin() + 5);
    const auto by = [&](Side side, const char* name, std::string_view path) { all.push_back({Of::Car, side, name, {path, Kind::Word, 0, 4, true, fewer}}); };
    by(Side::Driver, "WindowSwitch", "Vehicle.Cabin.Door.Row1.DriverSide.Window.Switch");
    by(Side::Passenger, "WindowSwitch", "Vehicle.Cabin.Door.Row1.PassengerSide.Window.Switch");
    by(Side::Driver, "FrontDoorSwitch", "Vehicle.Cabin.Door.Row1.DriverSide.Switch");
    by(Side::Passenger, "FrontDoorSwitch", "Vehicle.Cabin.Door.Row1.PassengerSide.Switch");
    by(Side::Driver, "RearDoorSwitch", "Vehicle.Cabin.Door.Row2.DriverSide.Switch");
    by(Side::Passenger, "RearDoorSwitch", "Vehicle.Cabin.Door.Row2.PassengerSide.Switch");
    by(Side::None, "trunkSwitch", "Vehicle.Body.Trunk.Rear.Switch");
    by(Side::None, "hoodSwitch", "Vehicle.Body.Hood.Switch");
    return all;
}

struct Service::Impl {
    struct Way {
        const Movable* what;
        Of of;
        Side side;
        size_t at;                          // the row of its place
        std::optional<size_t> by{};         // and of its switch
        std::optional<size_t> lock{};
        Phase phase = PHASE(STILL);
        float to = 0, last = 0, nearest = 0;
        Time asked{}, since{};              // `since`: it last moved, or it failed
        uint32_t number = 0;
        bool shutting = false;              // by the switch
        bool settling = false;              // the switch is let go; what is left of the way is opened when it stands
        bool roof() const { return what->left == PART(ROOF); }
    };
    const std::vector<vehicle::Shown> all = rows();
    const bool real;
    std::unique_ptr<vehicle::Link> link;
    vehicle::Report report = vehicle::Report(all.size());
    std::vector<Way> ways;

    explicit Impl(bool is) : real(is) {
        const auto add = [this](const Movable& m, Of of, Side side) {
            Way w{&m, of, side, *row(of, m.place, side)};
            if (m.by) w.by = row(of, m.by, side);
            const std::string_view name = m.place;
            if (name == "FrontDoor") w.lock = row(of, "FrontLocked", side);
            if (name == "RearDoor") w.lock = row(of, "RearLocked", side);
            if (name == "trunk") w.lock = row(of, "trunkLocked");
            ways.push_back(w);
        };
        for (const auto& m : Sided) for (const auto side : {Side::Driver, Side::Passenger}) add(m, Of::Car, side);
        for (const auto& m : Body) add(m, Of::Car, Side::None);
        for (const auto who : {Of::Driver, Of::Passenger}) add(Seat, who, Side::None);
    }
    std::optional<size_t> row(Of of, std::string_view name, Side side = Side::None) const {
        for (size_t i = 0; i < all.size(); ++i) if (all[i].of == of && all[i].side == side && all[i].name == name) return i;
        return {};
    }
    // Where it stands, as the screen has it: 0 to 100.
    std::optional<float> place(size_t i) const { return report[i] ? std::optional((report[i]->value - all[i].at0) / (all[i].at1 - all[i].at0)) : std::nullopt; }
    float reported(size_t i, float shown) const {
        const auto& s = all[i];
        const float value = s.at0 + shown * (s.at1 - s.at0);
        return std::clamp(s.row.kind == Kind::Float ? value : std::round(value), s.row.low, s.row.high);
    }
    bool right() const { return place(*row(Of::Car, "driverRight")).value_or(0) > 0.9f; }     // cabin_message.h has it so
    Part part(const Way& w) const { return (w.side == Side::Passenger) != right() ? w.what->right : w.what->left; }
    system_cabin_management_CabinMotion motion = system_cabin_management_CabinMotion_CabinMotion_CABIN_MOTION_NOT_KNOWN;
    // What the car's state forbids is in the system's one table (ivx-hmi vehicle/link/Conditions.h, with the owner's words), which the link
    // holds everybody to. It is looked up here too, so that a person sees what cannot be asked for before a finger is on it.
    bool barred(const Way& w, bool opens) const {
        const bool by = w.by && (w.roof() || !opens);
        const auto& row = all[by ? *w.by : w.at].row;
        return ivx::vehicle::conditions::refused(row, by ? float(opens ? OneShotOpen : OneShotClose) : opens ? row.high : row.low, ivx::vehicle::Car(motion));
    }
    bool opens(const Way& w, float to) const { return w.roof() ? to != 0 : two(w) ? to > 0 : to > *place(w.at); }
    bool can(const Way& w) const {
        return link && report[w.at] && (!w.by || link->settable(*w.by)) && (w.roof() || link->settable(w.at)) && !(barred(w, true) && barred(w, false));
    }
    bool two(const Way& w) const { return all[w.at].row.kind == Kind::Switch; }      // open or not
    bool locked(const Way& w) const { return w.lock && report[*w.lock] && report[*w.lock]->value != 0; }

    void send(size_t which, size_t row, float value, uint32_t number) {
        link->set(row, value, [this, which, number](vehicle::Sent sent) {
            auto& w = ways[which];
            if (sent == vehicle::Sent::Refused && number == w.number && w.phase == PHASE(MOVING)) w.phase = PHASE(REFUSED);
        });
    }
    void letGo(size_t which) { send(which, *ways[which].by, Inactive, ++ways[which].number); }
    void go(size_t which, float to, Time now) {
        auto& w = ways[which];
        const float is = *place(w.at);
        if (w.phase != PHASE(MOVING) && std::abs(is - to) < 0.5f) { w.phase = PHASE(STILL); return; }        // it is there
        const bool shut = w.by && !w.roof() && to < is;
        const bool turned = w.shutting && w.phase == PHASE(MOVING) && !shut;       // it was being shut, and is to open: first it stands
        w.phase = PHASE(MOVING), w.to = to, w.last = is, w.nearest = std::abs(is - to), w.asked = w.since = now;
        w.shutting = shut, w.settling = turned;
        if (turned) return letGo(which);
        const auto number = ++w.number;
        if (w.roof()) send(which, *w.by, to > 0 ? OneShotOpen : to < 0 ? TiltUp : is < 0 ? TiltDown : OneShotClose, number);
        else if (shut) send(which, *w.by, OneShotClose, number);
        else send(which, w.at, reported(w.at, to), number);
    }
    void stop(size_t which) {
        auto& w = ways[which];
        w.phase = PHASE(STILL), w.settling = false;
        if (w.roof() || w.by) letGo(which);
        else send(which, w.at, report[w.at]->value, ++w.number);
        w.shutting = false;
    }
    void follow(size_t which, Time now) {
        auto& w = ways[which];
        if (w.phase == PHASE(REFUSED) || w.phase == PHASE(NOT_DONE)) {
            w.shutting = w.settling = false;
            if (now - w.since > Said) w.phase = PHASE(STILL);
            return;
        }
        if (w.phase != PHASE(MOVING)) return;
        const auto is = place(w.at);
        if (is && *is != w.last) w.last = *is, w.since = now;
        if (w.settling) {
            if (now - w.since < Settling || !is) return;
            w.settling = w.shutting = false;
            if (barred(w, true) || (!two(w) && w.to - *is <= 2)) { w.phase = PHASE(STILL); return; }
            w.asked = w.since = now, w.nearest = std::abs(*is - w.to);
            return send(which, w.at, reported(w.at, w.to), ++w.number);         // this only opens
        }
        if (w.shutting && w.to > 0 && is && *is <= w.to + 1) {
            w.settling = true, w.since = now;
            return letGo(which);
        }
        // It stands still for so long before its end: it was not done. A door says only that it is open or not, so it gets more.
        const auto patience = two(w) ? 10s : 3s;
        const float far = is ? std::abs(*is - w.to) : 999;
        if (far <= 1) {
            w.phase = PHASE(STILL);
        } else if (now - w.since > patience) {
            w.phase = PHASE(NOT_DONE), w.since = now;
        } else {
            if (now - w.asked < Turning) w.nearest = far;
            else if (is && far > w.nearest + 3) w.phase = PHASE(STILL), w.shutting = false;      // a hand on the car's own switch: it counts
            else w.nearest = std::min(w.nearest, far);
            return;
        }
        if (w.roof() || w.shutting) letGo(which);
        w.shutting = false;
    }
};

Service::Service(const vehicle::Connect& connect, bool real) : impl_(new Impl(real)) {
    if (connect) impl_->link = connect(vehicle::rowsOf(impl_->all));
}
Service::~Service() = default;

void Service::stand(system_cabin_management_CabinMotion now) { impl_->motion = now; }
void Service::look(Time now) {
    if (!impl_->link) return;
    impl_->report = impl_->link->now();
    for (size_t i = 0; i < impl_->ways.size(); ++i) impl_->follow(i, now);
}

Service::Answer Service::move(const system_cabin_management_CabinMove& m, Time now) {
    auto& s = *impl_;
    const auto of = m.seat == system_cabin_management_CabinWho_CabinWho_CABIN_DRIVER ? Of::Driver : m.seat == system_cabin_management_CabinWho_CabinWho_CABIN_PASSENGER ? Of::Passenger : Of::Car;
    std::vector<size_t> found;
    for (size_t i = 0; i < s.ways.size(); ++i) if (s.ways[i].of == of && s.part(s.ways[i]) == m.part) found.push_back(i);
    if (found.empty()) return Answer::Invalid;
    const auto& one = s.ways[found[0]];
    const bool two = s.two(one);
    const float to = std::round(m.to);
    if (m.stop ? two : one.roof() ? to != -100 && to != 0 && to != 100 : two ? to != 0 && to != 100 : !(to >= 0 && to <= 100)) return Answer::Invalid;
    std::erase_if(found, [&](size_t i) { return !s.can(s.ways[i]); });
    if (found.empty()) return Answer::Refused;
    if (one.roof() && !m.stop && to < 0 && *s.place(one.at) > 1) return Answer::Invalid;      // an open roof is closed before it is tilted
    if (to > 0 && s.locked(one)) return Answer::Refused;
    if (!m.stop && s.barred(one, s.opens(one, to))) {
        for (const auto i : found) s.ways[i].phase = PHASE(REFUSED), s.ways[i].to = to, s.ways[i].since = now;
        return Answer::Refused;
    }
    for (const auto i : found) m.stop ? s.stop(i) : s.go(i, to, now);
    return Answer::Ok;
}

system_cabin_management_CabinState Service::state() const {
    const auto& s = *impl_;
    const vehicle::Cabin is(s.all, s.report);
    system_cabin_management_CabinState m{};
    m.stand_in = !s.real;
    m.motion = s.motion;
    m.has_car = m.has_driver = m.has_passenger = m.has_body = true;
    is.put(m.car);
    is.putSeat(m.driver, Of::Driver);
    is.putSeat(m.passenger, Of::Passenger);

    const auto left = s.right() ? Side::Passenger : Side::Driver, right = s.right() ? Side::Driver : Side::Passenger;
    const auto body = [&](bool (&to)[1], pb_size_t& count, const char* name, Side side = Side::None) {
        const auto& at = s.report[*s.row(Of::Car, name, side)];
        count = at ? 1 : 0, to[0] = at && at->value != 0;
    };
    auto& b = m.body;
    body(b.front_left_door, b.front_left_door_count, "FrontDoor", left), body(b.front_right_door, b.front_right_door_count, "FrontDoor", right);
    body(b.rear_left_door, b.rear_left_door_count, "RearDoor", left), body(b.rear_right_door, b.rear_right_door_count, "RearDoor", right);
    body(b.front_left_locked, b.front_left_locked_count, "FrontLocked", left), body(b.front_right_locked, b.front_right_locked_count, "FrontLocked", right);
    body(b.rear_left_locked, b.rear_left_locked_count, "RearLocked", left), body(b.rear_right_locked, b.rear_right_locked_count, "RearLocked", right);
    body(b.hood, b.hood_count, "hood"), body(b.trunk, b.trunk_count, "trunk"), body(b.trunk_locked, b.trunk_locked_count, "trunkLocked");

    for (const auto& w : s.ways) {
        const auto part = s.part(w);
        if (s.can(w)) (w.of == Of::Car ? m.can : w.of == Of::Driver ? m.can_driver : m.can_passenger) |= 1u << part;
        if (w.phase == PHASE(STILL)) continue;
        const auto who = w.of == Of::Car ? system_cabin_management_CabinWho_CabinWho_CABIN_NOBODY : w.of == Of::Driver ? system_cabin_management_CabinWho_CabinWho_CABIN_DRIVER : system_cabin_management_CabinWho_CabinWho_CABIN_PASSENGER;
        auto* const end = m.requests + m.requests_count;
        auto* const same = std::find_if(m.requests, end, [&](const auto& r) { return r.part == part && r.seat == who; });    // the locks: one word for all
        if (same != end) same->phase = same->phase == PHASE(MOVING) || w.phase == PHASE(MOVING) ? PHASE(MOVING) : std::max(same->phase, w.phase);
        else if (m.requests_count < std::size(m.requests)) m.requests[m.requests_count++] = {part, who, w.phase, w.to};
    }
    return m;
}

}  // namespace cabin
