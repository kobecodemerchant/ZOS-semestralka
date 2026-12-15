#include "path_resolver.hpp"
#include "entry_codec.hpp"

#include <sstream>

namespace fat {

PathResolver::PathResolver(DirectoryStore& directories) : directories_(directories) {}

std::vector<std::string> PathResolver::components(const std::string& path) {
    if (path.empty() || path.find('\0') != std::string::npos) {
        throw Error("INVALID PATH");
    }
    std::vector<std::string> result;
    std::istringstream input(path);
    std::string part;
    while (std::getline(input, part, '/')) {
        if (part.empty()) {
            continue;
        }
        if (part != "." && part != "..") {
            EntryCodec::validateName(part);
        }
        result.push_back(part);
    }
    return result;
}

std::vector<Located> PathResolver::currentStack() {
    std::vector<Located> stack{DirectoryStore::root()};
    for (const std::string& name : current_) {
        stack.push_back(directories_.lookup(stack.back().entry, name));
    }
    return stack;
}

void PathResolver::step(std::vector<Located>& stack, const std::string& component) {
    if (!stack.back().entry.directory) {
        throw Error("PATH NOT FOUND", ErrorCode::PathNotFound);
    }
    if (component == ".") {
        return;
    }
    if (component == "..") {
        if (stack.size() > 1) {
            stack.pop_back();
        }
        return;
    }
    stack.push_back(directories_.lookup(stack.back().entry, component));
}

std::vector<Located> PathResolver::resolveStack(const std::string& path) {
    // Všechna jména ověříme před hledáním prvního adresáře.
    const auto parts = components(path);
    std::vector<Located> stack{DirectoryStore::root()};
    if (path.front() != '/') {
        stack = currentStack();
    }
    for (const std::string& part : parts) {
        step(stack, part);
    }
    if (path.back() == '/' && !stack.back().entry.directory) {
        throw Error("PATH NOT FOUND", ErrorCode::PathNotFound);
    }
    return stack;
}

Located PathResolver::resolve(const std::string& path) {
    return resolveStack(path).back();
}

Located PathResolver::source(const std::string& path) {
    try {
        return resolve(path);
    } catch (const Error& error) {
        if (error.code() == ErrorCode::PathNotFound) {
            throw Error("FILE NOT FOUND");
        }
        throw;
    }
}

Located PathResolver::file(const std::string& path) {
    const Located found = source(path);
    if (found.entry.directory) {
        throw Error("FILE NOT FOUND: expected file");
    }
    return found;
}

Located PathResolver::directory(const std::string& path) {
    const Located found = resolve(path);
    if (!found.entry.directory) {
        throw Error("PATH NOT FOUND: expected directory", ErrorCode::PathNotFound);
    }
    return found;
}

Located PathResolver::parent(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return directory(".");
    }
    if (slash == 0) {
        return DirectoryStore::root();
    }
    return directory(path.substr(0, slash));
}

Destination PathResolver::destination(const std::string& path) {
    const auto parts = components(path);
    if (parts.empty() || path.back() == '/' || parts.back() == "." || parts.back() == "..") {
        resolve(path);
        throw Error("EXIST");
    }
    const Located targetParent = parent(path);
    for (const Located& child : directories_.children(targetParent.entry)) {
        if (child.entry.name == parts.back()) {
            throw Error("EXIST");
        }
    }
    return {targetParent, parts.back()};
}

std::string PathResolver::withoutTrailingSlashes(const std::string& path) {
    std::string trimmed = path;
    while (trimmed.size() > 1 && trimmed.back() == '/') {
        trimmed.pop_back();
    }
    return trimmed;
}

void PathResolver::changeDirectory(const std::string& path) {
    const auto stack = resolveStack(path);
    if (!stack.back().entry.directory) {
        throw Error("PATH NOT FOUND", ErrorCode::PathNotFound);
    }
    current_.clear();
    for (size_t i = 1; i < stack.size(); ++i) {
        current_.push_back(stack[i].entry.name);
    }
}

void PathResolver::reset() {
    current_.clear();
}

std::string PathResolver::currentPath() const {
    std::string path;
    for (const std::string& name : current_) {
        path += "/" + name;
    }
    if (path.empty()) {
        return "/";
    }
    return path;
}

bool PathResolver::isCurrentAncestor(const Entry& entry) {
    for (const Located& ancestor : currentStack()) {
        if (ancestor.entry.first == entry.first) {
            return true;
        }
    }
    return false;
}

} // namespace fat
