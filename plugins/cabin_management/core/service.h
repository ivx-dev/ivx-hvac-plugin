#pragma once
// The cabin as the vehicle reports it, in the plugin's own message, and what of it is asked to move. Plain C++: the plugin's
// process runs it, and so does the host application. One thread; the time is the caller's.
#include "link.h"
#include "system/cabin_management/cabin_management.pb.h"

#include <chrono>
#include <memory>
#include <string_view>

namespace vehicle { struct Shown; }     // cabin.h, which is C++20; the nodes are C++17

namespace cabin {

// What is read, and of it what may be asked for: the windows, the roof (by its switch: its place is a sensor in VSS), the
// doors, trunk and hood, their locks, and the front seats back and forward.
std::vector<vehicle::Shown> rows();

class Service {
public:
    using Time = std::chrono::steady_clock::time_point;
    enum class Answer { Ok, Invalid, Refused, NoSuch };             // Refused: nobody lets us, it is locked, the car is not parked, or not known where it stands
    Service(const vehicle::Connect& connect, bool real);    // no `connect`: nothing is known
    ~Service();
    void look(Time now);
    void stand(system_cabin_management_CabinMotion now);    // what State Management says; until then not known
    Answer move(const system_cabin_management_CabinMove& m, Time now);
    system_cabin_management_CabinState state() const;       // without a stamp
    // For Nina: a window, the roof, a door, the trunk or the hood by its name, all the way; or "all windows", "front windows", "rear windows", and to close "all doors":
    // each by its own rules. Of these it is Ok if one moves or all are there already; what became of each is in openings().
    // A window, or several, also a part of the way: `percent` is how far open it stands at the end, whichever way that is; 0: all the way.
    Answer open(std::string_view opening, Time now, unsigned percent = 0);
    Answer close(std::string_view opening, Time now, unsigned percent = 0);
    system_cabin_management_CabinOpenings openings() const; // without a stamp

private:
    Answer deed(std::string_view opening, bool opens, unsigned percent, Time now);
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cabin
