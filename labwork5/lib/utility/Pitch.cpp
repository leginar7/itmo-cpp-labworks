#include "Pitch.h"
#include <cmath>
#include "NoteModel.h"

float PitchToFrequency(const NoteEvents& note){
    int midi_note = (note.pitch.octave + 1) * 12 + static_cast<int>(note.pitch.note_name);
    float frequency = 440 * std::pow(2.0f, ((midi_note - 69) / 12.0f));
    return frequency;
}

float PitchToFrequency(const Pitch& pitch) {
    int midi_note = (pitch.octave + 1) * 12 + static_cast<int>(pitch.note_name);
    return 440.0f * std::pow(2.0f, (midi_note - 69) / 12.0f);
}