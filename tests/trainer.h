#pragma once
#include "../src/storage.h"
inline void regression() {
    kernelTest();
    Settings c(Object{{"games", 10}, {"epochs", 2}});
    Session a(c);
    auto initial = a.model.weights;
    Trainer t{a, 15};
    t.generation();
    require(initial != a.model.weights && initial == a.best()->weights && a.best()->stats.count == 0,
            "Winner attribution");
    for (int i = 1; i < 3; i++)
        t.generation();
    QTemporaryDir tmp;
    require(tmp.isValid(), "Temporary folder");
    auto file = tmp.filePath("flight.orbit");
    saveSession(a, file);
    auto b = restore(readJson(file));
    Trainer resumed{b};
    for (int i = 0; i < 3; i++) {
        t.generation();
        resumed.generation();
    }
    require(a.history == b.history && a.model.weights == b.model.weights &&
                a.model.variance == b.model.variance && pack(a.stats) == pack(b.stats),
            "Resume diverged");
    require(t.recent.size() == 15 && t.recent.first()["id"].toInt() == 46 &&
                t.recent.last()["id"].toInt() == 60,
            "History window");
    auto doc = snapshot(a);
    doc["v"] = "truncated";
    bool caught = false;
    try {
        restore(doc);
    } catch (std::exception &) {
        caught = true;
    }
    require(caught, "Bad session accepted");
    auto newConfig = c.json();
    newConfig["gravity"] = 6.0;
    b.configure(Settings(newConfig));
    require(!b.best() && b.model.weights == a.model.weights, "Settings groups");
    b.configure(c);
    require(b.best()->weights == a.best()->weights, "Winner lost");
    auto winner = a.best()->weights;
    int calls = 0;
    t.stop = [&]() { return ++calls > 1; };
    t.generation();
    require(a.history.last()["partial"].toBool() && a.best()->weights == winner, "Partial promotion");
    Random testRng(1);
    Episode trial(c, testRng, false);
    trial.trajectory.resize(2);
    trial.trajectory[0].reward = 1;
    trial.trajectory[1].reward = 2;
    c.lambda = 1;
    c.gamma = .5;
    std::vector<Sample> items;
    trial.finish(c, items);
    require(items[0].advantage == 2 && items[1].advantage == 2, "Advantage error");
}
