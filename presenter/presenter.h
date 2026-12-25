#pragma once
// The presenter: it alone keeps the climate's state. The view reads properties and calls the functions below, no more.
// PROTOTYPE: a request takes effect at once. The plugin's presenter asks the vehicle (VSS, through vehicle/link) and
// changes these values only when the vehicle reports them.
#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <algorithm>
#include <cmath>
#include <optional>

class Zone : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("the presenter has the zones")
    Q_PROPERTY(double temperature MEMBER temperature NOTIFY changed)
    Q_PROPERTY(int fan MEMBER fan NOTIFY changed)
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
    // This vehicle's own bounds, not the view's: later from the vehicle's description.
    Q_PROPERTY(double minTemperature MEMBER kMinTemperature CONSTANT)
    Q_PROPERTY(double maxTemperature MEMBER kMaxTemperature CONSTANT)
    Q_PROPERTY(int maxFan MEMBER kMaxFan CONSTANT)
    Q_PROPERTY(Zone* left READ left CONSTANT)
    Q_PROPERTY(Zone* right READ right CONSTANT)
    Q_PROPERTY(bool power MEMBER m_power NOTIFY changed)
    Q_PROPERTY(bool automatic MEMBER m_auto NOTIFY changed)
    Q_PROPERTY(bool sync MEMBER m_sync NOTIFY changed)
    Q_PROPERTY(bool cooling MEMBER m_cooling NOTIFY changed)
    Q_PROPERTY(bool maxCooling MEMBER m_maxCooling NOTIFY changed)
    Q_PROPERTY(bool recirculation MEMBER m_recirculation NOTIFY changed)
    Q_PROPERTY(bool maxDefrost MEMBER m_maxDefrost NOTIFY changed)
    Q_PROPERTY(bool rearDefrost MEMBER m_rearDefrost NOTIFY changed)
public:
    enum Air { Face = 1, Floor = 2, Screen = 4 };
    Q_ENUM(Air)
    const double kMinTemperature = 16, kMaxTemperature = 28;
    const int kMaxFan = 7;

    explicit Presenter(QObject* parent = nullptr) : QObject(parent) {}
    Zone* left() { return &m_left; }
    Zone* right() { return &m_right; }

    Q_INVOKABLE void setTemperature(Zone* zone, double value) {
        endMaximum();
        each(zone, [&](Zone& z) {
            z.temperature = std::clamp(std::round(value * 2) / 2, kMinTemperature, kMaxTemperature);
        });
    }
    Q_INVOKABLE void setFan(Zone* zone, int value) {
        if (!m_power) return;
        endMaximum();
        m_auto = false;  // open question for the owner: ends automatic for the zone or for the cabin? Here: the cabin
        each(zone, [&](Zone& z) { z.fan = std::clamp(value, 1, kMaxFan); });
    }
    Q_INVOKABLE void toggleAir(Zone* zone, int direction) {
        if (!m_power || !zone) return;
        const int air = zone->air ^ direction;
        if (!air) return;  // the last direction stays: the air has to go somewhere
        endMaximum();
        m_auto = false;
        each(zone, [&](Zone& z) { z.air = air; });
    }
    Q_INVOKABLE void setAir(Zone* zone, int directions) {
        if (!m_power || !(directions & (Face | Floor | Screen))) return;
        endMaximum();
        m_auto = false;
        each(zone, [&](Zone& z) { z.air = directions; });
    }
    Q_INVOKABLE void togglePower() { m_power = !m_power; emit changed(); }
    Q_INVOKABLE void toggleAutomatic() {
        endMaximum();
        m_auto = !m_auto;
        if (m_auto) each(nullptr, [](Zone& z) { z.fan = 3; z.air = Face | Floor | Screen; });
        emit changed();
    }
    Q_INVOKABLE void toggleSync() {
        m_sync = !m_sync;
        if (m_sync) copy(m_left, m_right);
        emit changed();
    }
    Q_INVOKABLE void toggleCooling() { endMaximum(); m_cooling = !m_cooling; emit changed(); }
    Q_INVOKABLE void toggleRecirculation() { endMaximum(); m_recirculation = !m_recirculation; emit changed(); }
    Q_INVOKABLE void toggleRearDefrost() { m_rearDefrost = !m_rearDefrost; emit changed(); }
    // The two maximum modes keep what was set before and put it back (catalogue, section 6.1).
    Q_INVOKABLE void toggleMaxCooling() { maximum(m_maxCooling, Face, kMinTemperature, true); }
    Q_INVOKABLE void toggleMaxDefrost() { maximum(m_maxDefrost, Screen, std::nullopt, false); }

signals:
    void changed();

private:
    struct Saved { double t[2]; int fan[2]; int air[2]; bool automatic, cooling, recirculation; };

    static void copy(const Zone& from, Zone& to) {
        to.temperature = from.temperature; to.fan = from.fan; to.air = from.air;
        emit to.changed();
    }
    template <class F> void each(Zone* zone, F f) {
        for (Zone* z : {&m_left, &m_right})
            if (!zone || z == zone || m_sync) { f(*z); emit z->changed(); }
        emit changed();
    }
    void maximum(bool& mode, int air, std::optional<double> temperature, bool recirculation) {
        const bool on = !mode;
        restore();
        if (on) {
            m_saved = Saved{{m_left.temperature, m_right.temperature}, {m_left.fan, m_right.fan},
                            {m_left.air, m_right.air}, m_auto, m_cooling, m_recirculation};
            mode = m_power = m_cooling = true;
            m_auto = false;
            m_recirculation = recirculation;
            each(nullptr, [&](Zone& z) { z.fan = kMaxFan; z.air = air; if (temperature) z.temperature = *temperature; });
        }
        emit changed();
    }
    void restore() {
        if (m_saved) {
            Zone* zones[] = {&m_left, &m_right};
            for (int i = 0; i < 2; ++i) {
                zones[i]->temperature = m_saved->t[i]; zones[i]->fan = m_saved->fan[i]; zones[i]->air = m_saved->air[i];
                emit zones[i]->changed();
            }
            m_auto = m_saved->automatic; m_cooling = m_saved->cooling; m_recirculation = m_saved->recirculation;
        }
        endMaximum();
    }
    void endMaximum() { m_saved.reset(); m_maxCooling = m_maxDefrost = false; }  // a hand on a control keeps what is set

    Zone m_left, m_right;
    std::optional<Saved> m_saved;
    bool m_power = true, m_auto = false, m_sync = false, m_cooling = true, m_maxCooling = false;
    bool m_recirculation = false, m_maxDefrost = false, m_rearDefrost = false;
};
