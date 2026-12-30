#pragma once
#include "../src/storage.h"
inline void regression() {
    kernelTest();
    for (QString spec :
         {"conv:0:3:relu", "conv:2:14:relu", "8:relu,max:2", "avg:1", "conv:50:2:elu", "max:2,avg:7"}) {
        bool rejected = false;
        try {
            Settings invalid(Object{{"architecture", spec}});
        } catch (std::exception &) {
            rejected = true;
        }
        require(rejected, "Invalid layer accepted");
    }
    Settings cnn(Object{{"architecture", "conv:4:3:relu,max:2,avg:2,8:tanh"}, {"games", 4}, {"epochs", 2}});
    Session experiment(cnn);
    auto before = experiment.model.weights;
    Trainer trialNet{experiment};
    trialNet.generation();
    require(!std::equal(before.begin(), before.begin() + 12, experiment.model.weights.begin()),
            "Filters did not learn");
    bool changedShape = false;
    try {
        experiment.configure(Settings(Object{{"architecture", "conv:4:2:relu,max:2,avg:2,8:tanh"}}));
    } catch (std::exception &) {
        changedShape = true;
    }
    require(changedShape, "Kernel change reused incompatible weights");
    auto copy = restore(snapshot(experiment));
    Trainer again{copy};
    again.generation();
    trialNet.generation();
    require(copy.model.weights == experiment.model.weights, "CNN restart diverged");
    Settings mixed(Object{{"multi", true}, {"pool", "6.8,8,9.5"}, {"games", 4}, {"epochs", 1}});
    Session levels(mixed);
    auto noWinner = gravityReport(levels, "7.4");
    require(!noWinner.first().toObject().contains("best"), "Invented a winner");
    Trainer mixTrainer{levels};
    mixTrainer.generation();
    auto beforeTest = snapshot(levels);
    const auto report = gravityReport(levels, "8,6.8,8,9.5");
    auto afterTest = snapshot(levels);
    beforeTest.remove("savedAt");
    afterTest.remove("savedAt");
    require(beforeTest == afterTest && report.size() == 4 && report[0] == report[2] &&
                report[0]["flights"].toInt() == 64 && report[0]["best"].isDouble(),
            "Gravity test mutated training");
    auto legacy = beforeTest["winners"].toObject();
    auto key = legacy.keys().first();
    auto value = legacy.take(key);
    legacy[key.replace("6.8, 8, 9.5", "6.8,8,9.5")] = value;
    beforeTest["winners"] = legacy;
    auto reloaded = restore(beforeTest);
    auto changed = mixed.json();
    changed["pool"] = "6.80, 8.0, 9.50";
    reloaded.configure(Settings(changed));
    require(reloaded.best() && gravityReport(reloaded, "8,6.8,8,9.5") == report,
            "Reformatted gravity list lost winner");
    changed["pool"] = "6.8,8,10";
    reloaded.configure(Settings(changed));
    require(!reloaded.best(), "New gravity list reused unrelated winner");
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
