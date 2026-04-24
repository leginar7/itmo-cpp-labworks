#pragma once

#include <vector>

class Effect {
public:
    virtual ~Effect() = default;
    virtual void Process(std::vector<float>& samples, float sample_rate) = 0;
};