#include "Tremolo.h"
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstddef>

Tremolo::Tremolo(float freq_, float depth_)
    : freq_(freq_), depth_(depth_) {}

void Tremolo::Process(std::vector<float>& samples, float sample_rate) {
    for (size_t i = 0; i < samples.size(); ++i) {
        float t = static_cast<float>(i) / sample_rate;
        float mod = 1.0f - depth_ + depth_ * std::sin(2.0f * 3.1415926535f * freq_ * t);
        samples[i] = std::clamp(samples[i] * mod, -1.0f, 1.0f);
    }
}