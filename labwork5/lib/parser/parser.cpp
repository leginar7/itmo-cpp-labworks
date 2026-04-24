#include "parser.h"
#include "../effects/include/Echo.h"
#include "../effects/include/Tremolo.h"
#include "../effects/include/Gain.h"
#include "../instruments/include/Sampler.h"
#include "../instruments/include/Square.h"
#include "../instruments/include/Triangle.h"
#include "../instruments/include/Sine.h"
#include "../instruments/include/Instrument.h"
#include "../utility/Pitch.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
#include <cctype>
#include <string>
#include <stdexcept>
#include <exception>
#include <memory>
#include <cstddef>

Composition Parser::ParseFile(const std::string& path) {
    std::ifstream itmo_loops(path);
    std::string line;

    if (!itmo_loops.is_open()) {
        throw std::runtime_error("Failed to open file: " + path);
    }

    int line_count = 0;
    while (std::getline(itmo_loops, line)){
        line_count++;
        ParseLine(line);
    }

    std::cout << "Finished parsing file: " << path << std::endl;

    Composition comp;
    comp.bpm = bpm_;
    comp.instruments = instruments_;
    comp.patterns = patterns_;

    std::cout << "Parsed " << instruments_.size() << " instruments, " << patterns_.size() << " patterns.\n";

    return comp;
}

std::vector<std::string> LineToWords(const std::string& line){
    std::istringstream iss(line);
    std::string word;
    std::vector<std::string> words;

    while(iss >> word) { words.push_back(word); }
    return words;
}

void Parser::ParseBpm(const std::vector<std::string>& words) {
    if (words.size() < 2) return;
    try {
        bpm_ = std::stoi(words[1]);
    } catch (const std::exception& e) {
        std::cerr << "Error parsing bpm: '" << words[1] << "' is not a valid number.\n";
        throw;
    }
}

void Parser::ParseLine(const std::string& line){
    if (line.empty() || line[0] == '#') return;
    std::vector<std::string> words = LineToWords(line);
    if(words.empty()) return;

    if(words[0]=="bpm") ParseBpm(words);
    else if(words[0]=="pattern") { ParsePatternHeader(words); state_ = State::kPattern; }
    else if(words[0]=="instrument") { ParseInstrumentHeader(words); state_ = State::kInstrument; }
    else if(state_ == State::kPattern) ParsePatternBody(words);
    else if(state_ == State::kInstrument) ParseInstrumentBody(words);
    else if(words[0]=="end") state_ = State::kNone;
}

void Parser::ParseInstrumentHeader(const std::vector<std::string>& words) {
    if(words.size() < 2) return;

    std::string name = words[1];
    std::string type = (words.size() > 2) ? words[2] : "";

    if(type == "sampler") current_instrument_ = std::make_shared<Sampler>();
    else if(type == "sine") current_instrument_ = std::make_shared<Sine>();
    else if(type == "triangle") current_instrument_ = std::make_shared<Triangle>();
    else if(type == "square") current_instrument_ = std::make_shared<Square>();
    else current_instrument_ = nullptr;

    if(!current_instrument_) {
        std::cerr << "Warning: Unknown instrument type '" << type << "' for instrument '" << name << "'\n";
        return;
    }

    instruments_[name] = current_instrument_;
}

void Parser::ParseEffect(const std::vector<std::string>& words) {
    if (!current_instrument_ || words.size() < 2) return;

    try {
        if (words[1] == "gain") {
            float gain = 1.0f;
            for (size_t i = 2; i < words.size(); ++i) {
                auto pos = words[i].find('=');
                if (pos != std::string::npos && words[i].substr(0, pos) == "gain") {
                    gain = std::stof(words[i].substr(pos + 1));
                }
            }
            current_instrument_->effects.push_back(std::make_shared<Gain>(gain));
        } else if (words[1] == "echo") {
            float delay = 0.0f, decay = 0.0f;
            for (size_t i = 2; i < words.size(); ++i) {
                auto pos = words[i].find('=');
                if (pos != std::string::npos) {
                    auto key = words[i].substr(0, pos);
                    auto val = std::stof(words[i].substr(pos + 1));
                    if (key == "delay") delay = val;
                    if (key == "decay") decay = val;
                }
            }
            current_instrument_->effects.push_back(std::make_shared<Echo>(delay, decay));
        } else if (words[1] == "tremolo") {
            float freq = 0.0f, depth = 0.0f;
            for (size_t i = 2; i < words.size(); ++i) {
                auto pos = words[i].find('=');
                if (pos != std::string::npos) {
                    auto key = words[i].substr(0, pos);
                    auto val = std::stof(words[i].substr(pos + 1));
                    if (key == "freq") freq = val;
                    if (key == "depth") depth = val;
                }
            }
            current_instrument_->effects.push_back(std::make_shared<Tremolo>(freq, depth));
        }
    } catch(const std::exception& e) {
        std::cerr << "Error parsing effect parameters.\n";
    }
}

