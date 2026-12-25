#include "stand.h"

#include "NodeRef.hh"
#include "system/services/sm/sm.pb.h"

#include <chrono>

THEIA_DECLARE_REMOTE_CODEC(system_services_sm_SmEmpty)
THEIA_DECLARE_REMOTE_CODEC(system_services_sm_SmStateMsg)

namespace vehicle {
namespace {

namespace rt = ::theia::runtime;
struct StateManagement { static constexpr const char* kNodeName = "sm_daemon"; };

}  // namespace

Stand askStand() {
    rt::RemoteRef<StateManagement, 0x8001000Du, 0u> sm;     // Theia's system/services/sm
    if (!sm.connect(300)) return Stand::Unknown;
    const auto r = rt::call<system_services_sm_SmStateMsg>(sm, system_services_sm_SmEmpty{}, 0, 700);
    if (r.tag != rt::CallTag::Reply) return Stand::Unknown;
    switch (r.reply.state) {
    case system_services_sm_SmState_SmState_PARKED: return Stand::Parked;
    case system_services_sm_SmState_SmState_READY: return Stand::Ready;
    case system_services_sm_SmState_SmState_DRIVING: return Stand::Driving;
    default: return Stand::Unknown;
    }
}

StandWatch::StandWatch(std::function<void(Stand)> changed)
    : thread_([this, changed = std::move(changed)] {
          auto last = Stand::Unknown;
          std::unique_lock<std::mutex> lock(mutex_);
          while (!stop_) {
              lock.unlock();
              if (const auto now = askStand(); now != last) changed(last = now);
              lock.lock();
              wake_.wait_for(lock, std::chrono::milliseconds(500), [this] { return stop_; });
          }
      }) {}

StandWatch::~StandWatch() {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    wake_.notify_all();
    thread_.join();
}

}  // namespace vehicle
