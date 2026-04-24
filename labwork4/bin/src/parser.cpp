#include <string>
#include <cstring>
#include <stdexcept>
#include "parser.h"

static bool IsNotCommand(char* argv_i){
	if(strcmp(argv_i, "-c")!=0 && strcmp(argv_i, "-f")!=0 && strcmp(argv_i, "-l")!=0 && strcmp(argv_i, "-a")!=0 && 
		strcmp(argv_i, "-d")!=0 && strcmp(argv_i, "-A")!=0 && strcmp(argv_i, "-x")!=0 && strcmp(argv_i, "--create")!=0 && 
		strncmp(argv_i, "--file=", 7)!=0 && strcmp(argv_i, "--list")!=0 && strcmp(argv_i, "--append")!=0 && strcmp(argv_i, "--delete")!=0 && 
		strcmp(argv_i, "--concatenate")!=0 && strcmp(argv_i, "--extract")!=0){
			return true;
	}
	else{
		return false;
	}
}

CommandLineCommands HammingParser::Parser(int argc, char* argv[]) {
    CommandLineCommands command_line = {};

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
 
        if (strcmp(a, "-c") == 0 || strcmp(a, "--create") == 0) {
            command_line.create = true;
        }
        else if (strncmp(a, "--file=", 7) == 0) {
            command_line.name = std::string(a + 7);
        }
        else if (strcmp(a, "-f") == 0) {
            if (i + 1 >= argc) throw std::runtime_error("-f requires an argument");
            command_line.name = argv[++i];
        }
        else if (strcmp(a, "-l") == 0 || strcmp(a, "--list") == 0) {
            command_line.list = true;
        }
        else if (strcmp(a, "-a") == 0 || strcmp(a, "--append") == 0) {
            if (i + 1 >= argc) throw std::runtime_error("-a/--append requires an argument");
            command_line.append = argv[++i];
        }
        else if (strcmp(a, "-d") == 0 || strcmp(a, "--delete") == 0) {
            if (i + 1 >= argc) throw std::runtime_error("-d/--delete requires an argument");
            command_line.to_delete = argv[++i];
        }
        else if (strcmp(a, "-A") == 0 || strcmp(a, "--concatenate") == 0) {
            if (i + 2 >= argc) throw std::runtime_error("-A/--concatenate requires two arguments");
            command_line.to_merge1 = argv[++i];
            command_line.to_merge2 = argv[++i];
        }
        else if (strcmp(a, "-x") == 0 || strcmp(a, "--extract") == 0) {
            command_line.extract_flag = true;
            int j = i + 1;
            for (; j < argc && IsNotCommand(argv[j]); ++j) {
                command_line.to_extract.push_back(argv[j]);
            }
            i = j - 1;
        }
        else {
            command_line.just_files.push_back(argv[i]);
        }
    }

    return command_line;
}