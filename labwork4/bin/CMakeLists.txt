include_directories(include)

add_executable(
    hamarc
    src/main.cpp
    src/parser.cpp
    src/HammingCodec.cpp
    src/HammingArchive.cpp
)

target_compile_features(hamarc PRIVATE cxx_std_20)

