#include "stand_in.h"

#include <QQmlEngine>
#include <QtQuickTest/quicktest.h>

// The services are connected to the simulated car itself.
class Setup : public QObject {
    Q_OBJECT
public slots:
    void qmlEngineAvailable(QQmlEngine* engine) { engine->singletonInstance<Car*>("ClimateHost", "Car")->drive(); }
};
QUICK_TEST_MAIN_WITH_SETUP(views, Setup)
#include "main.moc"
