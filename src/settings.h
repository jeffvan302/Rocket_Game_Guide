#pragma once
#include <QtCore>
#include <stdexcept>
#include <cmath>
#include <array>
#include <random>

inline void require(bool condition, QString why) {
    if (!condition)
        throw std::runtime_error(why.toStdString());
}
using Object = QJsonObject;
using Array = QJsonArray;
inline const QStringList functions{"relu", "tanh", "elu", "leaky_relu", "selu", "identity"};
#define FIELDS                                                                                               \
    FIELD(int, generations, 150, 1, 100000, "Training", "Generations")                                       \
    FIELD(int, games, 24, 1, 2048, "Training", "Flights per generation")                                     \
    FIELD(int, seed, 7, 0, 999999999, "Training", "Random seed")                                             \
    FIELD(double, lr, 0.0003, 0.0000001, 0.1, "Training", "Learning rate")                                   \
    FIELD(double, gamma, 0.995, 0, 1, "Training", "Discount")                                                \
    FIELD(double, lambda, 0.97, 0, 1, "Training", "GAE lambda")                                              \
    FIELD(double, clip, 0.2, 0.001, 1, "Training", "PPO clip")                                               \
    FIELD(double, entropy, 0.005, 0, 5, "Training", "Entropy weight")                                        \
    FIELD(double, value, 0.7, 0, 10, "Training", "Value weight")                                             \
    FIELD(int, epochs, 8, 1, 100, "Training", "PPO epochs")                                                  \
    FIELD(int, batch, 256, 1, 65536, "Training", "Minibatch size")                                           \
    FIELD(double, grad, 0.7, 0.001, 100, "Training", "Gradient limit")                                       \
    FIELD(double, sigma, 0.45, 0.001, 5, "Training", "Action deviation")                                     \
    FIELD(double, width, 100, 5, 10000, "Physics", "World width")                                            \
    FIELD(double, height, 140, 5, 10000, "Physics", "World height")                                          \
    FIELD(double, dt, 0.1, 0.001, 1, "Physics", "Step seconds")                                              \
    FIELD(double, gravity, 9.5, 0.01, 200, "Physics", "Gravity")                                             \
    FIELD(double, thrust, 19, 0.01, 500, "Physics", "Thrust")                                                \
    FIELD(double, drag, 0.03, 0, 1, "Physics", "Drag")                                                       \
    FIELD(double, wind, 0, -100, 100, "Physics", "Wind")                                                     \
    FIELD(double, fuel, 100, 0.01, 100000, "Physics", "Fuel capacity")                                       \
    FIELD(double, burn, 1.15, 0, 100, "Physics", "Fuel burn")                                                \
    FIELD(double, turn, 4, 0.001, 100, "Physics", "Angular acceleration")                                    \
    FIELD(double, damping, 0.92, 0, 1, "Physics", "Angular damping")                                         \
    FIELD(double, length, 8, 0.1, 100, "Physics", "Rocket height")                                           \
    FIELD(double, beam, 2.8, 0.1, 100, "Physics", "Rocket width")                                            \
    FIELD(double, pad, 16, 0.01, 5000, "Physics", "Pad width")                                               \
    FIELD(double, angle, 12, 0.1, 180, "Physics", "Landing angle °")                                         \
    FIELD(double, vx, 3, 0.01, 500, "Physics", "Touchdown speed X")                                          \
    FIELD(double, vy, 4, 0.01, 500, "Physics", "Touchdown speed Y")                                          \
    FIELD(int, steps, 500, 1, 10000, "Physics", "Max steps")                                                 \
    FIELD(double, extent, 44, 0, 5000, "Physics", "Spawn ±X")                                                \
    FIELD(double, low, 78, 0, 10000, "Physics", "Spawn min height")                                          \
    FIELD(double, high, 130, 0, 10000, "Physics", "Spawn max height")                                        \
    FIELD(double, tilt, 38, 0, 180, "Physics", "Spawn tilt °")                                               \
    FIELD(double, sx, 3, 0, 500, "Physics", "Initial speed X")                                               \
    FIELD(double, sy, 2.5, 0, 500, "Physics", "Initial speed Y")                                             \
    FIELD(double, land, 220, 0, 100000, "Rewards", "Landing bonus")                                          \
    FIELD(double, close, 4, 0, 100000, "Rewards", "Pad proximity")                                           \
    FIELD(double, progress, 80, 0, 100000, "Rewards", "Progress")                                            \
    FIELD(double, alive, 0.15, 0, 100000, "Rewards", "Survival")                                             \
    FIELD(double, center, 4, 0, 100000, "Rewards", "Center")                                                 \
    FIELD(double, reserve, 2, 0, 100000, "Rewards", "Fuel reserve")                                          \
    FIELD(double, upright, 3, 0, 100000, "Rewards", "Upright")                                               \
    FIELD(double, px, 1.5, 0, 100000, "Rewards", "Horizontal penalty")                                       \
    FIELD(double, py, 0.8, 0, 100000, "Rewards", "Altitude penalty")                                         \
    FIELD(double, tx, 0.6, 0, 100000, "Rewards", "Late X penalty")                                           \
    FIELD(double, ty, 0.4, 0, 100000, "Rewards", "Late Y penalty")                                           \
    FIELD(double, crash, 90, 0, 100000, "Rewards", "Crash penalty")                                          \
    FIELD(double, lost, 120, 0, 100000, "Rewards", "Offscreen penalty")                                      \
    FIELD(double, timeout, 60, 0, 100000, "Rewards", "Timeout penalty")                                      \
    FIELD(double, spinCost, 0, 0, 100000, "Rewards", "Turn penalty")                                         \
    FIELD(double, power, 0, 0, 100000, "Rewards", "Throttle penalty")                                        \
    FIELD(double, stepCost, 0.08, 0, 100000, "Rewards", "Step cost")                                         \
    FIELD(double, speed, 1.2, 0, 100000, "Rewards", "Velocity penalty")                                      \
    FIELD(double, rotation, 0.8, 0, 100000, "Rewards", "Spin penalty")

