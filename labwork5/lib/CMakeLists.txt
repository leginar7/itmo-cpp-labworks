add_executable(itmoloops
    main.cpp

    engine/AudioEngine.cpp
    parser/parser.cpp

    instruments/src/Sine.cpp
    instruments/src/Square.cpp
    instruments/src/Triangle.cpp
    instruments/src/Sampler.cpp

    effects/source/Gain.cpp
    effects/source/Echo.cpp
    effects/source/Tremolo.cpp

    WavWriter/WavWriter.cpp
    utility/Pitch.cpp
)

target_include_directories(itmoloops PRIVATE
    .
    engine
    parser
    instruments/include
    effects/include
    utility
    writer
)