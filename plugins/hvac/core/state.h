#pragma once
// The climate's state, as steps/state-spec.md (version 2) of the subject ivx-hvac-plugin says; T, S, L, I are its numbers.
// SETTINGS are what a person chose, and only a hand changes them. LAYERS (power, a maximum mode, SYNC, automatic) lie over
// them and copy nothing. What the vehicle is asked for is a function of both. Plain C++: no Qt, no KUKSA, no clock.
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace climate {

constexpr int Stations = 2;     // the driver's is 0
enum Air : uint8_t { Face = 1, Floor = 2, Screen = 4 };
enum Function : uint8_t { FanF = 1, AirF = 2, CoolingF = 4, IntakeF = 8, AllF = 15 };
enum class Mode : uint8_t { None, MaxCooling, MaxDefrost };

// This vehicle's: from its description.
struct Vehicle {
    int fanSteps = 7;
    double lowest = 16, highest = 28, degreeStep = 0.5;
    bool combines = true;       // air may go to more than one place at once
    int temperatures() const { return int((highest - lowest) / degreeStep + 0.5); }     // the highest index; 0 is the lowest
    double degrees(int index) const { return lowest + index * degreeStep; }
    int percent(int step) const { return (200 * step + fanSteps) / (2 * fanSteps); }
    int step(int percent) const { return percent <= 0 ? 0 : std::max(1, (2 * percent * fanSteps + 100) / 200); }
};

struct State {
    std::array<int8_t, Stations> temperature{12, 12};   // S1, as the vehicle's index
    std::array<int8_t, Stations> fan{3, 3};             // S2, 1 to fanSteps
    std::array<uint8_t, Stations> air{Face, Face};      // S3, never empty
    std::array<bool, Stations> stationOff{};            // S7
    bool cooling = false, recirculation = false;        // S4, S5
    bool front = false, rear = false;                   // S6
    bool power = true;                                  // L1
    Mode mode = Mode::None;                             // L2
    int8_t modeFan = 0;                                 // L3; 0 while there is no mode
    bool woke = false;                                  // L4
    bool modeCoolingOff = false;                        // L4a
    bool sync = false;                                  // L5
    uint8_t automatic = 0;                              // L6, of Function
    bool operator==(const State&) const = default;
};

// What automatic would have now (section 8).
struct Automatic {
    std::array<int8_t, Stations> fan{2, 2};
    std::array<uint8_t, Stations> air{Face, Face};
    bool cooling = false, recirculation = false;
    bool operator==(const Automatic&) const = default;
};

struct Effective {      // section 3
    std::array<int8_t, Stations> temperature, fan;
    std::array<uint8_t, Stations> air;
    bool cooling, recirculation, front;
    bool operator==(const Effective&) const = default;
};
struct Asked {          // section 4; a fan as its step, 0 is off
    std::array<int8_t, Stations> temperature, fan;
    std::array<uint8_t, Stations> air;
    bool cooling, front, rear;
    std::optional<bool> recirculation;      // nothing: not asked anew while the power is off
    bool operator==(const Asked&) const = default;
};
Effective effective(const State&, const Automatic&);
Asked asked(const State&, const Automatic&);

struct Event {
    enum Kind : uint8_t { Temperature, TemperatureBy, Fan, FanBy, ToggleAir, SetAir, Cooling, Recirculation, Rear, Front,
                          Auto, Sync, MaxCooling, MaxDefrost, Power } kind;
    int value = 0;
    int station = Both;
    static constexpr int Both = -1;
};
enum class Refused : uint8_t { No, LastDirection, FogsTheScreen, CabinUnknown, OutOfRange };
struct Outcome {
    int rule = 0;               // the last one that applied, of section 5
    Refused refused = Refused::No;
};
Outcome apply(const Vehicle&, State&, const Automatic&, const Event&, bool cabinKnown = true);

// Before automatic stops deciding `functions`, the settings take what it gave: nothing moves.
void leaveAutomatic(State&, const Automatic&, uint8_t functions);

// The plugin's own automatic, from the one temperature that is measured. `now` is any clock, in seconds.
class Comfort {
public:
    explicit Comfort(const Vehicle& vehicle) : vehicle_(vehicle) {}
    const Automatic& now() const { return now_; }
    void restore(const Automatic& was) { now_ = was; }
    void begin(const State&, double cabin, double now);     // at once, as AUTO is pressed
    void step(const State&, double cabin, double now);      // every 5 s
    void hand(const State&, double cabin, double now);      // a person changed a temperature: at once, not after 20 s
private:
    Automatic now_;
    std::array<double, 2 * Stations + 2> changed_{};
    const Vehicle vehicle_;
};

}  // namespace climate
