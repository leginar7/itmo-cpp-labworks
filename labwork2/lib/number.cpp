#include "number.h"
#include <cstring>
#include <iostream>
#include <cstdint>

const int kTotalBytes = 254;

bool IsNegative(const int2025_t& number) {
    return (number.data[253] & 0x01u) == 1;
}

int2025_t Invert(const int2025_t& number) {
    int2025_t copy = number;
    uint16_t carry = 1;
    for (int i = 0; i < kTotalBytes; ++i) {
        uint16_t val = uint16_t((~copy.data[i]) & 0xFFu) + carry;
        copy.data[i] = uint8_t(val & 0xFFu);
        carry = (val >> 8) & 1u;
    }
    return copy;
}

int2025_t Abs(int2025_t number){
    if(!IsNegative(number)) {return number;}
    else {return Invert(number);}
}

void SetBitToOne(int2025_t& byte, int k){
    int byte_n = k / 8;
    int bit_n = k % 8;

    byte.data[byte_n] = byte.data[byte_n] | (1 << bit_n);
}

bool CurrentBitValue(const int2025_t& a, int k) {
    int byte_n = k / 8;
    int bit_n  = k % 8;
    return (a.data[byte_n] & (1 << bit_n)) != 0;
}

int2025_t from_int(int32_t i) {
    int2025_t formatted = {};
    uint32_t ui = static_cast<uint32_t>(i);
    for (int j = 0; j < 4; ++j) {
        formatted.data[j] = uint8_t((ui >> (8 * j)) & 0xFFu);
    }
    if (i < 0) {
        for (int j = 4; j < kTotalBytes; ++j) formatted.data[j] = 0xFFu;
    } else {
        for (int j = 4; j < kTotalBytes; ++j) formatted.data[j] = 0x00u;
    }
    return formatted;
}

int2025_t operator+(const int2025_t& lhs, const int2025_t& rhs) {
    uint16_t carry = 0;
    int2025_t summed = {};
    for (int i = 0; i < kTotalBytes; ++i) {
        uint32_t s = uint32_t(lhs.data[i]) + uint32_t(rhs.data[i]) + carry;
        summed.data[i] = uint8_t(s & 0xFFu);
        carry = uint16_t((s >> 8) & 0xFFFFu);
    }
    return summed;
}

int2025_t operator-(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t inverted_rhs = Invert(rhs);
    int2025_t value = lhs + inverted_rhs;

    return value;
}

int2025_t BitShift(const int2025_t& result, int bit_shift){
    int2025_t copy = result;
    uint8_t carry = 0;
    for (int i = 0; i < kTotalBytes; ++i) {
        uint8_t new_carry = copy.data[i] >> (8 - bit_shift);
        copy.data[i] = uint8_t((copy.data[i] << bit_shift) | carry);
        carry = new_carry;
    }
    return copy;
}

int2025_t ByteShift(const int2025_t& result, const int2025_t& a, int byte_shift){
    int2025_t copy = result;
    for (int i = kTotalBytes - 1; i >= byte_shift; --i) {
        copy.data[i] = a.data[i - byte_shift];
    }
    return copy;
}

int2025_t operator<<(const int2025_t& a, int k) {
    int2025_t result;
    std::memset(result.data, 0, sizeof(result.data));
    if (k == 0) {
        std::memcpy(result.data, a.data, sizeof(a.data));
        return result;
    }

    int byte_shift = k / 8;
    int bit_shift = k % 8;

    result = ByteShift(result, a, byte_shift);

    if (bit_shift != 0) {
        result = BitShift(result, bit_shift);
    }
    return result;
}

int2025_t operator*(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t a = Abs(lhs);
    int2025_t b = Abs(rhs);
    int prev_shift = 0;
    int2025_t r = {};

    for(int i=0; i<2025; i++){
        if(CurrentBitValue(b, i)){
            a = a << (i - prev_shift);
            r = r + a;
            prev_shift = i;
        }
    }

    if (IsNegative(lhs) != IsNegative(rhs)) {
        r = Invert(r);
    }
    
    return r;
}

