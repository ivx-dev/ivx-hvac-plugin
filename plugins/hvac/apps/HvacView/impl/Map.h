#pragma once
// The panel for the QML (Presenter.qml): the plugin's view and the host application say it the same way.
#include "cabin_map.h"
#include "system/hvac/hvac.pb.h"

namespace climate {

inline QVariantMap map(const system_hvac_HvacPanel& s) {
    // As Presenter.Is
    const auto is = [](system_hvac_HvacShown how) { return how == system_hvac_HvacShown_HvacShown_HVAC_REPORTED ? 0 : how == system_hvac_HvacShown_HvacShown_HVAC_ON_ITS_WAY ? 1 : 2; };
    const auto station = [&](const system_hvac_HvacStation& z) {
        return QVariantMap{{"temperature", z.celsius}, {"fan", z.fan}, {"on", z.blows}, {"air", z.air}, {"temperatureIs", is(z.celsius_is)}, {"fanIs", is(z.fan_is)}, {"airIs", is(z.air_is)}};
    };
    return {{"standIn", s.stand_in}, {"lowest", s.lowest}, {"highest", s.highest}, {"degreeStep", s.degree_step}, {"fanSteps", s.fan_steps},
            {"driver", station(s.driver)}, {"passenger", station(s.passenger)}, {"power", s.power}, {"automatic", s.automatic}, {"sync", s.sync},
            {"maxCooling", s.mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_COOLING}, {"maxDefrost", s.mode == system_hvac_HvacMode_HvacMode_HVAC_MAX_DEFROST},
            {"cooling", s.cooling}, {"recirculation", s.recirculation}, {"rearDefrost", s.rear_defroster}, {"powerIs", is(s.power_is)}, {"coolingIs", is(s.cooling_is)},
            {"recirculationIs", is(s.recirculation_is)}, {"rearIs", is(s.rear_defroster_is)}, {"notice", int(s.notice)}, {"about", s.about}, {"car", vehicle::carMap(s.car)}};
}
// What Presenter.qml calls: hand {key, value, seat}, the numbers of HvacKey and HvacSeat.
inline system_hvac_HvacHand hand(const QVariantMap& arguments) {
    system_hvac_HvacHand m{};
    m.key = system_hvac_HvacKey(arguments["key"].toInt());
    m.value = arguments["value"].toFloat();
    m.seat = system_hvac_HvacSeat(arguments["seat"].toInt());
    return m;
}

}  // namespace climate