// Flattened channel-major layout. Dense rows consume the entire previous row.
struct Layer {
    QString kind, activation;
    int inputs, outputs, length, kernel, channels, start = 0;
    bool pool() const { return kind == "max" || kind == "avg"; }
    int span() const { return inputs / length; }
    int positions() const { return outputs / channels; }
    int fan() const { return kernel * span(); }
    int parameters() const { return pool() ? 0 : channels * (fan() + 1); }
    static Layer dense(int in, int out, QString activation) {
        return {"dense", activation, in, out, in, in, out};
    }
};
using Layers = std::vector<Layer>;

struct Settings {
#define FIELD(type, name, d, lo, hi, group, label) type name = d;
    FIELDS
#undef FIELD
    QString architecture = "8:relu,40:relu,8:relu", output = "tanh", pool = "6.8, 8, 9.5";
    bool multi = false;
    QVector<double> gravities;
    Layers layers;
    QStringList warnings;
    int hiddenParameters = 0;

    Object design() const {
        Array rows;
        int last = 13;
        for (auto &l : layers) {
            rows.append(Object{{"kind", l.kind},
                               {"units", l.channels},
                               {"kernel", l.kernel},
                               {"activation", l.activation},
                               {"positions", l.positions()},
                               {"parameters", l.parameters()}});
            last = l.outputs;
        }
        return {{"rows", rows}, {"parameters", hiddenParameters + 2 * (last + 1)}, {"output", output}};
    }

