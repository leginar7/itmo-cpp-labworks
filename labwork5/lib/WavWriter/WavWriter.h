#pragma once

#include <string>
#include <vector>

class WavWriter {
public:
    static void Write(
        const std::string& path,
        const std::vector<float>& samples,
        int sample_rate = 44100
    );
};