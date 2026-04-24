#include "AudioEngine.h"
#include "../parser/parser.h"
#include "../utility/NoteModel.h"
#include "../utility/Pattern.h"
#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#include <cmath>

AudioEngine::AudioEngine(int sample_rate_)
    : sample_rate_(sample_rate_) {}

std::vector<float> AudioEngine::Render(const Composition& composition) {
    std::vector<NoteEvents> notes;
    
    auto main_it = composition.patterns.find("main");
    if (main_it == composition.patterns.end()) {
        std::cerr << "Error: no main pattern found!\n";
        return {};
    }

    ExpandPattern(composition, main_it->second, 0.0f, notes);

    float duration = ComputeTrackDuration(notes);
    int total_samples = static_cast<int>(duration * sample_rate_);
    std::cout << "Total notes: " << notes.size() << ", total_samples: " << total_samples << "\n";

    std::vector<float> buffer(total_samples, 0.0f);

    for (const auto& note : notes) {
        int start_sample = static_cast<int>(note.start * sample_rate_);
        int end_sample = static_cast<int>((note.start + note.duration) * sample_rate_);
        end_sample = std::min(end_sample, total_samples);

        if (end_sample <= start_sample) continue;

        bool has_nonzero = false;

        for (int i = start_sample; i < end_sample; ++i) {
            float t = static_cast<float>(i) / sample_rate_;
            float sample = note.instrument->GenerateSample(note, t);
            buffer[i] += sample;
            if (sample != 0.0f) has_nonzero = true;
        }
    }
    float max_amp = 0.0f;
    for (float v : buffer)
        max_amp = std::max(max_amp, std::abs(v));

    if (max_amp > 0.0f) {
        float norm_factor = 0.9f / max_amp;
        for (auto& v : buffer)
            v *= norm_factor;
    } else {
        std::cerr << "Warning: final buffer has zero amplitude.\n";
    }

    return buffer;
}

void AudioEngine::ExpandPattern(
    const Composition& composition,
    const Pattern& pattern,
    float pattern_start_sec,
    std::vector<NoteEvents>& out_notes)
{
    float beat_duration = 60.0f / composition.bpm;
    float unit_duration = beat_duration / pattern.resolution;

    for (const auto& event : pattern.events) {
        float event_time = pattern_start_sec + event.start * unit_duration;

        if (event.type == kNoteCall) {
            NoteEvents note = event.note;
            note.start = event_time;
            note.duration = note.duration * unit_duration;
            if (note.duration <= 0.0f || !note.instrument) continue;
            out_notes.push_back(note);
        }
        else if (event.type == kPatternCall) {
            std::string called_name = event.pattern_name.substr(1);
            auto it = composition.patterns.find(called_name);

            if (it == composition.patterns.end()) continue;

            ExpandPattern(composition, it->second, event_time, out_notes);
        }
        else {
            std::cerr << "Warning: unknown event type at time " << event_time << "\n";
        }
    }
}

float AudioEngine::ComputeTrackDuration(const std::vector<NoteEvents>& notes) {
    float max_time = 0.0f;

    for (const auto& note : notes) {
        if (note.duration <= 0.0f) continue;
        float end = note.start + note.duration;
        if (end > max_time)
            max_time = end;
    }

    return max_time;
}