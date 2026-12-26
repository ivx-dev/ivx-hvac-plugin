// ivx-hvac-now — Climate's state as Nina reads it (HvacControl.Now), one line of JSON, for a check in a guest without Python.
//
//   ivx-hvac-now        {"revision":12,"stand_in":true,"zones":[{"name":"cabin","celsius":21,...},...]}
//
// It calls Now and nothing else. A number or a switch that is not known is left out, never 0 or false; so is a phase or a reach
// that is none or not known, and where the air goes when the car does not say. Exit: 2 wrong use; 3 Climate does not answer.
#include "NodeRef.hh"
#include "TipcMux.hh"
#include "lib/hvac_codecs.hh"

#include <cstdio>
#include <iterator>
#include <string>

namespace {

struct HvacTag { static constexpr const char* kNodeName = "hvac_plugin"; };
using Hvac = theia::runtime::RemoteRef<HvacTag, 0xd0495301u, 3u>;     // system/hvac/package.art: node HvacPlugin, plugin 3

const char* const kPhase[] = {nullptr, "ASKED", "CONFIRMED", "REFUSED", "NOT_SEEN", "OVERTAKEN"};
const char* const kReach[] = {nullptr, "FIXED", "LOWEST", "BETWEEN", "HIGHEST"};
const char* const kFlow[] = {nullptr, "TO_FACE", "TO_FLOOR", "TO_FACE_AND_FLOOR", "TO_WINDSCREEN", "TO_FACE_AND_WINDSCREEN",
                             "TO_FLOOR_AND_WINDSCREEN", "TO_ALL"};
static_assert(std::size(kPhase) == _system_hvac_HvacPhase_ARRAYSIZE && std::size(kReach) == _system_hvac_HvacReach_ARRAYSIZE &&
              std::size(kFlow) == _system_hvac_HvacAirFlow_ARRAYSIZE, "a word without its name");

struct Line {
    std::string out;
    void key(const char* k) { out += (out.back() == '{' || out.back() == '[' ? "\"" : ",\"") + std::string(k) + "\":"; }
    template <class T, size_t N> void word(const char* k, T v, const char* const (&names)[N]) {
        if (size_t(v) < N && names[size_t(v)]) key(k), out += std::string("\"") + names[size_t(v)] + "\"";
    }
    void number(const char* k, const float* v, pb_size_t n) { if (n) { char b[32]; std::snprintf(b, sizeof b, "%g", double(*v)); key(k), out += b; } }
    void number(const char* k, const uint32_t* v, pb_size_t n) { if (n) key(k), out += std::to_string(*v); }
    void yes(const char* k, const bool* v, pb_size_t n) { if (n) key(k), out += *v ? "true" : "false"; }
};

}  // namespace

int main(int argc, char**) {
    if (argc != 1) return std::fputs("ivx-hvac-now: no arguments; it prints Climate's state\n", stderr), 2;
    theia::runtime::TipcMux mux;
    Hvac hvac;
    if (hvac.connect(1000)) {
        mux.watch_remote_ref(hvac);
        mux.start();
        const auto r = theia::runtime::call<system_hvac_HvacState>(hvac, system_hvac_HvacNow{}, 0, 2000);
        mux.stop();
        if (r.tag == theia::runtime::CallTag::Reply) {
            const auto& s = r.reply;
            Line l{"{"};
            if (s.has_stamp) l.key("revision"), l.out += std::to_string(s.stamp.revision);
            l.key("stand_in"), l.out += s.stand_in ? "true" : "false";
            l.key("zones"), l.out += "[";
            for (pb_size_t i = 0; i < s.zones_count; ++i) {
                const auto& z = s.zones[i];
                l.out += i ? ",{" : "{";
                l.key("name"), l.out += "\"" + std::string(z.name) + "\"";     // the car's own word: letters only
                l.number("celsius", z.celsius, z.celsius_count), l.number("set_celsius", z.set_celsius, z.set_celsius_count);
                l.number("fan_percent", z.fan_percent, z.fan_percent_count);
                l.word("set_reach", z.set_reach, kReach), l.word("set_phase", z.set_phase, kPhase);
                l.word("fan_reach", z.fan_reach, kReach), l.word("fan_phase", z.fan_phase, kPhase);
                l.word("air_flow", z.air_flow, kFlow), l.word("air_flow_reach", z.air_flow_reach, kReach), l.word("air_flow_phase", z.air_flow_phase, kPhase);
                l.yes("recirculation", z.recirculation, z.recirculation_count);
                l.word("recirculation_reach", z.recirculation_reach, kReach), l.word("recirculation_phase", z.recirculation_phase, kPhase);
                l.yes("front_defroster", z.front_defroster, z.front_defroster_count);
                l.word("front_defroster_reach", z.front_defroster_reach, kReach), l.word("front_defroster_phase", z.front_defroster_phase, kPhase);
                l.yes("rear_defroster", z.rear_defroster, z.rear_defroster_count);
                l.word("rear_defroster_reach", z.rear_defroster_reach, kReach), l.word("rear_defroster_phase", z.rear_defroster_phase, kPhase);
                l.yes("power", z.power, z.power_count), l.yes("automatic", z.automatic, z.automatic_count);
                l.yes("sync", z.sync, z.sync_count), l.yes("max_defrost", z.max_defrost, z.max_defrost_count);
                l.word("modes_reach", z.modes_reach, kReach), l.word("power_phase", z.power_phase, kPhase);
                l.word("automatic_phase", z.automatic_phase, kPhase), l.word("sync_phase", z.sync_phase, kPhase);
                l.word("max_defrost_phase", z.max_defrost_phase, kPhase);
                l.out += "}";
            }
            std::puts((l.out + "]}").c_str());
            return 0;
        }
    }
    std::fputs("ivx-hvac-now: Climate does not answer\n", stderr);
    return 3;
}
