#pragma once
// A presenter's link through the KUKSA Databroker: ivx-hmi's Broker, and a thread of its own that hands on what is asked, since
// that waits up to half a second.
#include "Broker.h"
#include "link.h"

namespace vehicle {
Connect kuksa(ivx::vehicle::Broker::To to);
}
