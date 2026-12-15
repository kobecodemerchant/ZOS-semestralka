#include "host_files.hpp"

#include <filesystem>
#include <fstream>

namespace fat {

void HostFiles::requireRegular(const std::string& path) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
        throw Error("FILE NOT FOUND");
    }
}

uint64_t HostFiles::size(const std::string& path) {
    requireRegular(path);
    std::error_code error;
    const uint64_t bytes = std::filesystem::file_size(path, error);
    if (error) {
        throw Error("IO ERROR: cannot determine source size");
    }
    return bytes;
}

std::vector<char> HostFiles::read(const std::string& path, uint64_t expectedSize) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw Error("FILE NOT FOUND");
    }
    std::vector<char> data(static_cast<size_t>(expectedSize));
    if (!data.empty()) {
        input.read(data.data(), static_cast<std::streamsize>(data.size()));
    }
    if (!input) {
        throw Error("IO ERROR: cannot read source");
    }
    return data;
}

void HostFiles::writeNew(const std::string& path, const std::vector<char>& data) {
    std::error_code error;
    const std::filesystem::path target(path);
    std::filesystem::path parent = ".";
    if (target.has_parent_path()) {
        parent = target.parent_path();
    }
    if (!std::filesystem::is_directory(parent, error)) {
        throw Error("PATH NOT FOUND", ErrorCode::PathNotFound);
    }
    const auto status = std::filesystem::symlink_status(target, error);
    if (!error && std::filesystem::exists(status)) {
        throw Error("EXIST");
    }
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw Error("PATH NOT FOUND: cannot create target", ErrorCode::PathNotFound);
    }
    if (!data.empty()) {
        output.write(data.data(), static_cast<std::streamsize>(data.size()));
    }
    output.close();
    if (!output) {
        throw Error("IO ERROR: cannot write target");
    }
}

} // namespace fat
