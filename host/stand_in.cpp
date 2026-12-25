#include "stand_in.h"

#include "cabin.h"
#include "signals.h"

#include "../plugins/hvac/apps/HvacView/impl/Map.h"
#include "../plugins/cabin_management/apps/CabinManagementView/impl/Map.h"

static auto now() { return std::chrono::steady_clock::now(); }

void Model::look() {
    if (!now) return;
    auto state = now();
    if (state == state_) return;    // the view is told of a change only
    state_ = std::move(state);
    emit changed();
}
bool Model::call(const QString& operation, const QVariantMap& arguments, const QJSValue& answer) {
    if (!available() || !act) return false;
    act(operation, arguments);      // what came of it is in the state
    look();
    if (answer.isCallable()) answer.call({true});
    return true;
}

static std::vector<vehicle::Row> all() {
    auto rows = climate::rows();
    const auto cabin = vehicle::rowsOf(cabin::rows());
    rows.insert(rows.end(), cabin.begin(), cabin.end());
    return rows;
}

Car::Car(QObject* parent) : QObject(parent), car_(std::make_shared<vehicle::SimCar>(all())) {
    connect_ = [car = car_](std::vector<vehicle::Row> rows) { return std::make_unique<vehicle::SimLink>(car, rows); };
    climate_.now = [this] { return climateService_ ? climate::map(climateService_->panel()) : QVariantMap(); };
    climate_.act = [this](const QString& operation, const QVariantMap& arguments) {
        return operation == "hand" && climateService_ && climateService_->hand(climate::hand(arguments), now()) == climate::Climate::Answer::Ok;
    };
    cabin_.now = [this] { return cabinService_ ? cabin::map(cabinService_->state()) : QVariantMap(); };
    cabin_.act = [this](const QString& operation, const QVariantMap& arguments) {
        return operation == "move" && cabinService_ && cabinService_->move(cabin::move(arguments), now()) == cabin::Service::Answer::Ok;
    };
    reset();
    connect(&timer_, &QTimer::timeout, this, [this] { car_->tick(now()); });
    timer_.start(33);
    connect(&look_, &QTimer::timeout, this, [this] {
        if (climateService_) climateService_->look(now());
        if (cabinService_) cabinService_->look(now());
        climate_.look();
        cabin_.look();
    });
    look_.start(100);
}

void Car::reset() {
    setWays(Obeys);
    stand(1);
    for (size_t i = 0; i < car_->size(); ++i) car_->unknown(car_->row(i).path, false), car_->hand(car_->row(i).path, 0.f, true);
    for (const char* who : {"Driver", "Passenger"}) {
        const QString station = QStringLiteral("Station.Row1.%1.").arg(who);
        turn(station + "Temperature", 22), turn(station + "FanSpeed", 43), turn(station + "AirDistribution", 0);
    }
    turn("IsAirConditioningActive", 1), turn("AmbientAirTemperature", 24), turn("Station.Row2.Driver.Temperature", 22);
    set("ambient", "#d97757"), set("ambientLevel", 0.7, true), set("wipesPerMinute", 37, true);
    set("charge", 64, true), set("chargeReal", 62, true), set("chargeLimit", 80, true), set("chargeWanted", 1, true), set("chargeTime", "2026-12-26T05:00:00Z");
    for (const QString who : {"driver.", "passenger."}) {
        const bool other = who == "passenger.";
        for (const auto& [name, at] : std::initializer_list<std::pair<const char*, double>>{{"slide", other ? 30 : 50}, {"height", 40}, {"inclination", 30}, {"depth", 30},
                 {"cushionSides", 40}, {"recline", other ? 50 : 35}, {"backSides", 40}, {"lumbarHeight", 50}, {"lumbar", 30}, {"headrest", 40}})
            set(who + name, at, true);
    }
    if (climateService_) drive(connect_);
}

void Car::set(const QString& name, const QVariant& value, bool at_once) {
    if (name == "motion") return stand(value.toInt());
    using vehicle::Of, vehicle::Side;
    const auto parts = name.split('.');
    const auto of = parts.size() < 2 ? Of::Car : parts[0] == "driver" ? Of::Driver : Of::Passenger;
    const bool right = cabin_.state()["car"].toMap()["driverRight"].toBool();
    for (const auto& one : cabin::rows()) {
        const QString shown = one.side == Side::None ? QString(one.name) : ((one.side == Side::Driver) != right ? "left" : "right") + QString(one.name);
        if (one.of != of || shown != parts.last()) continue;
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

void Car::drive(vehicle::Connect connect, const std::string& store) {
    if (connect) connect_ = std::move(connect);
    climateService_.reset();    // the one before writes to the same file
    climateService_ = std::make_unique<climate::Climate>(connect_, store, false);
    if (!cabinService_) cabinService_ = std::make_unique<cabin::Service>(connect_, false);
    stand(stands_);
    climateService_->look(now());
    cabinService_->look(now());
    climate_.look();
    cabin_.look();
}
