#include <iostream>
#include <string>
#include <cstring>
#include <cstdio>
#include <limits.h>
#include "HammingArchive.h"
#include "parser.h"

int main(int argc, char* argv[]) {
    HammingParser parser;

	CommandLineCommands cmd = parser.Parser(argc, argv);

	if(!cmd.create && cmd.name.empty()){
		std::cout << "Specify which archive do you want to work with!" << std::endl;
		return 1;
	}

	if (cmd.name.find(".haf") == std::string::npos) {
		cmd.name += ".haf";
	}

	HammingArchive archive(cmd.name);

	if (cmd.create) {
		archive.Create(cmd.just_files);
	} 
	else {
		ReadFooter(archive);
    }

	if(!cmd.append.empty()){
		archive.Append(cmd.append);
	}
	if(!cmd.to_delete.empty()){
		archive.Delete(cmd.to_delete);
	}
	if(!cmd.to_merge1.empty() && !cmd.to_merge2.empty()){
		archive.ConcatenateArchives(cmd.to_merge1, cmd.to_merge2, cmd.name);
	}
	if(cmd.extract_flag){
		archive.Extract(cmd.to_extract);
	}
	if(cmd.list){
		archive.List();
	}

	return 0;
}
