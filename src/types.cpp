#include "types.hpp"

namespace fat {

Error::Error(const std::string& message, ErrorCode code)
    : std::runtime_error(message), code_(code) {}

ErrorCode Error::code() const {
    return code_;
}

} // namespace fat
