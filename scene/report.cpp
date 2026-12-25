#include "report.h"

#include <cmath>

CabinReport::CabinReport(QObject* parent) : QObject(parent), last_(signals_.size()) {
    connect(&timer_, &QTimer::timeout, this, &CabinReport::look);
}

void CabinReport::connectTo(const vehicle::Connect& connect) {
    link_ = connect(vehicle::cabinRows());
    timer_.start(100);
    look();
}

void CabinReport::again() {
    last_.assign(signals_.size(), {});
    if (car_) car_->setProperty("driverRight", driverRight_);
    emit changed();
    look();
}

QString CabinReport::shownAs(const vehicle::Shown& one, bool driverRight) {
    if (one.side == vehicle::Side::None) return QString::fromLatin1(one.name);
    return (one.side == vehicle::Side::Driver) != driverRight ? QStringLiteral("left") + QLatin1String(one.name) : QStringLiteral("right") + QLatin1String(one.name);
}

void CabinReport::look() {
    const auto report = link_ ? link_->now() : vehicle::Report(signals_.size());
    QStringList unknown;
    bool changes = false;
    for (size_t i = 0; i < signals_.size(); ++i) {
        const auto& one = signals_[i];
        const auto name = shownAs(one, driverRight_);
        if (one.of == vehicle::Of::Car && !report[i]) unknown << name;
        QVariant value;
        if (one.row.kind == vehicle::Kind::Switch) value = report[i] && report[i]->value != 0;
        else if (one.row.kind == vehicle::Kind::List) value = report[i] ? QString::fromStdString(report[i]->list.at(0)) : QStringLiteral("transparent");
        else value = report[i] ? (report[i]->value - one.at0) / (one.at1 - one.at0) : std::numeric_limits<double>::quiet_NaN();
        const bool both_nan = value.typeId() == QMetaType::Double && last_[i].typeId() == QMetaType::Double && std::isnan(value.toDouble()) && std::isnan(last_[i].toDouble());
        if (value == last_[i] || both_nan) continue;
        QObject* to = one.of == vehicle::Of::Car ? car_ : one.of == vehicle::Of::Driver ? driver_ : passenger_;
        if (!to) continue;
        // from or to what is not known nothing glides
        const bool jump = value.typeId() == QMetaType::Double && (!last_[i].isValid() || std::isnan(value.toDouble()) || std::isnan(last_[i].toDouble()));
        if (jump) to->setProperty("still", true);
        to->setProperty(name.toLatin1().constData(), value);
        if (jump) to->setProperty("still", false);
        last_[i] = value;
        changes = true;
    }
    if (car_ && (changes || car_->property("unknown").toStringList() != unknown)) car_->setProperty("unknown", unknown);
}
