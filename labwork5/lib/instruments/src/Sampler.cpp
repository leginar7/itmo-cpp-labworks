#include "../include/Sampler.h"
#include "../../utility/Pitch.h"
#include "../../utility/NoteModel.h"
#include <fstream>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <string>

struct WAVHeader {
    char riff[4];
    uint32_t chunk_size;
    char wave[4];
    char fmt[4];
    uint32_t subchunk1_size;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    char data[4];
    uint32_t data_size;
};

std::vector<float> Sampler::LoadWav(const std::string& file_path) {
    std::vector<float> samples;
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open WAV file: " << file_path << std::endl;
        return samples;
    }

    WAVHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(WAVHeader));

    if (std::string(header.riff, 4) != "RIFF" ||
        std::string(header.wave, 4) != "WAVE" ||
        header.audio_format != 1 ||
        header.bits_per_sample != 16 ||
        header.num_channels != 1) {
        std::cerr << "Only 16-bit PCM mono WAV supported: " << file_path << std::endl;
        return samples;
    }

    int num_samples = header.data_size / 2;
    samples.resize(num_samples);

    for (int i = 0; i < num_samples; ++i) {
        int16_t sample = 0;
        file.read(reinterpret_cast<char*>(&sample), sizeof(int16_t));
        samples[i] = static_cast<float>(sample) / 32768.0f;
    }

    return samples;
}

void Sampler::SetSamplePath(const std::string& path) {
    sample_path_ = path;
    loaded_wav = LoadWav(path);
}

void Sampler::SetRoot(const Pitch& p) {
    root_ = p;
}

void Sampler::SetLoop(int start, int end) {
    loop_start_ = start;
    loop_end_ = end;
    has_loop_ = (loop_end_ > loop_start_);
}

float Sampler::GetSampleAt(float index) const {
    int i0 = static_cast<int>(index);
    int i1 = std::min(i0 + 1, static_cast<int>(loaded_wav.size() - 1));
    float frac = index - i0;
    return loaded_wav[i0] * (1.0f - frac) + loaded_wav[i1] * frac;
}

float Sampler::GenerateSample(const NoteEvents& note, float t) {
    float t_rel = t - note.start;
    if (t_rel < 0.0f || t_rel > note.duration)
        return 0.0f;

    float freq = PitchToFrequency(note);
    float root_freq = PitchToFrequency(root_);
    float resample_ratio = freq / root_freq;

    float sample_index = t_rel * 44100.0f * resample_ratio;

    if (has_loop_ && sample_index >= loop_start_) {
        float loop_len = loop_end_ - loop_start_;
        sample_index = loop_start_ + std::fmod(sample_index - loop_start_, loop_len);
    }

    if (sample_index < 0 || sample_index >= loaded_wav.size())
        return 0.0f;

    float sample = GetSampleAt(sample_index);

    float env = ComputeEnvelope(t_rel, note.duration);
    sample *= env;

    sample *= note.velocity / 100.0f;

    return std::clamp(sample, -1.0f, 1.0f);
}