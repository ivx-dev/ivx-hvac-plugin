#pragma once
// A simulated car, for the build machine: it reports its signals and does what it is asked a moment later. A hand on the
// car's own controls is `hand`. How it misbehaves is `ways`. Plain C++, any thread; the time is the caller's.
#include "link.h"

#include <chrono>
#include <cmath>
#include <mutex>

namespace vehicle {

class SimCar {
public:
    using Time = std::chrono::steady_clock::time_point;
    enum class Ways { Obeys, Refuses, Silent, Away };   // Silent: takes it and does nothing. Away: reports nothing

    explicit SimCar(std::vector<Row> rows, std::chrono::milliseconds takes = std::chrono::milliseconds(300)) : takes_(takes) {
        for (auto& row : rows) {
            Signal s{std::move(row)};
            s.value = s.target = std::clamp(0.f, s.row.low, s.row.high);
            for (const auto& [end, rate] : Rates) if (s.row.path.ends_with(end)) s.rate = rate;
            all_.push_back(std::move(s));
        }
    }
    const Row& row(size_t i) const { return all_[i].row; }
    size_t size() const { return all_.size(); }
    std::optional<size_t> find(std::string_view path) const {
        for (size_t i = 0; i < all_.size(); ++i) if (all_[i].row.path == path) return i;
        return {};
    }

    void hand(std::string_view path, float value, bool at_once = false) {
        const std::lock_guard lock(mutex_);
        if (const auto i = find(path)) {
            auto& s = all_[*i];
            s.target = std::clamp(value, s.row.low, s.row.high);
            if (at_once || s.rate == 0) s.value = s.target;
            s.asked.clear();
        }
    }
    void hand(std::string_view path, std::string text) {
        const std::lock_guard lock(mutex_);
        if (const auto i = find(path)) all_[*i].text = std::move(text), all_[*i].value = 1;
    }
    void unknown(std::string_view path, bool is) {
        const std::lock_guard lock(mutex_);
        if (const auto i = find(path)) all_[*i].unknown = is;
    }
    void ways(Ways ways) { const std::lock_guard lock(mutex_); ways_ = ways; }
    Ways ways() const { const std::lock_guard lock(mutex_); return ways_; }

    Sent ask(size_t i, float value, Time now) {
        const std::lock_guard lock(mutex_);
        if (ways_ == Ways::Refuses || ways_ == Ways::Away || !all_[i].row.settable) return Sent::Refused;
        log_.push_back({std::string(all_[i].row.path), value});
        if (ways_ == Ways::Obeys) all_[i].asked.push_back({value, now + takes_});
        return Sent::Taken;
    }
    std::optional<Reading> at(size_t i) const {
        const std::lock_guard lock(mutex_);
        const auto& s = all_[i];
        if (s.unknown || ways_ == Ways::Away) return {};
        if (s.row.kind != Kind::List) return Reading{s.row.kind == Kind::Float ? s.value : std::round(s.value)};
        return s.text.empty() ? std::nullopt : std::optional(Reading{1, {s.text}});
    }
    std::vector<std::pair<std::string, float>> log() const { const std::lock_guard lock(mutex_); return log_; }      // all that was taken
    // What was asked is done, what moves goes on, and the air inside follows what blows.
    void tick(Time now) {
        const std::lock_guard lock(mutex_);
        const float seconds = last_ == Time{} ? 0 : std::min(1.f, std::chrono::duration<float>(now - last_).count());
        last_ = now;
        for (auto& s : all_) {
            for (; !s.asked.empty() && s.asked.front().second <= now; s.asked.erase(s.asked.begin())) {
                s.target = std::clamp(s.asked.front().first, s.row.low, s.row.high);
                if (s.rate == 0) s.value = s.target;
                if (s.row.path.ends_with(".Switch")) moved(s.row.path, int(s.value));
            }
            if (s.rate > 0) s.value += std::clamp(s.target - s.value, -s.rate * seconds, s.rate * seconds);
        }
        const auto inside = find(Hvac + "AmbientAirTemperature");
        if (!inside) return;
        for (const std::string who : {"Driver", "Passenger"}) {
            const auto degrees = find(Hvac + "Station.Row1." + who + ".Temperature"), fan = find(Hvac + "Station.Row1." + who + ".FanSpeed");
            if (degrees && fan) all_[*inside].value += (all_[*degrees].value - all_[*inside].value) * 0.0002f * all_[*fan].value * seconds;
        }
        all_[*inside].target = all_[*inside].value;
    }

private:
    void moved(std::string_view by, int asked) {     // the words of Window.Switch and the like, and Sunroof's two more
        const std::string of(by.substr(0, by.size() - 6));
        const auto place = find(of + "Position"), open = find(of + "IsOpen");
        if (!place && !open) return;
        auto& s = all_[place ? *place : *open];
        s.target = asked == 0 ? s.value : asked == 2 || asked == 4 ? s.row.high : asked == 5 ? s.row.low : 0;
        if (s.rate == 0) s.value = s.target;
    }
    struct Signal {
        Row row;
        float value = 0, target = 0, rate = 0;      // rate: a second; 0: at once
        std::string text{};
        bool unknown = false;
        std::vector<std::pair<float, Time>> asked{};
    };
    static inline const std::string Hvac = "Vehicle.Cabin.HVAC.";
    static constexpr std::pair<std::string_view, float> Rates[] = {
        {"Window.Position", 30}, {"Sunroof.Position", 35}, {"Side.Position", 70}, {"Side.Height", 18}, {"Tilt", 4}, {"Seating.Length", 16},
        {"SupportLeft", 28}, {"SideBolsterSupport", 28}, {"Recline", 16}, {"LumbarHeight", 14}, {"LumbarSupport", 28}, {"Headrest.Height", 22}};
    std::vector<Signal> all_;
    std::vector<std::pair<std::string, float>> log_;
    mutable std::mutex mutex_;
    Ways ways_ = Ways::Obeys;
    std::chrono::milliseconds takes_;
    Time last_{};
};

// A plugin's connection to it without a Databroker. Whoever has the car ticks it.
class SimLink : public Link {
public:
    SimLink(std::shared_ptr<SimCar> car, const std::vector<Row>& rows) : car_(std::move(car)) {
        for (const auto& row : rows) rows_.push_back(car_->find(row.path));
    }
    Report now() override {
        Report all;
        for (const auto& i : rows_) all.push_back(i ? car_->at(*i) : std::nullopt);
        for (const auto& done : std::exchange(done_, {})) done();
        return all;
    }
    void set(size_t row, float value, std::function<void(Sent)> done) override {
        const auto sent = rows_[row] ? car_->ask(*rows_[row], value, std::chrono::steady_clock::now()) : Sent::Refused;
        done_.push_back([done = std::move(done), sent] { done(sent); });
    }
    bool settable(size_t row) const override { return rows_[row] && car_->row(*rows_[row]).settable; }

private:
    std::shared_ptr<SimCar> car_;
    std::vector<std::optional<size_t>> rows_;
    std::vector<std::function<void()>> done_;
};

}  // namespace vehicle
