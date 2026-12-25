#pragma once
// What the vehicle reports of the cabin, into the objects that the views show: a CarState and two SeatStates. It asks the
// vehicle for nothing. A number that is not known is NaN there; a switch that is not known is false, and in `unknown`.
#include "signals.h"

#include <QObject>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class CabinReport : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QObject* car MEMBER car_ WRITE setCar NOTIFY changed)
    Q_PROPERTY(QObject* driver MEMBER driver_ WRITE setDriver NOTIFY changed)
    Q_PROPERTY(QObject* passenger MEMBER passenger_ WRITE setPassenger NOTIFY changed)
    Q_PROPERTY(bool driverRight MEMBER driverRight_ WRITE setDriverRight NOTIFY changed)    // of the car's description
public:
    explicit CabinReport(QObject* parent = nullptr);
    void connectTo(const vehicle::Connect& connect);
    void setCar(QObject* o) { car_ = o; again(); }
    void setDriver(QObject* o) { driver_ = o; again(); }
    void setPassenger(QObject* o) { passenger_ = o; again(); }
    void setDriverRight(bool is) { driverRight_ = is; again(); }
    Q_INVOKABLE void look();
    static QString shownAs(const vehicle::Shown& one, bool driverRight);

signals:
    void changed();

private:
    void again();       // all of it anew
    const std::vector<vehicle::Shown> signals_ = vehicle::cabinSignals();
    std::vector<QVariant> last_;
    std::unique_ptr<vehicle::Link> link_;
    QObject *car_ = nullptr, *driver_ = nullptr, *passenger_ = nullptr;
    bool driverRight_ = false;
    QTimer timer_;
};
