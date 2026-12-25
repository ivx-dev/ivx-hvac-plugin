// The host application: the view on the build machine, outside any image (--help).
// --grab runs for --seconds, prints frames a second and processor load, saves the picture and ends.
#include "kuksa.h"
#include "kuksa_car.h"
#include "stand_in.h"

#include <QCommandLineParser>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTemporaryFile>
#include <QTimer>
#include <ctime>
#include <cstdio>

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    QCommandLineParser args;
    args.addHelpOption();
    args.addOptions({{"view", "collapsed, expanded, rotary or seats", "name", "expanded"},
                     {"car", "whose cabin: a folder of assets/cars", "name", "test"},
                     {"fan", "fan step of both zones", "n", "3"},
                     {"directions", "air directions: face 1 + floor 2 + screen 4", "n", "1"},
                     {"degrees", "temperature of both zones", "n", "22"},
                     {"page", "of the Cabin plugin: seats or doors", "name", "seats"},
                     {"width", "of the plugin's place: 455, 640, 910, 1280 in the pane, 439, 894 under the tabs", "px", "1280"},
                     {"height", "of it: 400 in the pane, 326 under the tabs", "px", "400"},
                     {"state", "what the simulated car reports, as \"leftWindow=60 wiping=1 driver.recline=80\"", "list"},
                     {"databroker", "the simulated car stands behind this KUKSA Databroker, which is started", "program"},
                     {"kuksa", "no simulated car: a Databroker that runs, without tokens or TLS", "host:port"},
                     {"store", "the file that keeps the climate's state", "file"},
                     {"drawn", "the drawn cabin in place of the photograph of --car"},
                     {"pressed", "the encoders pressed once"},
                     {"grab", "save a picture and end", "file"}, {"seconds", "how long --grab runs", "s", "4"}});
    args.process(app);

    std::unique_ptr<vehicle::KuksaCar> kuksa;     // ends after the services
    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    const QString cabin = QStringLiteral(CABINS "/%1").arg(args.value("car"));
    engine.setInitialProperties({{"view", args.value("view")}, {"page", args.value("page")}, {"width", args.value("width").toInt()}, {"place", args.value("height").toInt()}, {"startFan", args.value("fan").toInt()},
                                 {"startDirections", args.value("directions").toInt()},
                                 {"startDegrees", args.value("degrees").toDouble()}, {"state", args.value("state")}, {"photo", !args.isSet("drawn")}, {"startPressed", args.isSet("pressed")},
                                 {"cabin", QFile::exists(cabin + "/cabin.png") ? QUrl::fromLocalFile(cabin) : QUrl()}});
    auto* car = engine.singletonInstance<Car*>("ClimateHost", "Car");
    QTemporaryFile token;       // the Broker asks for nothing without one
    vehicle::Connect connect;
    if (args.isSet("databroker")) {
        kuksa = std::make_unique<vehicle::KuksaCar>(car->car(), args.value("databroker").toStdString());
        connect = vehicle::kuksa({kuksa->address(), {}, {}, {}, kuksa->token(), [car] { return car->stands(); }});
    } else if (args.isSet("kuksa") && token.open() && token.write("none") && token.flush()) {
        car->stand(0);      // nobody says it here
        connect = vehicle::kuksa({args.value("kuksa").toStdString(), {}, {}, {}, token.fileName().toStdString()});
    }
    car->drive(connect, args.value("store").toStdString());
    engine.loadFromModule("ClimateHost", "Main");
    if (engine.rootObjects().isEmpty()) return 1;

    if (args.isSet("grab")) {
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        static int frames = 0;
        static QElapsedTimer clock;
        static std::clock_t cpu;
        QObject::connect(window, &QQuickWindow::afterAnimating, window, [] { ++frames; });
        QTimer::singleShot(1000, window, [] { frames = 0; clock.start(); cpu = std::clock(); });
        QTimer::singleShot(1000 + int(args.value("seconds").toDouble() * 1000), window, [&, window] {
            const double s = clock.elapsed() / 1000.0;
            std::printf("%.1f frames/s, %.1f %% of one core\n", frames / s, 100.0 * (std::clock() - cpu) / CLOCKS_PER_SEC / s);
            const bool ok = window->grabWindow().save(args.value("grab"));
            QCoreApplication::exit(ok ? 0 : 1);
        });
    }
    return app.exec();
}