    static Array schema() {
        Array list;
#define FIELD(type, name, d, lo, hi, group, label)                                                           \
    list.append(Object{                                                                                      \
        {"key", #name}, {"title", label}, {"section", group}, {"min", lo}, {"max", hi}, {"default", d}});
        FIELDS
#undef FIELD
        return list;
    }
    Object json() const {
        Object o{{"architecture", architecture}, {"output", output}, {"pool", pool}, {"multi", multi}};
#define FIELD(type, name, d, lo, hi, group, label) o[#name] = name;
        FIELDS
#undef FIELD
        return o;
    }
    // Whitespace and decimal spelling do not change the training task.
    // Preserve order and duplicates because these affect seeded sampling.
    static QString taskKey(Object task) {
        if (task["multi"].toBool()) {
            QStringList levels;
            for (const auto &token : task["pool"].toString().split(',')) {
                bool valid;
                double g = token.toDouble(&valid);
                require(valid && g >= .01 && g <= 200, "Invalid gravity list");
                levels << QString::number(g, 'g', QLocale::FloatingPointShortest);
            }
            task["pool"] = levels.join(", ");
        }
        return QString::fromUtf8(QJsonDocument(task).toJson(QJsonDocument::Compact));
    }
    QString group() const {
        Object o = json();
        for (QJsonValue v : schema())
            if (v["section"].toString() == "Training")
                o.remove(v["key"].toString());
        if (!multi)
            o.remove("pool");
        else
            o.remove("gravity");
        return taskKey(o);
    }
    explicit Settings(Object o = {}) {
#define FIELD(type, name, d, lo, hi, group, label)                                                           \
    if (o.contains(#name)) {                                                                                 \
        bool ok;                                                                                             \
        double x = o[#name].toVariant().toDouble(&ok);                                                       \
        require(ok && x >= lo && x <= hi && (std::is_same_v<type, double> || std::floor(x) == x),            \
                QString(label " must be between %1 and %2").arg(lo).arg(hi));                                \
        name = type(x);                                                                                      \
    }
        FIELDS
#undef FIELD
        for (auto k : o.keys())
            require(json().contains(k), "Unknown setting: " + k);
        require(!o.contains("multi") || o["multi"].isBool(), "multi must be a boolean");
        multi = o["multi"].toBool();
        pool = o["pool"].toString(pool);
        if (multi) {
            for (QString s : pool.split(',')) {
                auto g = s.toDouble();
                require(g >= .01 && g <= 200, "Invalid gravity list");
                gravities << g;
            }
        } else
            gravities << gravity;
        for (double g : gravities)
            if (g >= thrust) {
                warnings << "Thrust cannot overcome all gravity settings.";
                break;
            }
        require(low <= high && low > length / 2 && high <= height,
                "Spawn heights must be ordered and inside the world");
        require(extent <= width * .65 && pad < width && beam < width,
                "Check spawn extent, pad and rocket widths");
        require(games * steps <= 2000000, "Reduce flights or max steps (2 million step limit)");
        output = o["output"].toString(output);
        architecture = o["architecture"].toString(architecture).toLower().remove(' ');
        require(functions.contains(output), "Unsupported output activation");
        int length = 13, channels = 1;
        bool flattened = false;
        for (QString s : architecture.split(',', Qt::SkipEmptyParts)) {
            require(layers.size() < 8, "Use at most 8 hidden layers.");
            auto parts = s.split(':');
            QString kind = parts.first();
            int last = length * channels;
            if (kind == "conv" || kind == "max" || kind == "avg") {
                require(!flattened, "Move convolution and pooling above all dense layers.");
                bool conv = kind == "conv";
                require(parts.size() == (conv ? 4 : 2), "Use conv:4:3:relu, max:2 or avg:2.");
                int kernel = parts[conv ? 2 : 1].toInt();
                int out = conv ? parts[1].toInt() : channels;
                require(conv || length > 1, "Pooling needs at least two positions per channel.");
                require(kernel >= (conv ? 1 : 2) && kernel <= length,
                        QString("Layer %1 needs a window of %2 to %3.")
                            .arg(layers.size() + 1)
                            .arg(conv ? 1 : 2)
                            .arg(length));
                int next = conv ? length - kernel + 1 : length / kernel;
                require(out > 0 && out <= 512 / next,
                        QString("Use 1 to %1 filters for this window.").arg(512 / next));
                layers.push_back(
                    {kind, conv ? parts.last() : "identity", last, next * out, length, kernel, out});
                channels = out;
                length = next;
            } else {
                int size = parts[0].toInt();
                require(parts.size() == 2 && size > 0 && size <= 512,
                        "Dense layers need 1–512 nodes, e.g. 8:relu.");
                layers.push_back(Layer::dense(last, size, parts.last()));
                flattened = true;
                length = size;
                channels = 1;
            }
            auto &l = layers.back();
            require(functions.contains(l.activation), "Unknown activation function.");
            hiddenParameters += l.parameters();
            require(hiddenParameters <= 150000 && batch * l.outputs <= 4000000,
                    "Network or minibatch too large.");
        }
        if (games < 4)
            warnings << "Very few flights per update.";
    }
};
#undef FIELDS
