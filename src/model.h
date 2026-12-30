#pragma once
#include "flight.h"

using Data = std::vector<float>;
struct Sample {
    Input state;
    Action action;
    float value, logp, reward, advantage = 0, target = 0;
};
struct Layer {
    int start, inputs, outputs;
    QString activation;
};
using Layers = std::vector<Layer>;
struct Model {
    Layers actor, critic;
    Data weights, momentum, variance;
    int updates = 0;
    explicit Model(const Settings &);
    Action predict(const Input &x, float *value = nullptr) const;
    void optimize(const Settings &, std::vector<Sample> &, Random &);
    Object network() const;
};
void cpuInit();
Object kernelTest();
