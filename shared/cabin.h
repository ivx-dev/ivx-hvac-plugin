#pragma once
// The signals of the cabin (VSS 6.0), as they are shown: what of it may be asked for, Cabin says (core/service.h). Climate reads those of the car, Cabin all of them. The
// numbers of this car (how far a seat travels) come with its description; these stand in for it.
#include "link.h"

namespace vehicle {

enum class Of { Car, Driver, Passenger };
enum class Side { None, Driver, Passenger };    // "left" and "right" are the car's; which is the driver's, its description says
struct Shown {
    Of of;
    Side side;
    const char* name;           // as CarState and SeatState have it; with a side: leftWindow for "Window"
    Row row;
    float at0 = 0, at1 = 1;     // the reported number that is 0, and the one that is 1, there
};
inline std::vector<Shown> carSignals() {
    using enum Kind;
    static const std::vector<std::string_view> sides{"LEFT", "MIDDLE", "RIGHT"};
    return {
        {Of::Car, Side::None, "driverRight", {"Vehicle.Cabin.DriverPosition", Word, 0, 2, false, sides}, 0, 2},
        {Of::Car, Side::Driver, "Window", {"Vehicle.Cabin.Door.Row1.DriverSide.Window.Position", Whole, 0, 100}},
        {Of::Car, Side::Passenger, "Window", {"Vehicle.Cabin.Door.Row1.PassengerSide.Window.Position", Whole, 0, 100}},
        {Of::Car, Side::None, "sunroof", {"Vehicle.Cabin.Sunroof.Position", Whole, -100, 100}},
        {Of::Car, Side::None, "wiping", {"Vehicle.Body.Windshield.Front.Wiping.System.IsWiping", Switch}},
        {Of::Car, Side::None, "wipesPerMinute", {"Vehicle.Body.Windshield.Front.Wiping.System.Frequency", Whole, 0, 200}},
        {Of::Car, Side::Driver, "MirrorFolded", {"Vehicle.Body.Mirrors.DriverSide.IsFolded", Switch}},
        {Of::Car, Side::Passenger, "MirrorFolded", {"Vehicle.Body.Mirrors.PassengerSide.IsFolded", Switch}},
        {Of::Car, Side::None, "mirrorHeating", {"Vehicle.Body.Mirrors.DriverSide.IsHeatingOn", Switch}},
        {Of::Car, Side::None, "ambientOn", {"Vehicle.Cabin.Light.AmbientLight.Row1.DriverSide.IsLightOn", Switch}},
        {Of::Car, Side::None, "ambientLevel", {"Vehicle.Cabin.Light.AmbientLight.Row1.DriverSide.Intensity", Whole, 0, 100}, 0, 100},
        {Of::Car, Side::None, "ambient", {"Vehicle.Cabin.Light.AmbientLight.Row1.DriverSide.Color", List, 1, 1}},   // one string
        {Of::Car, Side::None, "lowBeam", {"Vehicle.Body.Lights.Beam.Low.IsOn", Switch}},
        {Of::Car, Side::None, "highBeam", {"Vehicle.Body.Lights.Beam.High.IsOn", Switch}},
        {Of::Car, Side::None, "leftIndicator", {"Vehicle.Body.Lights.DirectionIndicator.Left.IsSignaling", Switch}},
        {Of::Car, Side::None, "rightIndicator", {"Vehicle.Body.Lights.DirectionIndicator.Right.IsSignaling", Switch}},
    };
}
inline std::vector<Shown> cabinSignals() {
    using enum Kind;
    auto all = carSignals();
#define SEAT(who, S) \
        {who, Side::None, "slide", {S "Position", Whole, 0, 1000}, 260, 257.4f}, /* in mm from its foremost place; here 0 is the rearmost */ \
        {who, Side::None, "height", {S "Height", Whole, 0, 500}, 0, 0.7f}, \
        {who, Side::None, "inclination", {S "Tilt", Float, -45, 45}, 0, 0.15f}, \
        {who, Side::None, "depth", {S "Seating.Length", Whole, 0, 500}, 0, 0.6f}, \
        {who, Side::None, "cushionSides", {S "Seating.SideBolsterSupportLeft", Float, 0, 100}}, \
        {who, Side::None, "recline", {S "Backrest.Recline", Float, -90, 90}, 0, 0.6f}, \
        {who, Side::None, "backSides", {S "Backrest.SideBolsterSupport", Float, 0, 100}}, \
        {who, Side::None, "lumbarHeight", {S "Backrest.LumbarHeight", Whole, 0, 255}, 0, 0.5f}, \
        {who, Side::None, "lumbar", {S "Backrest.LumbarSupport", Float, 0, 100}}, \
        {who, Side::None, "headrest", {S "Headrest.Height", Whole, 0, 255}, 0, 0.8f}, \
        {who, Side::None, "heatingCooling", {S "HeatingCooling", Whole, -100, 100}},
    const std::vector<Shown> seats{SEAT(Of::Driver, "Vehicle.Cabin.Seat.Row1.DriverSide.") SEAT(Of::Passenger, "Vehicle.Cabin.Seat.Row1.PassengerSide.")};
#undef SEAT
    all.insert(all.end(), seats.begin(), seats.end());
    return all;
}
inline std::vector<Row> rowsOf(const std::vector<Shown>& all) {
    std::vector<Row> rows;
    for (const auto& one : all) rows.push_back(one.row);
    return rows;
}

}  // namespace vehicle
