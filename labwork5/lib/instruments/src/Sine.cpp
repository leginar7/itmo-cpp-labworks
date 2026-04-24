#include <cmath>
#include "Sine.h"
#include "../../utility/Pitch.h"
#include "../../utility/NoteModel.h"

float Sine::GenerateSample(const NoteEvents& note, float t) {
    float t_rel = t - note.start;
    if (t_rel < 0.0f || t_rel > note.duration)
        return 0.0f;

    float freq = PitchToFrequency(note);
    float sample = std::sin(2.0f * 3.1415926535f * freq * t_rel);

    return sample * ComputeEnvelope(t_rel, note.duration)
                   * (note.velocity / 100.0f);
}