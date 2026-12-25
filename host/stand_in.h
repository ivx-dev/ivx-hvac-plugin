#pragma once
// The host's simulated car and the hands in it: the keys of the strip, and the tests.
#include "presenter.h"
#include "report.h"
#include "sim.h"

#include <QQmlEngine>
#include <QTimer>

class Car : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int ways READ ways WRITE setWays NOTIFY waysChanged)
public:
    enum Ways { Obeys, Refuses, Silent, Away };
    Q_ENUM(Ways)
    explicit Car(QObject* parent = nullptr);
    std::shared_ptr<vehicle::SimCar> car() const { return car_; }
    int ways() const { return int(car_->ways()); }
    void setWays(int ways) { car_->ways(vehicle::SimCar::Ways(ways)); emit waysChanged(); }
    // By the name that the scene has for it, in its numbers: "leftWindow", "driver.recline"; "color" as text. NaN: not known.
    Q_INVOKABLE void set(const QString& name, const QVariant& value, bool at_once = false);
    // A hand on the climate's own controls, in the vehicle's numbers: "Station.Row1.Driver.Temperature"
    Q_INVOKABLE void turn(const QString& climate, double value) { car_->hand("Vehicle.Cabin.HVAC." + climate.toStdString(), float(value)); }
    Q_INVOKABLE double says(const QString& climate) const;
    Q_INVOKABLE void reset();

    // The presenters of an engine, connected: to this car itself, or through `kuksa`.
    void drive(QQmlEngine* engine, vehicle::Connect connect = {}, const QString& store = {});

signals:
    void waysChanged();

private:
    std::shared_ptr<vehicle::SimCar> car_;
    CabinReport* report_ = nullptr;
    QTimer timer_;
};
