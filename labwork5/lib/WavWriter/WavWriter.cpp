#include "WavWriter.h"
#include <fstream>
#include <iostream>
#include <cstdint>
#include <algorithm>
#include <string>
#include <vector>

void WavWriter::Write(
    const std::string& path,
    const std::vector<float>& samples,
    int sample_rate
) {
    std::ofstream file(path, std::ios::binary);
    if (!file) return;

    constexpr int kBitsPerSymbol = 16;
    constexpr int kNumChannels = 1;

    int byte_rate = sample_rate * kNumChannels * kBitsPerSymbol / 8;
    int block_align = kNumChannels * kBitsPerSymbol / 8;
    int data_size = samples.size() * block_align;
    int chunk_size = 36 + data_size;

    file.write("RIFF", 4);
    file.write(reinterpret_cast<const char*>(&chunk_size), 4);
    file.write("WAVE", 4);

    file.write("fmt ", 4);
    int subchunk1_size = 16;
    short audio_format = 1;
    short channels = kNumChannels;
    short bits = kBitsPerSymbol;

    file.write(reinterpret_cast<const char*>(&subchunk1_size), 4);
    file.write(reinterpret_cast<const char*>(&audio_format), 2);
    file.write(reinterpret_cast<const char*>(&channels), 2);
    file.write(reinterpret_cast<const char*>(&sample_rate), 4);
    file.write(reinterpret_cast<const char*>(&byte_rate), 4);
    file.write(reinterpret_cast<const char*>(&block_align), 2);
    file.write(reinterpret_cast<const char*>(&bits), 2);

    file.write("data", 4);
    file.write(reinterpret_cast<const char*>(&data_size), 4);

    for (float s : samples) {
        s = std::clamp(s, -1.0f, 1.0f);
        int16_t pcm = static_cast<int16_t>(s * 32767);
        file.write(reinterpret_cast<const char*>(&pcm), sizeof(pcm));
    }

    file.close();
}