#include "argparser.h"
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <climits>
#include <vector>

namespace nargparse {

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

struct FlagSpec {
    char* short_name;
    char* long_name;
    char* description;
    void* storage;
    bool if_true;
};

struct ArgumentParserImpl {
    char* program_name;
    ArgSpec* args;
    int args_count;
    FlagSpec* flags;
    int flags_count;
    size_t max_arg_len;
    int next_pos_arg;
};

static char* CopyString(const char* str) {
    if (!str) return nullptr;
    size_t len = std::strlen(str) + 1;
    char* buffer = new char[len];
    std::memcpy(buffer, str, len);
    return buffer;
}

ArgumentParser CreateParser(const char* name, size_t arg_len) {
    ArgumentParserImpl* parser = new ArgumentParserImpl{};
    parser->program_name = CopyString(name ? name : " ");
    parser->max_arg_len = arg_len;
    parser->args_count = 0;
    parser->flags_count = 0;
    parser->args = nullptr;
    parser->flags = nullptr;
    parser->next_pos_arg = 0;
    return parser;
}

void FreeParser(ArgumentParser parser) {
    if (!parser) return;
    for (int i = 0; i < parser->args_count; i++) {
        ArgSpec& a = parser->args[i];
        delete[] a.short_name;
        delete[] a.long_name;
        delete[] a.description;
        delete[] a.err_msg;
        delete[] a.name;
        if (a.values_array) {
            if (a.type == kString) {
                char** arr = (char**)a.values_array;
                for (int j = 0; j < a.repeated_count; j++) delete[] arr[j];
                delete[] arr;
            } else {
                delete[] (char*)a.values_array;
            }
        }
    }
    delete[] parser->args;

    for (int i = 0; i < parser->flags_count; i++) {
        FlagSpec& f = parser->flags[i];
        delete[] f.short_name;
        delete[] f.long_name;
        delete[] f.description;
    }
    delete[] parser->flags;

    delete[] parser->program_name;
    delete parser;
}

static bool StrToIntCheck(const char* s, int& out) {
    if (!s) return false;
    errno = 0;
    char* end = nullptr;
    long val = std::strtol(s, &end, 10);
    if (end == s) return false;
    if (*end != '\0') return false;
    if (errno == ERANGE) return false;
    if (val < INT_MIN || val > INT_MAX) return false;
    out = (int)val;
    return true;
}

static bool StrToFloatCheck(const char* s, float& out) {
    if (!s) return false;
    errno = 0;
    char* end = nullptr;
    float val = std::strtof(s, &end);
    if (end == s) return false;
    if (*end != '\0') return false;
    if (errno == ERANGE) return false;
    out = val;
    return true;
}

static void AddRepeatedValue(void** array, int type_size, int& count, const void* value) {
    char* old_arr = (char*)(*array);
    char* new_arr = new char[type_size * (count + 1)];
    if (old_arr && count > 0) std::memcpy(new_arr, old_arr, type_size * count);
    std::memcpy(new_arr + type_size * count, value, type_size);
    delete[] old_arr;
    *array = new_arr;
    count++;
}

static void AddRepeatedString(char*** array, int& count, const char* value) {
    char** old = *array;
    char** n = new char*[count + 1];
    for (int i = 0; i < count; ++i) n[i] = old[i];
    n[count] = CopyString(value);
    delete[] old;
    *array = n;
    count++;
}

int GetRepeatedCount(ArgumentParser parser, const char* type) {
    if (!parser) return 0;
    for (int i = 0; i < parser->args_count; i++) {
        if (parser->args[i].name && std::strcmp(parser->args[i].name, type) == 0) return parser->args[i].repeated_count;
    }
    return 0;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index, int* value) {
    if (!parser || !value) return false;
    for (int i = 0; i < parser->args_count; i++) {
        ArgSpec& a = parser->args[i];
        if (a.name && std::strcmp(a.name, name) == 0 && a.type == kInt) {
            if (index < 0 || index >= a.repeated_count) return false;
            *value = ((int*)a.values_array)[index];
            return true;
        }
    }
    return false;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index, float* value) {
    if (!parser || !value) return false;
    for (int i = 0; i < parser->args_count; i++) {
        ArgSpec& a = parser->args[i];
        if (a.name && std::strcmp(a.name, name) == 0 && a.type == kFloat) {
            if (index < 0 || index >= a.repeated_count) return false;
            *value = ((float*)a.values_array)[index];
            return true;
        }
    }
    return false;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index, char** value) {
    if (!parser || !value) return false;
    for (int i = 0; i < parser->args_count; i++) {
        ArgSpec& a = parser->args[i];
        if (a.name && std::strcmp(a.name, name) == 0 && a.type == kString) {
            if (index < 0 || index >= a.repeated_count) return false;
            *value = ((char**)a.values_array)[index];
            return true;
        }
    }
    return false;
}

bool GetRepeated(ArgumentParser parser, const char* name, int index, const char** value) {
    if (!parser || !value) return false;
    for (int i = 0; i < parser->args_count; i++) {
        ArgSpec& a = parser->args[i];
        if (a.name && std::strcmp(a.name, name) == 0 && a.type == kString) {
            if (index < 0 || index >= a.repeated_count) return false;
            *value = ((const char**)a.values_array)[index];
            return true;
        }
    }
    return false;
}


void PrintHelp(ArgumentParser parser) {
    if (!parser) return;
    std::cout << "Arguments:\n";
    for (int i = 0; i < parser->args_count; ++i) {
        ArgSpec& a = parser->args[i];
        std::cout << "  ";
        if (a.short_name) std::cout << a.short_name << ", ";
        if (a.long_name) std::cout << a.long_name << " ";
        if (a.name) std::cout << a.name;
        if (a.description) std::cout << "\t" << a.description;
        std::cout << "\n";
    }
    std::cout << "Flags:\n";
    for (int i = 0; i < parser->flags_count; ++i) {
        FlagSpec& f = parser->flags[i];
        std::cout << "  ";
        if (f.short_name) std::cout << f.short_name << ", ";
        if (f.long_name) std::cout << f.long_name;
        if (f.description) std::cout << "\t" << f.description;
        std::cout << "\n";
    }
}

static void RegisterArgument(ArgumentParser parser,
                             const char* short_name,
                             const char* long_name,
                             const char* name,
                             const char* description,
                             const char* err_msg,
                             void* storage_ptr,
                             ArgType type,
                             NargsType nargs,
                             bool (*validate_int)(const int&),
                             bool (*validate_float)(const float&),
                             bool (*validate_str)(const char* const&)) {
    ArgSpec* new_args = new ArgSpec[parser->args_count + 1];
    for (int i = 0; i < parser->args_count; ++i) new_args[i] = parser->args[i];
    ArgSpec& a = new_args[parser->args_count];
    a.short_name = short_name ? CopyString(short_name) : nullptr;
    a.long_name = long_name ? CopyString(long_name) : nullptr;
    a.description = description ? CopyString(description) : nullptr;
    a.err_msg = err_msg ? CopyString(err_msg) : nullptr;
    a.name = name ? CopyString(name) : nullptr;
    a.storage_ptr = storage_ptr;
    a.type = type;
    a.nargs = nargs;
    a.repeated_count = 0;
    a.values_array = nullptr;
    a.was_set = false;
    a.validate_int = validate_int;
    a.validate_float = validate_float;
    a.validate_str = validate_str;
    delete[] parser->args;
    parser->args = new_args;
    parser->args_count++;
}

void AddArgument(ArgumentParser parser,
                 int* value,
                 const char* name,
                 NargsType nargs,
                 bool (*validate)(const int&),
                 const char* err_msg) {
    RegisterArgument(parser, nullptr, nullptr, name, nullptr, err_msg, value, kInt, nargs, validate, nullptr, nullptr);
}

void AddArgument(ArgumentParser parser,
                 float* value,
                 const char* name,
                 NargsType nargs,
                 bool (*validate)(const float&),
                 const char* err_msg) {
    RegisterArgument(parser, nullptr, nullptr, name, nullptr, err_msg, value, kFloat, nargs, nullptr, validate, nullptr);
}

void AddArgument(ArgumentParser parser,
                 void* str_buffer,
                 const char* name,
                 NargsType nargs,
                 bool (*validate)(const char* const&),
                 const char* err_msg) {
    RegisterArgument(parser, nullptr, nullptr, name, nullptr, err_msg, str_buffer, kString, nargs, nullptr, nullptr, validate);
}

void AddArgument(ArgumentParser parser,
                 const char* short_name,
                 const char* long_name,
                 int* value,
                 const char* name,
                 NargsType nargs,
                 bool (*validate)(const int&),
                 const char* err_msg) {
    RegisterArgument(parser, short_name, long_name, name, nullptr, err_msg, value, kInt, nargs, validate, nullptr, nullptr);
}

void AddArgument(ArgumentParser parser,
                 const char* short_name,
                 const char* long_name,
                 float* value,
                 const char* name,
                 NargsType nargs,
                 bool (*validate)(const float&),
                 const char* err_msg) {
    RegisterArgument(parser, short_name, long_name, name, nullptr, err_msg, value, kFloat, nargs, nullptr, validate, nullptr);
}

void AddArgument(ArgumentParser parser,
                 const char* short_name,
                 const char* long_name,
                 void* str_buffer,
                 const char* name,
                 NargsType nargs,
                 bool (*validate)(const char* const&),
                 const char* err_msg) {
    RegisterArgument(parser, short_name, long_name, name, nullptr, err_msg, str_buffer, kString, nargs, nullptr, nullptr, validate);
}

void AddFlag(ArgumentParser parser,
             const char* short_name,
             const char* long_name,
             bool* flag,
             const char* command,
             bool if_true) {
    FlagSpec* new_flags = new FlagSpec[parser->flags_count + 1];
    for (int i = 0; i < parser->flags_count; ++i) new_flags[i] = parser->flags[i];
    FlagSpec& f = new_flags[parser->flags_count];
    f.short_name = short_name ? CopyString(short_name) : nullptr;
    f.long_name = long_name ? CopyString(long_name) : nullptr;
    f.description = command ? CopyString(command) : nullptr;
    f.storage = flag;
    f.if_true = if_true;
    if (flag) *flag = if_true;
    delete[] parser->flags;
    parser->flags = new_flags;
    parser->flags_count++;
}

void AddFlag(ArgumentParser parser,
             const char* short_name,
             const char* long_name,
             bool* flag,
             const char* command) {
    FlagSpec* new_flags = new FlagSpec[parser->flags_count + 1];
    for (int i = 0; i < parser->flags_count; ++i) new_flags[i] = parser->flags[i];
    FlagSpec& f = new_flags[parser->flags_count];
    f.short_name = short_name ? CopyString(short_name) : nullptr;
    f.long_name = long_name ? CopyString(long_name) : nullptr;
    f.description = command ? CopyString(command) : nullptr;
    f.storage = flag;
    f.if_true = true;
    delete[] parser->flags;
    parser->flags = new_flags;
    parser->flags_count++;
}

void AddHelp(ArgumentParser parser) {
    static bool help_flag = false;
    AddFlag(parser, "-h", "--help", &help_flag, "Show this help message", true);
}

static bool MatchSimpleFlag(ArgumentParser parser, FlagSpec& fl, const char* token) {
    if ((fl.short_name && std::strcmp(token, fl.short_name) == 0) ||
        (fl.long_name && std::strcmp(token, fl.long_name) == 0)) {
        if (fl.storage) *((bool*)fl.storage) = true;

        if (fl.long_name && std::strcmp(fl.long_name, "--help") == 0) {
            PrintHelp(parser);
            return true;
        }

        return true;
    }
    return false;
}

static bool MatchFlagWithValue(FlagSpec& fl, const char* maybe_name, const char* equal) {
    if (equal && fl.long_name) {
        size_t len_left = (size_t)(equal - maybe_name);
        if (len_left == std::strlen(fl.long_name) &&
            std::strncmp(maybe_name, fl.long_name, len_left) == 0) {
            if (fl.storage) *((bool*)fl.storage) = fl.if_true;
            return true;
        }
    }
    return false;
}

static bool HandleFlag(ArgumentParser parser, const char* token, const char* maybe_name,
                       const char* equal, const char* equal_value, bool used_equal_syntax) {
    if (!parser) return false;

    for (int f = 0; f < parser->flags_count; ++f) {
        FlagSpec& fl = parser->flags[f];

        if (MatchSimpleFlag(parser, fl, token))
            return true;

        if (MatchFlagWithValue(fl, maybe_name, equal))
            return true;
    }

    return false;
}

static bool HandleIntArg(ArgSpec& arg, const char* value) {
    int v;
    if (!StrToIntCheck(value, v)) return false;
    if (arg.validate_int && !arg.validate_int(v)) return false;

    if (arg.nargs == kNargsOptional || arg.nargs == kNargsRequired) {
        if (arg.storage_ptr) *((int*)arg.storage_ptr) = v;
        arg.was_set = true;
    } else {
        AddRepeatedValue(&arg.values_array, sizeof(int), arg.repeated_count, &v);
        if (arg.repeated_count == 1 && arg.storage_ptr) *((int*)arg.storage_ptr) = v;
    }
    return true;
}

static bool HandleFloatArg(ArgSpec& arg, const char* value) {
    float v;
    if (!StrToFloatCheck(value, v)) return false;
    if (arg.validate_float && !arg.validate_float(v)) return false;

    if (arg.nargs == kNargsOptional || arg.nargs == kNargsRequired) {
        if (arg.storage_ptr) *((float*)arg.storage_ptr) = v;
        arg.was_set = true;
    } else {
        AddRepeatedValue(&arg.values_array, sizeof(float), arg.repeated_count, &v);
        if (arg.repeated_count == 1 && arg.storage_ptr) *((float*)arg.storage_ptr) = v;
    }
    return true;
}

static bool HandleStringArg(ArgSpec& arg, const char* value) {
    if (arg.validate_str && !arg.validate_str(value)) return false;

    if (arg.nargs == kNargsOptional || arg.nargs == kNargsRequired) {
        if (arg.storage_ptr) std::strcpy((char*)arg.storage_ptr, value);
        arg.was_set = true;
    } else {
        AddRepeatedString((char***)&arg.values_array, arg.repeated_count, value);
        if (arg.repeated_count == 1 && arg.storage_ptr) std::strcpy((char*)arg.storage_ptr, value);
    }
    return true;
}

static const char* GetArgValue(int& i, int argc, const char* argv[], const char* token, const char* equal, const char* equal_value, bool used_equal_syntax) {
    if (equal && used_equal_syntax) return equal_value;
    if (i + 1 >= argc) return nullptr;
    return argv[++i];
}

static bool ProcessArgValue(ArgumentParser parser, ArgSpec& arg, const char* value) {
    if ((arg.nargs == kNargsOptional || arg.nargs == kNargsRequired) && arg.was_set) return false;

    if (arg.type == kString && parser->max_arg_len > 0) {
        size_t len = std::strlen(value);
        if (len >= parser->max_arg_len) return false;
    }

    if (arg.type == kInt) return HandleIntArg(arg, value);
    if (arg.type == kFloat) return HandleFloatArg(arg, value);
    if (arg.type == kString) return HandleStringArg(arg, value);

    return false;
}

static bool MatchNamedArg(const ArgSpec& arg, const char* token, const char* maybe_name, const char* equal) {
    if (arg.short_name && std::strcmp(token, arg.short_name) == 0)
        return true;
    if (arg.long_name && std::strcmp(token, arg.long_name) == 0)
        return true;
    if (equal && arg.long_name) {
        size_t len_left = (size_t)(equal - maybe_name);
        if (len_left == std::strlen(arg.long_name) &&
            std::strncmp(maybe_name, arg.long_name, len_left) == 0)
            return true;
    }
    return false;
}

static bool HandleNamedArgToken(ArgumentParser parser, int& i, int argc, const char* token, const char* maybe_name,
                                const char* equal, const char* equal_value, bool used_equal_syntax, const char* argv[]) {
    for (int a = 0; a < parser->args_count; ++a) {
        ArgSpec& arg = parser->args[a];
        bool match = MatchNamedArg(arg, token, maybe_name, equal);
        if (!match) continue;
        const char* value = GetArgValue(i, argc, argv, token, equal, equal_value, used_equal_syntax);
        if (!value) return false;
        if (!ProcessArgValue(parser, arg, value)) return false;
        return true;
    }

    return false;
}

static int FindNextPositionalArgIndex(ArgumentParser parser) {
    int target = parser->next_pos_arg;
    while (target < parser->args_count) {
        ArgSpec& a = parser->args[target];
        if (!a.short_name && !a.long_name)
            break;
        ++target;
    }
    if (target >= parser->args_count)
        return -1;
    return target;
}

static bool ValidateRequiredArgs(ArgumentParser parser) {
    for (int a = 0; a < parser->args_count; ++a) {
        ArgSpec& arg = parser->args[a];
        if (arg.nargs == kNargsRequired) {
            if (!arg.was_set && arg.repeated_count == 0)
                return false;
        }
        if (arg.nargs == kNargsOneOrMore) {
            if (arg.repeated_count == 0)
                return false;
        }
    }
    return true;
}

static bool HandlePositionalArg(ArgumentParser parser, const char* token) {
    int target = FindNextPositionalArgIndex(parser);
    if (target == -1)
        return false;

    ArgSpec& targ = parser->args[target];
    bool success = false;

    if (targ.type == kInt)
        success = HandleIntArg(targ, token);
    else if (targ.type == kFloat)
        success = HandleFloatArg(targ, token);
    else if (targ.type == kString)
        success = HandleStringArg(targ, token);

    if (!success)
        return false;

    if (targ.nargs == kNargsRequired || targ.nargs == kNargsOptional) {
        targ.was_set = true;
        parser->next_pos_arg = target + 1;
    }

    return true;
}

bool Parse(ArgumentParser parser, int argc, const char* argv[]) {
    if (!parser) return false;

    for (int i = 1; i < argc; ++i) {
        const char* token = argv[i];

        const char* equal = std::strchr(token, '=');
        const char* maybe_name = token;
        const char* equal_value = nullptr;
        bool used_equal_syntax = false;
        if (equal) {
            maybe_name = token;
            equal_value = equal + 1;
            used_equal_syntax = true;
        }

        if (HandleFlag(parser, token, maybe_name, equal, equal_value, used_equal_syntax)) {
            continue;
        }

        bool named_handled = HandleNamedArgToken(parser, i, argc, token, maybe_name, equal, equal_value, used_equal_syntax, argv);
        if (named_handled) continue;

        if (!HandlePositionalArg(parser, token)) return false;
    }
    
    return ValidateRequiredArgs(parser);
}

bool Parse(ArgumentParser parser, int argc, char* argv[]) {
    return Parse(parser, argc, const_cast<const char**>(argv));
}

} // namespace nargparse