#include "lib/HvacView.hh"

#include "Map.h"

namespace system_hvac {

namespace rt = ::theia::runtime;

std::optional<HvacPanel> HvacInView::read(Ref& plugin) {
    const auto r = rt::call<HvacPanel>(plugin, HvacPanelNow{}, 0, 1000);
    if (r.tag != rt::CallTag::Reply) return std::nullopt;
    return r.reply;
}

QVariantMap HvacInView::map(const State& s) { return climate::map(s); }

// "done" is that the plugin took it: what became of it is in the state.
std::optional<QVariantMap> HvacInView::act(Ref& plugin, const ivx::ViewCall& call, const Tell& tell) {
    if (call.operation != QLatin1String("hand")) return QVariantMap{{"done", false}};
    const auto r = rt::call<HvacPanelAnswer>(plugin, climate::hand(call.arguments), 0, 1000);
    if (r.tag != rt::CallTag::Reply) return std::nullopt;
    tell(r.reply.panel);
    return QVariantMap{{"done", r.reply.reason == system_ivx_plugin::PLUGIN_OK}};
}

void HvacView::init(HvacViewState& s) { s.view.init(*this); }
void HvacView::handle_cast(const HvacPanel& m, HvacViewState& s) { s.view.event(m); }
void HvacView::handle_info(const char* info, HvacViewState& s) { s.view.info(*this, info); }

}  // namespace system_hvac
