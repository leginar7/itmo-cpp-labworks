#pragma once

#include <iostream>
#include <vector>
#include <string>
#include "HammingCodec.h"

enum CopyMode{
	kFromDisk,
	kFromArchive
};

struct ArchiveEntry{
    std::string name;
    uint64_t initial_size;
    uint64_t encoded_size;
    uint64_t position;
};

class HammingArchive{
    private:
        std::string name_;
        std::vector<ArchiveEntry> files_;
        HammingCodec codec_;

        friend ArchiveEntry WriteOneFile(const std::string& cur_name, std::ostream& arch, HammingArchive& archive_model, CopyMode mode, std::istream* archive_source);
        friend void SaveFooter(HammingArchive& archive_model, std::ostream& file);
        friend uint64_t ReadFooter(HammingArchive& archive_model);
        friend void CopyFromArch(const std::string& dest_name, const std::string& origin_name, HammingArchive& archive_model, const ArchiveEntry& entry);
        friend void WriteFromDisk(std::string cur_name, ArchiveEntry& entry, HammingArchive& archive_model, std::ostream& dest);
        friend void WriteFromArchive(std::istream* archive_source, const std::string& cur_name, HammingArchive& archive_model, ArchiveEntry& entry, std::ostream& dest);
        friend std::vector<ArchiveEntry> MergeTwoArchives(HammingArchive& archive1, HammingArchive& archive2, const std::string& result_name);
        friend void CopyUniqueFromSecond(HammingArchive& archive2, std::vector<ArchiveEntry>& merged_files, std::ofstream& result, std::ifstream& source2);
    public: 
        HammingArchive(const std::string& name);

        void Create(const std::vector<std::string>& files_to_arch);
        void Append(const std::string& file);
        void Delete(const std::string& file);
        void Extract(const std::vector<std::string>& files_to_extract);
        void List();
        void ConcatenateArchives(const std::string& archive1_name, const std::string& archive2_name, const std::string& result_name);
};