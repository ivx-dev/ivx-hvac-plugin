#pragma once
// What is reported of the cabin, into the messages of both plugins: they have the same fields (HvacCar and CabinCar, CabinSeat).
#include "cabin.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace vehicle {

// A part of a report: that of the signals `all`, which begins at `from`.
class Cabin {
public:
    Cabin(const std::vector<Shown>& all, const Report& report, size_t from = 0) : all_(all), report_(report), from_(from) {}

    template <class Car> void put(Car& m) const {
        const bool right = number(Of::Car, "driverRight").value_or(0) > 0.9f;       // in the middle: as at the left (VSS)
        const auto left = right ? Side::Passenger : Side::Driver, other = right ? Side::Driver : Side::Passenger;
        const auto car = [&](auto& to, auto& count, const char* name, Side side = Side::None) { one(to, count, number(Of::Car, name, side)); };
        m.driver_right = right;
        car(m.left_window, m.left_window_count, "Window", left);
        car(m.right_window, m.right_window_count, "Window", other);
        car(m.sunroof, m.sunroof_count, "sunroof");
        car(m.wiping, m.wiping_count, "wiping");
        car(m.wipes_per_minute, m.wipes_per_minute_count, "wipesPerMinute");
        car(m.left_mirror_folded, m.left_mirror_folded_count, "MirrorFolded", left);
        car(m.right_mirror_folded, m.right_mirror_folded_count, "MirrorFolded", other);
        car(m.mirror_heating, m.mirror_heating_count, "mirrorHeating");
        car(m.ambient_on, m.ambient_on_count, "ambientOn");
        car(m.ambient_level, m.ambient_level_count, "ambientLevel");
        car(m.low_beam, m.low_beam_count, "lowBeam");
        car(m.high_beam, m.high_beam_count, "highBeam");
        car(m.left_indicator, m.left_indicator_count, "leftIndicator");
        car(m.right_indicator, m.right_indicator_count, "rightIndicator");
        const auto colour = at(Of::Car, "ambient");
        if (colour && !(*colour)->list.empty()) (*colour)->list[0].copy(m.ambient, sizeof m.ambient - 1);
    }
    template <class Seat> void putSeat(Seat& m, Of who) const {
        const auto seat = [&](auto& to, auto& count, const char* name) { one(to, count, number(who, name)); };
        seat(m.slide, m.slide_count, "slide");
        seat(m.height, m.height_count, "height");
        seat(m.inclination, m.inclination_count, "inclination");
        seat(m.depth, m.depth_count, "depth");
        seat(m.cushion_sides, m.cushion_sides_count, "cushionSides");
        seat(m.recline, m.recline_count, "recline");
        seat(m.back_sides, m.back_sides_count, "backSides");
        seat(m.lumbar_height, m.lumbar_height_count, "lumbarHeight");
        seat(m.lumbar, m.lumbar_count, "lumbar");
        seat(m.headrest, m.headrest_count, "headrest");
        seat(m.heating_cooling, m.heating_cooling_count, "heatingCooling");
    }

private:
    std::optional<const Reading*> at(Of of, std::string_view name, Side side = Side::None, const Shown** which = nullptr) const {
        for (size_t i = 0; i < all_.size(); ++i)
            if (all_[i].of == of && all_[i].side == side && all_[i].name == name) {
                if (which) *which = &all_[i];
                return report_[from_ + i] ? std::optional(&*report_[from_ + i]) : std::nullopt;
            }
        return {};
    }
    std::optional<float> number(Of of, std::string_view name, Side side = Side::None) const {
        const Shown* which = nullptr;
        const auto is = at(of, name, side, &which);
        return is ? std::optional(std::round(((*is)->value - which->at0) / (which->at1 - which->at0) * 100) / 100) : std::nullopt;
    }
    template <class T, class Count> static void one(T (&to)[1], Count& count, std::optional<float> is) {
        count = is ? 1 : 0;
        to[0] = is ? T(*is) : T{};
    }

    const std::vector<Shown>& all_;
    const Report& report_;
    const size_t from_;
};

}  // namespace vehicle
