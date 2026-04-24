#pragma once

#include "Instrument.h"

class Square : public Instrument{
private:
    float duty_;

public:
    Square(float attack = 0.0f, float release = 0.0f, float duty = 50.0f){
        this->attack = attack;
        this->release = release;
        this->duty_ = duty;
    }
    void SetDuty(float d) { duty_ = d; }
    float GenerateSample(const NoteEvents& note, float t) override;
};
