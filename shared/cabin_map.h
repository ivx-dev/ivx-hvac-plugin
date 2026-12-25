#pragma once
// The same messages for the QML (LiveCar, LiveSeat): what is not known has no entry. Only what the view's library may bring along.
#include <QString>
#include <QVariantMap>

namespace vehicle {

#define ONE(name, field) if (m.field##_count) out[name] = m.field[0]
template <class Car> QVariantMap carMap(const Car& m) {
    QVariantMap out{{"driverRight", m.driver_right}};
    ONE("leftWindow", left_window);
    ONE("rightWindow", right_window);
    ONE("sunroof", sunroof);
    ONE("wiping", wiping);
    ONE("wipesPerMinute", wipes_per_minute);
    ONE("leftMirrorFolded", left_mirror_folded);
    ONE("rightMirrorFolded", right_mirror_folded);
    ONE("mirrorHeating", mirror_heating);
    ONE("ambientOn", ambient_on);
    ONE("ambientLevel", ambient_level);
    ONE("lowBeam", low_beam);
    ONE("highBeam", high_beam);
    ONE("leftIndicator", left_indicator);
    ONE("rightIndicator", right_indicator);
    if (*m.ambient) out["ambient"] = QString::fromUtf8(m.ambient);
    return out;
}
template <class Seat> QVariantMap seatMap(const Seat& m) {
    QVariantMap out;
    ONE("slide", slide);
    ONE("height", height);
    ONE("inclination", inclination);
    ONE("depth", depth);
    ONE("cushionSides", cushion_sides);
    ONE("recline", recline);
    ONE("backSides", back_sides);
    ONE("lumbarHeight", lumbar_height);
    ONE("lumbar", lumbar);
    ONE("headrest", headrest);
    ONE("heatingCooling", heating_cooling);
    return out;
}
#undef ONE

}  // namespace vehicle
