#include "filesystem.hpp"
#include "host_files.hpp"
#include "integrity_checker.hpp"

namespace fat {

FileSystem::FileSystem(const std::string& image)
    : disk_(image), table_(disk_), directories_(disk_, table_),
      paths_(directories_), files_(disk_, table_) {
    mount();
}

void FileSystem::mount() {
    try {
        if (!disk_.open()) {
            return;
        }
        table_.load();
        formatted_ = true;
        IntegrityChecker checker(disk_, table_, directories_);
        checker.validate();
    } catch (const Error& error) {
        damage_ = error.what();
    }
}

void FileSystem::requireReady() const {
    if (!formatted_) {
        throw Error("NOT FORMATTED");
    }
    if (!damage_.empty()) {
        throw Error(damage_ + "; use format");
    }
}

uint64_t FileSystem::parseSize(const std::string& size) {
    const std::string message = "INVALID SIZE: expected 1MB..600MB";
    if (size.size() < 3 || size.substr(size.size() - 2) != "MB") {
        throw Error(message);
    }
    const std::string number = size.substr(0, size.size() - 2);
    if (number.empty() || number.size() > 3) {
        throw Error(message);
    }
    for (char digit : number) {
        if (digit < '0' || digit > '9') {
            throw Error(message);
        }
    }
    const unsigned mb = static_cast<unsigned>(std::stoul(number));
    if (mb < 1 || mb > 600) {
        throw Error(message);
    }
    return uint64_t(mb) * 1000000;
}

void FileSystem::format(const std::string& size) {
    const uint64_t bytes = parseSize(size);
    formatted_ = false;
    try {
        disk_.create(bytes);
        table_.format();
        disk_.flush();
    } catch (const Error&) {
        throw Error("CANNOT CREATE FILE");
    }
    paths_.reset();
    damage_.clear();
    formatted_ = true;
}

void FileSystem::createFile(const Destination& target, const std::vector<char>& data) {
    directories_.ensureCapacity(target.parent.entry, clustersFor(data.size()));
    insertCreated(target, files_.create(data));
    disk_.flush();
}

void FileSystem::insertCreated(const Destination& target, const Entry& entry) {
    try {
        directories_.insert(target, entry);
    } catch (const Error&) {
        // Bez adresářové položky by clustery osiřely a příští připojení by obraz odmítlo.
        table_.discard(table_.chain(entry.first));
        throw;
    }
}

void FileSystem::copy(const std::string& source, const std::string& target) {
    requireReady();
    const Located from = paths_.file(source);
    const Destination to = paths_.destination(target);
    createFile(to, files_.read(from.entry));
}

void FileSystem::move(const std::string& source, const std::string& target) {
    requireReady();
    Located from = paths_.file(source);
    const Destination to = paths_.destination(target);
    const Located oldParent = paths_.parent(source);
    from.entry.name = to.name;
    // Přejmenování ve stejném adresáři nepotřebuje nový slot ani na plném disku.
    if (oldParent.entry.first == to.parent.entry.first) {
        directories_.write(from.offset, from.entry);
    } else {
        directories_.ensureCapacity(to.parent.entry, 0);
        directories_.insert(to, from.entry);
        directories_.clear(from.offset);
    }
    disk_.flush();
}

void FileSystem::makeDirectory(const std::string& path) {
    requireReady();
    const Destination to = paths_.destination(PathResolver::withoutTrailingSlashes(path));
    directories_.ensureCapacity(to.parent.entry, 1);
    Entry entry;
    entry.directory = true;
    entry.first = table_.allocate(1).front();
    insertCreated(to, entry);
    disk_.flush();
}

void FileSystem::erase(const Located& found) {
    table_.release(found.entry.first);
    directories_.clear(found.offset);
    disk_.flush();
}

void FileSystem::removeFile(const std::string& path) {
    requireReady();
    erase(paths_.file(path));
}

void FileSystem::removeDirectory(const std::string& path) {
    requireReady();
    const Located found = paths_.directory(path);
    if (found.offset == 0) {
        throw Error("CANNOT REMOVE ROOT");
    }
    if (!directories_.children(found.entry).empty()) {
        throw Error("NOT EMPTY");
    }
    if (paths_.isCurrentAncestor(found.entry)) {
        throw Error("DIRECTORY IN USE");
    }
    erase(found);
}

void FileSystem::list(const std::string& path, std::ostream& out) {
    requireReady();
    const Located directory = paths_.directory(path);
    for (const Located& child : directories_.children(directory.entry)) {
        if (child.entry.directory) {
            out << "DIR: ";
        } else {
            out << "FILE: ";
        }
        out << child.entry.name << '\n';
    }
}

void FileSystem::cat(const std::string& path, std::ostream& out) {
    requireReady();
    const auto data = files_.read(paths_.file(path).entry);
    if (!data.empty()) {
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
    }
}

void FileSystem::changeDirectory(const std::string& path) {
    requireReady();
    paths_.changeDirectory(path);
}

std::string FileSystem::currentPath() const {
    requireReady();
    return paths_.currentPath();
}

void FileSystem::info(const std::string& path, std::ostream& out) {
    requireReady();
    const Located found = paths_.source(path);
    out << found.entry.name;
    if (found.entry.directory) {
        out << " - dir - cluster - ";
    } else {
        out << " - file - velikost: " << found.entry.size << "B - ";
    }
    printClusters(table_.chain(found.entry.first), out);
}

void FileSystem::printClusters(const std::vector<uint32_t>& clusters, std::ostream& out) {
    if (clusters.empty()) {
        out << "none";
    }
    for (size_t i = 0; i < clusters.size(); ++i) {
        if (i != 0) {
            out << ',';
        }
        out << clusters[i];
    }
    out << '\n';
}

void FileSystem::requireHostSource(const std::string& path) const {
    HostFiles::requireRegular(path);
    if (disk_.isSameFile(path)) {
        throw Error("INVALID SOURCE: filesystem image");
    }
}

void FileSystem::importFile(const std::string& source, const std::string& target) {
    requireReady();
    const Destination to = paths_.destination(target);
    requireHostSource(source);
    const uint64_t bytes = HostFiles::size(source);
    if (bytes > disk_.size()) {
        throw Error("NOT ENOUGH SPACE");
    }
    directories_.ensureCapacity(to.parent.entry, clustersFor(bytes));
    createFile(to, HostFiles::read(source, bytes));
}

void FileSystem::exportFile(const std::string& source, const std::string& target) {
    requireReady();
    const auto data = files_.read(paths_.file(source).entry);
    if (disk_.isSameFile(target)) {
        throw Error("INVALID TARGET: filesystem image");
    }
    HostFiles::writeNew(target, data);
}

void FileSystem::defrag(const std::string& path) {
    requireReady();
    Located found = paths_.file(path);
    files_.defragment(found.entry);
    directories_.write(found.offset, found.entry);
    disk_.flush();
}

} // namespace fat