void Parser::ParseInstrumentBody(const std::vector<std::string>& words) {
    if (!current_instrument_ || words.empty()) return;

    try {
        if (words[0] == "effect" && words.size() > 1) {
            ParseEffect(words);
            return;
        }

        std::string key, value;
        auto pos_eq = words[0].find('=');
        if (pos_eq != std::string::npos) {
            key = words[0].substr(0, pos_eq);
            value = words[0].substr(pos_eq + 1);

            if (key == "attack") {
                current_instrument_->attack = std::stof(value);
                return;
            }
            if (key == "release") {
                current_instrument_->release = std::stof(value);
                return;
            }

            if (auto sampler = dynamic_cast<Sampler*>(current_instrument_.get())) {
                if (key == "sample") {
                    sampler->SetSamplePath(value);
                    return;
                }
                if (key == "root") {
                    sampler->SetRoot(ConvertStringToPitch(value));
                    return;
                }
                if (key == "loop") {
                    auto pos_comma = value.find(',');
                    if (pos_comma != std::string::npos) {
                        int start = std::stoi(value.substr(0, pos_comma));
                        int end = std::stoi(value.substr(pos_comma + 1));
                        sampler->SetLoop(start, end);
                    }
                    return;
                }
            }
            if (key == "duty") {
                if (auto square = dynamic_cast<Square*>(current_instrument_.get())) {
                    square->SetDuty(std::stof(value));
                    return;
                } else {
                    std::cerr << "Warning: duty parameter ignored for non-square instrument.\n";
                    return;
                }
            }

        } else {
            std::cerr << "Warning: unknown instrument parameter format: " << words[0] << "\n";
        }

    } catch(const std::exception& e) {
        std::cerr << "Error parsing instrument body: " << e.what() << "\n";
    }
}

void Parser::ParsePatternHeader(const std::vector<std::string>& words){
    if(words.size() < 4) return;
    Pattern new_pattern;
    new_pattern.name = words[1];
    try {
        new_pattern.resolution = std::stoi(words[3]);
    } catch (const std::exception& e) {
        std::cerr << "Error parsing pattern resolution: '" << words[3] << "'\n";
        return;
    }
    patterns_[new_pattern.name] = new_pattern;
    current_pattern_ = &patterns_[new_pattern.name];
}

Instrument* Parser::ConvertStringToInstrument(const std::string& name) {
    auto it = instruments_.find(name);
    if (it != instruments_.end()) return it->second.get();
    return nullptr;
}

Pitch Parser::ConvertStringToPitch(const std::string& str) {
    if(str.empty()) return {NoteName::kC, 0};

    NoteName name;
    int i = 0;
    switch(str[i]) {
        case 'C': name = NoteName::kC; break;
        case 'D': name = NoteName::kD; break;
        case 'E': name = NoteName::kE; break;
        case 'F': name = NoteName::kF; break;
        case 'G': name = NoteName::kG; break;
        case 'A': name = NoteName::kA; break;
        case 'B': name = NoteName::kB; break;
        default: name = NoteName::kC; break;
    }
    i++;
    if(i < str.size() && str[i] == 's') { name = static_cast<NoteName>(static_cast<int>(name)+1); i++; }
    int octave = 0;
    if(i < str.size()) octave = str[i] - '0';
    return {name, octave};
}

void Parser::ParsePatternBody(const std::vector<std::string>& words){
    if(words.empty() || !current_pattern_) return;
    if (!std::isdigit(words[0][0])) return;

    PatternEvent event;
    try {
        event.start = std::stoi(words[0]);
    } catch (const std::exception& e) {
        std::cerr << "Error parsing event start: '" << words[0] << "'\n";
        return;
    }

    event.type = (words[1][0] == '@') ? kPatternCall : kNoteCall;

    if(event.type == kNoteCall){
        if(words.size() < 5) return;
        event.note.start = event.start;
        event.note.instrument = ConvertStringToInstrument(words[1]);
        if (!event.note.instrument) { std::cerr << "Error: instrument '" << words[1] << "' is null\n"; return; }
        event.note.pitch = ConvertStringToPitch(words[2]);
        try {
            event.note.duration = std::stof(words[3]);
            event.note.velocity = std::stoi(words[4]);
        } catch(const std::exception& e) {
            std::cerr << "Error parsing note duration/velocity.\n";
            return;
        }
        event.pattern_name = "";
    } else {
        if(words.size() < 2) return;
        event.pattern_name = words[1];
        event.note = {};
    }

    current_pattern_->events.push_back(event);
}