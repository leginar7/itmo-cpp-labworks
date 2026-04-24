#pragma once

#include <unordered_map>
#include <vector>
#include "../instruments/include/Instrument.h"
#include "../utility/Pattern.h"
#include "../instruments/include/Sampler.h"
#include "../instruments/include/Sine.h"
#include "../instruments/include/Square.h"
#include "../instruments/include/Triangle.h"

struct Composition {
    int bpm;
    std::unordered_map<std::string, std::shared_ptr<Instrument>> instruments;
    std::unordered_map<std::string, Pattern> patterns;
};

class Parser {
public:
    Composition ParseFile(const std::string& path);

private:
    enum class State {
        kNone,
        kInstrument,
        kPattern
    } state_ = State::kNone;
    void ParseLine(const std::string& line);

    void ParseBpm(const std::vector<std::string>& words);
    void ParseInstrumentHeader(const std::vector<std::string>& words);
    void ParseInstrumentBody(const std::vector<std::string>& words);
    void ParsePatternHeader(const std::vector<std::string>& words);
    void ParsePatternBody(const std::vector<std::string>& words);
    void ParseEffect(const std::vector<std::string>& words);
    Instrument* ConvertStringToInstrument(const std::string& name);
    Pitch ConvertStringToPitch(const std::string& pitch_str);

    int bpm_ = 120;

    std::unordered_map<std::string, std::shared_ptr<Instrument>> instruments_;
    std::unordered_map<std::string, Pattern> patterns_;

    Pattern* current_pattern_ = nullptr;
    std::shared_ptr<Instrument> current_instrument_ = nullptr;

};