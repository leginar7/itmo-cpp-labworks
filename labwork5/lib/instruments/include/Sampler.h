#pragma once

#include "Instrument.h"
#include <vector>
#include <algorithm>
#include <iostream>

class Sampler : public Instrument {
public:
    Sampler(const std::string& path = "") {
        if (!path.empty()) {
            SetSamplePath(path);
        }
        else{
            std::cerr << "Couldn't find the sample path" << std::endl;
        }
    }

    void SetSamplePath(const std::string& path);
    void SetRoot(const Pitch& pitch);
    void SetLoop(int start, int end);

    float GenerateSample(const NoteEvents& note, float t) override;
    std::string GetInstrumentName();
    std::vector<float> loaded_wav;

private:
    std::string sample_path_;

    Pitch root_;

    bool has_loop_ = false;
    int loop_start_ = 0;
    int loop_end_ = 0;

    float GetSampleAt(float index) const;
    std::string instrument_name_;
    
    std::vector<float> LoadWav(const std::string& file_path);
};