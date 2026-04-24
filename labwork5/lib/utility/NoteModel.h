#pragma once

class Instrument;

enum Type{
    kPatternCall,
    kNoteCall
};

enum class NoteName {
    kC=0, kCs=1, kD=2, kDs=3, kE=4, kF=5, kFs=6, kG=7, kGs=8, kA=9, kAs=10, kB=11
};

struct Pitch{
    NoteName note_name;
    int octave;
};

struct NoteEvents{
    float start;
    Instrument* instrument;
    Pitch pitch;
    float duration;
    int velocity;
};