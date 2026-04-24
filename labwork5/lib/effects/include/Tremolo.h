#pragma once

#include "Effect.h"

class Tremolo : public Effect {
public:
    Tremolo(float freq_, float dept_);

    void Process(std::vector<float>& samples, float sample_rate) override;

private:
    float freq_;
    float depth_;
};