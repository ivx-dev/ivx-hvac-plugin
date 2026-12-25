#pragma once
// The presenter: the climate's state and rules (session.h, state.h) for the view, which reads properties and calls the
// functions below, no more. It is connected to a vehicle by whoever starts it; without one nothing is known.
#include "link.h"
#include "session.h"

#include <QObject>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class Zone : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("the presenter has the zones")
    Q_PROPERTY(double temperature MEMBER temperature NOTIFY changed)
    Q_PROPERTY(int fan MEMBER fan NOTIFY changed)       // the step it has when it blows
    Q_PROPERTY(int air MEMBER air NOTIFY changed)
    Q_PROPERTY(bool on MEMBER on NOTIFY changed)        // it blows
    Q_PROPERTY(int temperatureIs MEMBER temperatureIs NOTIFY changed)   // Presenter::Is
    Q_PROPERTY(int fanIs MEMBER fanIs NOTIFY changed)
    Q_PROPERTY(int airIs MEMBER airIs NOTIFY changed)
public:
    using QObject::QObject;
    double temperature = 22;
    int fan = 3, air = 1;
    bool on = false;
    int temperatureIs = 2, fanIs = 2, airIs = 2;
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
    Q_PROPERTY(int coolingIs READ coolingIs NOTIFY changed)
    Q_PROPERTY(int recirculationIs READ recirculationIs NOTIFY changed)
    Q_PROPERTY(int rearIs READ rearIs NOTIFY changed)
    Q_PROPERTY(int powerIs READ powerIs NOTIFY changed)     // also a maximum mode's, whose signals are on their way
    Q_PROPERTY(QString notice READ notice NOTIFY changed)   // what did not come about, in words
public:
    enum Air { Face = climate::Face, Floor = climate::Floor, Screen = climate::Screen };
    Q_ENUM(Air)
    enum Is { Reported, OnItsWay, NotKnown };
    Q_ENUM(Is)
    using E = climate::Event;

    explicit Presenter(QObject* parent = nullptr);
    ~Presenter() override;
    // `store`: the file that keeps the state; none: it begins with what the vehicle reports.
    void connectTo(const vehicle::Connect&, const QString& store = {});

    double minTemperature() const { return vehicle_.lowest; }
    double maxTemperature() const { return vehicle_.highest; }
    int maxFan() const { return vehicle_.fanSteps; }
    Zone* left() { return &zones_[0]; }
    Zone* right() { return &zones_[1]; }
    const climate::State& state() const { return session_->state(); }
    bool power() const { return state().power; }
    // Under a maximum mode automatic rests; without power nothing of it is at work.
    bool automatic() const { return state().automatic == climate::AllF && power() && state().mode == climate::Mode::None; }
    bool sync() const { return state().sync; }
    bool maxCooling() const { return state().mode == climate::Mode::MaxCooling; }
    bool maxDefrost() const { return state().mode == climate::Mode::MaxDefrost; }
    // Off, the compressor and the intake are not asked for: their keys show the setting.
    bool cooling() const { return power() ? session_->shown(climate::Compressor).value_or(0) : effective().cooling; }
    bool recirculation() const { return power() ? session_->shown(climate::Intake).value_or(0) : effective().recirculation; }
    bool rearDefrost() const { return session_->shown(climate::RearHeater).value_or(0); }
    int coolingIs() const { return is(climate::Compressor); }
    int recirculationIs() const { return is(climate::Intake); }
    int rearIs() const { return is(climate::RearHeater); }
    int powerIs() const { return session_->blind() ? NotKnown : Reported; }
    QString notice() const { return notice_; }

    // The events. No zone: both.
    Q_INVOKABLE void stepTemperature(Zone* zone, int by) { send({E::TemperatureBy, by, station(zone)}); }
    Q_INVOKABLE void setTemperature(Zone* zone, double degrees) { send({E::Temperature, index(degrees), station(zone)}); }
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
    // For the host and the tests: as at the first start, with what the vehicle reports now.
    Q_INVOKABLE void reset();

signals:
    void changed();

private:
    int station(Zone* zone) const { return zone == &zones_[0] ? 0 : zone == &zones_[1] ? 1 : E::Both; }
    int index(double degrees) const { return std::clamp(qRound((degrees - vehicle_.lowest) / vehicle_.degreeStep), 0, vehicle_.temperatures()); }
    climate::Effective effective() const { return climate::effective(state(), session_->automatic()); }
    int is(int signal) const { return session_->waiting(signal) ? OnItsWay : session_->known(signal) ? Reported : NotKnown; }
    climate::Values values(const vehicle::Report&) const;
    float raw(int signal, int value) const;
    static QString name(int signal);
    void send(const E&);
    void look();
    void hand();
    void say(const QString& words);
    void show();
    void keep();

    climate::Vehicle vehicle_;
    std::shared_ptr<climate::Session> session_;
    std::unique_ptr<vehicle::Link> link_;
    QString store_, kept_, notice_, said_;
    QVariantList shown_;
    Zone zones_[climate::Stations];
    QTimer look_, quiet_;
};
