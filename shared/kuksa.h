#pragma once
// A plugin's link through the KUKSA Databroker: ivx-hmi's Broker, and a thread of its own that hands on what is asked, since
// that waits up to half a second.
#include "Broker.h"
#include "link.h"

namespace vehicle {
Connect kuksa(ivx::vehicle::Broker::To to);
// The Databroker that the image names to its plugins (ivx-hmi vehicle/README.md: IVX_VEHICLE_BROKER and what belongs to it); empty: none is named.
// `car`: how the car is, for what may be set only while it is parked; without it that is always refused (Conditions.h).
Connect image(std::function<ivx::vehicle::Car()> car = {});
bool isReal();      // the image says so (IVX_VEHICLE_KIND): else what is read is a simulated vehicle's
}
