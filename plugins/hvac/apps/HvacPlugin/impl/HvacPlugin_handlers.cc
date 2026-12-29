// The process: it has the climate (core/climate.h) and says what changed. Nothing here waits.
#include "lib/HvacPlugin.hh"

#include "Kept.h"
#include "TimerService.hh"
#include "kuksa.h"
#include "lib/ivx_plugin_codecs.hh"
#include "model.h"

#include <string_view>

namespace system_hvac {
namespace {

namespace rt = ::theia::runtime;
using namespace system_ivx_plugin;
using climate::Climate;

constexpr int Look = 100;       // ms: a finger or a hand in the car is seen at once

auto now() { return std::chrono::steady_clock::now(); }

void tell(HvacPlugin& node, HvacPluginState& s) {
    if (s.panel->changes(s.climate->panel())) node.broadcast_panel_hvac_panel(s.panel->now());
    if (s.air->changes(s.climate->state())) {
        node.broadcast_events_hvac_state(s.air->now());
        if (s.nina) s.nina->changed(s.air->now().stamp.revision);
    }
}

PluginReason reason(Climate::Answer a) {
    return a == Climate::Answer::Ok ? PLUGIN_OK : a == Climate::Answer::NoSuch ? PLUGIN_NO_SUCH : a == Climate::Answer::Invalid ? PLUGIN_INVALID : PLUGIN_REFUSED;
}
// It is asked for before this is answered, so nobody reads the end of the one before it as its own.
HvacAnswer answer(HvacPlugin& node, HvacPluginState& s, Climate::Answer a) {
    tell(node, s);
    HvacAnswer m{};
    m.reason = reason(a);
    m.has_state = true;
    m.state = s.air->now();
    return m;
}

}  // namespace

void HvacPlugin::init(HvacPluginState& s) {
    const auto start = ivx::plugin::newStart();
    s.panel = std::make_unique<ivx::plugin::Told<HvacPanel>>(system_hvac_HvacPanel_fields, system_hvac_HvacPanel_size, start);
    s.air = std::make_unique<ivx::plugin::Told<HvacState>>(system_hvac_HvacState_fields, system_hvac_HvacState_size, start);
    pg_watch<HvacState>([this] { rt::post_info(*this, "listeners"); });
    pg_watch<HvacPanel>([this] { rt::post_info(*this, "screens"); });
    const auto vehicle = vehicle::image();
    if (!vehicle) log().warn("no Databroker is named (IVX_VEHICLE_BROKER): nothing is known of the climate");
    s.climate = std::make_unique<Climate>(vehicle, ivx::plugin::folder(ivx::plugin::Folder::State, "hvac") + "/climate", vehicle::isReal());
    const ivx::plugin::Identity me{tipc_instance(), "hvac", start, "0.3.2", ivx::plugin::Model};
    s.core = std::make_unique<ivx::plugin::Attach>(ivx::plugin::Peer::Core, me);
    s.nina = std::make_unique<ivx::plugin::Attach>(ivx::plugin::Peer::Nina, me);
    rt::post_info(*this, "look");
}

void HvacPlugin::handle_info(const char* info, HvacPluginState& s) {
    const std::string_view what = info;
    if (what == "look") {
        s.climate->look(now());
        tell(*this, s);
        rt::process_timers().send_after(Look, *this, "look");
    } else if (what == "listeners") {
        broadcast_events_hvac_state(s.air->now());
    } else if (what == "screens") {
        broadcast_panel_hvac_panel(s.panel->now());
    }
}

HvacState HvacPlugin::handle_call(const HvacNow&, HvacPluginState& s) { return s.air->now(); }
HvacAnswer HvacPlugin::handle_call(const HvacSet& m, HvacPluginState& s) { return answer(*this, s, s.climate->set(m.zone, m.celsius, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacWarmer& m, HvacPluginState& s) { return answer(*this, s, s.climate->warmer(m.zone, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacCooler& m, HvacPluginState& s) { return answer(*this, s, s.climate->cooler(m.zone, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacFan& m, HvacPluginState& s) { return answer(*this, s, s.climate->fan(m.zone, m.percent, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacAir& m, HvacPluginState& s) { return answer(*this, s, s.climate->airFlow(m.zone, uint32_t(m.air_flow), now())); }
HvacAnswer HvacPlugin::handle_call(const HvacRecirculation& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::Recirculation, m.zone, m.on, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacFrontDefroster& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::FrontDefroster, m.zone, m.on, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacRearDefroster& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::RearDefroster, m.zone, m.on, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacPower& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::Power, m.zone, m.on, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacAutomatic& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::Automatic, m.zone, m.on, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacSync& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::Sync, m.zone, m.on, now())); }
HvacAnswer HvacPlugin::handle_call(const HvacMaxDefrost& m, HvacPluginState& s) { return answer(*this, s, s.climate->turn(Climate::Switch::MaxDefrost, m.zone, m.on, now())); }

HvacPanel HvacPlugin::handle_call(const HvacPanelNow&, HvacPluginState& s) { return s.panel->now(); }
HvacPanelAnswer HvacPlugin::handle_call(const HvacHand& m, HvacPluginState& s) {
    const auto done = s.climate->hand(m, now());
    tell(*this, s);
    HvacPanelAnswer out{};
    out.reason = reason(done);
    out.has_panel = true;
    out.panel = s.panel->now();
    return out;
}

}  // namespace system_hvac
