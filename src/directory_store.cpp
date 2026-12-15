#include "directory_store.hpp"
#include "entry_codec.hpp"

#include <array>
#include <set>

namespace fat {

DirectoryStore::DirectoryStore(DiskImage& disk, FatTable& table)
    : disk_(disk), table_(table) {}

Located DirectoryStore::root() {
    return {{"/", true, 0, 0}, 0};
}

std::vector<Located> DirectoryStore::children(const Entry& directory) {
    if (!directory.directory) {
        throw Error("PATH NOT FOUND", ErrorCode::PathNotFound);
    }
    if (directory.first == endOfChain) {
        throw Error("FS CORRUPTED: directory without cluster");
    }
    std::vector<Located> result;
    std::set<std::string> names;
    for (uint32_t cluster : table_.chain(directory.first)) {
        std::array<unsigned char, clusterSize> bytes{};
        disk_.read(disk_.clusterOffset(cluster), bytes.data(), bytes.size());
        for (size_t slot = 0; slot < clusterSize; slot += entrySize) {
            if (EntryCodec::isEmpty(bytes.data() + slot)) {
                continue;
            }
            const Entry entry = EntryCodec::decode(bytes.data() + slot);
            if (!names.insert(entry.name).second) {
                throw Error("FS CORRUPTED: duplicate directory name");
            }
            result.push_back({entry, disk_.clusterOffset(cluster) + slot});
        }
    }
    return result;
}

Located DirectoryStore::lookup(const Entry& directory, const std::string& name) {
    for (const Located& child : children(directory)) {
        if (child.entry.name == name) {
            return child;
        }
    }
    throw Error("PATH NOT FOUND", ErrorCode::PathNotFound);
}

void DirectoryStore::write(uint64_t offset, const Entry& entry) {
    const auto bytes = EntryCodec::encode(entry);
    disk_.write(offset, bytes.data(), bytes.size());
}

void DirectoryStore::clear(uint64_t offset) {
    std::array<char, entrySize> zero{};
    disk_.write(offset, zero.data(), zero.size());
}

uint64_t DirectoryStore::findSlot(const Entry& directory) {
    for (uint32_t cluster : table_.chain(directory.first)) {
        std::array<unsigned char, clusterSize> bytes{};
        disk_.read(disk_.clusterOffset(cluster), bytes.data(), bytes.size());
        for (size_t slot = 0; slot < clusterSize; slot += entrySize) {
            if (EntryCodec::isEmpty(bytes.data() + slot)) {
                return disk_.clusterOffset(cluster) + slot;
            }
        }
    }
    return 0;
}

uint64_t DirectoryStore::reserveSlot(const Entry& directory) {
    const uint64_t slot = findSlot(directory);
    if (slot != 0) {
        return slot;
    }
    const auto clusters = table_.chain(directory.first);
    const auto extra = table_.allocate(1);
    try {
        table_.set(clusters.back(), extra.front());
    } catch (const Error&) {
        // Nepřipojený cluster by nepatřil žádnému adresáři.
        table_.discard(extra);
        throw;
    }
    return disk_.clusterOffset(extra.front());
}

void DirectoryStore::ensureCapacity(const Entry& directory, size_t dataClusters) {
    size_t needed = dataClusters;
    if (findSlot(directory) == 0) {
        ++needed;
    }
    if (needed > table_.freeCount()) {
        throw Error("NOT ENOUGH SPACE");
    }
}

void DirectoryStore::insert(const Destination& target, Entry entry) {
    entry.name = target.name;
    write(reserveSlot(target.parent.entry), entry);
}

} // namespace fat
