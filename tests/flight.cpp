#include "../src/flight.h"
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    Settings c;
    Random r(1);
    Flight f(c, r);
    f.x = f.u = f.v = f.a = 0;
    f.y = 50;
    f.step(c, {-1, 0});
    require(abs(f.y - 49.905) < 1e-8 && f.observe(c).size() == 13, "free fall");
    std::cout << "After 0.1 s from 50 m: " << f.y << " m\n";
    for (int outcome = 1; outcome <= 4; outcome++) {
        Flight t(c, r);
        t.x = t.a = t.u = t.v = 0;
        t.y = c.length / 2 + .01;
        if (outcome == 2)
            t.x = 20;
        if (outcome == 3) {
            t.x = 70;
            t.y = 20;
        }
        if (outcome == 4) {
            t.n = c.steps - 1;
            t.y = 20;
        }
        t.step(c, {-1, 0});
        require(t.result == outcome, "terminal result");
    }
    Settings multi(Object{{"multi", true}, {"pool", "6,9"}});
    for (int i = 0; i < 100; i++) {
        Flight test(multi, r);
        require(test.g == 6 || test.g == 9, "pool");
    }
    for (auto bad : {Object{{"low", 140}}, Object{{"multi", true}, {"pool", "1,-3"}}, Object{{"pad", 120}}}) {
        try {
            Settings test(bad);
            return 1;
        } catch (std::runtime_error &) {
        }
    }
    QFile trace(QCoreApplication::applicationDirPath() + "/traces.txt");
    require(trace.open(QFile::ReadOnly), "Cannot find traces.txt");
    int last = 0, finished = 0;
    while (!trace.atEnd()) {
        const auto row = trace.readLine().simplified().split(' ');
        require(row.size() == 24, "Trace width");
        int kind = row[0].toInt();
        if (kind != last) {
            last = kind;
            c.steps = kind == 4 ? 8 : 500;
            f = Flight(c, r);
            f.x = row[1].toDouble();
            f.y = row[2].toDouble();
            f.u = row[3].toDouble();
            f.v = row[4].toDouble();
            f.a = row[5].toDouble();
        }
        double reward = f.step(c, {row[6].toFloat(), row[7].toFloat()});
        require(abs(f.x - row[8].toDouble()) < 1e-5 && abs(f.y - row[9].toDouble()) < 1e-5, "Trace position");
        require(abs(reward - row[10].toDouble()) < 1e-4, "Trace score");
        auto obs = f.observe(c);
        for (int i = 0; i < 13; i++)
            require(abs(obs[i] - row[11 + i].toDouble()) < 1e-5, "Trace observation");
        if (f.result) {
            require(kind == f.result, "Wrong terminal state");
            finished++;
        }
    }
    require(finished == 4, "Missing outcomes");
    std::cout << "Flight checks passed\n";
}
