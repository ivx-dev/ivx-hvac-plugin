#pragma once
// The signals of the vehicle (VSS 6.0) that Climate reads, and the ten of them that it sets. The order is climate::Signal's;
// after them the air inside and what the rear is set to, which are read only.
#include "link.h"

namespace climate {

// AirDistribution has UP, MIDDLE and DOWN; the words for more than one are our extension of the catalogue. In the order of
// climate::Air's bits, less one.
inline const std::vector<std::string_view> AirWords{"MIDDLE", "DOWN", "MIDDLE_DOWN", "UP", "UP_MIDDLE", "UP_DOWN", "UP_MIDDLE_DOWN"};
#define HVAC "Vehicle.Cabin.HVAC."
inline std::vector<vehicle::Row> rows() {
    using vehicle::Kind;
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
        {HVAC "AmbientAirTemperature", Kind::Float, -60, 100},
        {HVAC "Station.Row2.Driver.Temperature", Kind::Float, 0, 50},
    };
}
#undef HVAC

}  // namespace climate
