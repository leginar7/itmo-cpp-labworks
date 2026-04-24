#pragma once

#include "../instruments/include/Instrument.h"
#include "../parser/parser.h"
#include "../effects/include/Effect.h"

class AudioEngine {
public:
    explicit AudioEngine(int sample_rate_ = 44100);

    std::vector<float> Render(const Composition& composition);

private:
    int sample_rate_;

    void ExpandPattern(
        const Composition& composition,
        const Pattern& pattern,
        float pattern_start_sec,
        std::vector<NoteEvents>& out_notes
    );

    float ComputeTrackDuration(const std::vector<NoteEvents>& notes);
};