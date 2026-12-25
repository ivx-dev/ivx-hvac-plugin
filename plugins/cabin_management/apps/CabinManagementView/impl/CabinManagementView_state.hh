#pragma once
#include "lib/CabinManagementView_netgraph.hh"
#include "system/cabin_management/cabin_management.pb.h"

#include "View.h"

namespace system_cabin_management {

struct CabinManagementInView {
    using Ref = netgraph::CabinManagementPluginRef;
    using State = system_cabin_management_CabinState;
    using Tell = std::function<void(const State&)>;

    static std::optional<State> read(Ref& plugin);
    static QVariantMap map(const State& s);
    static std::optional<QVariantMap> act(Ref& plugin, const ivx::ViewCall& call, const Tell& tell);
};

struct CabinManagementViewState {
    ivx::View<CabinManagementInView> view;
};

}  // namespace system_cabin_management
