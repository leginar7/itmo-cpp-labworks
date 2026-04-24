#include <cstdint>
#include <vector>
#include "HammingCodec.h"

uint8_t CalcParity(uint16_t codeword, int parityPos) {
    uint8_t p = 0;
    for (int bit_pos = 1; bit_pos <= 12; bit_pos++) {
        if (bit_pos & parityPos) {
            p ^= (codeword >> (bit_pos - 1)) & 1;
        }
    }
    return p;
}

std::vector<uint16_t> HammingCodec::Encode(const std::vector<uint8_t>& input){
	std::vector<uint16_t> encoded = {};
	for(const uint8_t& num : input){
		
		uint16_t coded = 0;

		int data_index = 0;
		for (int pos = 1; pos <= 12; pos++) {
			if (pos == 1 || pos == 2 || pos == 4 || pos == 8)
				continue;

			uint8_t bit = (num >> data_index) & 1;
			coded |= (bit << (pos - 1));
			data_index++;
		}

		uint8_t p1 = CalcParity(coded, 1);
		uint8_t p2 = CalcParity(coded , 2);
		uint8_t p4 = CalcParity(coded, 4);
		uint8_t p8 = CalcParity(coded, 8);

		coded |= (p1 << 0);
		coded |= (p2 << 1);
		coded |= (p4 << 3);
		coded |= (p8 << 7);

		encoded.push_back(coded);
	}
	return encoded;
}

std::vector<uint8_t> HammingCodec::Decode(const std::vector<uint16_t>& input){
    std::vector<uint8_t> decoded;

    for(const uint16_t& num : input){
        uint16_t corrected = num;
        uint8_t syndrome = 0;

        if(CalcParity(num, 1)) syndrome |= 1;
        if(CalcParity(num, 2)) syndrome |= 2;
        if(CalcParity(num, 4)) syndrome |= 4;
        if(CalcParity(num, 8)) syndrome |= 8;

        if(syndrome != 0){
            corrected ^= (1 << (syndrome - 1));
        }

        uint8_t byte = 0;
        int position = 0;
        for(int i = 1; i <= 12; i++){
            if (i == 1 || i == 2 || i == 4 || i == 8) continue;
            uint8_t bit = (corrected >> (i - 1)) & 1;
            byte |= (bit << position);
            position++;
        }

        decoded.push_back(byte);
    }

    return decoded;
}