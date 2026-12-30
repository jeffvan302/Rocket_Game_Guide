#include <ATen/ATen.h>
#include <ATen/Parallel.h>
#include <ATen/core/grad_mode.h>
#include <torch/csrc/autograd/autograd.h>
#include "model.h"
#include <numeric>
using T = at::Tensor;

void cpuInit() {
    at::set_num_threads(1);
    at::set_num_interop_threads(1);
}

Model::Model(const Settings &c) {
    Random rng(c.seed);
    auto build = [&](Layers &net, int outputs) {
        net = c.layers;
        int last = net.empty() ? 13 : net.back().outputs;
        net.push_back(Layer::dense(last, outputs, outputs == 2 ? c.output : "identity"));
        for (auto &l : net) {
            l.start = int(weights.size());
            if (l.pool())
                continue;
            float scale = (&l == &net.back() ? .1f : 1.f) * sqrtf(3.f / l.fan());
            for (int j = 0; j < l.fan() * l.channels; j++)
                weights.push_back(std::uniform_real_distribution<float>(-scale, scale)(rng));
            weights.resize(weights.size() + l.channels, 0);
        }
    };
    build(actor, 2);
    build(critic, 1);
    weights.insert(weights.end(), 2, float(log(c.sigma)));
    momentum.resize(weights.size());
    variance.resize(weights.size());
}

Object Model::network() const {
    Array sizes{13}, links;
    for (auto &layer : actor) {
        sizes.append(layer.outputs);
        Array w;
        for (int i = 0; i < layer.parameters() - layer.channels; i++)
            w.append(weights[layer.start + i]);
        links.append(w);
    }
    return {{"sizes", sizes}, {"links", links}};
}

// Avoid dispatching a tensor operation for each tiny layer of a single flight.
Action Model::predict(const Input &x, float *value) const {
    float left[512], right[512];
    auto run = [&](const Layers &net) {
        float *src = left, *dst = right;
        std::copy(x.begin(), x.end(), src);
        for (const Layer &l : net) {
            const float *w = weights.data() + l.start;
            if (l.pool()) {
                for (int j = 0; j < l.outputs; ++j) {
                    auto first = src + (j / l.positions()) * l.length + (j % l.positions()) * l.kernel;
                    dst[j] = l.kind == "max" ? *std::max_element(first, first + l.kernel)
                                             : std::accumulate(first, first + l.kernel, 0.f) / l.kernel;
                }
                std::swap(src, dst);
                continue;
            }
            int act = functions.indexOf(l.activation);
            bool dense = l.kind == "dense";
            for (int j = 0; j < l.outputs; j++) {
                int channel = dense ? j : j / l.positions();
                float y = w[l.fan() * l.channels + channel];
                if (dense) {
                    for (int i = 0; i < l.inputs; i++)
                        y += src[i] * w[j * l.inputs + i];
                } else {
                    auto filter = w + channel * l.fan();
                    for (int i = 0; i < l.span(); ++i)
                        for (int k = 0; k < l.kernel; ++k)
                            y += src[i * l.length + j % l.positions() + k] * filter[i * l.kernel + k];
                }
                switch (act) {
                case 0:
                    y = std::max(0.f, y);
                    break;
                case 1:
                    y = tanhf(y);
                    break;
                case 2:
                    if (y < 0)
                        y = expm1f(y);
                    break;
                case 3:
                    if (y < 0)
                        y *= .01f;
                    break;
                case 4:
                    y = 1.050701f * (y >= 0 ? y : 1.6732632f * expm1f(y));
                    break;
                }
                dst[j] = y;
            }
            std::swap(src, dst);
        }
        return src;
    };
    if (value)
        *value = run(critic)[0];
    auto y = run(actor);
    return {y[0], y[1]};
}
static T forward(T x, T p, const Layers &layers) {
    for (const auto &l : layers) {
        if (l.pool()) {
            auto windows = x.reshape({x.size(0), l.span(), l.length}).unfold(2, l.kernel, l.kernel);
            x = (l.kind == "max" ? std::get<0>(windows.max(-1)) : windows.mean(-1)).flatten(1);
            continue;
        }
        int n = l.fan() * l.channels;
        auto w = p.narrow(0, l.start, n);
        auto bias = p.narrow(0, l.start + n, l.channels);
        if (l.kind == "dense")
            x = at::linear(x, w.view({l.outputs, l.inputs}), bias);
        else
            x = at::conv1d(x.reshape({x.size(0), l.span(), l.length}),
                           w.view({l.channels, l.span(), l.kernel}), bias)
                    .flatten(1);
        switch (functions.indexOf(l.activation)) {
        case 0:
            x = x.relu();
            break;
        case 1:
            x = x.tanh();
            break;
        case 2:
            x = at::elu(x);
            break;
        case 3:
            x = at::leaky_relu(x);
            break;
        case 4:
            x = at::selu(x);
            break;
        }
    }
    return x;
}

