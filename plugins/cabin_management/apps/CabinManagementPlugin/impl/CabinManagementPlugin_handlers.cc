// The process: it reads the cabin ten times a second and says what changed.
#include "lib/CabinManagementPlugin.hh"

#include "TimerService.hh"
#include "kuksa.h"
#include "lib/ivx_plugin_codecs.hh"
#include "model.h"

#include <string_view>

namespace system_cabin_management {

namespace {

namespace rt = ::theia::runtime;
using cabin::Service;

static_assert(int(vehicle::Stand::Parked) == system_cabin_management_CabinMotion_CabinMotion_CABIN_PARKED && int(vehicle::Stand::Driving) == system_cabin_management_CabinMotion_CabinMotion_CABIN_DRIVES);
auto now() { return std::chrono::steady_clock::now(); }
void tell(CabinManagementPlugin& node, CabinManagementPluginState& s) {
    s.cabin->stand(static_cast<system_cabin_management_CabinMotion>(s.stands.load()));      // in the same order
    if (s.told->changes(s.cabin->state())) node.broadcast_events_cabin_state(s.told->now());
}

}  // namespace

void CabinManagementPlugin::init(CabinManagementPluginState& s) {
    const auto start = ivx::plugin::newStart();
    s.told = std::make_unique<ivx::plugin::Told<CabinState>>(system_cabin_management_CabinState_fields, system_cabin_management_CabinState_size, start);
    pg_watch<CabinState>([this] { rt::post_info(*this, "listeners"); });
    const auto vehicle = vehicle::image(vehicle::askStand);
    if (!vehicle) log().warn("no Databroker is named (IVX_VEHICLE_BROKER): nothing is known of the cabin");
    s.cabin = std::make_unique<cabin::Service>(vehicle, vehicle::isReal());
    s.core = std::make_unique<ivx::plugin::Attach>(ivx::plugin::Peer::Core, ivx::plugin::Identity{tipc_instance(), "cabin-management", start, "0.1.0", ivx::plugin::Model});
    s.watch = std::make_unique<vehicle::StandWatch>([&s](vehicle::Stand now) { s.stands = now; });
    rt::post_info(*this, "look");
}

void CabinManagementPlugin::handle_info(const char* info, CabinManagementPluginState& s) {
    const std::string_view what = info;
    if (what == "look") {
        s.cabin->look(now());
        tell(*this, s);
        rt::process_timers().send_after(100, *this, "look");
    } else if (what == "listeners") {
        broadcast_events_cabin_state(s.told->now());
    }
}

CabinState CabinManagementPlugin::handle_call(const CabinNow&, CabinManagementPluginState& s) { return s.told->now(); }
CabinAnswer CabinManagementPlugin::handle_call(const CabinMove& m, CabinManagementPluginState& s) {
    s.cabin->stand(static_cast<system_cabin_management_CabinMotion>(s.stands.load()));
    const auto done = s.cabin->move(m, now());
    tell(*this, s);
    CabinAnswer out{};
    out.reason = done == Service::Answer::Ok ? system_ivx_plugin::PLUGIN_OK : done == Service::Answer::Invalid ? system_ivx_plugin::PLUGIN_INVALID : system_ivx_plugin::PLUGIN_REFUSED;
    out.has_state = true;
    out.state = s.told->now();
    return out;
}

}  // namespace system_cabin_management
