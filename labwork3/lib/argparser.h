#pragma once
#include <cstddef>
#include <cstring>
#include <vector>

namespace nargparse{
    enum ArgType {
        kInt,
        kFloat,
        kString,
        kFlag
    };
    enum NargsType {
        kNargsOptional,
        kNargsRequired,
        kNargsZeroOrMore,
        kNargsOneOrMore
    };  

    struct ArgSpec {
        char* short_name;
        char* long_name;
        char* name;
        char* description;
        char* err_msg;
        void* storage_ptr;
        ArgType type;
        NargsType nargs;
        int repeated_count;
        void* values_array;
        bool was_set;
        bool (*validate_int)(const int&);
        bool (*validate_float)(const float&);
        bool (*validate_str)(const char* const&);
    };

    struct ArgumentParserImpl;
    using ArgumentParser = ArgumentParserImpl*;

    ArgumentParser CreateParser(const char* name, size_t arg_len = 0);

    bool HandleNamedArgToken(ArgumentParser parser, int& i, int argc, const char* token, const char* maybe_name,
                                const char* equal, const char* equal_value, bool used_equal_syntax, const char* argv[]);
    bool MatchNamedArg(const ArgSpec& arg, const char* token, const char* maybe_name, const char* equal);
    void FreeParser(ArgumentParser parser);

    bool Parse(ArgumentParser parser, int argc, const char* argv[]);
    bool Parse(ArgumentParser parser, int argc, char* argv[]);

    void AddFlag(ArgumentParser parser,
                const char* short_name, 
                const char* long_name, 
                bool* flag, 
                const char* command, 
                bool if_true);

    void AddFlag(ArgumentParser parser,
                const char* short_name, 
                const char* long_name, 
                bool* flag, 
                const char* command);

    int GetRepeatedCount(ArgumentParser parser, const char* type);

    bool GetRepeated(ArgumentParser parser, const char* name, int index, int* value);
    bool GetRepeated(ArgumentParser parser, const char* name, int index, float* value);
    bool GetRepeated(ArgumentParser parser, const char* name, int index, char** value);
    bool GetRepeated(ArgumentParser parser, const char* name, int index, const char** value);

    void AddHelp(ArgumentParser parser);
    void PrintHelp(ArgumentParser parser);

    void AddArgument(ArgumentParser parser,
                    int* value,
                    const char* name,
                    NargsType nargs = NargsType::kNargsRequired,
                    bool (*validate)(const int&) = nullptr,
                    const char* err_msg = nullptr);

    void AddArgument(ArgumentParser parser,
                    float* value,
                    const char* name,
                    NargsType nargs = NargsType::kNargsRequired,
                    bool (*validate)(const float&) = nullptr,
                    const char* err_msg = nullptr);


    void AddArgument(ArgumentParser parser,
                    void* str_buffer,
                    const char* name,
                    NargsType nargs = NargsType::kNargsRequired,
                    bool (*validate)(const char* const&) = nullptr,
                    const char* err_msg = nullptr);

    void AddArgument(ArgumentParser parser,
                    const char* short_name,
                    const char* long_name,
                    int* value,
                    const char* name,
                    NargsType nargs = kNargsOptional,
                    bool (*validate)(const int&) = nullptr,
                    const char* err_msg = nullptr);

    void AddArgument(ArgumentParser parser,
                    const char* short_name,
                    const char* long_name,
                    float* value,
                    const char* name,
                    NargsType nargs = kNargsOptional,
                    bool (*validate)(const float&) = nullptr,
                    const char* err_msg = nullptr);

    void AddArgument(ArgumentParser parser,
                    const char* short_name,
                    const char* long_name,
                    void* str_buffer,
                    const char* name,
                    NargsType nargs = kNargsOptional,
                    bool (*validate)(const char* const&) = nullptr,
                    const char* err_msg = nullptr);


} // namespace nargparse
