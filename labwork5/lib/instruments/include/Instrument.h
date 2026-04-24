#pragma once

#include <vector>
#include <memory>
#include "../../utility/NoteModel.h"
#include "../../effects/include/Effect.h"

class Instrument {
public:
    float attack = 0.0f;
    float release = 0.0f;
    std::vector<std::shared_ptr<Effect>> effects;

    virtual ~Instrument() = default;

    virtual float GenerateSample(const NoteEvents& note, float t) = 0;
    
    virtual void ApplyEffects(std::vector<float>& samples, float sampleRate) {
        for (auto& eff : effects)
            eff->Process(samples, sampleRate);
    }

protected:
    float ComputeEnvelope(float t, float duration) const {
        if (t < attack) return t / attack;
        if (t > duration - release) return (duration - t) / release;
        return 1.0f;
    }
};