void Model::optimize(const Settings &c, std::vector<Sample> &samples, Random &rng) {
    const int n = int(samples.size());
    if (!n)
        return;
    double sum = 0, sq = 0;
    for (auto &s : samples) {
        sum += s.advantage;
        sq += double(s.advantage) * s.advantage;
    }
    double avg = sum / n, den = sqrt(std::max(0., sq / n - avg * avg) + 1e-8);
    for (auto &s : samples)
        s.advantage = float((s.advantage - avg) / den);

    auto view = [](Data &d) { return at::from_blob(d.data(), {int64_t(d.size())}, at::kFloat); };
    auto p = view(weights).set_requires_grad(true), m = view(momentum), v = view(variance);
    constexpr int stride = 20;
    for (int epoch = 0; epoch < c.epochs; epoch++) {
        std::shuffle(samples.begin(), samples.end(), rng);
        for (int start = 0; start < n; start += c.batch) {
            int count = std::min(c.batch, n - start);
            static_assert(sizeof(Sample) == stride * sizeof(float));
            auto b = at::from_blob(&samples[start], {count, stride}, at::kFloat);
            auto x = b.slice(1, 0, 13), actions = b.slice(1, 13, 15);
            auto mean = forward(x, p, actor);
            auto values = forward(x, p, critic).squeeze(1);
            auto logs = p.slice(0, -2);
            auto z = (actions - mean) / logs.exp();
            auto logp = (-.5 * z.square() - logs - .9189385332).sum(1);
            auto ratio = (logp - b.select(1, 16)).clamp(-20, 20).exp();
            auto adv = b.select(1, 18);
            auto gain = at::minimum(ratio * adv, ratio.clamp(1 - c.clip, 1 + c.clip) * adv).mean();
            auto loss = -gain + c.value * (values - b.select(1, 19)).square().mean() - c.entropy * logs.sum();
            auto grad = torch::autograd::grad({loss}, {p})[0];
            at::NoGradGuard guard;
            double norm = grad.norm().item<double>();
            require(std::isfinite(norm), "Non-finite gradient. Reduce the learning rate or rewards.");
            if (norm > c.grad)
                grad.mul_(c.grad / (norm + 1e-9));
            // Adam, with both moments persisted for an exact restart.
            ++updates;
            m.mul_(.9).add_(grad, .1);
            v.mul_(.999).addcmul_(grad, grad, .001);
            p.addcdiv_(m, (v / (1 - pow(.999, updates))).sqrt_().add_(1e-8), -c.lr / (1 - pow(.9, updates)));
            p.slice(0, -2).clamp_(-7, 1.61);
        }
    }
}
Object kernelTest() {
    for (QString spec :
         {"8:relu,40:relu,8:relu", "conv:4:3:elu,max:2,conv:3:2:leaky_relu,avg:2,6:selu", "avg:3", ""}) {
        Model m(Settings(Object{{"architecture", spec}}));
        Input x{};
        for (int i = 0; i < 13; ++i)
            x[i] = float(sin(1.7 * i));
        float value;
        auto a = m.predict(x, &value);
        auto p = at::from_blob(m.weights.data(), {int64_t(m.weights.size())}, at::kFloat);
        auto states = at::from_blob(x.data(), {1, 13}, at::kFloat).repeat({3, 1});
        auto y = forward(states, p, m.actor);
        for (int k = 0; k < 2; k++)
            require(abs(y[2][k].item<float>() - a[k]) < 1e-5, "Inference mismatch");
        require(abs(forward(states, p, m.critic)[1][0].item<float>() - value) < 1e-5, "Critic mismatch");
    }
    auto b = at::ones({13, 2}).set_requires_grad(true);
    auto loss = at::matmul(at::ones({10, 13}), b).square().mean();
    loss.backward();
    float g = b.grad().mean().item<float>();
    require(abs(g - 13) < .00001, "Gradient mismatch");
    return {{"loss", loss.item<float>()}, {"gradient", g}, {"updated", 1 - .001 * g}};
}
