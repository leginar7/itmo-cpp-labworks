#pragma once

#include "Instrument.h"
#include <algorithm>

class Triangle : public Instrument{
public:
    Triangle(float attack = 0.0f, float release = 0.0f){
        this->attack = attack;
        this->release = release;
    }
    float GenerateSample(const NoteEvents& note, float t) override;

}; 