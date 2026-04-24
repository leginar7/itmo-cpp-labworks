#include "../include/Gain.h"
#include <algorithm>
#include <vector>

Gain::Gain(float gain)
    : gain_(gain_) {}

void Gain::Process(std::vector<float>& samples, float) {
    for (auto& s : samples) {
        s = std::clamp(s * gain_, -1.0f, 1.0f);
    }
}