#pragma once
#include "trainer.h"
#include <atomic>
#include <thread>

struct TestTotals {
    qint64 done = 0, wins = 0;
    double sum = 0, peak = 0;
    void add(bool landed, double score) {
        peak = done ? std::max(peak, score) : score;
        sum += score;
        ++done;
        wins += landed;
    }
    Object data() const {
        Object out{{"done", done}, {"wins", wins}};
        if (done) {
            out["rate"] = double(wins) / done;
            out["peak"] = peak;
            out["mean"] = sum / done;
        }
        return out;
    }
};

// Own a snapshot. No mutable session, training RNG or optimizer is used by the flight loop.
struct Evaluation {
    Settings c;
    Model pilot;
    Statistics normal;
    Random rng;
    QVector<double> levels;
    QVector<TestTotals> scores;
    TestTotals total;
    Array recent, chart;
    QString source;
    int seed;
    static constexpr int perLevel = 8;
    Evaluation(const Session &s, bool best, QString list, int testSeed)
        : c(s.c), pilot(s.model), normal(s.stats), rng(testSeed), seed(testSeed) {
        require(seed >= 0 && seed <= 999999999, "Test seed must be 0 to 999999999.");
        levels = Settings(Object{{"multi", true}, {"pool", list}}).gravities;
        require(levels.size() <= 12, "Use 1 to 12 test gravity levels.");
        std::sort(levels.begin(), levels.end());
        require(std::adjacent_find(levels.begin(), levels.end()) == levels.end(),
                "Remove repeated test gravities.");
        scores.resize(levels.size());
        source = QString("Current · update %1").arg(pilot.updates);
        if (best) {
            auto winner = s.best();
            require(winner != nullptr, "No Best controller for this task.");
            pilot.weights = winner->weights;
            normal = winner->stats;
            source = QString("Best · generation %1").arg(winner->report["generation"].toInt());
        }
    }
    int batchSize() const { return int(levels.size()) * perLevel; }
    bool fly(int capacity, std::stop_token stop = {}) {
        // Round-robin scheduling assigns a fresh independent draw to every level.
        const int index = int(total.done % levels.size());
        Flight f(c, rng);
        f.g = levels.at(index);
        Array path;
        if (capacity)
            path.append(f.pose());
        while (!f.result) {
            if (stop.stop_requested())
                return false;
            auto action = pilot.predict(normal.normalize(f.observe(c)));
            if (!std::isfinite(action[0]) || !std::isfinite(action[1]))
                throw std::runtime_error("Non-finite controller output.");
            f.step(c, action);
            if (capacity && (f.result || f.n % std::max(1, (c.steps + 199) / 200) == 0))
                path.append(f.pose());
        }
        require(std::isfinite(f.score), "Non-finite test score.");
        scores[index].add(f.result == 1, f.score);
        total.add(f.result == 1, f.score);
        if (total.done % batchSize() == 0) {
            auto point = total.data();
            point["batch"] = total.done / batchSize();
            chart.append(point);
            if (chart.size() > 300)
                chart.removeFirst();
        }
        if (capacity)
            recent.append(Object{{"id", total.done},
                                 {"gravity", f.g},
                                 {"result", f.result},
                                 {"score", f.score},
                                 {"path", path}});
        while (recent.size() > capacity)
            recent.removeFirst();
        return true;
    }
    Object report(double elapsed) const {
        auto out = total.data();
        Array rows;
        for (int i = 0; i < levels.size(); ++i) {
            auto row = scores[i].data();
            row["gravity"] = levels.at(i);
            rows.append(row);
        }
        out["levels"] = rows;
        out["seed"] = seed;
        out["source"] = source;
        out["batchSize"] = batchSize();
        out["fps"] = elapsed > 0 ? total.done / elapsed : 0.;
        return out;
    }
};

struct TestFrame {
    Object summary;
    Array recent, chart;
    bool finished = false;
    QString error;
};

// One mailbox per run. Overwriting an unread display frame cannot drop a scored flight.
class TestWorker {
    std::atomic<int> capacity;
    QMutex lock;
    TestFrame pending;
    std::jthread thread; // joins before the mailbox is destroyed
  public:
    TestWorker(Evaluation task, int count)
        : capacity(count), thread([this, run = std::move(task)](std::stop_token stop) mutable {
              QElapsedTimer timer;
              timer.start();
              qint64 last = 0;
              auto publish = [&](bool finished, QString error = {}) {
                  last = timer.elapsed();
                  TestFrame frame{run.report(timer.nsecsElapsed() * 1e-9), run.recent, run.chart, finished,
                                  error};
                  QMutexLocker guard(&lock);
                  pending = std::move(frame);
              };
              try {
                  while (!stop.stop_requested() && run.fly(capacity.load(), stop))
                      if (run.total.done == 1 || timer.elapsed() - last >= 100)
                          publish(false);
                  publish(true);
              } catch (const std::exception &e) {
                  publish(true, QString::fromUtf8(e.what()));
              }
          }) {}
    void view(int count) { capacity.store(count); }
    void stop() { thread.request_stop(); }
    TestFrame take() {
        QMutexLocker guard(&lock);
        return std::exchange(pending, TestFrame{});
    }
};
