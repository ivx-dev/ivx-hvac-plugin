// The rights of each plugin's tokens are those of its own signals, no more and no fewer; and the test rig's
// vehicle has them all:  scopes FOLDER RIG [write]
// FOLDER is yocto/recipes-ivx, RIG tests/rig. With "write" the files are made anew.
#include "cabin.h"
#include "kuksa_car.h"
#include "service.h"
#include "signals.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    int wrong = 0;
    const auto is = [&](const std::string& file, const std::string& text) {
        if (argc > 3) return void(std::ofstream(file) << text);
        std::ifstream in(file);
        if (std::string(std::istreambuf_iterator<char>(in), {}) != text) ++wrong, std::cerr << file << " is not what the plugins' signals are: run `scopes FOLDER RIG write`\n";
    };
    const auto one = [&](const std::string& file, const std::string& says, const char* right, const std::vector<vehicle::Row>& rows, bool set) {
        std::set<std::string> paths;
        for (const auto& row : rows) if (!set || row.settable) paths.insert(std::string(row.path));
        std::string text = "# " + says + "\ngroup:ivx-" + (file.find("-hvac/") != std::string::npos ? "hvac" : "cabin-management") + "\n";    // the plugin's own user reads its key
        for (const auto& path : paths) text += std::string(right) + ":" + path + "\n";
        is(argv[1] + file, text);
    };
    auto climate = climate::rows();
    const auto car = vehicle::rowsOf(vehicle::carSignals()), cabin = vehicle::rowsOf(cabin::rows());
    climate.insert(climate.end(), car.begin(), car.end());
    one("/ivx-plugin-hvac/files/ivx-climate.scope", "What Climate reads, made by tests/scopes.cpp of its signals.", "read", climate, false);
    one("/ivx-plugin-hvac/files/ivx-climate-set.scope", "What Climate may ask for, made by tests/scopes.cpp of its signals.", "actuate", climate, true);
    one("/ivx-plugin-cabin-management/files/ivx-cabin.scope", "What Cabin reads, made by tests/scopes.cpp of its signals.", "read", cabin, false);
    one("/ivx-plugin-cabin-management/files/ivx-cabin-set.scope", "What Cabin may ask for, made by tests/scopes.cpp of its signals.", "actuate", cabin, true);
    climate.insert(climate.end(), cabin.begin(), cabin.end());
    std::ostringstream all;
    vehicle::catalogue(all, climate);
    is(std::string(argv[2]) + "/signals.json", all.str() + "\n");
    return wrong;
}
