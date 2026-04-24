#include "../include/Echo.h"
#include <algorithm>
#include <vector>
#include <cstddef>

Echo::Echo(float delay_, float decay_)
    : delay_(delay_), decay_(decay_) {}

void Echo::Process(std::vector<float>& samples, float sample_rate) {
    size_t delay_samples = static_cast<size_t>(delay_ * sample_rate);

    for (size_t i = delay_samples; i < samples.size(); ++i) {
        samples[i] = std::clamp(samples[i] + decay_ * samples[i - delay_samples], -1.0f, 1.0f);
    }
}