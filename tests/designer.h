#pragma once
// Exercise the actual Qt Quick controls in the offline distribution.
inline int designerTest(QGuiApplication &app, QQuickWindow *window) {
    // Check the executable resource used by Explorer and the Qt window separately.
    require(FindResourceW(nullptr, MAKEINTRESOURCEW(1), MAKEINTRESOURCEW(14)) != nullptr,
            "Missing Windows icon group");
    for (int size : {16, 32, 48, 256})
        require(!window->icon().pixmap(size, size).isNull(), "Missing Orbit window icon");
    auto capture = [&](const QString &path) {
        require(window->grabWindow().save(path), "Cannot save " + path);
    };
    auto settle = [&] {
        QEventLoop loop;
        QTimer::singleShot(85, &loop, &QEventLoop::quit);
        loop.exec();
    };
    auto find = [&](QString name) {
        auto visit = [&](auto &self, QQuickItem *root) -> QQuickItem * {
            if (root->objectName() == name)
                return root;
            for (auto item : root->childItems())
                if (auto child = self(self, item))
                    return child;
            return nullptr;
        };
        auto item = visit(visit, window->contentItem());
        require(item && item->isVisible(), "Missing design control: " + name);
        return item;
    };
    auto mouse = [&](QPointF pos, QEvent::Type type, bool drag = false) {
        QMouseEvent event(type, pos, window->mapToGlobal(pos.toPoint()),
                          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          drag || type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton,
                          Qt::NoModifier);
        app.sendEvent(window, &event);
    };
    auto click = [&](QString name) {
        auto item = find(name);
        auto pos = item->mapToScene(item->boundingRect().center());
        mouse(pos, QEvent::MouseMove);
        mouse(pos, QEvent::MouseButtonPress);
        mouse(pos, QEvent::MouseButtonRelease);
        settle();
    };
    auto key = [&](int code, QString text = {}, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
        for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
            QKeyEvent event(type, code, modifiers, text);
            app.sendEvent(window, &event);
        }
    };
    settle();
    settle();
    auto scope = qobject_cast<Scope *>(find("diagram"));
    require(scope && scope->nodeInfo(14, scope->height() / 2)["title"].toString().contains("Elapsed steps") &&
                scope->nodeInfo(scope->width() - 14, scope->height() / 2 - 14)["title"].toString().contains(
                    "Thrust"),
            "Node mapping");
    mouse(scope->mapToScene({14, scope->height() / 2 - 28}), QEvent::MouseMove);
    settle();
    find("nodeTip");
    capture("node.png");
    click("designTab");
    click("cnn");
    click("units0");
    key(Qt::Key_A, "", Qt::ControlModifier);
    key(Qt::Key_0, "0");
    settle();
    require(!find("buildDesign")->isEnabled(), "Invalid filter count accepted");
    key(Qt::Key_Backspace);
    key(Qt::Key_5, "5");
    find("activation0")->forceActiveFocus();
    key(Qt::Key_Down);
    settle();
    capture("editor.png");
    click("buildDesign");
    require(desk->session.c.architecture == "conv:5:3:tanh,max:2,16:tanh",
            "Draft not applied: " + desk->session.c.architecture);
    auto hover = [&](int column, int columns, int index, int size) {
        auto spacing = std::min(28., (scope->height() - 56) / (size - 1));
        return QPointF(14 + (scope->width() - 28) * column / (columns - 1),
                       scope->height() / 2 + (index - (size - 1) * .5) * spacing);
    };
    auto conv = hover(1, 5, 16, 55);
    mouse(scope->mapToScene(conv), QEvent::MouseMove);
    settle();
    find("nodeTip");
    auto info = scope->nodeInfo(conv.x(), conv.y());
    require(info["channel"].toInt() == 1 && info["position"].toInt() == 5 &&
                info["sensors"].toString().contains("Fuel remaining") &&
                info["operation"].toString().contains("Tanh"),
            "Convolution window");
    capture("filter.png");
    auto pool = hover(2, 5, 9, 25);
    info = scope->nodeInfo(pool.x(), pool.y());
    require(info["channel"].toInt() == 1 && info["source"].toString().contains("9–10") &&
                info["sensors"].toString().contains("9–12"),
            "Pool window");
    click("designTab");
    require(!find("buildDesign")->isEnabled(), "Stale draft after build");
    window->resize(1080, 660);
    settle();
    capture("compact.png");
    auto config = desk->config();
    config["architecture"] = "conv:4:3:relu,avg:2,conv:3:2:elu,8:tanh";
    config["games"] = 4;
    config["epochs"] = 1;
    require(desk->apply(config, true), "Stacked convolution");
    Trainer trainer{desk->session};
    trainer.generation();
    desk->resetWatch();
    settle();
    click("bestTab");
    auto deep = hover(3, 6, 6, 12);
    mouse(scope->mapToScene(deep), QEvent::MouseMove);
    settle();
    find("nodeTip");
    info = scope->nodeInfo(deep.x(), deep.y());
    require(desk->prefer && info["source"].toString().contains("All 4 channels") &&
                info["sensors"].toString().contains("5–10"),
            "Best stacked convolution");
    capture("stacked.png");
    mouse(scope->mapToScene({0, 0}), QEvent::MouseMove);
    settle();
    require(scope->nodeInfo(0, 0).isEmpty(), "Hover state");
    window->resize(1380, 880);
    window->setProperty("tab", 1);
    settle();
    auto history = desk->session.history;
    click("testGravity");
    for (int i = 0; desk->gravityWorker && i < 120; i++)
        settle();
    require(!desk->gravityWorker && desk->gravityScores.size() == 5 && history == desk->session.history,
            "Read-only gravity test failed");
    settle();
    desk->writeTo(desk->folder.filePath("pre-example.orbit"));
    window->setProperty("tab", 0);
    settle();
    click("exampleButton");
    require(desk->session.c.architecture == desk->gravityLayout() && desk->session.c.multi &&
                desk->session.best() && desk->session.history.size() == 150,
            "Gravity example");
    for (int i = 0; desk->gravityWorker && i < 120; i++)
        settle();
    require(desk->gravityScores.size() == 5, "Example test failed");
    for (QJsonValue row : desk->gravityScores)
        require(row["best"].toInt() >= 60 && row["current"].toInt() >= 60, "Example performance regression");
    settle();
    capture("gravity.png");
    // Check the example against two different sets of independent starts.
    for (int seed : {99, 101}) {
        Evaluation run(desk->session, false, "6.8,8,9.5", seed);
        std::array<int, 3> leftStarts{};
        std::array<double, 3> offset{}, height{}, tilt{}, horizontal{}, vertical{};
        for (int n = 1; n <= 256; ++n) {
            for (int level = 0; level < 3; ++level) {
                run.fly(1);
                auto pose = run.recent.last().toObject()["path"].toArray().first().toArray();
                double x = pose.at(0).toDouble();
                leftStarts[level] += x < 0;
                offset[level] += std::abs(x);
                height[level] += pose.at(1).toDouble();
                tilt[level] += std::abs(pose.at(2).toDouble());
                horizontal[level] += std::abs(pose.at(6).toDouble());
                vertical[level] += pose.at(7).toDouble();
                if (n == 64 || n == 256) {
                    require(run.scores[level].done == n, "Missing test starts");
                    qInfo() << "sample" << seed << n << run.levels[level] << "wins" << run.scores[level].wins
                            << "left" << leftStarts[level] << "mean |x|, y, |tilt|, |vx|, vy"
                            << offset[level] / n << height[level] / n << tilt[level] / n
                            << horizontal[level] / n << vertical[level] / n;
                }
            }
        }
    }
    QVariant rate;
    require(QMetaObject::invokeMethod(window, "pct", Q_RETURN_ARG(QVariant, rate),
                                      Q_ARG(QVariant, QVariant(147024. / 147062))) &&
                rate.toString() == "99.97%",
            "Near-perfect test displayed as perfect");
    auto before = snapshot(desk->session);
    auto curve = desk->display["chart"].toArray();
    window->resize(1920, 950);
    settle();
    click("testMode");
    click("bestTab");
    click("runTest");
    require(desk->testWorker && desk->prefer && !find("trainMode")->isEnabled() &&
                !find("currentTab")->isEnabled(),
            "Test locks");
    for (int i = 0; i < 80 && desk->trial.chart.isEmpty(); ++i)
        settle();
    require(!desk->trial.chart.isEmpty() && desk->trial.summary["levels"].toArray().size() == 5,
            "Live test batches");
    auto expand = [&] {
        auto handle = find("divider");
        auto start = handle->mapToScene(handle->boundingRect().center());
        auto end = start - QPointF(320, 0);
        mouse(start, QEvent::MouseButtonPress);
        mouse(end, QEvent::MouseMove, true);
        mouse(end, QEvent::MouseButtonRelease);
        settle();
        require(handle->parentItem()->width() > 560, "Network panel drag");
    };
    expand();
    click("faster");
    auto left = find("learningPlot"), right = find("testPlot");
    require(left->x() < right->x() && std::abs(left->width() - right->width()) < 2 && desk->speed == 1.5,
            "Split graphs or playback");
    capture("continuous.png");
    click("designTab");
    expand();
    window->resize(1080, 660);
    settle();
    require(left->y() < right->y(), "Stacked graphs");
    capture("small.png");
    click("runTest");
    for (int i = 0; i < 30 && desk->testWorker; ++i)
        settle();
    require(!desk->testWorker && desk->trial.error.isEmpty() && !desk->replay.isEmpty(), "Test stop");
    auto report = desk->trial.summary;
    desk->pulse.stop();
    auto shot = desk->replay;
    auto clock = desk->replayClock;
    click("faster");
    require(shot == desk->replay && clock == desk->replayClock && desk->speed == 2, "Speed restarted replay");
    desk->replayClock = 0;
    desk->advancePlayback(.01);
    require(std::abs(desk->replayClock - .02) < 1e-8, "Replay clock");
    for (int multiplier : {1, 2, 3}) {
        desk->playbackSpeed(100 * multiplier);
        desk->replayClock = 0;
        double end = shot["path"].toArray().last().toArray().at(5).toInt() * desk->session.c.dt + .45;
        desk->advancePlayback((end - .001) / multiplier);
        require(desk->replay == shot && std::abs(desk->replayClock - end + .001) < 1e-7,
                "Premature replay end");
        desk->advancePlayback(.002);
        require(desk->replayClock == 0 && desk->trial.summary == report, "Replay counted twice");
        desk->replay = shot;
    }
    desk->pulse.start();
    click("currentTab");
    require(!desk->prefer && desk->trial.summary == report &&
                report["source"].toString().startsWith("Best") && desk->display["chart"].toArray() == curve,
            "Attribution or replay changed totals");
    window->resize(2560, 1150);
    settle();
    require(find("divider")->parentItem()->width() > 560 && left->x() < right->x(), "Restore wide view");
    desk->startTest("8", "1");
    desk->stopTest();
    for (int i = 0; i < 30 && desk->testWorker; ++i)
        settle();
    require(desk->trial.summary["seed"].toInt() == 1 &&
                desk->trial.summary["source"].toString().startsWith("Current") && desk->trial.finished,
            "Quick restart");
    click("trainMode");
    auto after = snapshot(desk->session);
    before.remove("savedAt");
    after.remove("savedAt");
    require(before == after && !desk->running && !desk->testMode, "Test changed session");
    desk->pulse.stop();
    desk->resetWatch();
    desk->playbackSpeed(100);
    desk->advancePlayback(.5);
    auto pose = desk->watch->pose();
    desk->playbackSpeed(300);
    desk->advancePlayback(.1);
    auto fast = desk->watch->pose();
    require(fast[5].toInt() == pose[5].toInt() + 3, "Live clock");
    Array trajectory;
    double score = 0;
    for (int multiplier : {1, 2, 3}) {
        desk->resetWatch();
        desk->rng.seed(42);
        desk->playbackSpeed(100 * multiplier);
        do {
            desk->advancePlayback(.01);
        } while (!desk->watch->result);
        if (multiplier == 1) {
            trajectory = desk->evalFrames;
            score = desk->watch->score;
        }
        require(desk->evalFrames == trajectory && desk->watch->score == score, "Live speed changed flight");
    }
    // Reproduce the paused replay loss in both directions, through the real controls.
    desk->pulse.start();
    auto shortRun = desk->config();
    shortRun["games"] = 16;
    shortRun["generations"] = 1;
    desk->begin(shortRun);
    for (int i = 0; i < 120 && desk->running; ++i)
        settle();
    auto trainingPaths = desk->recent;
    require(!desk->running && trainingPaths.size() == 15, "Missing training paths before test");
    click("testMode");
    click("historySize10");
    click("viewMode3");
    click("runTest");
    for (int i = 0; i < 40 && !desk->trial.summary["done"].toInteger(); ++i)
        settle();
    click("runTest");
    for (int i = 0; i < 40 && desk->testWorker; ++i)
        settle();
    require(!desk->testWorker && desk->trial.summary["done"].toInteger() > 0 && desk->trial.recent.isEmpty(),
            "Off should keep scores only");
    click("trainMode");
    require(window->property("mode").toInt() == 2 && window->property("amount").toInt() == 15 &&
                desk->recent == trainingPaths,
            "Test settings discarded training paths");
    click("reviewFlights");
    require(desk->inspect && !desk->replay.isEmpty(), "Paused recordings cannot be reviewed");
    click("testMode");
    require(window->property("mode").toInt() == 3 && window->property("amount").toInt() == 10,
            "Test settings lost");
    click("viewMode2");
    click("historySize15");
    click("runTest");
    for (int i = 0; i < 40 && desk->trial.recent.size() < 15; ++i)
        settle();
    click("runTest");
    for (int i = 0; i < 40 && desk->testWorker; ++i)
        settle();
    const auto testPaths = desk->trial.recent;
    require(!desk->testWorker && testPaths.size() == 15, "Missing test paths");
    click("trainMode");
    click("historySize10");
    click("historySize15");
    click("testMode");
    require(desk->paths() == testPaths && desk->recent.size() == 10, "Training settings changed test paths");
    return 0;
}
