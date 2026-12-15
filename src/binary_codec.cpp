#include "binary_codec.hpp"

namespace fat {

uint32_t BinaryCodec::read32(const unsigned char* bytes) {
    uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) {
        value |= uint32_t(bytes[i]) << (8 * i);
    }
    return value;
}

uint64_t BinaryCodec::read64(const unsigned char* bytes) {
    uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) {
        value |= uint64_t(bytes[i]) << (8 * i);
    }
    return value;
}

void BinaryCodec::write32(unsigned char* bytes, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) {
        bytes[i] = static_cast<unsigned char>(value >> (8 * i));
    }
}

void BinaryCodec::write64(unsigned char* bytes, uint64_t value) {
    for (unsigned i = 0; i < 8; ++i) {
        bytes[i] = static_cast<unsigned char>(value >> (8 * i));
    }
}

} // namespace fat
