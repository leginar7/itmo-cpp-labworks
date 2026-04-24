#pragma once
#include <cstdint>
#include <vector>

class HammingCodec{
    public:
        std::vector<uint16_t> Encode(const std::vector<uint8_t>& input);
        std::vector<uint8_t> Decode(const std::vector<uint16_t>& input);
};