#pragma once
// Exercise the actual Qt Quick controls in the offline distribution.
inline int designerTest(QGuiApplication &app, QQuickWindow *window) {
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
    auto mouse = [&](QPointF pos, QEvent::Type type) {
        QMouseEvent event(type, pos, window->mapToGlobal(pos.toPoint()),
                          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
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
    window->grabWindow().save("node.png");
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
    window->grabWindow().save("editor.png");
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
    window->grabWindow().save("filter.png");
    auto pool = hover(2, 5, 9, 25);
    info = scope->nodeInfo(pool.x(), pool.y());
    require(info["channel"].toInt() == 1 && info["source"].toString().contains("9–10") &&
                info["sensors"].toString().contains("9–12"),
            "Pool window");
    click("designTab");
    require(!find("buildDesign")->isEnabled(), "Stale draft after build");
    window->resize(1080, 660);
    settle();
    window->grabWindow().save("compact.png");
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
    window->grabWindow().save("stacked.png");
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
    window->grabWindow().save("gravity.png");
    return 0;
}
