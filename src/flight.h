#pragma once
#include "settings.h"
#include <numbers>
using Input = std::array<float, 13>;
using Action = std::array<float, 2>;
using Random = std::mt19937;
constexpr double pi = std::numbers::pi;
inline const QStringList outcomes{"Flying", "Landed", "Crash", "Offscreen", "Timeout"};
struct Flight {
    double x = 0, y = 0, u = 0, v = 0, a = 0, w = 0, f = 0, g = 0, throttle = 0, turn = 0, score = 0;
    int n = 0, result = 0;

    Flight(const Settings &c, Random &rng) : f(c.fuel) {
        auto draw = [&](double l, double r) { return std::uniform_real_distribution<double>(l, r)(rng); };
        g = c.gravities[rng() % c.gravities.size()];
        double side = rng() % 2 ? 1 : -1;
        x = side * c.extent * (.6 + .4 * pow(draw(0, 1), .35));
        if (draw(0, 1) < .2)
            x *= draw(.15, .55);
        y = draw(c.low, c.high);
        u = -side * .7 * draw(std::min(.5, c.sx), c.sx) + .3 * draw(-c.sx, c.sx);
        v = -draw(std::min(.4, c.sy), c.sy);
        a = (draw(-c.tilt, c.tilt) - (abs(x) > 20 ? side * draw(0, 12) : 0)) * pi / 180;
    }
    double maxSpeed(const Settings &c) const { return std::max({10., .9 * c.thrust, 2.5 * g}); }
    double maxSpin(const Settings &c) const { return std::max(1.5, 7 * c.turn * c.dt); }
    Input observe(const Settings &c) const {
        if (result == 1) {
            Flight resting = *this;
            resting.result = 0;
            resting.u = resting.v = resting.w = 0;
            return resting.observe(c);
        }
        double bearing = atan2(-x, std::max(y, 1e-6)), s = maxSpeed(c);
        return {float(y / c.height),
                float(2 * x / c.width),
                float(bearing / pi),
                float(sin(bearing)),
                float(cos(bearing)),
                float(f / std::max(1., c.fuel)),
                float(n) / c.steps,
                float(v / s),
                float(u / s),
                float(a / pi),
                float(hypot(u, v) / s),
                float(w / maxSpin(c)),
                float(hypot(x, y) / hypot(c.width, c.height))};
    }
    Array pose() const { return {x, y, a, throttle, turn, n, u, v, f}; }
    double step(const Settings &c, Action command) {
        double old = hypot(x, y), dt = c.dt;
        throttle = std::clamp(.5 + .5 * command[0], 0., 1.);
        turn = std::clamp(double(command[1]), -1., 1.);
        if (c.burn > 0)
            throttle = std::min(throttle, f / (c.burn * dt));
        f = std::max(0., f - throttle * c.burn * dt);
        w = (w + turn * c.turn * dt) * c.damping;
        a = std::remainder(a + w * dt, 2 * pi);
        u += dt * (c.thrust * throttle * sin(a) + c.wind * sin(.035 * n + .07 * x) - c.drag * u);
        v += dt * (c.thrust * throttle * cos(a) - g - c.drag * v);
        x += u * dt;
        y += v * dt;
        ++n;

        double far = hypot(c.width, c.height), d = hypot(x, y), rx = std::min(2., abs(x) * 2 / c.width);
        double ry = std::min(2., abs(y) / c.height), rSpeed = std::min(2., hypot(u, v) / maxSpeed(c));
        double tilt = 1 - abs(a) / pi, spin = std::min(2., abs(w) / maxSpin(c)),
               fuel = f / std::max(1., c.fuel);
        double reward =
            c.alive - c.stepCost + c.progress * (old - d) / far +
            .08 * c.close * (1 - std::min(2., d / far)) + .07 * c.center * (1 - rx) + .02 * c.reserve * fuel +
            .05 * c.upright * tilt - .12 * c.px * rx - .10 * c.py * ry -
            .08 * n / c.steps * (c.tx * rx + c.ty * ry) -
            .05 * (c.spinCost * abs(turn) + c.power * throttle + c.speed * rSpeed + c.rotation * spin);
        if (y <= c.length / 2) {
            y = c.length / 2;
            bool safe = abs(x) <= c.pad / 2 && abs(a) * 180 / pi <= c.angle && abs(u) <= c.vx &&
                        abs(v) <= c.vy && spin <= 1;
            result = safe ? 1 : 2;
            reward +=
                safe ? c.land + 10 * c.reserve * fuel + c.upright * tilt + 15 * (1 - std::min(1., rSpeed))
                     : -c.crash;
        } else if (abs(x) > .65 * c.width || y > 1.08 * c.height) {
            result = 3;
            reward -= c.lost;
        } else if (n >= c.steps) {
            result = 4;
            reward -= c.timeout;
        }
        score += reward;
        return reward;
    }
};
