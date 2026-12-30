#pragma once
#include "model.h"
#include <deque>
struct Statistics {
    std::array<double, 13> sum{}, squares{};
    qint64 count = 0;
    void add(const Input &in) {
        count++;
        for (int i = 0; i < 13; i++) {
            sum[i] += in[i];
            squares[i] += double(in[i]) * in[i];
        }
    }
    Input normalize(Input in) const {
        if (!count)
            return in;
        for (int i = 0; i < 13; i++) {
            double mean = sum[i] / count;
            in[i] = float(
                std::clamp((in[i] - mean) / sqrt(std::max(1e-5, squares[i] / count - mean * mean)), -8., 8.));
        }
        return in;
    }
};
struct Winner {
    Statistics stats;
    Data weights;
    Object report;
    bool beats(double success, double score) const {
        double old = report["rate"].toDouble(-1);
        return success > old || (success == old && score > report["mean"].toDouble());
    }
};
struct Session {
    Settings c;
    Model model;
    Statistics stats;
    QMap<QString, Winner> winners;
    Array history;
    qint64 flights = 0, steps = 0;
    explicit Session(Settings settings) : c(settings), model(c) {}
    const Winner *best() const {
        auto it = winners.constFind(c.group());
        return it == winners.cend() ? nullptr : &it.value();
    }
    void configure(Settings next) {
        require(next.layers.size() == c.layers.size(), "Layer count changed. Start a new session.");
        for (size_t i = 0; i < c.layers.size(); ++i) {
            auto &a = c.layers[i];
            auto &b = next.layers[i];
            require(a.kind == b.kind && a.kernel == b.kernel && a.channels == b.channels,
                    "Layer layout changed. Start a new session.");
        }
        if (next.sigma != c.sigma)
            std::fill(model.weights.end() - 2, model.weights.end(), float(log(next.sigma)));
        model = ModelWithState(next);
        c = next;
    }
    Model ModelWithState(const Settings &next) const {
        Model updated(next);
        updated.weights = model.weights;
        updated.momentum = model.momentum;
        updated.variance = model.variance;
        updated.updates = model.updates;
        return updated;
    }
};
struct Episode {
    Flight flight;
    std::vector<Sample> trajectory;
    Array frames;
    Episode(const Settings &c, Random &rng, bool capture) : flight(c, rng) {
        if (capture)
            frames.append(flight.pose());
    }
    void finish(const Settings &c, std::vector<Sample> &all) {
        float future = 0, adv = 0;
        for (auto it = trajectory.rbegin(); it != trajectory.rend(); ++it) {
            adv = float(it->reward + c.gamma * future - it->value + c.gamma * c.lambda * adv);
            future = it->value;
            it->advantage = adv;
            it->target = future + adv;
        }
        all.insert(all.end(), trajectory.begin(), trajectory.end());
    }
};
struct Trainer {
    Session &s;
    int capacity = 0;
    Array recent;
    std::function<bool()> stop = []() { return false; };
    std::function<void()> publish = []() {};
    using Optimizer = std::function<void(Model &, const Settings &, std::vector<Sample> &, Random &)>;
    bool generation(const Optimizer &external = {}) {
        auto &c = s.c;
        auto &m = s.model;
        int gen = int(s.history.size()) + 1;
        // A separate deterministic stream per generation makes a saved boundary repeatable.
        Random rng(unsigned(c.seed) + unsigned(gen) * 100003u);
        std::normal_distribution<float> noise;
        int started = 0, done = 0, wins = 0;
        std::deque<Episode> active;
        std::vector<Sample> all;
        Statistics next = s.stats;
        bool stopping = false;
        double sum = 0, peak = -1e100;
        int ticks = 0;
        while (true) {
            if (ticks++ % 4 == 0)
                stopping |= stop();
            while (!stopping && started < c.games && active.size() < 8) {
                active.emplace_back(c, rng, capacity > 0);
                started++;
            }
            if (active.empty())
                break;
            for (auto it = active.begin(); it != active.end();) {
                auto &e = *it;
                auto &f = e.flight;
                Sample sample{};
                auto raw = f.observe(c);
                next.add(raw);
                sample.state = s.stats.normalize(raw);
                auto mean = m.predict(sample.state, &sample.value);
                for (int k = 0; k < 2; k++) {
                    float z = noise(rng), logStd = m.weights[m.weights.size() - 2 + k];
                    sample.action[k] = mean[k] + expf(logStd) * z;
                    sample.logp -= .5f * z * z + logStd + .9189385332f;
                }
                sample.reward = float(f.step(c, sample.action));
                e.trajectory.push_back(sample);
                if (capacity && (f.result || f.n % std::max(1, (c.steps + 199) / 200) == 0))
                    e.frames.append(f.pose());
                if (!f.result) {
                    ++it;
                    continue;
                }
                e.finish(c, all);
                ++done;
                wins += f.result == 1;
                sum += f.score;
                peak = std::max(peak, f.score);
                if (capacity) {
                    recent.append(Object{{"id", s.flights + done},
                                         {"gen", gen},
                                         {"path", e.frames},
                                         {"result", f.result},
                                         {"score", f.score},
                                         {"gravity", f.g}});
                    while (recent.size() > capacity)
                        recent.removeFirst();
                    publish();
                }
                it = active.erase(it);
            }
            if (started < c.games && active.size() < 8)
                stopping |= stop();
        }
        if (done == 0)
            return false;
        double rate = double(wins) / done;
        Object summary{{"generation", gen},
                       {"rate", rate},
                       {"mean", sum / done},
                       {"peak", peak},
                       {"games", done},
                       {"steps", qint64(all.size())},
                       {"partial", done < c.games},
                       {"policy", m.updates},
                       {"wins", wins}};
        auto group = c.group();
        auto b = s.best();
        if (done == c.games && (!b || b->beats(rate, sum / done))) {
            // Copy before Adam changes a single weight.
            s.winners[group] = Winner{s.stats, m.weights, summary};
        }
        if (external)
            external(m, c, all, rng);
        else
            m.optimize(c, all, rng);
        s.stats = next;
        s.steps += all.size();
        s.flights += done;
        s.history.append(summary);
        return true;
    }
};
// A test set fixes all initial conditions except gravity. No sampling noise or training updates.
inline QVector<Flight> testStarts(const Settings &c, const QString &path) {
    Random rng(99);
    QVector<Flight> starts;
    if (path.isEmpty()) {
        for (int i = 0; i < 64; ++i)
            starts.emplaceBack(c, rng);
        return starts;
    }
    QFile f(path);
    require(f.open(QFile::ReadOnly), "Cannot read flight starts");
    while (!f.atEnd()) {
        auto z = f.readLine(1024).trimmed().split(',');
        require(z.size() == 5 && starts.size() < 100000,
                "Expected five start fields and at most 100000 rows");
        Flight t(c, rng);
        auto read = [&](int i) {
            bool ok;
            double x = z.at(i).toDouble(&ok);
            require(ok && std::isfinite(x) && std::abs(x) < 1e8, "Invalid flight start value");
            return x;
        };
        t.x = read(0);
        t.y = read(1);
        t.u = read(2);
        t.v = read(3);
        t.a = read(4);
        starts.append(t);
    }
    require(!starts.isEmpty(), "Empty test set");
    return starts;
}

