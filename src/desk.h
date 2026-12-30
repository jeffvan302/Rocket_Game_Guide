#pragma once
#include "channel.h"
#include "evaluation.h"
#include <QtQuick>
#include <QtGui>

class Desk : public QObject {
    Q_OBJECT
    Q_PROPERTY(QJsonObject data READ data NOTIFY changed)
    Q_PROPERTY(QJsonObject config READ config NOTIFY configured)
    Q_PROPERTY(QJsonArray fields READ fields CONSTANT)
    Q_PROPERTY(QString gravityLayout READ gravityLayout CONSTANT)
    Q_PROPERTY(QString message MEMBER message NOTIFY notice)
  public:
    Session session{Settings{}};
    QTemporaryDir folder;
    QProcess process;
    QProcess *gravityWorker = nullptr;
    Array gravityScores;
    std::unique_ptr<TestWorker> testWorker;
    TestFrame trial;
    bool testMode = false, stoppingTest = false;
    double speed = 1.;
    struct ViewSettings {
        int mode = 2, capacity = 15;
        bool highlight = false;
        int captureCount() const { return mode == 3 ? 0 : capacity; }
    };
    ViewSettings trainingView, testView;
    const ViewSettings &activeView() const { return testMode ? testView : trainingView; }
    bool showingTest() const { return testMode && !trial.summary.isEmpty(); }
    bool playing() const { return running || inspect || showingTest(); }
    const Array &paths() const { return showingTest() ? trial.recent : recent; }
    bool occupied() const { return running || testWorker || gravityWorker; }
    Q_INVOKABLE void playbackSpeed(int percent) { speed = std::clamp(percent, 100, 300) / 100.; }
    Q_INVOKABLE void setTestMode(bool on) {
        if (occupied() || testMode == on)
            return;
        testMode = on;
        inspect = false;
        replay = {};
        Q_EMIT changed();
        Q_EMIT testPlot();
    }
    Q_INVOKABLE void startTest(QString levels, QString seed) {
        if (occupied() || !testMode)
            return;
        attempt([&] {
            bool ok;
            int number = seed.toInt(&ok);
            require(ok, "Enter a numeric test seed.");
            Evaluation run(session, prefer, levels, number);
            TestFrame initial;
            initial.summary = run.report(0);
            testWorker = std::make_unique<TestWorker>(std::move(run), testView.captureCount());
            trial = std::move(initial);
            stoppingTest = false;
            inspect = false;
            replay = {};
            tell("Testing on CPU. The controller and training session stay unchanged.");
            Q_EMIT changed();
            Q_EMIT testPlot();
        });
    }
    Q_INVOKABLE void stopTest() {
        if (!testWorker || stoppingTest)
            return;
        stoppingTest = true;
        testWorker->stop();
        Q_EMIT changed();
    }
    void receiveTest() {
        auto next = testWorker->take();
        if (next.summary.isEmpty())
            return;
        trial = std::move(next);
        while (trial.recent.size() > testView.captureCount())
            trial.recent.removeFirst();
        if (trial.finished) {
            testWorker.reset();
            stoppingTest = false;
            tell(trial.error.isEmpty()
                     ? "Test stopped. Results are kept until the next test or session change."
                     : "Test incomplete. " + trial.error);
        }
        Q_EMIT changed();
        Q_EMIT testPlot();
    }
    std::unique_ptr<Channel> link;
    QTimer pulse;
    QElapsedTimer elapsed;
    Object display, replay;
    QString pendingSave;
    bool dirty = false;
    QString message = "Ready for a fresh run";
    bool running = false, prefer = false, inspect = false;
    int lastResult = 0;
    std::array<int, 5> counts{};
    Array recent, evalFrames;
    Random rng{78231};
    std::unique_ptr<Flight> watch;
    Model pilot{session.c};
    Statistics normal;
    double fraction = 0, replayClock = 0;
    bool mesh = false, skyMotion = true, sampled = false;
    double skyTime = 0;
    Input lastInput{};
    Action lastAction{};
    Q_INVOKABLE void animateSky(bool enabled) { skyMotion = enabled; }
    Q_INVOKABLE QJsonObject describeDesign(QJsonObject cfg) const {
        try {
            return Settings(cfg).design();
        } catch (std::exception &e) {
            return {{"error", QString::fromUtf8(e.what())}};
        }
    }
    int framesSince = 0;

