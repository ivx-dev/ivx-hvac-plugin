#pragma once
// What a plugin has of the vehicle: what is reported of the signals it named, and a way to ask for one. Behind it is the
// Databroker (kuksa.h) or, on the build machine, a simulated car (sim.h). Row and Reading are ivx-hmi's, vehicle/link.
#include "Readings.h"

#include <functional>
#include <memory>

namespace vehicle {

using ivx::vehicle::Kind;
using ivx::vehicle::Reading;
using ivx::vehicle::Row;
using Report = std::vector<std::optional<Reading>>;     // in the order of the rows; nothing: it does not say

enum class Sent { Taken, Refused };     // taken, or perhaps: only the report can say that it is done

class Link {
public:
    virtual ~Link() = default;
    virtual Report now() = 0;           // also calls the `done` of what was sent, so on the caller's thread
    virtual void set(size_t row, float value, std::function<void(Sent)> done) = 0;      // of two for one row the last one counts
    virtual bool settable(size_t row) const = 0;        // whether anybody lets us
};
using Connect = std::function<std::unique_ptr<Link>(std::vector<Row>)>;

}  // namespace vehicle
