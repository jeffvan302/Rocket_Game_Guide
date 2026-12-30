#pragma once
#include "../src/storage.h"
#include "../src/evaluation.h"

inline void checkEvaluation() {
    Settings c(Object{{"games", 6}, {"epochs", 2}, {"steps", 130}});
    Session base(c);
    bool rejected = false;
    try {
        Evaluation bad(base, true, "8", 37);
    } catch (const std::exception &) {
        rejected = true;
    }
    require(rejected, "Missing Best accepted");
    rejected = false;
    try {
        Evaluation bad(base, false, "8,8.0", 37);
    } catch (const std::exception &) {
        rejected = true;
    }
    require(rejected, "Duplicate levels accepted");
    Trainer training{base};
    training.generation();
    Session control = restore(snapshot(base));
    auto content = [](const Session &x) {
        auto doc = snapshot(x);
        doc.remove("savedAt");
        return doc;
    };
    auto initial = content(base);
    for (bool best : {false, true}) {
        Evaluation run(base, best, "9.5,6.8,8", 37);
        Evaluation hidden(base, best, "8,9.5,6.8", 37);
        const auto &weights = best ? base.best()->weights : base.model.weights;
        const auto &stats = best ? base.best()->stats : base.stats;
        require(run.pilot.weights == weights && pack(run.normal) == pack(stats), "Wrong frozen controller");
        Random starts(37);
        Flight expected(c, starts);
        expected.g = 6.8;
        auto model = base.model;
        model.weights = weights;
        while (!expected.result)
            expected.step(c, model.predict(stats.normalize(expected.observe(c))));
        run.fly(15);
        require(run.total.sum == expected.score &&
                    run.recent.first().toObject()["result"].toInt() == expected.result,
                "Evaluation disagrees with flight simulator");
        for (int i = 1; i < 194; ++i)
            run.fly(15);
        for (int i = 0; i < 194; ++i)
            hidden.fly(0);
        require(run.report(1) == hidden.report(1) && run.chart == hidden.chart && hidden.recent.isEmpty(),
                "Display or gravity order changed results");
        require(run.scores[0].done == 65 && run.scores[1].done == 65 && run.scores[2].done == 64 &&
                    run.chart.size() == 8 && run.recent.size() == 15 &&
                    run.recent.last().toObject()["id"].toInt() == 194,
                "Unbalanced or missing flights");
        std::stop_source stop;
        stop.request_stop();
        require(!run.fly(15, stop.get_token()) && run.total.done == 194, "Cancelled flight counted");
    }
    Evaluation shortRuns(base, false, "1,2,3,4,5,6,7,8,9,10,11,12", 3);
    shortRuns.c.steps = 1;
    for (int i = 0; i < 95; ++i)
        shortRuns.fly(10);
    require(shortRuns.total.done == 95 && shortRuns.chart.isEmpty(), "Partial batch plotted");
    shortRuns.fly(10);
    require(shortRuns.chart.size() == 1 && shortRuns.scores.last().done == 8, "First complete batch");
    Evaluation longRun(base, false, "8", 37);
    longRun.c.steps = 1;
    for (int i = 0; i < 2410; ++i)
        longRun.fly(0);
    require(longRun.total.done == 2410 && longRun.chart.size() == 300 &&
                longRun.chart.first().toObject()["batch"].toInt() == 2,
            "Rolling chart truncated totals");
    // Inject a numerical failure and check the worker sends its final, uncredited result.
    std::fill(longRun.pilot.weights.begin(), longRun.pilot.weights.end(),
              std::numeric_limits<float>::quiet_NaN());
    TestWorker failed(std::move(longRun), 0);
    TestFrame result;
    for (int i = 0; i < 200 && !result.finished; ++i) {
        QThread::msleep(5);
        result = failed.take();
    }
    require(result.finished && !result.error.isEmpty() && result.summary["done"].toInteger() == 2410,
            "Incomplete test lost or counted a failed flight");
    TestTotals totals;
    require(!totals.data().contains("mean"), "Undefined score reported");
    totals.add(false, -6);
    require(totals.peak == -6, "Negative peak");
    totals.add(true, 10);
    totals.add(true, 20);
    require(totals.wins == 2 && totals.peak == 20 && totals.data()["mean"].toDouble() == 8,
            "Score aggregation");
    require(content(base) == initial, "Evaluation changed session");
    training.generation();
    Trainer{control}.generation();
    require(content(base) == content(control), "Evaluation changed next generation");
}

inline void regression() {
    checkEvaluation();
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
