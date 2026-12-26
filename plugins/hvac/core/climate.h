#pragma once
// The climate as a service: the state and its rules (session.h, state.h) with a vehicle, a file that keeps it, and its words for
// the screen and for Nina, which are the plugin's own messages. Its caller calls `look` some times a second, all on one thread.
// Plain C++: the plugin's process runs it, and so does the host application on the build machine.
#include "link.h"
#include "system/hvac/hvac.pb.h"

#include <chrono>
#include <memory>
#include <string>
#include <string_view>

namespace climate {

class Climate {
public:
    using Time = std::chrono::steady_clock::time_point;
    // `store`: the file that keeps the state; empty, or none there: it begins with what the vehicle reports. No `connect`: nothing is known.
    // `real`: what is read is a real vehicle's.
    Climate(const vehicle::Connect& connect, std::string store, bool real);
    ~Climate();

    void look(Time now);
    enum class Answer { Ok, NoSuch, Invalid, Refused };     // Ok: it is asked for. What became of it is in the messages
    Answer hand(const system_hvac_HvacHand&, Time now);     // a finger on the screen
    Answer set(std::string_view zone, float celsius, Time now);     // Nina's
    Answer warmer(std::string_view zone, Time now);
    Answer cooler(std::string_view zone, Time now);
    Answer fan(std::string_view zone, uint32_t percent, Time now);
    Answer airFlow(std::string_view zone, uint32_t to, Time now);  // climate::Air's bits, of "driver" or "passenger"
    // The cabin's switches, by the screen's keys. The first three are each a signal of the vehicle; the four layers are ours, and
    // what they ask of the vehicle is their end. Only "cabin" has them.
    enum class Switch { Recirculation, FrontDefroster, RearDefroster, Power, Automatic, Sync, MaxDefrost };
    Answer turn(Switch, std::string_view zone, bool on, Time now);

    // As it is now, without a stamp.
    system_hvac_HvacPanel panel() const;
    system_hvac_HvacState state() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace climate