    QString statusText = "Evaluation";
    QString file() const { return folder.filePath("run.orbit"); }
    Object config() const { return session.c.json(); }
    Array fields() const { return Settings::schema(); }
    Object data() const {
        Object last = display["last"].toObject(), winner = display["winner"].toObject();
        int wins = 0;
        for (QJsonValue shot : paths())
            wins += shot["result"].toInt() == 1;
        return {{"running", running},
                {"testMode", testMode},
                {"viewMode", activeView().mode},
                {"historySize", activeView().capacity},
                {"highlight", activeView().highlight},
                {"evaluating", bool(testWorker)},
                {"stoppingTest", stoppingTest},
                {"trial", trial.summary},
                {"updates", session.model.updates},
                {"testError", trial.error},
                {"dirty", dirty},
                {"testing", gravityWorker != nullptr},
                {"scores", gravityScores},
                {"saving", !pendingSave.isEmpty()},
                {"state", statusText},
                {"gen", display["gen"]},
                {"flights", display["flights"]},
                {"rate", last["rate"]},
                {"mean", last["mean"]},
                {"peak", last["peak"]},
                {"partial", last["partial"]},
                {"best", winner["rate"]},
                {"bestGen", winner["generation"]},
                {"recent", paths().size()},
                {"wins", wins},
                {"last", lastResult ? outcomes[lastResult] : "Watching"},
                {"landed", counts[1]},
                {"crash", counts[2]},
                {"lost", counts[3]},
                {"timeout", counts[4]},
                {"inspect", inspect}};
    }
    void tell(QString msg) {
        message = msg;
        Q_EMIT notice();
    }
    void resetWatch() {
        counts = {};
        lastResult = 0;
        pilot = session.model;
        normal = session.stats;
        if (prefer && session.best()) {
            pilot.weights = session.best()->weights;
            normal = session.best()->stats;
        }
        watch.reset();
        sampled = false;
        evalFrames = {};
        fraction = 0;
        display = status(session, prefer);
        Q_EMIT panels();
        Q_EMIT changed();
    }
    template <class F> bool attempt(F fn) {
        try {
            fn();
            return true;
        } catch (std::exception &e) {
            tell(QString::fromUtf8(e.what()).left(160));
            return false;
        }
    }
    void clearTest() {
        gravityScores = {};
        if (auto worker = std::exchange(gravityWorker, nullptr)) {
            worker->disconnect(this);
            worker->kill();
            worker->deleteLater();
        }
    }
    Q_INVOKABLE void checkGravity(QString levels) {
        if (occupied() || testMode)
            return;
        attempt([&] {
            require(folder.isValid(), "Cannot create temporary test session");
            auto path = folder.filePath("test.orbit");
            saveSession(session, path);
            gravityScores = {};
            auto worker = gravityWorker = new QProcess(this);
            worker->setCreateProcessArgumentsModifier(
                [](QProcess::CreateProcessArguments *a) { a->flags |= CREATE_NO_WINDOW; });
            auto finishTest = [this, worker](int code) {
                if (worker != gravityWorker)
                    return;
                gravityWorker = nullptr;
                if (!code)
                    gravityScores = QJsonDocument::fromJson(worker->readAllStandardOutput()).array();
                if (gravityScores.isEmpty())
                    tell("Gravity test failed. " +
                         (code < 0 ? worker->errorString()
                                   : QString::fromUtf8(worker->readAllStandardError()).trimmed().left(120)));
                else
                    tell("Gravity test complete. Training and session unchanged.");
                worker->deleteLater();
                Q_EMIT changed();
            };
            connect(worker, &QProcess::finished, this, [finishTest](int code, QProcess::ExitStatus status) {
                finishTest(status == QProcess::CrashExit ? -1 : code);
            });
            connect(worker, &QProcess::errorOccurred, this, [finishTest](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart)
                    finishTest(-1);
            });
            tell("Testing the active controllers on 64 matched starts per gravity");
            Q_EMIT changed();
            worker->start(QCoreApplication::applicationFilePath(),
                          {"gravity-check", "--load", path, "--pool", levels});
        });
    }
    Q_INVOKABLE bool apply(QJsonObject cfg, bool fresh) {
        if (occupied())
            return false;
        return attempt([&] {
            Settings c(cfg);
            bool change = c.group() != session.c.group();
            bool changedSettings = c.json() != session.c.json();
            if (fresh || session.history.isEmpty())
                session = Session(c);
            else
                session.configure(c);
            clearTest();
            if (fresh || changedSettings) {
                trial = {};
                replay = {};
                Q_EMIT testPlot();
            }
            dirty = fresh || dirty || changedSettings;
            if (fresh || change) {
                recent = {};
                replay = {};
                inspect = false;
            }
            resetWatch();
            Q_EMIT configured();
            if (fresh)
                Q_EMIT replaced();
            tell(c.warnings.isEmpty() ? (fresh ? "New session" : "Settings applied") : c.warnings.join(" "));
        });
    }
    Q_INVOKABLE void begin(QJsonObject cfg) {
        if (testMode || !apply(cfg, false))
            return;
        attempt([&] {
            require(folder.isValid(), "Cannot create temporary session");
            saveSession(session, file());
            auto id = QUuid::createUuid().toString(QUuid::Id128);
            link = std::make_unique<Channel>(id, true);
            link->view(trainingView.mode, trainingView.capacity, prefer);
            process.setProgram(QCoreApplication::applicationFilePath());
            process.setArguments(
                {"--worker", id, file(), QString::number(QCoreApplication::applicationPid())});
            process.setCreateProcessArgumentsModifier(
                [](QProcess::CreateProcessArguments *a) { a->flags |= CREATE_NO_WINDOW; });
            trial = {};
            running = true;
            inspect = false;
            statusText = "Training";
            replay = {};
            tell("Training on CPU  /  " + QString::number(session.c.generations) + " generations requested" +
                 (session.c.warnings.isEmpty() ? "" : "   •   " + session.c.warnings.join(" ")));
            Q_EMIT changed();
            process.start();
        });
    }
    Q_INVOKABLE void interrupt(int action) {
        if (!running)
            return;
        link->control(action);
        statusText = action == 1 ? "Pausing" : "Stopping";
        tell(action == 1 ? "Finishing this generation" : "Finishing active flights");
        Q_EMIT changed();
    }
    Q_INVOKABLE void view(int m, int count, bool best, bool featured) {
        if (testWorker)
            best = prefer;
        if (!running && prefer != best) {
            prefer = best;
            resetWatch();
        }
        prefer = best;
        // An inactive recording buffer must survive changes on the other tab.
        auto &settings = testMode ? testView : trainingView;
        settings = {m, count, featured};
        if (link)
            link->view(m, count, best);
        if (testWorker)
            testWorker->view(testView.captureCount());
        auto &recordings = testMode ? trial.recent : recent;
        while (recordings.size() > count)
            recordings.removeFirst();
        if (!testMode && m == 3) {
            recent = {};
            inspect = false;
        }
        replay = {};
        Q_EMIT changed();
    }
    Q_INVOKABLE void render3D(bool on) {
        mesh = on;
        Q_EMIT frame();
    }
    Q_INVOKABLE void examine() {
        if (!occupied() && !testMode && !recent.isEmpty()) {
            inspect = !inspect;
            Q_EMIT changed();
        }
    }
    void writeTo(const QString &path) {
        saveSession(session, path);
        dirty = false;
        tell("Saved " + QFileInfo(path).fileName());
        Q_EMIT changed();
    }
    Q_INVOKABLE void save(QUrl url) {
        attempt([&] {
            auto path = url.toLocalFile();
            require(!path.isEmpty(), "Select a local file");
            if (!path.endsWith(".orbit", Qt::CaseInsensitive))
                path += ".orbit";
            if (running) {
                pendingSave = path;
                if (link->requested() == 0)
                    interrupt(1);
                tell("Saving after the active update finishes");
                Q_EMIT changed();
            } else
                writeTo(path);
        });
    }
    static constexpr auto examplePath = ":/examples/Gravity-CNN.orbit";
    QString gravityLayout() const {
        return readJson(examplePath)["settings"].toObject()["architecture"].toString();
    }
    Q_INVOKABLE void loadExample() { loadSession(examplePath); }
    Q_INVOKABLE void load(QUrl url) { loadSession(url.toLocalFile()); }
    bool loadSession(const QString &path) {
        if (occupied())
            return false;
        return attempt([&] {
            session = restore(readJson(path));
            trial = {};
            testMode = false;
            Q_EMIT testPlot();
            clearTest();
            dirty = false;
            recent = {};
            replay = {};
            inspect = false;
            Q_EMIT configured();
            resetWatch();
            Q_EMIT replaced();
            tell("Loaded " + QFileInfo(path).fileName());
        });
    }
    void receive() {
        auto update = link->receive();
        if (update.isEmpty())
            return;
        bool refresh = update["gen"] != display["gen"] || update["network"] != display["network"];
        display = update;
        recent = update["recent"].toArray();
        while (recent.size() > trainingView.capacity)
            recent.removeFirst();
        if (refresh)
            Q_EMIT panels();
        Q_EMIT changed();
    }
    void finish(int code) {
        if (!running)
            return;
        receive();
        int cmd = link->requested();
        link.reset();
        running = false;
        statusText = "Evaluation";
        QString path = std::exchange(pendingSave, QString{});
        if (code)
            tell("Training stopped: " + QString::fromUtf8(process.readAllStandardError()).left(120));
        else
            attempt([&] {
                session = restore(readJson(file()));
                dirty = true;
                tell(cmd == 1   ? "Paused at generation boundary"
                     : cmd == 2 ? "Stopped • active flights finished"
                                : "Training complete");
                if (!path.isEmpty())
                    writeTo(path);
            });
        resetWatch();
    }
    void tick() {
        double seconds = std::min(.1, elapsed.restart() / 1000.);
        if (skyMotion)
            skyTime += seconds;
        if (running && ++framesSince % 2 == 0)
            receive();
        if (testWorker)
            receiveTest();
        advancePlayback(seconds);
        Q_EMIT frame();
    }
    void advancePlayback(double seconds) {
        seconds *= speed;
        if (playing()) {
            const auto &visiblePaths = paths();
            int mode = activeView().mode;
            if ((mode == 1 || mode == 2) && !visiblePaths.isEmpty()) {
                replayClock += seconds;
                if (replay.isEmpty() ||
                    replayClock >
                        replay["path"].toArray().last().toArray().at(5).toInt() * session.c.dt + .45) {
                    Object pick = visiblePaths.last().toObject();
                    if (activeView().highlight) {
                        for (QJsonValue j : visiblePaths) {
                            bool a = j["result"].toInt() == 1, b = pick["result"].toInt() == 1;
                            if ((a && !b) || (a == b && j["score"].toDouble() >= pick["score"].toDouble()))
                                pick = j.toObject();
                        }
                    }
                    replay = pick;
                    replayClock = 0;
                }
            }
        } else {
            auto &c = session.c;
            if (!watch || (watch->result && fraction > .65)) {
                watch = std::make_unique<Flight>(c, rng);
                sampled = false;
                fraction = 0;
                evalFrames = {};
                evalFrames.append(watch->pose());
            }
            fraction += seconds;
            while (!watch->result && fraction >= c.dt) {
                fraction -= c.dt;
                lastInput = normal.normalize(watch->observe(c));
                lastAction = pilot.predict(lastInput);
                sampled = true;
                watch->step(c, lastAction);
                evalFrames.append(watch->pose());
                if (evalFrames.size() > 150)
                    evalFrames.removeFirst();
                if (watch->result) {
                    lastResult = watch->result;
                    ++counts[lastResult];
                    Q_EMIT changed();
                }
            }
        }
    }
    Desk() {
        resetWatch();
        elapsed.start();
        connect(&pulse, &QTimer::timeout, this, &Desk::tick);
        pulse.setTimerType(Qt::PreciseTimer);
        pulse.start(16);
        connect(&process, &QProcess::finished, this, [this](int result, QProcess::ExitStatus state) {
            finish(state == QProcess::CrashExit ? 1 : result);
        });
        connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart)
                finish(1);
        });
    }
    ~Desk() {
        clearTest();
        if (link) {
            link->control(2);
            if (!process.waitForFinished(5000)) {
                process.kill();
                process.waitForFinished();
            }
        }
    }
  Q_SIGNALS:
    void configured();
    void replaced();
    void changed();
    void notice();
    void panels();
    void testPlot();
    void frame();
};
