#pragma once

#include "Effect.h"

class Echo : public Effect {
public:
    Echo(float delay_, float decay_);

    void Process(std::vector<float>& samples, float sample_rate) override;

private:
    float delay_;
    float decay_;
};