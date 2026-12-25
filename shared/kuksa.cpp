#include "kuksa.h"

#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <thread>

namespace vehicle {
namespace {

using ivx::vehicle::Broker;

class KuksaLink : public Link {
public:
    KuksaLink(Broker::To to, std::vector<Row> rows)
        : broker_(std::move(to), std::move(rows), [](const std::string& words) { std::fprintf(stderr, "%s\n", words.c_str()); }), thread_([this] { run(); }) {}
    ~KuksaLink() override {
        { const std::lock_guard lock(mutex_); stopping_ = true; }
        wake_.notify_all();
        thread_.join();
    }
    Report now() override {
        std::vector<std::function<void()>> done;
        { const std::lock_guard lock(mutex_); done.swap(done_); }
        for (const auto& one : done) one();
        return broker_.now();
    }
    void set(size_t row, float value, std::function<void(Sent)> done) override {
        { const std::lock_guard lock(mutex_); asked_.insert_or_assign(row, Asked{value, std::move(done)}); }
        wake_.notify_all();
    }
    bool settable(size_t row) const override { return broker_.settable(row); }

private:
    struct Asked { float value; std::function<void(Sent)> done; };
    void run() {
        for (std::unique_lock lock(mutex_);;) {
            wake_.wait(lock, [this] { return stopping_ || !asked_.empty(); });
            if (stopping_) return;
            const auto one = asked_.extract(asked_.begin());
            lock.unlock();
            const auto how = broker_.set(one.key(), one.mapped().value);
            lock.lock();
            // Lost: perhaps it was handed on, so only the report can say.
            const auto sent = how == Broker::Sent::Taken || how == Broker::Sent::Lost ? Sent::Taken : Sent::Refused;
            done_.push_back([done = one.mapped().done, sent] { done(sent); });
        }
    }

    Broker broker_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::map<size_t, Asked> asked_;
    std::vector<std::function<void()>> done_;
    bool stopping_ = false;
    std::thread thread_;
};

}  // namespace

Connect image(std::function<ivx::vehicle::Car()> car) {
    const auto set = [](const char* name) { const char* value = std::getenv(name); return std::string(value ? value : ""); };
    const auto address = set("IVX_VEHICLE_BROKER");
    if (address.empty()) return {};
    return kuksa({address, set("IVX_VEHICLE_BROKER_CA"), set("IVX_VEHICLE_BROKER_NAME"), set("IVX_VEHICLE_BROKER_TOKEN"), set("IVX_VEHICLE_BROKER_ACTUATE"), std::move(car)});
}
bool isReal() {
    const char* kind = std::getenv("IVX_VEHICLE_KIND");
    return kind && std::string_view(kind) == "vehicle";
}

Connect kuksa(Broker::To to) {
    return [to](std::vector<Row> rows) { return std::make_unique<KuksaLink>(to, std::move(rows)); };
}

}  // namespace vehicle
