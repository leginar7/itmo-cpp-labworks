#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <limits.h>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <system_error>
#include "HammingArchive.h"
#include "HammingCodec.h"

const int kBufferSize = 4096;

HammingArchive::HammingArchive(const std::string& archive_name) : name_(archive_name) {}

void WriteFromDisk(std::string cur_name, ArchiveEntry& entry, HammingArchive& archive_model, std::ostream& dest){
    std::ifstream cur_file(cur_name, std::ios::binary | std::ios::ate);

    entry.initial_size = cur_file.tellg();
    cur_file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(kBufferSize);

    while (cur_file) {
        cur_file.read(reinterpret_cast<char*>(buffer.data()), kBufferSize);
        std::streamsize bytes_read = cur_file.gcount();
        if (bytes_read <= 0) break;

        std::vector<uint16_t> encoded = archive_model.codec_.Encode(
            std::vector<uint8_t>(buffer.begin(), buffer.begin() + bytes_read)
        );

        dest.write(reinterpret_cast<char*>(encoded.data()), encoded.size() * sizeof(uint16_t));
    }
}

void WriteFromArchive(std::istream* archive_source, const std::string& cur_name, HammingArchive& archive_model, ArchiveEntry& entry, std::ostream& dest){
    const ArchiveEntry* origin = nullptr;
    for (const auto& e : archive_model.files_) {
        if (e.name == cur_name) {
            origin = &e;
            break;
        }
    }

    entry.initial_size = origin->initial_size;

    archive_source->seekg(origin->position, std::ios::beg);

    uint64_t bytes_left = origin->encoded_size;
    std::vector<char> buffer(kBufferSize);

    while (bytes_left > 0) {
        uint64_t chunk = std::min<uint64_t>(buffer.size(), bytes_left);
        archive_source->read(buffer.data(), chunk);
        std::streamsize read_now = archive_source->gcount();
        if (read_now <= 0) break;

        dest.write(buffer.data(), read_now);
        bytes_left -= read_now;
    }
}

std::string GetFileNameOnly(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) return path;
    return path.substr(pos + 1);
}

ArchiveEntry WriteOneFile(const std::string& cur_name, std::ostream& dest, HammingArchive& archive_model, CopyMode mode, std::istream* archive_source = nullptr) {
    ArchiveEntry entry;
    entry.name = GetFileNameOnly(cur_name);
    auto pos_before_sp = dest.tellp();
	uint64_t pos_before = static_cast<uint64_t>(pos_before_sp);
	entry.position = pos_before;
    entry.position = pos_before;

    if (mode == CopyMode::kFromDisk) {
        WriteFromDisk(cur_name, entry, archive_model, dest);
    } 
    else if (mode == CopyMode::kFromArchive) {
        WriteFromArchive(archive_source, cur_name, archive_model, entry, dest);
    }

    auto pos_after_sp = dest.tellp();
	uint64_t pos_after = static_cast<uint64_t>(pos_after_sp);
	entry.encoded_size = pos_after - pos_before;

    return entry;
}

void WriteUint64(std::vector<uint8_t>& out, uint64_t value) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&value);
    out.insert(out.end(), p, p + sizeof(uint64_t));
}

void WriteToRawFooter(const ArchiveEntry& e, std::vector<uint8_t>& footer_raw){
    WriteUint64(footer_raw, e.name.size());
    footer_raw.insert(footer_raw.end(), reinterpret_cast<const uint8_t*>(e.name.data()), reinterpret_cast<const uint8_t*>(e.name.data()) + e.name.size());
    WriteUint64(footer_raw, e.initial_size);
    WriteUint64(footer_raw, e.encoded_size);
    WriteUint64(footer_raw, e.position);
}



