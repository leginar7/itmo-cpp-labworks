#pragma once

#include "Effect.h"

class Gain : public Effect {
public:
    explicit Gain(float gain);

    void Process(std::vector<float>& samples, float sample_rate) override;

private:
    float gain_;
};