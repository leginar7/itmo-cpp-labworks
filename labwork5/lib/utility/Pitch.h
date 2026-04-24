#pragma once

#include "NoteModel.h"
#include <cmath>

float PitchToFrequency(const NoteEvents& note);
float PitchToFrequency(const Pitch& pitch);