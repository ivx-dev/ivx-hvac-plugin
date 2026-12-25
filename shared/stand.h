#pragma once
// Whether the car is parked, stands ready or drives, asked of Theia's State Management twice a second, as IVI Core does (ivx-hmi
// ivi-core/node/CarWatch.h). It is the system's one source for this: no plugin finds it out from the speed. C++17, for a plugin's process.
#include "Conditions.h"

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

namespace vehicle {

using Stand = ivx::vehicle::Car;    // Unknown: no answer, and any state that says nothing of the car
Stand askStand();                   // now: a second at most. For Broker::To::car, which asks at each setting that a condition holds for

class StandWatch {
public:
    explicit StandWatch(std::function<void(Stand)> changed);    // on a thread of its own; at first it is Unknown
    ~StandWatch();                                              // waits for a question that is out: a second at most
    StandWatch(const StandWatch&) = delete;

private:
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stop_ = false;
    std::thread thread_;
};

}  // namespace vehicle
