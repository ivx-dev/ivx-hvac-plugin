#include "stand_in.h"

static std::vector<vehicle::Row> all() {
    auto rows = vehicle::climateRows();
    const auto cabin = vehicle::cabinRows();
    rows.insert(rows.end(), cabin.begin(), cabin.end());
    return rows;
}

Car::Car(QObject* parent) : QObject(parent), car_(std::make_shared<vehicle::SimCar>(all())) {
    reset();
    connect(&timer_, &QTimer::timeout, this, [this] { car_->tick(std::chrono::steady_clock::now()); });
    timer_.start(33);
}

void Car::reset() {
    setWays(Obeys);
    for (size_t i = 0; i < car_->size(); ++i) car_->unknown(car_->row(i).path, false), car_->hand(car_->row(i).path, 0.f, true);
    for (const char* who : {"Driver", "Passenger"}) {
        const QString station = QStringLiteral("Station.Row1.%1.").arg(who);
        turn(station + "Temperature", 22), turn(station + "FanSpeed", 43), turn(station + "AirDistribution", 0);
    }
    turn("IsAirConditioningActive", 1), turn("AmbientAirTemperature", 24);
    set("ambient", "#d97757"), set("ambientLevel", 0.7, true), set("wipesPerMinute", 37, true);
    for (const QString who : {"driver.", "passenger."}) {
        const bool other = who == "passenger.";
        for (const auto& [name, at] : std::initializer_list<std::pair<const char*, double>>{{"slide", other ? 30 : 50}, {"height", 40}, {"inclination", 30}, {"depth", 30},
                 {"cushionSides", 40}, {"recline", other ? 50 : 35}, {"backSides", 40}, {"lumbarHeight", 50}, {"lumbar", 30}, {"headrest", 40}})
            set(who + name, at, true);
    }
}

void Car::set(const QString& name, const QVariant& value, bool at_once) {
    const auto parts = name.split('.');
    const auto of = parts.size() < 2 ? vehicle::Of::Car : parts[0] == "driver" ? vehicle::Of::Driver : vehicle::Of::Passenger;
    for (const auto& one : vehicle::cabinSignals()) {
        if (one.of != of || CabinReport::shownAs(one, report_ && report_->property("driverRight").toBool()) != parts.last()) continue;
        if (one.row.kind == vehicle::Kind::List) return car_->hand(one.row.path, value.toString().toStdString());
        const double to = value.toDouble();
        car_->unknown(one.row.path, std::isnan(to));
        if (!std::isnan(to)) car_->hand(one.row.path, float(one.at0 + to * (one.at1 - one.at0)), at_once);
        return;
    }
    qWarning("the simulated car has no %s", qPrintable(name));
}

double Car::says(const QString& climate) const {
    const auto i = car_->find("Vehicle.Cabin.HVAC." + climate.toStdString());
    const auto is = i ? car_->at(*i) : std::nullopt;
    return is ? is->value : qQNaN();
}

void Car::drive(QQmlEngine* engine, vehicle::Connect connect, const QString& store) {
    if (!connect) connect = [car = car_](std::vector<vehicle::Row> rows) { return std::make_unique<vehicle::SimLink>(car, rows); };
    report_ = engine->singletonInstance<CabinReport*>("CabinScene", "CabinReport");
    report_->connectTo(connect);
    engine->singletonInstance<Presenter*>("Climate", "Presenter")->connectTo(connect, store);
}
