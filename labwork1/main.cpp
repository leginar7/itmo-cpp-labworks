#include <iostream>
#include <fstream>
#include <cstring>

const int kMaxLineSize = 100;
const int kMaxLinesAmount = 1024;
const int kBufferSize = 65536;

struct KeyValue{
    char key[kMaxLineSize];
    char value[kMaxLineSize];
};

enum class ErrorCodes{
    kSuccess = 0,
    kUndefinedKey = 1,
    kInvalidArguments = 2,
    kInOutError = 3,
    kInvalidTemplate = 4,
    kUndefinedError = 5,
};

bool WriteCharToFile(std::ofstream& file, char symbol){
    file << symbol;
    if (!file) {
        return false;
    }
    return true;
}

bool ParseLineToPair(const char* line, KeyValue& pair) {
    if (line[0] == '#' || (line[0] == '/' && line[1] == '/')) return false;

    int i = 0, j = 0;
    while (line[i] != '=' && line[i] != '\0') {
        if (line[i] != ' ') pair.key[j++] = line[i];
        i++;
    }
    pair.key[j] = '\0';
    if (line[i] != '=') return false;
    i++;

    j = 0;
    while (line[i] != '\0') {
        if ((line[i] == '/' && line[i + 1] == '/') || (line[i] == '#')) break;
        if (line[i] != ' ') pair.value[j++] = line[i];
        i++;
    }
    pair.value[j] = '\0';
    return true;
}

KeyValue* GetPairs(std::ifstream& data, int* pair_count) {
    static KeyValue data_map[kMaxLinesAmount];
    memset(data_map, 0, sizeof(data_map));

    char line[kMaxLineSize];
    int pair_i = 0;

    while (data.getline(line, kMaxLineSize)) {
        if (ParseLineToPair(line, data_map[pair_i])) {
            pair_i++;
        }
    }
    *pair_count = pair_i;
    return data_map;
}

bool ExtractPlaceholder(const char* line, int& i, char* extracted) {
    i += 2;
    int j = 0;
    while (!(line[i] == '}' && line[i + 1] == '}') && line[i] != '\0') {
        if (line[i] != ' '){
            extracted[j++] = line[i];
        } 
        i++;
    }
    if (line[i] == '\0') return false;
    extracted[j] = '\0';
    return true;
}

bool FindValueForKey(const char* key, KeyValue* data_pairs, int num_pairs, char* value) {
    bool if_executed_right = false;
    for (int k = 0; k < num_pairs; k++) {
        if (strcmp(data_pairs[k].key, key) == 0) {
            strncpy(value, data_pairs[k].value, kMaxLineSize - 1);
            value[kMaxLineSize - 1] = '\0';
            if_executed_right = true;
        }
    }
    return if_executed_right;
}

bool OutputString(const char* str, std::ofstream& file, bool to_file) {
    if (to_file) {
        file << str;
        return (bool)file;
    } else {
        std::cout << str;
        return true;
    }
}

int Parser(std::ifstream& unparsed, KeyValue* data_pairs, bool if_in_file, int num_pairs, const char* file_output_path) {
    char line[kBufferSize];

    std::ofstream output_file;
    if(if_in_file){
        output_file.open(file_output_path);
        if(!output_file){
            return (int)ErrorCodes::kInOutError;
        }
    }

    bool first_line = true;
    while(unparsed.getline(line, kBufferSize)){
        if(!first_line){
            if(!OutputString("\n", output_file, if_in_file)){
                return (int)ErrorCodes::kInOutError;
            }
        }
        first_line = false;
        for(int i=0; line[i]!='\0'; i++){
            if(line[i]=='{' && line[i+1]=='{'){
                char key[kMaxLineSize], value[kMaxLineSize];
                if(!ExtractPlaceholder(line, i, key)){
                    return (int)ErrorCodes::kInvalidTemplate;
                }
                if(!FindValueForKey(key, data_pairs, num_pairs, value)){
                    return (int)ErrorCodes::kUndefinedKey;
                }
                if(!OutputString(value, output_file, if_in_file)){
                    return (int)ErrorCodes::kInOutError;
                }
                i++;
            }else{
                char c[2] = {line[i], '\0'};
                if(!OutputString(c, output_file, if_in_file)){
                    return (int)ErrorCodes::kInOutError;
                }
            }
        }
    }
    return (int)ErrorCodes::kSuccess;
}

void GetFilePath(int argc, char* argv[], char** path_to_file, const char* which_file){
    for (int i=1; i<argc; i++){
        if (strcmp(which_file, "template")==0){
            if(strcmp(argv[i], "-t")==0){
                *path_to_file = argv[i+1];
            }
            else if (strncmp(argv[i], "--template=", 11) == 0) {
                *path_to_file = argv[i] + 11;
            }
        }
        else if(strcmp(which_file, "data")==0){
            if(strcmp(argv[i], "-d")==0){
                *path_to_file = argv[i+1];
            }
            else if (strncmp(argv[i], "--data=", 7) == 0) {
                *path_to_file = argv[i] + 7;
            }
        }
        else if(strcmp(which_file, "output")==0){
            if(strcmp(argv[i], "-o")==0){
                *path_to_file = argv[i+1];
            }
            else if (strncmp(argv[i], "--output=", 9) == 0) {
                *path_to_file = argv[i] + 9;
            }
        }
    }
}

int main(int argc, char* argv[]) {
    char* placeholder_pathname;
    char* data_pathname;
    char* output_pathname = nullptr;
    bool if_output_file = true;
    int parse_code;

    GetFilePath(argc, argv, &data_pathname, "data");
    GetFilePath(argc, argv, &placeholder_pathname, "template");
    GetFilePath(argc, argv, &output_pathname, "output");
    if (output_pathname==nullptr) {
        if_output_file = false;
    }

    std::ifstream data(data_pathname);
    if (!data) {
        return (int)ErrorCodes::kInOutError;
    }

    std::ifstream placeholder(placeholder_pathname);
    if (!placeholder) {
        return (int)ErrorCodes::kInOutError;
    }

    int num_pairs = 0;
    KeyValue* data_map = GetPairs(data, &num_pairs);

    parse_code = Parser(placeholder, data_map, if_output_file, num_pairs, output_pathname);
    return parse_code;
}