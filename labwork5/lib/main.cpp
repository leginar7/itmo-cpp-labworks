#include "WavWriter/WavWriter.h"
#include "parser/parser.h"
#include "engine/AudioEngine.h"
#include <iostream>
#include <string>
#include <vector>
#include <exception>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: itmoloops <input.txt> <output.wav>\n";
        return 1;
    }

    std::string input_path = argv[1];
    std::string output_path = argv[2];

    try {
        Parser parser;
        Composition comp = parser.ParseFile(input_path);

        AudioEngine engine;
        std::vector<float> samples = engine.Render(comp);

        WavWriter::Write(output_path, samples, 44100);

        std::cout << "Saved to " << output_path << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}