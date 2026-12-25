#pragma once

#include "Told.h"
#include "service.h"
#include "stand.h"

#include <atomic>
#include <memory>

namespace system_cabin_management {

struct CabinManagementPluginState {
    std::unique_ptr<cabin::Service> cabin;
    std::unique_ptr<ivx::plugin::Told<system_cabin_management_CabinState>> told;
    std::unique_ptr<ivx::plugin::Told<system_cabin_management_CabinOpenings>> openings;      // Nina's
    std::unique_ptr<ivx::plugin::Attach> core, nina;
    std::atomic<vehicle::Stand> stands{vehicle::Stand::Unknown};   // written by the watch's thread
    std::unique_ptr<vehicle::StandWatch> watch;
};

}  // namespace system_cabin_management
