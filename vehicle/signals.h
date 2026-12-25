#pragma once
// The signals of the vehicle (VSS 6.0) that the two plugins use, and nothing else is read. The numbers of this car (how far a
// seat travels) come with its description; these stand in for it.
#include "link.h"

namespace vehicle {

// --- climate. The order is climate::Signal's, and after them the air inside.
// AirDistribution has UP, MIDDLE and DOWN; the words for more than one are our extension of the catalogue. In the order of
// climate::Air's bits, less one.
inline const std::vector<std::string_view> AirWords{"MIDDLE", "DOWN", "MIDDLE_DOWN", "UP", "UP_MIDDLE", "UP_DOWN", "UP_MIDDLE_DOWN"};
#define HVAC "Vehicle.Cabin.HVAC."
inline std::vector<Row> climateRows() {
    return {
        {HVAC "Station.Row1.Driver.Temperature", Kind::Float, 5, 40, true},
        {HVAC "Station.Row1.Passenger.Temperature", Kind::Float, 5, 40, true},
        {HVAC "Station.Row1.Driver.FanSpeed", Kind::Whole, 0, 100, true},
        {HVAC "Station.Row1.Passenger.FanSpeed", Kind::Whole, 0, 100, true},
        {HVAC "Station.Row1.Driver.AirDistribution", Kind::Word, 0, 6, true, AirWords},
        {HVAC "Station.Row1.Passenger.AirDistribution", Kind::Word, 0, 6, true, AirWords},
        {HVAC "IsAirConditioningActive", Kind::Switch, 0, 1, true},
        {HVAC "IsRecirculationActive", Kind::Switch, 0, 1, true},
        {HVAC "IsFrontDefrosterActive", Kind::Switch, 0, 1, true},
        {HVAC "IsRearDefrosterActive", Kind::Switch, 0, 1, true},
        {HVAC "AmbientAirTemperature", Kind::Float, -40, 85},
    };
}
#undef HVAC

// --- the cabin: only shown, so none may be asked for
enum class Of { Car, Driver, Passenger };
enum class Side { None, Driver, Passenger };    // "left" and "right" are the car's; which is the driver's, its description says
struct Shown {
    Of of;
    Side side;
    const char* name;           // the property that shows it (CarState, SeatState); with a side: leftWindow for "Window"
    Row row;
    float at0 = 0, at1 = 1;     // the reported number that is 0, and the one that is 1, there
};
inline std::vector<Shown> cabinSignals() {
    using enum Kind;
    std::vector<Shown> all{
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
inline std::vector<Row> cabinRows() {
    std::vector<Row> rows;
    for (const auto& one : cabinSignals()) rows.push_back(one.row);
    return rows;
}

}  // namespace vehicle
