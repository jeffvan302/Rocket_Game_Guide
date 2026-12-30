#include "tests/trainer.h"
#include <iostream>
#include "src/scope.h"
#include <QQuickStyle>
#include "tests/designer.h"

static QString option(const QStringList &args, const QString &flag, QString fallback = {}) {
    auto index = args.indexOf(flag);
    if (index < 0)
        return fallback;
    require(index == args.lastIndexOf(flag), "Repeated option " + flag);
    auto value = args.value(index + 1);
    // An explicitly empty architecture connects the sensors straight to the output layer.
    require(index + 1 < args.size() && !value.startsWith("--") &&
                (!value.trimmed().isEmpty() || (flag == "--architecture" && value.isEmpty())),
            "Missing value for " + flag);
    return value;
}

static int integerOption(const QStringList &args, const QString &flag, int fallback, int low, int high) {
    bool ok;
    auto value = option(args, flag, QString::number(fallback)).toInt(&ok);
    require(ok && value >= low && value <= high,
            QString("%1 must be an integer from %2 to %3").arg(flag).arg(low).arg(high));
    return value;
}

int gui(int argc, char **argv) {
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
    QGuiApplication::setWindowIcon(QIcon(":/assets/orbit.ico"));
    QCoreApplication::setOrganizationName("RocketGameGuide");
    auto args = app.arguments();
    Desk control;
    desk = &control;
    qmlRegisterType<Scope>("Orbit", 1, 0, "Scope");
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("lab", desk);
    engine.load(QUrl("qrc:/ui/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 2;
    auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    // Pace drawing from the swapchain. A low-frequency timer keeps the worker
    // responsive while the window is obscured or minimized.
    if (app.platformName() == "windows") {
        control.pulse.setInterval(45);
        QObject::connect(
            window, &QQuickWindow::frameSwapped, &control,
            [&control]() {
                if (control.elapsed.elapsed() >= 5)
                    control.tick();
                else
                    QTimer::singleShot(6, &control, [&control]() {
                        if (control.elapsed.elapsed() >= 5)
                            control.tick();
                    });
            },
            Qt::QueuedConnection);
    }
    if (args.contains("--load")) {
        const auto path = QFileInfo(option(args, "--load")).absoluteFilePath();
        if (!control.loadSession(path)) {
            std::cerr << "Failed to load " << path.toStdString() << ": " << control.message.toStdString()
                      << std::endl;
            return 1;
        }
    }
    if (args.contains("--profile")) {
        const int mode = integerOption(args, "--profile", 2, 0, 3);
        const int size = integerOption(args, "--traces", 15, 10, 20);
        const auto pool = option(args, "--test-pool");
        const bool testing = !pool.isEmpty();
        const auto initialGenerations = control.session.history.size();
        window->resize(1380, 880);
        window->setPosition(-24000, -24000);
        control.setTestMode(testing);
        control.view(mode, size, false, false);
        control.mesh = args.contains("--mesh");
        QElapsedTimer elapsed;
        QVector<double> intervals;
        double previous = 0;
        QObject::connect(
            window, &QQuickWindow::frameSwapped, &app,
            [&]() {
                if (!elapsed.isValid())
                    return;
                double now = elapsed.nsecsElapsed() * 1e-6;
                if (previous > 0)
                    intervals << now - previous;
                previous = now;
            },
            Qt::QueuedConnection);
        QTimer::singleShot(400, &app, [&] {
            if (testing) {
                window->setProperty("gravityList", pool);
                if (args.contains("--fast"))
                    window->setProperty("speed", 300);
                elapsed.start();
                control.startTest(pool, "99");
                if (!control.testWorker) {
                    std::cerr << control.message.toStdString() << std::endl;
                    app.exit(7);
                    return;
                }
                QTimer::singleShot(60000, &control, &Desk::stopTest);
                return;
            }
            auto cfg = control.config();
            cfg["generations"] = 45;
            cfg["games"] = 32;
            elapsed.start();
            control.begin(cfg);
        });
        QTimer poll;
        QObject::connect(&poll, &QTimer::timeout, &app, [&]() {
            if (!elapsed.isValid() || control.running || control.testWorker)
                return;
            std::sort(intervals.begin(), intervals.end());
            std::cout << "mode=" << mode << " capacity=" << size << " ms=" << elapsed.elapsed()
                      << " frames=" << intervals.size()
                      << " p95=" << intervals.value(int(.95 * intervals.size()))
                      << " p99=" << intervals.value(int(.99 * intervals.size()))
                      << " steps=" << control.session.steps << " traces=" << control.paths().size()
                      << std::endl;
            if (testing) {
                const auto &trial = control.trial;
                std::cout << QJsonDocument(trial.summary).toJson(QJsonDocument::Compact).constData()
                          << std::endl;
                app.exit(trial.finished && trial.error.isEmpty() && !trial.chart.isEmpty() ? 0 : 7);
                return;
            }
            app.exit(control.session.history.size() == initialGenerations + 45 &&
                             control.recent.size() == (mode == 3 ? 0 : size)
                         ? 0
                         : 7);
        });
        poll.start(20);
        QTimer::singleShot(90000, &app, [&] { app.exit(9); });
        return app.exec();
    }
    if (args.contains("--preview")) {
        control.mesh = args.contains("--mesh");
        auto path = args.value(args.indexOf("--preview") + 1);
        QTimer::singleShot(650, &app, [&, path] {
            auto frame = window->grabWindow();
            app.exit(frame.save(path) ? 0 : 3);
        });
    }
    if (args.contains("--design-test"))
        return designerTest(app, window);
    if (args.contains("--ui-test")) {
        QTimer::singleShot(300, &app, [&] {
            auto cfg = control.config();
            cfg["generations"] = 15;
            cfg["games"] = 32;
            control.begin(cfg);
        });
        QTimer::singleShot(1450, &app, [&] {
            if (!window->grabWindow().save("training.png")) {
                std::cerr << "Cannot save training.png" << std::endl;
                app.exit(3);
                return;
            }
            control.save(QUrl::fromLocalFile(control.folder.filePath("paused.orbit")));
        });
        QTimer::singleShot(4500, &app, [&] {
            std::cout << control.message.toStdString() << " " << control.session.flights << " flights "
                      << control.recent.size() << " traces" << std::endl;
            const QString file = control.folder.filePath("paused.orbit");
            app.exit(!control.running && !control.dirty && QFile::exists(file) && control.session.flights &&
                             control.recent.size() == 15
                         ? 0
                         : 4);
        });
    }
    return app.exec();
}

int cli(QStringList args) {
    auto opt = [&](QString key, QString fallback = QString()) { return option(args, "--" + key, fallback); };
    if (args.value(1) == "smoke-test") {
        regression();
        std::cout
            << "CPU kernel, flight history, PPO, selection, restart, partial stop and save checks passed"
            << std::endl;
        return 0;
    }
    if (args.value(1) == "gravity-check") {
        require(!opt("load").isEmpty(), "Specify --load SESSION");
        auto session = restore(readJson(opt("load")));
        auto levels =
            opt("pool", session.c.multi ? session.c.pool : QString::number(session.c.gravity, 'g', 16));
        auto rows = gravityReport(session, levels, opt("evaluate"));
        std::cout << QJsonDocument(rows).toJson(QJsonDocument::Compact).constData() << std::endl;
        return 0;
    }
    if (args.value(1) == "--help") {
        std::cout << "Orbit gravity-check --load SESSION [--pool G1,G2,...] [--evaluate CSV]" << std::endl;
        std::cout << "Orbit [gui | smoke-test | headless-train] [--load PATH] [--save PATH] [--config JSON] "
                     "[--generations N] [--games N] [--seed N] [--seconds N] [--evaluate CSV] [--interval N]"
                  << std::endl;
        return 0;
    }
    require(args.value(1) == "headless-train", "Unknown mode. Run --help");
    QString load = opt("load");
    Session s = load.isEmpty() ? Session(Settings{}) : restore(readJson(load));
    auto cfg = s.c.json();
    if (!opt("config").isEmpty()) {
        auto patch = readJson(opt("config"));
        for (auto k : patch.keys())
            cfg[k] = patch[k];
    }
    for (int i = 2; i < args.size(); i += 2) {
        QString key = args[i].mid(2);
        require(args[i].startsWith("--") && i + 1 < args.size(), "Expected --option value");
        if (cfg.contains(key)) {
            if (key == "multi") {
                const auto value = opt(key).toLower();
                require(value == "true" || value == "false", "--multi must be true or false");
                cfg[key] = value == "true";
            } else
                cfg[key] = opt(key);
        } else
            require(
                QStringList{"load", "save", "config", "capture", "evaluate", "seconds", "interval"}.contains(
                    key),
                "Unknown option " + key);
    }
    Settings next(cfg);
    if (load.isEmpty())
        s = Session(next);
    else
        s.configure(next);
    for (auto w : s.c.warnings)
        std::cerr << w.toStdString() << std::endl;
    Trainer t{s};
    t.capacity = integerOption(args, "--capture", 0, 0, 20);
    const int seconds = integerOption(args, "--seconds", 0, 0, INT_MAX);
    const int interval = integerOption(args, "--interval", 0, 0, INT_MAX);
    const auto savePath = opt("save");
    QString evaluation = opt("evaluate");
    if (interval > 0)
        require(!evaluation.isEmpty(), "Specify --evaluate CSV with --interval");
    QElapsedTimer clock;
    qint64 excluded = 0;
    auto check = [&]() {
        auto elapsed = clock.elapsed();
        int success = evaluate(s, evaluation);
        std::cout << "CHECK " << s.history.size() << " " << (elapsed - excluded) << "ms landings " << success
                  << std::endl;
        excluded += clock.elapsed() - elapsed;
    };
    clock.start();
    if (interval > 0)
        check();
    for (int i = 0; i < s.c.generations; i++) {
        t.generation();
        if (interval > 0 && (i + 1) % interval == 0)
            check();
        bool deadline = seconds > 0 && clock.elapsed() - excluded >= seconds * 1000LL;
        if (i == 0 || i % 25 == 24 || i + 1 == s.c.generations || deadline)
            std::cout << "CPU generation " << s.history.size() << " " << (clock.elapsed() - excluded) << "ms "
                      << s.steps << " steps best " << s.best()->report["rate"].toDouble() << std::endl;
        if (deadline)
            break;
    }
    if (!savePath.isEmpty())
        saveSession(s, savePath);
    if (!opt("evaluate").isEmpty())
        std::cout << "Landings " << evaluate(s, opt("evaluate")) << " best "
                  << evaluate(s, opt("evaluate"), true) << std::endl;
    return 0;
}
int main(int argc, char **argv) {

    try {
        cpuInit();
        if (argc < 2 || QString(argv[1]) == "gui" || QString(argv[1]) == "--load") {
            DWORD ids[2];
            if (GetConsoleProcessList(ids, 2) == 1)
                FreeConsole();
            return gui(argc, argv);
        }
        QCoreApplication app(argc, argv);
        if (app.arguments().value(1) == "--worker" && argc == 5)
            return worker(app.arguments());
        return cli(app.arguments());
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
