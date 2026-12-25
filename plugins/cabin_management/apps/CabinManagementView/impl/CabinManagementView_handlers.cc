#include "lib/CabinManagementView.hh"

#include "Map.h"

namespace system_cabin_management {

namespace rt = ::theia::runtime;

std::optional<CabinState> CabinManagementInView::read(Ref& plugin) {
    const auto r = rt::call<CabinState>(plugin, CabinNow{}, 0, 1000);
    if (r.tag != rt::CallTag::Reply) return std::nullopt;
    return r.reply;
}

QVariantMap CabinManagementInView::map(const State& s) { return cabin::map(s); }

// "done" is that the plugin took it: what became of it is in the state.
std::optional<QVariantMap> CabinManagementInView::act(Ref& plugin, const ivx::ViewCall& call, const Tell& tell) {
    if (call.operation != QLatin1String("move")) return QVariantMap{{"done", false}};
    const auto r = rt::call<CabinAnswer>(plugin, cabin::move(call.arguments), 0, 1000);
    if (r.tag != rt::CallTag::Reply) return std::nullopt;
    tell(r.reply.state);
    return QVariantMap{{"done", r.reply.reason == system_ivx_plugin::PLUGIN_OK}};
}

void CabinManagementView::init(CabinManagementViewState& s) { s.view.init(*this); }
void CabinManagementView::handle_cast(const CabinState& m, CabinManagementViewState& s) { s.view.event(m); }
void CabinManagementView::handle_info(const char* info, CabinManagementViewState& s) { s.view.info(*this, info); }

}  // namespace system_cabin_management
