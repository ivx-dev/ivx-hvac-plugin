#pragma once
// The climate's state (state.h) with a vehicle: sections 6 and 7 of the specification. What is asked follows from the state;
// what the vehicle reports and we did not ask for is a hand at the car's own controls, and is the event that a finger would be.
// Plain C++: no Qt, no KUKSA; the time is the caller's.
#include "Requests.h"
#include "state.h"

#include <string>
#include <vector>

namespace climate {

enum Signal { DriverTemperature, PassengerTemperature, DriverFan, PassengerFan, DriverAir, PassengerAir, Compressor, Intake, FrontHeater, RearHeater, Signals };
constexpr bool isTemperature(int s) { return s <= PassengerTemperature; }
constexpr bool isFan(int s) { return s == DriverFan || s == PassengerFan; }
constexpr bool isAir(int s) { return s == DriverAir || s == PassengerAir; }

// In the state's own numbers: an index of temperature, a step of the fan, air's bits, 0 or 1.
using Values = std::array<std::optional<int>, Signals>;

class Session {
public:
    using Requests = ivx::vehicle::Requests;
    using Time = Requests::Time;
    using Phase = Requests::Phase;
    struct Stored { State state; Automatic automatic; Values asked; };     // and what was last asked of each signal

    // Nothing stored: the settings are what the vehicle reports (B2).
    Session(const Vehicle& vehicle, const std::optional<Stored>& stored);

    Outcome event(const Event&, Time now);
    void report(const Values&, std::optional<double> cabin, Time now);  // what it says now, some times a second
    struct Send { int signal; uint32_t number; int value; };
    std::vector<Send> take() { return std::exchange(sends_, {}); }      // to be handed on
    void sent(int signal, uint32_t number, bool taken);

    const State& state() const { return state_; }
    const Automatic& automatic() const { return comfort_.now(); }
    Stored stored() const { return {state_, comfort_.now(), wanted_}; }
    bool blind() const { return blind_; }                               // the vehicle says nothing at all
    bool cabinKnown() const { return cabin_.has_value(); }
    bool known(int s) const { return reported_[s].has_value(); }
    bool waiting(int s) const { return phase(s) == Phase::Asked; }
    // What a control shows: what is reported, and while a request is out what was asked.
    std::optional<int> shown(int s) const { return waiting(s) ? wanted_[s] : reported_[s]; }
    std::optional<int> wanted(int s) const { return wanted_[s]; }
    Phase phase(int s) const { return requests_.phase(name(s)); }
    // The vehicle did not do it, though the state holds to it: a mode, power off or SYNC is not complete (R4, R5).
    bool missing(int s) const { return !waiting(s) && wanted_[s] && reported_[s] != wanted_[s]; }
    // What did not come about since the last look, to be said for a few seconds.
    struct Failure { int signal; Phase phase; };
    std::vector<Failure> failures() { return std::exchange(failures_, {}); }
    bool automaticLost() { return std::exchange(automaticLost_, false); }   // it ended: the air inside is not known

private:
    static std::string name(int s) { return std::to_string(s); }
    Values asked() const;
    bool holds(int s) const;
    void learn(const Values&);
    void hand(int s, int value);
    void failed(int s);
    void ask(Time now);
    void automatics(Time now, bool hand = false);
    bool echo(int s, int value, Time now) const;

    const Vehicle vehicle_;
    State state_;
    Comfort comfort_;
    Requests requests_{std::chrono::seconds(3), 0.5f};
    Values wanted_{}, reported_{}, last_{};     // last: the last that was reported, also when it is not known now
    std::array<Phase, Signals> phases_{};
    std::array<bool, Signals> learned_{}, again_{};
    struct Earlier { int value; Time until; };
    std::array<std::vector<Earlier>, Signals> earlier_;
    std::vector<Send> sends_;
    std::vector<Failure> failures_;
    std::optional<double> cabin_;
    Time cabinSeen_{}, stepped_{};
    bool learning_, blind_ = true, atWork_ = false, automaticLost_ = false;
};

// The state as lines of text, and back; what does not fit this vehicle is nothing.
std::string write(const Session::Stored&);
std::optional<Session::Stored> read(const std::string&, const Vehicle&);

}  // namespace climate
