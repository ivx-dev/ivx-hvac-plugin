#pragma once

#include "lib/HvacPlugin_netgraph.hh"
#include "system/hvac/hvac.pb.h"

#include "Told.h"
#include "climate.h"

#include <memory>

namespace system_hvac {

struct HvacPluginState {
    std::unique_ptr<climate::Climate> climate;
    std::unique_ptr<ivx::plugin::Told<system_hvac_HvacPanel>> panel;    // for the screen
    std::unique_ptr<ivx::plugin::Told<system_hvac_HvacState>> air;      // for Nina
    std::unique_ptr<ivx::plugin::Attach> core, nina;
};

}  // namespace system_hvac
