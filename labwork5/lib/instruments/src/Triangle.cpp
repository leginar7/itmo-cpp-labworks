#include <cmath>
#include <algorithm>
#include "../include/Triangle.h"
#include "../../utility/Pitch.h"
#include "../../utility/NoteModel.h"

float Triangle::GenerateSample(const NoteEvents& note, float t) {
    float t_rel = t - note.start;
    if (t_rel < 0.0f || t_rel > note.duration)
        return 0.0f;

    float freq = PitchToFrequency(note);

    float phase = std::fmod(freq * t_rel, 1.0f);   // [0,1)
    float sample = 4.0f * std::abs(phase - 0.5f) - 1.0f;

    sample *= ComputeEnvelope(t_rel, note.duration);
    sample *= note.velocity / 100.0f;

    return std::clamp(sample, -1.0f, 1.0f);
}
