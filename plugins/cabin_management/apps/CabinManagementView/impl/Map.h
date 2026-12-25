#pragma once
// The cabin for the QML (Card.qml, Panel.qml): the plugin's view and the host application say it the same way.
#include "cabin_map.h"
#include "system/cabin_management/cabin_management.pb.h"

namespace cabin {

inline QVariantMap bodyMap(const system_cabin_management_CabinBody& b) {
    QVariantMap m;
#define ONE(name, field) if (b.field##_count) m[name] = b.field[0]
    ONE("frontLeftDoor", front_left_door); ONE("frontRightDoor", front_right_door); ONE("rearLeftDoor", rear_left_door); ONE("rearRightDoor", rear_right_door);
    ONE("hood", hood); ONE("trunk", trunk);
    ONE("frontLeftLocked", front_left_locked); ONE("frontRightLocked", front_right_locked); ONE("rearLeftLocked", rear_left_locked); ONE("rearRightLocked", rear_right_locked);
    ONE("trunkLocked", trunk_locked); ONE("rearLeftWindow", rear_left_window); ONE("rearRightWindow", rear_right_window);
#undef ONE
    return m;
}
inline QVariantMap chargeMap(const system_cabin_management_CabinCharge& b) {
    QVariantMap m{{"timer", int(b.timer)}, {"time", QString::fromUtf8(b.time)}};
#define ONE(name, field) if (b.field##_count) m[name] = b.field[0]
    ONE("percent", percent); ONE("charging", charging); ONE("wanted", wanted); ONE("limit", limit); ONE("secondsLeft", seconds_left);
    ONE("cable", cable); ONE("cableLocked", cable_locked); ONE("port", port); ONE("fuelFlap", fuel_flap);
#undef ONE
    return m;
}
inline QVariantMap map(const system_cabin_management_CabinState& s) {
    QVariantMap requests;       // by seat and part: "0.3"
    for (pb_size_t i = 0; i < s.requests_count; ++i) {
        const auto& r = s.requests[i];
        requests[QString::number(r.seat) + QLatin1Char('.') + QString::number(r.part)] = QVariantMap{{"phase", int(r.phase)}, {"to", r.to}};
    }
    return {{"standIn", s.stand_in}, {"motion", int(s.motion)}, {"car", vehicle::carMap(s.car)}, {"driver", vehicle::seatMap(s.driver)}, {"passenger", vehicle::seatMap(s.passenger)},
            {"body", bodyMap(s.body)}, {"charge", chargeMap(s.charge)}, {"can", QVariantList{s.can, s.can_driver, s.can_passenger}}, {"requests", requests}};
}
inline system_cabin_management_CabinMove move(const QVariantMap& of) {
    return {system_cabin_management_CabinPart(of["part"].toInt()), system_cabin_management_CabinWho(of["seat"].toInt()), of["to"].toFloat(), of["stop"].toBool()};
}

}  // namespace cabin