inline int landings(const Settings &c, const Model &model, const Statistics &norm,
                    const QVector<Flight> &starts, double gravity = 0) {
    int wins = 0;
    for (Flight t : starts) {
        if (gravity > 0)
            t.g = gravity;
        while (!t.result)
            t.step(c, model.predict(norm.normalize(t.observe(c))));
        wins += t.result == 1;
    }
    return wins;
}

inline int evaluate(const Session &s, QString path, bool best = false) {
    auto starts = testStarts(s.c, path);
    if (best && s.best()) {
        auto model = s.model;
        model.weights = s.best()->weights;
        return landings(s.c, model, s.best()->stats, starts);
    }
    return landings(s.c, s.model, s.stats, starts);
}

inline Array gravityReport(const Session &s, QString pool, QString path = {}) {
    // Keep the winner from the active training task, even at unseen test gravities.
    Settings test(Object{{"multi", true}, {"pool", pool}});
    require(test.gravities.size() <= 12, "Choose at most 12 test gravities.");
    const auto starts = testStarts(s.c, path);
    auto winner = s.best();
    auto best = s.model;
    if (winner)
        best.weights = winner->weights;
    Array rows;
    for (double g : test.gravities) {
        Object row{{"gravity", g},
                   {"flights", starts.size()},
                   {"current", landings(s.c, s.model, s.stats, starts, g)}};
        if (winner)
            row["best"] = landings(s.c, best, winner->stats, starts, g);
        rows.append(row);
    }
    return rows;
}
