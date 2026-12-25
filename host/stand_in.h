#pragma once
// The host in place of the infotainment system: a `model` for each plugin's view, as IVI Core gives it, with the plugin's own
// service behind it in this process; the simulated car; and the hands in it, for the keys of the strip and the tests.
#include "Conditions.h"
#include "climate.h"
#include "service.h"
#include "sim.h"

#include <QJSValue>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <atomic>
#include <functional>

// ivx-hmi ivi-core/NodeModel.h, as far as these views use it. Here a call is answered at once.
class Model : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("the car has them")
    Q_PROPERTY(bool available READ available WRITE setAvailable NOTIFY changed)
    Q_PROPERTY(QString link READ link NOTIFY changed)
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
public:
    using QObject::QObject;
    std::function<QVariantMap()> now;
    std::function<bool(const QString&, const QVariantMap&)> act;
    void look();
    bool available() const { return available_ && !state_.isEmpty(); }
    void setAvailable(bool is) { available_ = is; emit changed(); }
    QString link() const { return available() ? "up" : state_.isEmpty() ? "connecting" : "away"; }
    QVariantMap state() const { return state_; }
    Q_INVOKABLE bool call(const QString& operation, const QVariantMap& arguments = {}, const QJSValue& answer = {});

signals:
    void changed();

private:
    bool available_ = true;
    QVariantMap state_;
};

class Car : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int ways READ ways WRITE setWays NOTIFY waysChanged)
    Q_PROPERTY(Model* climate READ climate CONSTANT)
    Q_PROPERTY(Model* cabin READ cabin CONSTANT)
public:
    enum Ways { Obeys, Refuses, Silent, Away };
    Q_ENUM(Ways)
    explicit Car(QObject* parent = nullptr);
    std::shared_ptr<vehicle::SimCar> car() const { return car_; }
    int ways() const { return int(car_->ways()); }
    void setWays(int ways) { car_->ways(vehicle::SimCar::Ways(ways)); emit waysChanged(); }
    Model* climate() { return &climate_; }
    Model* cabin() { return &cabin_; }
    // By the name that the scene has for it, in its numbers: "leftWindow", "driver.recline"; "ambient" as text. NaN: not known.
    Q_INVOKABLE void set(const QString& name, const QVariant& value, bool at_once = false);
    // A hand on the climate's own controls, in the vehicle's numbers: "Station.Row1.Driver.Temperature"
    Q_INVOKABLE void turn(const QString& climate, double value) { car_->hand("Vehicle.Cabin.HVAC." + climate.toStdString(), float(value)); }
    Q_INVOKABLE double says(const QString& climate) const;
    // What State Management says of the car, in Cabin.Motion: parked, until something else is said here.
    Q_INVOKABLE void stand(int motion) { stands_ = motion; if (cabinService_) cabinService_->stand(system_cabin_management_CabinMotion(motion)); }
    ivx::vehicle::Car stands() const { return ivx::vehicle::Car(stands_.load()); }
    Q_INVOKABLE void reset();       // the car as it was, and the climate as at its first start

    // The services, connected: to this car itself, or through `connect`.
    void drive(vehicle::Connect connect = {}, const std::string& store = {});

signals:
    void waysChanged();

private:
    std::shared_ptr<vehicle::SimCar> car_;
    vehicle::Connect connect_;
    std::unique_ptr<climate::Climate> climateService_;
    std::unique_ptr<cabin::Service> cabinService_;
    Model climate_, cabin_;
    std::atomic<int> stands_ = 1;      // the Databroker's thread asks too
    QTimer timer_, look_;
};
