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
    require(scope && scope->nodeInfo(14, scope->height() / 2).contains("Elapsed steps") &&
                scope->nodeInfo(scope->width() - 14, scope->height() / 2 - 14).contains("Thrust"),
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
    click("designTab");
    require(!find("buildDesign")->isEnabled(), "Stale draft after build");
    window->resize(1080, 660);
    settle();
    window->grabWindow().save("compact.png");
    return 0;
}
