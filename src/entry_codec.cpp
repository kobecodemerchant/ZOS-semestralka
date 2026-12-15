#include "entry_codec.hpp"
#include "binary_codec.hpp"

#include <algorithm>

namespace fat {

bool EntryCodec::validPart(const std::string& part) {
    const std::string punctuation = "!#$%&'()-@^_`{}~";
    for (char c : part) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        const bool digit = c >= '0' && c <= '9';
        if (!letter && !digit && punctuation.find(c) == std::string::npos) {
            return false;
        }
    }
    return true;
}

void EntryCodec::validateName(const std::string& name) {
    const size_t dot = name.find('.');
    const std::string base = name.substr(0, dot);
    std::string extension;
    if (dot != std::string::npos) {
        extension = name.substr(dot + 1);
        if (extension.empty()) {
            throw Error("INVALID NAME: expected ASCII 8.3 name");
        }
    }
    if (base.empty() || base.size() > 8 || extension.size() > 3 ||
        !validPart(base) || !validPart(extension)) {
        throw Error("INVALID NAME: expected ASCII 8.3 name");
    }
}

std::string EntryCodec::readPart(const unsigned char* bytes, size_t count) {
    std::string value;
    bool padding = false;
    for (size_t i = 0; i < count; ++i) {
        if (bytes[i] == 0) {
            padding = true;
        } else {
            if (padding) {
                throw Error("FS CORRUPTED: invalid name padding");
            }
            value += static_cast<char>(bytes[i]);
        }
    }
    return value;
}

bool EntryCodec::isEmpty(const unsigned char* bytes) {
    if (bytes[0] != 0) {
        return false;
    }
    for (size_t i = 0; i < entrySize; ++i) {
        if (bytes[i] != 0) {
            throw Error("FS CORRUPTED: malformed empty entry");
        }
    }
    return true;
}

Entry EntryCodec::decode(const unsigned char* bytes) {
    std::string name = readPart(bytes, 8);
    const std::string extension = readPart(bytes + 8, 3);
    if (!extension.empty()) {
        name += "." + extension;
    }
    try {
        validateName(name);
    } catch (const Error&) {
        throw Error("FS CORRUPTED: invalid name");
    }
    if (bytes[11] != 0 || (bytes[12] != 1 && bytes[12] != 2) ||
        bytes[13] != 0 || bytes[14] != 0 || bytes[15] != 0 ||
        BinaryCodec::read32(bytes + 28) != 0) {
        throw Error("FS CORRUPTED: invalid directory entry");
    }
    return {name, bytes[12] == 2, BinaryCodec::read32(bytes + 16),
            BinaryCodec::read64(bytes + 20)};
}

EntryCodec::Bytes EntryCodec::encode(const Entry& entry) {
    validateName(entry.name);
    Bytes bytes{};
    const size_t dot = entry.name.find('.');
    const std::string base = entry.name.substr(0, dot);
    std::copy(base.begin(), base.end(), bytes.begin());
    if (dot != std::string::npos) {
        const std::string extension = entry.name.substr(dot + 1);
        std::copy(extension.begin(), extension.end(), bytes.begin() + 8);
    }
    bytes[12] = 1;
    if (entry.directory) {
        bytes[12] = 2;
    }
    BinaryCodec::write32(bytes.data() + 16, entry.first);
    BinaryCodec::write64(bytes.data() + 20, entry.size);
    return bytes;
}

} // namespace fat
