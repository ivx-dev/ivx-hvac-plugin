#pragma once
// A plugin's link through the KUKSA Databroker: ivx-hmi's Broker, and a thread of its own that hands on what is asked, since
// that waits up to half a second.
#include "Broker.h"
#include "link.h"

namespace vehicle {
Connect kuksa(ivx::vehicle::Broker::To to);
// The Databroker that the image names to its plugins (ivx-hmi vehicle/README.md: IVX_VEHICLE_BROKER and what belongs to it); empty: none is named.
Connect image();
bool isReal();      // the image says so (IVX_VEHICLE_KIND): else what is read is a simulated vehicle's
}