bool operator>=(const int2025_t& lhs, const int2025_t& rhs) {
    for (int i = kTotalBytes - 1; i >= 0; --i) {
        if (lhs.data[i] > rhs.data[i]) return true;
        if (lhs.data[i] < rhs.data[i]) return false;
    }
    return true;
}

int2025_t operator/(const int2025_t& lhs, const int2025_t& rhs) {
    if (rhs == from_int(0)) {
        return from_int(0);
    }

    bool negative_result = (IsNegative(lhs) != IsNegative(rhs));
    int2025_t dividend = Abs(lhs);
    int2025_t divisor  = Abs(rhs);
    int2025_t quotient = from_int(0);
    int2025_t remainder = from_int(0);

    for (int i = 2024; i >= 0; --i) {
        remainder = remainder << 1;
        if (CurrentBitValue(dividend, i)) {
            SetBitToOne(remainder, 0);
        }
        if (remainder >= divisor) {
            remainder = remainder - divisor;
            SetBitToOne(quotient, i);
        }
    }

    if (negative_result) quotient = Invert(quotient);
    return quotient;
}

int2025_t FromStringBase(const char* buff, int i){
    int2025_t formatted = from_int(0);
    for(int j=i; j<std::strlen(buff); j++){
        formatted = formatted * from_int(10);
        formatted = formatted + from_int(buff[j] - '0');
    }

    return formatted;
}

int2025_t from_string(const char* buff) {
    int2025_t formatted = from_int(0);
    if(buff[0]=='-'){
        formatted = FromStringBase(buff, 1);
        formatted = Invert(formatted);
    }
    else if(buff[0]=='+'){
        formatted = FromStringBase(buff, 1);
    }
    else{
        formatted = FromStringBase(buff, 0);
    }
    
    return formatted;
}

bool operator==(const int2025_t& lhs, const int2025_t& rhs) {
    bool check = true;
    for(int i=0; i<254; i++){
        if (lhs.data[i]!=rhs.data[i]){
            check = false;
            break;
        }
    }
    return check;
}

bool operator!=(const int2025_t& lhs, const int2025_t& rhs) {
    bool check = false;
    for(int i=0; i<254; i++){
        if (lhs.data[i]!=rhs.data[i]){
            check = true;
            break;
        }
    }
    return check;
}

bool CheckIfZero(const int2025_t& value){
    bool is_zero = true;
    for (int i = 0; i < kTotalBytes; ++i) {
        if (value.data[i] != 0) { 
            is_zero = false; 
            break; 
        }
    }
    return is_zero;
}

uint16_t ExtractDigits(int2025_t& temp, uint16_t remainder, int i, bool& all_zero){
    uint32_t cur = (uint32_t(remainder) << 8) | uint32_t(temp.data[i]);
    temp.data[i] = uint8_t(cur / 10u);
    remainder = uint16_t(cur % 10u);
    if (temp.data[i] != 0) all_zero = false;
    return remainder;
}

bool ProcessOutput(int2025_t& temp, int digits[], int& digit_count){
    uint16_t remainder = 0;
    bool all_zero = true;
    for (int i = kTotalBytes - 1; i >= 0; --i) {
       remainder = ExtractDigits(temp, remainder, i, all_zero);
    }
    digits[digit_count++] = remainder;
    return all_zero;
}

std::ostream& operator<<(std::ostream& stream, const int2025_t& value) {
    int2025_t temp = value;
    int digits[900];
    int digit_count = 0;
    bool negative = IsNegative(temp);

    if (negative) temp = Invert(temp);

    bool is_zero = CheckIfZero(value);
    if (is_zero) {
        stream << "0";
        return stream;
    }

    while (true) {
        bool all_zero = ProcessOutput(temp, digits, digit_count);
        if (all_zero) break;
    }

    if (negative) stream << '-';
    for (int i = digit_count - 1; i >= 0; --i) stream << digits[i];
    return stream;
}
