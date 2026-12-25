#pragma once

#include "Told.h"
#include "service.h"

#include <memory>

namespace system_cabin_management {

struct CabinManagementPluginState {
    std::unique_ptr<cabin::Service> cabin;
    std::unique_ptr<ivx::plugin::Told<system_cabin_management_CabinState>> told;
    std::unique_ptr<ivx::plugin::Attach> core;
};

}  // namespace system_cabin_management
