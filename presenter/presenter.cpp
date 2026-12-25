#include "presenter.h"

#include "signals.h"

#include <QFile>
#include <QSaveFile>
#include <cmath>

using namespace climate;

Presenter::Presenter(QObject* parent) : QObject(parent), session_(std::make_shared<Session>(vehicle_, std::nullopt)) {
    connect(&look_, &QTimer::timeout, this, &Presenter::look);
    quiet_.setSingleShot(true);
    connect(&quiet_, &QTimer::timeout, this, [this] { said_.clear(); show(); });
}
Presenter::~Presenter() = default;

void Presenter::connectTo(const vehicle::Connect& connect, const QString& store) {
    store_ = store;
    std::optional<Session::Stored> stored;
    if (QFile file(store_); !store_.isEmpty() && file.open(QIODevice::ReadOnly)) {
        kept_ = QString::fromUtf8(file.readAll());
        stored = read(kept_.toStdString(), vehicle_);
    }
    session_ = std::make_shared<Session>(vehicle_, stored);
    link_ = connect(vehicle::climateRows());
    look_.start(100);
    look();
}

void Presenter::reset() {
    session_ = std::make_shared<Session>(vehicle_, std::nullopt);
    said_.clear();
    look();
}

// --- the vehicle's numbers and ours
Values Presenter::values(const vehicle::Report& report) const {
    Values v;
    for (int s = 0; s < Signals; ++s) {
        if (!report[size_t(s)]) continue;
        const float is = report[size_t(s)]->value;
        v[size_t(s)] = isTemperature(s) ? index(is) : isFan(s) ? vehicle_.step(int(is)) : int(is) + isAir(s);
    }
    return v;
}
float Presenter::raw(int s, int value) const {
    return isTemperature(s) ? float(vehicle_.degrees(value)) : isFan(s) ? float(vehicle_.percent(value)) : float(value - isAir(s));
}

void Presenter::look() {
    if (!link_) return;
    const auto report = link_->now();
    const auto& inside = report[Signals];
    session_->report(values(report), inside ? std::optional<double>(inside->value) : std::nullopt, std::chrono::steady_clock::now());
    hand();
}

void Presenter::send(const E& event) {
    if (!link_ || session_->blind()) return;     // the notice says so, as long as it is so
    switch (session_->event(event, std::chrono::steady_clock::now()).refused) {
        case Refused::FogsTheScreen: say(tr("Recirculation would fog the windscreen while it is being cleared")); break;
        case Refused::LastDirection: say(tr("The air has to go somewhere")); break;
        case Refused::CabinUnknown: say(tr("AUTO needs the cabin's temperature, and the car does not say it")); break;
        default: break;
    }
    hand();
}

void Presenter::hand() {
    for (const auto& one : session_->take())
        link_->set(size_t(one.signal), raw(one.signal, one.value), [this, of = std::weak_ptr(session_), one](vehicle::Sent sent) {
            if (const auto session = of.lock()) session->sent(one.signal, one.number, sent == vehicle::Sent::Taken);
        });
    QStringList none;
    bool late = false;
    for (const auto& one : session_->failures()) none << name(one.signal), late = late || one.phase == Session::Phase::NotSeen;
    none.removeDuplicates();
    if (!none.isEmpty()) say((late ? tr("The car did not do it: %1") : tr("The car refused: %1")).arg(none.join(", ")));
    if (session_->automaticLost()) say(tr("AUTO has ended: the car no longer says the cabin's temperature"));
    keep();
    show();
}

QString Presenter::name(int s) {
    return isTemperature(s) ? tr("temperature") : isFan(s) ? tr("fan") : isAir(s) ? tr("air direction")
         : s == Compressor ? tr("air conditioning") : s == Intake ? tr("recirculation") : s == FrontHeater ? tr("front defroster") : tr("rear defroster");
}

void Presenter::say(const QString& words) {
    said_ = words;
    quiet_.start(4000);
    show();
}

void Presenter::keep() {
    if (store_.isEmpty() || session_->blind()) return;
    const auto now = QString::fromStdString(write(session_->stored()));
    if (now == kept_) return;
    if (QSaveFile file(store_); file.open(QIODevice::WriteOnly) && file.write(now.toUtf8()) >= 0 && file.commit()) kept_ = now;
}

void Presenter::show() {
    const auto e = effective();
    for (int z = 0; z < Stations; ++z) {
        Zone& zone = zones_[z];
        const auto all = [&] { return std::tuple(zone.temperature, zone.on, zone.fan, zone.air, zone.temperatureIs, zone.fanIs, zone.airIs); };
        const auto was = all();
        const int fan = session_->shown(DriverFan + z).value_or(0);
        zone.temperature = vehicle_.degrees(session_->shown(DriverTemperature + z).value_or(e.temperature[z]));
        zone.on = power() && fan > 0;
        zone.fan = zone.on ? fan : e.fan[z];
        zone.air = session_->shown(DriverAir + z).value_or(e.air[z]);
        zone.temperatureIs = is(DriverTemperature + z);
        zone.fanIs = is(DriverFan + z);
        zone.airIs = is(DriverAir + z);
        if (all() != was) emit zone.changed();
    }
    // What stays true is said as long as it is: a layer that the vehicle did not follow (R4, R5).
    QStringList missing;
    const auto mode = state().mode;
    if (link_ && !session_->blind() && (mode != Mode::None || !power() || state().sync))
        for (int s = 0; s < Signals; ++s)
            if (session_->missing(s)) missing << name(s);
    missing.removeDuplicates();
    const auto which = mode == Mode::MaxCooling ? tr("AC MAX") : mode == Mode::MaxDefrost ? tr("Front defrost") : !power() ? tr("Off") : tr("SYNC");
    notice_ = !said_.isEmpty() ? said_ : session_->blind() ? tr("The car does not answer") : missing.isEmpty() ? QString() : tr("%1 is not complete: %2").arg(which, missing.join(", "));
    // The view is told of a change only: this runs ten times a second.
    const QVariantList now{power(), automatic(), sync(), cooling(), maxCooling(), recirculation(), maxDefrost(), rearDefrost(), coolingIs(), recirculationIs(), rearIs(), powerIs(), notice_};
    if (now != shown_) shown_ = now, emit changed();
}
