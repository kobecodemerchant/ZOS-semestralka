#include "integrity_checker.hpp"

namespace fat {

IntegrityChecker::IntegrityChecker(DiskImage& disk, FatTable& table, DirectoryStore& directories)
    : disk_(disk), table_(table), directories_(directories) {}

void IntegrityChecker::visit(const Entry& entry, std::vector<bool>& used,
                             std::vector<Entry>& pending) {
    const auto clusters = table_.chain(entry.first);
    for (uint32_t cluster : clusters) {
        if (used[cluster]) {
            throw Error("FS CORRUPTED: cluster shared by multiple entries");
        }
        used[cluster] = true;
    }
    if (!entry.directory) {
        if (entry.size > disk_.size() || clusters.size() != clustersFor(entry.size)) {
            throw Error("FS CORRUPTED: file size does not match FAT chain");
        }
        return;
    }
    if (entry.size != 0) {
        throw Error("FS CORRUPTED: directory size must be zero");
    }
    for (const Located& child : directories_.children(entry)) {
        pending.push_back(child.entry);
    }
}

void IntegrityChecker::validate() {
    std::vector<bool> used(disk_.clusterCount(), false);
    std::vector<Entry> pending{DirectoryStore::root().entry};
    // Iterativní průchod nespotřebovává zásobník volání podle hloubky adresářů.
    while (!pending.empty()) {
        const Entry entry = pending.back();
        pending.pop_back();
        visit(entry, used, pending);
    }
    for (uint32_t cluster = 0; cluster < disk_.clusterCount(); ++cluster) {
        if (table_.at(cluster) != freeCluster && !used[cluster]) {
            throw Error("FS CORRUPTED: orphan cluster");
        }
    }
}

} // namespace fat
