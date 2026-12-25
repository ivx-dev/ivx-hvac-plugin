// shared/stand.h with Theia's real State Management, which the vehicle's stand-in tells of the car.
//   stand_test SM VEHICLE-STANDIN
//   stand_test SM VEHICLE-STANDIN hold      the car is parked for as long as this runs: for another test
#include "NodeRef.hh"
#include "TipcMux.hh"
#include "stand.h"
#include "system/services/sm/sm.pb.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

namespace rt = ::theia::runtime;
THEIA_DECLARE_REMOTE_CODEC(system_services_sm_SystemBoot)
THEIA_DECLARE_REMOTE_CODEC(system_services_sm_StartupComplete)
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "Failed at %d: %s\n", __LINE__, #c); std::_Exit(1); } } while (false)

using vehicle::Stand;
struct Test { static constexpr const char* kNodeName = "stand_test"; } test;
static std::atomic<Stand> is{Stand::Unknown};

static bool becomes(Stand wanted, int seconds) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (is != wanted && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(20));
    return is == wanted;
}
static int start(const char* program) {
    const int pid = fork();
    if (!pid) prctl(PR_SET_PDEATHSIG, SIGKILL), execl(program, program, nullptr), std::_Exit(127);
    return pid;
}

int main(int count, char** argv) {
    const std::string file = std::string(std::getenv("TEST_TMPDIR")) + "/vehicle";
    const auto say = [&](const char* words) { std::ofstream(file) << words; };
    setenv("IVX_VEHICLE_STANDIN", file.c_str(), 1);
    rt::TipcMux mux;
    rt::set_process_mux(&mux);
    mux.start();
    vehicle::StandWatch watch([](Stand now) { is = now; });     // before there is a State Management
    const int sm = start(argv[1]);
    std::this_thread::sleep_for(std::chrono::seconds(3));
    const rt::TipcAddr gate{0x8001001Du, 0u};
    rt::cast(test, system_services_sm_SystemBoot{}, gate);
    rt::cast(test, system_services_sm_StartupComplete{}, gate);
    say("car parked\n");
    const int car = start(argv[2]);
    CHECK(becomes(Stand::Parked, 10));
    if (count > 3) {
        std::puts("parked");
        std::fflush(stdout);
        for (;;) pause();
    }
    say("car ready\n");
    CHECK(becomes(Stand::Ready, 4));
    say("car driving\n");
    CHECK(becomes(Stand::Driving, 4));
    say("car parked\n");
    CHECK(becomes(Stand::Parked, 4));
    kill(car, SIGKILL);
    CHECK(becomes(Stand::Unknown, 8));
    const int again = start(argv[2]);
    CHECK(becomes(Stand::Parked, 6));
    kill(sm, SIGKILL);
    CHECK(becomes(Stand::Unknown, 4));
    kill(again, SIGKILL);
    while (wait(nullptr) > 0) {}
    std::puts("PASS parked, ready, driving; and not known when nobody says it any more, or State Management is gone");
    std::fflush(stdout);
    std::_Exit(0);
}