uint64_t ReadUint64(const std::vector<uint8_t>& data, size_t& offset){
    uint64_t value = 0;
    std::memcpy(&value, data.data() + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    return value;
}

uint64_t ReadEncodedFooterLength(const std::string& filename, HammingCodec& codec) {
    std::ifstream file(filename, std::ios::binary);

    file.seekg(-8 * sizeof(uint16_t), std::ios::end);

    std::vector<uint16_t> encoded_footer_len(8);
    file.read(reinterpret_cast<char*>(encoded_footer_len.data()), 8 * sizeof(uint16_t));

    std::vector<uint8_t> decoded = codec.Decode(encoded_footer_len);

    uint64_t footer_bytes = 0;
    std::memcpy(&footer_bytes, decoded.data(), 8);

    return footer_bytes;
}

std::vector<uint8_t> ReadFullEncodedFooter(const std::string& filename, uint64_t footer_bytes, HammingCodec& codec){
    std::ifstream file(filename, std::ios::binary);

    std::vector<uint16_t> encoded_footer(footer_bytes / sizeof(uint16_t));

    file.seekg(-(static_cast<std::streamoff>(footer_bytes) + 16), std::ios::end);
    file.read(reinterpret_cast<char*>(encoded_footer.data()),
              static_cast<std::streamsize>(footer_bytes));

    return codec.Decode(encoded_footer);
}

void DecodeFooterEntries(std::vector<uint8_t>& raw, std::vector<ArchiveEntry>& entries) {
    size_t offset = 0;

    uint64_t count = ReadUint64(raw, offset);
    entries.clear();
    entries.reserve(count);

    for (uint64_t i = 0; i < count; ++i) {
        ArchiveEntry e;

        uint64_t name_len = ReadUint64(raw, offset);
        e.name = std::string(reinterpret_cast<const char*>(raw.data() + offset), name_len);
        offset += name_len;

        e.initial_size = ReadUint64(raw, offset);
        e.encoded_size = ReadUint64(raw, offset);
        e.position     = ReadUint64(raw, offset);

        entries.push_back(e);
    }
}

uint64_t ReadFooter(HammingArchive& archive_model) {
    uint64_t footer_bytes = ReadEncodedFooterLength(archive_model.name_, archive_model.codec_);

    std::vector<uint8_t> footer_raw = ReadFullEncodedFooter(archive_model.name_, footer_bytes, archive_model.codec_);

    DecodeFooterEntries(footer_raw, archive_model.files_);

    return footer_bytes;
}

void HammingArchive::Create(const std::vector<std::string>& files_to_arch){
	std::ofstream arch(name_, std::ios::binary | std::ios::trunc);
	files_.clear();
	for(int i=0; i < files_to_arch.size(); i++){
		ArchiveEntry entry = WriteOneFile(files_to_arch[i], arch, *this, kFromDisk);
		files_.push_back(entry);
	}
	SaveFooter(*this, arch);
}

void HammingArchive::List(){
	for(int i=0; i<files_.size(); i++){
		std::cout << files_[i].name << std::endl;
	}
}

void HammingArchive::Append(const std::string& file){
	uint64_t footer_size = ReadFooter(*this);
	std::fstream arch(name_, std::ios::binary | std::ios::in | std::ios::out);
	
	arch.clear();
	arch.seekp(0, std::ios::end);

	ArchiveEntry entry = WriteOneFile(file, arch, *this, kFromDisk);
	files_.push_back(entry);

	SaveFooter(*this, arch);
}

void HammingArchive::Delete(const std::string& to_delete){
	ReadFooter(*this);
	std::ifstream old_arch(name_, std::ios::binary);
	std::string new_name = name_ + "_temp";
	std::ofstream new_arch(new_name, std::ios::binary | std::ios::trunc);

	std::vector<ArchiveEntry> new_files;
	for (const auto& e : files_) {
		if (e.name != to_delete) {
			ArchiveEntry copied = WriteOneFile(e.name, new_arch, *this, CopyMode::kFromArchive, &old_arch);
			new_files.push_back(copied);
		}
	}

	files_ = std::move(new_files);
	SaveFooter(*this, new_arch);

	new_arch.close();
	old_arch.close();

	std::remove(name_.c_str());
	std::rename(new_name.c_str(), name_.c_str());
}

void CopyFromArch(const std::string& dest_name, const std::string& origin_name, HammingArchive& archive_model, const ArchiveEntry& entry){
    std::ofstream destination(dest_name, std::ios::binary);

    std::ifstream origin(origin_name, std::ios::binary);

    origin.seekg(static_cast<std::streamoff>(entry.position), std::ios::beg);

    size_t num_elements = static_cast<size_t>(entry.encoded_size / sizeof(uint16_t));
    std::vector<uint16_t> encoded(num_elements);

    origin.read(reinterpret_cast<char*>(encoded.data()), static_cast<std::streamsize>(entry.encoded_size));

    std::vector<uint8_t> decoded = archive_model.codec_.Decode(encoded);

    destination.write(reinterpret_cast<const char*>(decoded.data()), static_cast<std::streamsize>(decoded.size()));
}

void HammingArchive::Extract(const std::vector<std::string>& files_to_extract = {}) {
    ReadFooter(*this);

    std::filesystem::path cwd = std::filesystem::current_path();

    for (const auto& e : this->files_) {
        if (files_to_extract.empty() || std::find(files_to_extract.begin(), files_to_extract.end(), e.name) != files_to_extract.end()) {

            std::string entry_name = e.name;
            while (!entry_name.empty() && (entry_name[0] == '/' || entry_name[0] == '\\')) {
                entry_name.erase(0, 1);
            }

            std::filesystem::path full_path = cwd / entry_name;

            if (full_path.has_parent_path()) {
                std::error_code ec;
                std::filesystem::create_directories(full_path.parent_path(), ec);
                if (ec) {
                    throw std::runtime_error("Failed to create directories for extraction: " + ec.message());
                }
            }

            CopyFromArch(full_path.string(), this->name_, *this, e);
        }
    }
}

void CopyUniqueFromSecond(HammingArchive& archive2, std::vector<ArchiveEntry>& merged_files, std::ofstream& result, std::ifstream& source2){
    for (const auto& e : archive2.files_) {

        bool exists = false;
        for (const auto& f : merged_files) {
            if (f.name == e.name) {
                exists = true;
                break;
            }
        }

        if (!exists) {
            ArchiveEntry copied =
                WriteOneFile(e.name, result, archive2, CopyMode::kFromArchive, &source2);
            merged_files.push_back(copied);
        }
    }
}


std::vector<ArchiveEntry> MergeTwoArchives(HammingArchive& archive1, HammingArchive& archive2, const std::string& result_name){
    std::vector<ArchiveEntry> merged_files;
    std::ofstream result(result_name, std::ios::binary | std::ios::trunc);

    std::ifstream source1(archive1.name_, std::ios::binary);
    for (const auto& e : archive1.files_) {
        ArchiveEntry copied =
            WriteOneFile(e.name, result, archive1, CopyMode::kFromArchive, &source1);
        merged_files.push_back(copied);
    }

    std::ifstream source2(archive2.name_, std::ios::binary);
    CopyUniqueFromSecond(archive2, merged_files, result, source2);

    return merged_files;
}


void HammingArchive::ConcatenateArchives(const std::string& archive1_name, const std::string& archive2_name, const std::string& result_name){
    HammingArchive archive1(archive1_name);
    HammingArchive archive2(archive2_name);

    ReadFooter(archive1);
    ReadFooter(archive2);

    std::vector<ArchiveEntry> merged_files = MergeTwoArchives(archive1, archive2, result_name);

    std::ofstream result(result_name, std::ios::binary | std::ios::trunc);
    HammingArchive result_archive(result_name);

    result_archive.files_ = std::move(merged_files);
    SaveFooter(result_archive, result);
}
