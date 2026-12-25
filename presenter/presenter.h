#pragma once
// The presenter: it alone keeps the climate's state, by the rules of state.h. The view reads properties and calls the
// functions below, no more.
// STAND-IN: the vehicle does at once what it is asked, and its cabin gets warmer or cooler by a simple rule. The plugin's
// presenter asks the real one (VSS, through vehicle/link) and shows what it reports.
#include "state.h"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>
#include <cmath>

class Zone : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("the presenter has the zones")
    Q_PROPERTY(double temperature MEMBER temperature NOTIFY changed)
    Q_PROPERTY(int fan MEMBER fan NOTIFY changed)       // the step it has when it blows
    Q_PROPERTY(int air MEMBER air NOTIFY changed)
public:
    using QObject::QObject;
    double temperature = 22;
    int fan = 3;
    int air = 1;
signals:
    void changed();
};

class Presenter : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(double minTemperature READ minTemperature CONSTANT)
    Q_PROPERTY(double maxTemperature READ maxTemperature CONSTANT)
    Q_PROPERTY(int maxFan READ maxFan CONSTANT)
    Q_PROPERTY(Zone* left READ left CONSTANT)
    Q_PROPERTY(Zone* right READ right CONSTANT)
    Q_PROPERTY(bool power READ power NOTIFY changed)
    Q_PROPERTY(bool automatic READ automatic NOTIFY changed)
    Q_PROPERTY(bool sync READ sync NOTIFY changed)
    Q_PROPERTY(bool cooling READ cooling NOTIFY changed)
    Q_PROPERTY(bool maxCooling READ maxCooling NOTIFY changed)
    Q_PROPERTY(bool recirculation READ recirculation NOTIFY changed)
    Q_PROPERTY(bool maxDefrost READ maxDefrost NOTIFY changed)
    Q_PROPERTY(bool rearDefrost READ rearDefrost NOTIFY changed)
public:
    enum Air { Face = climate::Face, Floor = climate::Floor, Screen = climate::Screen };
    Q_ENUM(Air)
    using E = climate::Event;

    explicit Presenter(QObject* parent = nullptr) : QObject(parent), comfort_(vehicle_) {
        reset();
        connect(&second_, &QTimer::timeout, this, &Presenter::second);
        second_.start(1000);
    }
    double minTemperature() const { return vehicle_.lowest; }
    double maxTemperature() const { return vehicle_.highest; }
    int maxFan() const { return vehicle_.fanSteps; }
    Zone* left() { return &zones_[0]; }
    Zone* right() { return &zones_[1]; }
    bool power() const { return state_.power; }
    // Under a maximum mode automatic rests; without power nothing of it is at work.
    bool automatic() const { return state_.automatic == climate::AllF && state_.power && state_.mode == climate::Mode::None; }
    bool sync() const { return state_.sync; }
    bool cooling() const { return climate::effective(state_, comfort_.now()).cooling; }
    bool recirculation() const { return climate::effective(state_, comfort_.now()).recirculation; }
    bool maxCooling() const { return state_.mode == climate::Mode::MaxCooling; }
    bool maxDefrost() const { return state_.mode == climate::Mode::MaxDefrost; }
    bool rearDefrost() const { return state_.rear; }

    // The events. No zone: both.
    Q_INVOKABLE void stepTemperature(Zone* zone, int by) { send({E::TemperatureBy, by, station(zone)}); }
    Q_INVOKABLE void setTemperature(Zone* zone, double degrees) {
        const int index = qRound((degrees - vehicle_.lowest) / vehicle_.degreeStep);
        send({E::Temperature, std::clamp(index, 0, vehicle_.temperatures()), station(zone)});
    }
    Q_INVOKABLE void stepFan(Zone* zone, int by) { send({E::FanBy, by, station(zone)}); }
    Q_INVOKABLE void setFan(Zone* zone, int step) { send({E::Fan, step, station(zone)}); }
    Q_INVOKABLE void toggleAir(Zone* zone, int direction) { send({E::ToggleAir, direction, station(zone)}); }
    Q_INVOKABLE void setAir(Zone* zone, int directions) { send({E::SetAir, directions, station(zone)}); }
    Q_INVOKABLE void togglePower() { send({E::Power}); }
    Q_INVOKABLE void toggleAutomatic() { send({E::Auto}); }
    Q_INVOKABLE void toggleSync() { send({E::Sync}); }
    Q_INVOKABLE void toggleCooling() { send({E::Cooling}); }
    Q_INVOKABLE void toggleRecirculation() { send({E::Recirculation}); }
    Q_INVOKABLE void toggleRearDefrost() { send({E::Rear}); }
    Q_INVOKABLE void toggleMaxCooling() { send({E::MaxCooling}); }
    Q_INVOKABLE void toggleMaxDefrost() { send({E::MaxDefrost}); }
    // For the host and the tests: as at the first start.
    Q_INVOKABLE void reset() {
        state_ = {};
        state_.cooling = true;
        cabin_ = 24;
        show();
    }

signals:
    void changed();
    void refused(int why);      // climate::Refused: nothing followed

private:
    int station(Zone* zone) const { return zone == &zones_[0] ? 0 : zone == &zones_[1] ? 1 : E::Both; }
    void send(const E& event) {
        const bool rested = !(state_.automatic && state_.power && state_.mode == climate::Mode::None);
        const auto outcome = climate::apply(vehicle_, state_, comfort_.now(), event);
        if (state_.automatic && state_.power && state_.mode == climate::Mode::None && rested) comfort_.begin(state_, cabin_, seconds_);
        if (outcome.refused != climate::Refused::No) emit refused(int(outcome.refused));
        show();
    }
    void second() {
        ++seconds_;
        const auto asked = climate::asked(state_, comfort_.now());
        const double wanted = (vehicle_.degrees(asked.temperature[0]) + vehicle_.degrees(asked.temperature[1])) / 2;
        cabin_ += (wanted - cabin_) * 0.002 * (asked.fan[0] + asked.fan[1]);
        if (state_.automatic && std::fmod(seconds_, 5) == 0) {
            comfort_.step(state_, cabin_, seconds_);
            show();
        }
    }
    void show() {
        const auto e = climate::effective(state_, comfort_.now());
        for (int z = 0; z < climate::Stations; ++z) {
            zones_[z].temperature = vehicle_.degrees(e.temperature[z]);
            zones_[z].fan = e.fan[z];
            zones_[z].air = e.air[z];
            emit zones_[z].changed();
        }
        emit changed();
    }

    climate::Vehicle vehicle_;
    climate::State state_;
    climate::Comfort comfort_;
    Zone zones_[climate::Stations];
    QTimer second_;
    double seconds_ = 0, cabin_ = 24;
};
