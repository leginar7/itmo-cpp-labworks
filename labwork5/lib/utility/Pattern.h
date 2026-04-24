#pragma once

#include "NoteModel.h"
#include <string>
#include <vector>

struct PatternEvent{
    int start;
    Type type;

    std::string pattern_name;
    NoteEvents note;
};

struct Pattern{
    std::string name;
    int resolution;

    std::vector<PatternEvent> events;
};