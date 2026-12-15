#include "disk_image.hpp"
#include "binary_codec.hpp"

#include <algorithm>
#include <filesystem>
#include <utility>

namespace fat {
namespace {
constexpr std::array<unsigned char, 8> diskSignature = {'Z', 'O', 'S', 'F', 'A', 'T', '2', 0};
}

DiskImage::DiskImage(std::string path) : path_(std::move(path)) {}

bool DiskImage::open() {
    std::error_code error;
    if (!std::filesystem::is_regular_file(path_, error)) {
        return false;
    }
    stream_.open(path_, std::ios::in | std::ios::out | std::ios::binary);
    if (!stream_) {
        return false;
    }
    stream_.seekg(0, std::ios::end);
    const auto length = stream_.tellg();
    if (length < static_cast<std::streamoff>(headerSize)) {
        return false;
    }
    size_ = static_cast<uint64_t>(length);
    Header header{};
    read(0, header.data(), header.size());
    if (!validHeader(header)) {
        return false;
    }
    clusterCount_ = BinaryCodec::read32(header.data() + 24);
    dataOffset_ = BinaryCodec::read64(header.data() + 32);
    return true;
}

bool DiskImage::validHeader(const Header& header) const {
    const uint32_t count = BinaryCodec::read32(header.data() + 24);
    const uint64_t offset = BinaryCodec::read64(header.data() + 32);
    if (!std::equal(diskSignature.begin(), diskSignature.end(), header.begin()) ||
        BinaryCodec::read32(header.data() + 8) != 1 ||
        BinaryCodec::read32(header.data() + 12) != clusterSize ||
        BinaryCodec::read64(header.data() + 16) != size_ ||
        BinaryCodec::read32(header.data() + 28) != 0) {
        return false;
    }
    if (size_ > maxImageSize || count == 0 ||
        offset != headerSize + uint64_t(count) * 4 || offset > size_ ||
        uint64_t(count) * clusterSize > size_ - offset) {
        return false;
    }
    for (size_t i = 40; i < header.size(); ++i) {
        if (header[i] != 0) {
            return false;
        }
    }
    return true;
}

DiskImage::Header DiskImage::makeHeader() const {
    Header header{};
    std::copy(diskSignature.begin(), diskSignature.end(), header.begin());
    BinaryCodec::write32(header.data() + 8, 1);
    BinaryCodec::write32(header.data() + 12, clusterSize);
    BinaryCodec::write64(header.data() + 16, size_);
    BinaryCodec::write32(header.data() + 24, clusterCount_);
    BinaryCodec::write64(header.data() + 32, dataOffset_);
    return header;
}

void DiskImage::create(uint64_t bytes) {
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path_, error);
    if (!error && std::filesystem::exists(status) && !std::filesystem::is_regular_file(status)) {
        throw Error("CANNOT CREATE FILE");
    }
    if (stream_.is_open()) {
        stream_.close();
    }
    stream_.clear();
    stream_.open(path_, std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);
    if (!stream_) {
        throw Error("CANNOT CREATE FILE");
    }
    size_ = bytes;
    clusterCount_ = static_cast<uint32_t>((bytes - headerSize) / (clusterSize + 4));
    dataOffset_ = headerSize + uint64_t(clusterCount_) * 4;
    const char zero = 0;
    write(size_ - 1, &zero, 1);
    const Header header = makeHeader();
    write(0, header.data(), header.size());
}

void DiskImage::validateRange(uint64_t offset, size_t count) const {
    if (offset > size_ || count > size_ - offset) {
        throw Error("FS CORRUPTED: access outside image");
    }
}

void DiskImage::read(uint64_t offset, void* data, size_t count) {
    validateRange(offset, count);
    stream_.clear();
    stream_.seekg(static_cast<std::streamoff>(offset));
    stream_.read(static_cast<char*>(data), static_cast<std::streamsize>(count));
    if (!stream_) {
        throw Error("IO ERROR: cannot read image");
    }
}

void DiskImage::write(uint64_t offset, const void* data, size_t count) {
    validateRange(offset, count);
    stream_.clear();
    stream_.seekp(static_cast<std::streamoff>(offset));
    stream_.write(static_cast<const char*>(data), static_cast<std::streamsize>(count));
    if (!stream_) {
        throw Error("IO ERROR: cannot write image");
    }
}

void DiskImage::flush() {
    stream_.flush();
    if (!stream_) {
        throw Error("IO ERROR: cannot flush image");
    }
}

void DiskImage::clearCluster(uint32_t cluster) {
    std::array<char, clusterSize> zero{};
    write(clusterOffset(cluster), zero.data(), zero.size());
}

uint64_t DiskImage::clusterOffset(uint32_t cluster) const {
    if (cluster >= clusterCount_) {
        throw Error("FS CORRUPTED: invalid cluster");
    }
    return dataOffset_ + uint64_t(cluster) * clusterSize;
}

uint64_t DiskImage::size() const {
    return size_;
}

uint32_t DiskImage::clusterCount() const {
    return clusterCount_;
}

bool DiskImage::isSameFile(const std::string& path) const {
    std::error_code error;
    if (std::filesystem::equivalent(path_, path, error) && !error) {
        return true;
    }
    error.clear();
    const auto target = std::filesystem::weakly_canonical(path, error);
    if (error) {
        return false;
    }
    const auto image = std::filesystem::weakly_canonical(path_, error);
    return !error && target == image;
}

} // namespace fat
