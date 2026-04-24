#pragma once

#include <iostream>
#include <vector>
#include <string>

struct CommandLineCommands{
	bool create = false;
	std::string name;
    std::string directory;
	bool list = false;
	std::vector<std::string> to_extract;
    bool extract_flag = false;
	std::vector<std::string> just_files;
	std::string append;
	std::string to_delete;
	std::string to_merge1;
	std::string to_merge2;
};

class HammingParser{
    public:
        CommandLineCommands Parser(int argc, char* argv[]);
};