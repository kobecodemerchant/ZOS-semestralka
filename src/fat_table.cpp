#include "fat_table.hpp"
#include "binary_codec.hpp"

#include <algorithm>
#include <array>
#include <set>

namespace fat {

FatTable::FatTable(DiskImage& disk) : disk_(disk) {}

void FatTable::load() {
    entries_.resize(disk_.clusterCount());
    std::vector<unsigned char> bytes(entries_.size() * 4);
    disk_.read(headerSize, bytes.data(), bytes.size());
    for (size_t i = 0; i < entries_.size(); ++i) {
        entries_[i] = BinaryCodec::read32(bytes.data() + i * 4);
    }
}

void FatTable::format() {
    entries_.assign(disk_.clusterCount(), freeCluster);
    entries_[0] = endOfChain;
    std::vector<unsigned char> bytes(entries_.size() * 4);
    for (size_t i = 0; i < entries_.size(); ++i) {
        BinaryCodec::write32(bytes.data() + i * 4, entries_[i]);
    }
    disk_.write(headerSize, bytes.data(), bytes.size());
    disk_.clearCluster(0);
}

uint32_t FatTable::at(uint32_t cluster) const {
    if (cluster >= entries_.size()) {
        throw Error("FS CORRUPTED: invalid cluster");
    }
    return entries_[cluster];
}

std::vector<uint32_t> FatTable::chain(uint32_t first) const {
    std::vector<uint32_t> result;
    std::set<uint32_t> visited;
    uint32_t cluster = first;
    while (cluster != endOfChain) {
        const uint32_t next = at(cluster);
        if (!visited.insert(cluster).second) {
            throw Error("FS CORRUPTED: FAT cycle");
        }
        if (next == freeCluster) {
            throw Error("FS CORRUPTED: chain references free cluster");
        }
        result.push_back(cluster);
        cluster = next;
    }
    return result;
}

void FatTable::set(uint32_t cluster, uint32_t next) {
    at(cluster);
    std::array<unsigned char, 4> bytes{};
    BinaryCodec::write32(bytes.data(), next);
    disk_.write(headerSize + uint64_t(cluster) * 4, bytes.data(), bytes.size());
    entries_[cluster] = next;
}

void FatTable::link(const std::vector<uint32_t>& clusters) {
    for (size_t i = 0; i < clusters.size(); ++i) {
        uint32_t next = endOfChain;
        if (i + 1 < clusters.size()) {
            next = clusters[i + 1];
        }
        set(clusters[i], next);
    }
}

size_t FatTable::freeCount() const {
    return static_cast<size_t>(std::count(entries_.begin(), entries_.end(), freeCluster));
}

std::vector<uint32_t> FatTable::allocate(size_t count) {
    if (freeCount() < count) {
        throw Error("NOT ENOUGH SPACE");
    }
    std::vector<uint32_t> result;
    for (uint32_t cluster = 1; cluster < entries_.size() && result.size() < count; ++cluster) {
        if (entries_[cluster] == freeCluster) {
            result.push_back(cluster);
        }
    }
    try {
        for (uint32_t cluster : result) {
            disk_.clearCluster(cluster);
        }
        link(result);
    } catch (const Error&) {
        // Částečně propojený řetězec by zůstal bez vlastníka.
        discard(result);
        throw;
    }
    return result;
}

void FatTable::discard(const std::vector<uint32_t>& clusters) {
    for (uint32_t cluster : clusters) {
        try {
            set(cluster, freeCluster);
        } catch (const Error&) {
            // Úklid je jen pokus; volající ohlásí původní příčinu selhání.
        }
    }
}

void FatTable::release(uint32_t first) {
    const auto clusters = chain(first);
    for (uint32_t cluster : clusters) {
        set(cluster, freeCluster);
    }
}

std::vector<uint32_t> FatTable::contiguousRange(const std::vector<uint32_t>& owned) const {
    const std::set<uint32_t> reusable(owned.begin(), owned.end());
    std::vector<uint32_t> range;
    for (uint32_t cluster = 1; cluster < entries_.size(); ++cluster) {
        if (entries_[cluster] == freeCluster || reusable.count(cluster) != 0) {
            range.push_back(cluster);
            if (range.size() == owned.size()) {
                return range;
            }
        } else {
            range.clear();
        }
    }
    throw Error("NOT ENOUGH CONTIGUOUS SPACE");
}

} // namespace fat
