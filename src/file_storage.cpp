#include "file_storage.hpp"

#include <algorithm>

namespace fat {

FileStorage::FileStorage(DiskImage& disk, FatTable& table) : disk_(disk), table_(table) {}

std::vector<char> FileStorage::read(const Entry& entry) {
    const auto clusters = table_.chain(entry.first);
    if (entry.size > disk_.size() || clusters.size() != clustersFor(entry.size)) {
        throw Error("FS CORRUPTED: file size does not match FAT chain");
    }
    std::vector<char> data(static_cast<size_t>(entry.size));
    for (size_t i = 0; i < clusters.size(); ++i) {
        const size_t offset = i * clusterSize;
        const size_t count = std::min(static_cast<size_t>(clusterSize), data.size() - offset);
        disk_.read(disk_.clusterOffset(clusters[i]), data.data() + offset, count);
    }
    return data;
}

void FileStorage::write(const std::vector<uint32_t>& clusters, const std::vector<char>& data) {
    for (size_t i = 0; i < clusters.size(); ++i) {
        const size_t offset = i * clusterSize;
        const size_t count = std::min(static_cast<size_t>(clusterSize), data.size() - offset);
        disk_.write(disk_.clusterOffset(clusters[i]), data.data() + offset, count);
    }
}

Entry FileStorage::create(const std::vector<char>& data) {
    const auto clusters = table_.allocate(clustersFor(data.size()));
    try {
        write(clusters, data);
    } catch (const Error&) {
        table_.discard(clusters);
        throw;
    }
    Entry entry;
    entry.size = data.size();
    if (!clusters.empty()) {
        entry.first = clusters.front();
    }
    return entry;
}

bool FileStorage::isContiguous(const std::vector<uint32_t>& clusters) {
    for (size_t i = 1; i < clusters.size(); ++i) {
        if (clusters[i] != clusters[i - 1] + 1) {
            return false;
        }
    }
    return true;
}

void FileStorage::defragment(Entry& entry) {
    const auto old = table_.chain(entry.first);
    if (isContiguous(old)) {
        return;
    }
    const auto target = table_.contiguousRange(old);
    // Obsah načteme před uvolněním: původní a nový rozsah se mohou překrývat.
    const auto data = read(entry);
    table_.release(entry.first);
    for (uint32_t cluster : target) {
        disk_.clearCluster(cluster);
    }
    table_.link(target);
    write(target, data);
    entry.first = target.front();
}

} // namespace fat
