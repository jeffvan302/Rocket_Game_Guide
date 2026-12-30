// Test-only DLL. The production application has no Python dependency.
#include "../src/trainer.h"
#include <numeric>
using Callback = int (*)(float *, int, Sample *, int, int *, int);
extern "C" __declspec(dllexport) double measure(int seed, int generations, Callback update, double *result) {
    try {
        Settings cfg(Object{{"seed", seed}, {"games", 32}});
        Session s(cfg);
        Trainer t{s};
        Trainer::Optimizer external;
        if (update)
            external = [&](Model &m, const Settings &c, std::vector<Sample> &data, Random &r) {
                int n = int(data.size());
                std::vector<int> indices(n), order;
                std::iota(indices.begin(), indices.end(), 0);
                for (int i = 0; i < c.epochs; i++) {
                    std::shuffle(indices.begin(), indices.end(), r);
                    order.insert(order.end(), indices.begin(), indices.end());
                }
                static_assert(sizeof(Sample) == 20 * sizeof(float));
                require(update(m.weights.data(), int(m.weights.size()), data.data(), n, order.data(),
                               c.epochs) == 0,
                        "Python optimizer");
            };
        QElapsedTimer time;
        time.start();
        for (int i = 0; i < generations; i++)
            t.generation(external);
        double seconds = time.nsecsElapsed() * 1e-9;
        result[0] = s.steps;
        result[1] = evaluate(s, "experiments/starts.csv");
        result[2] = s.best()->report["rate"].toDouble();
        result[3] = s.model.weights[0];
        return seconds;
    } catch (...) {
        return -1;
    }
}
