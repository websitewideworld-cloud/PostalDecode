#include "validation/checksum.hpp"

namespace postaldecode {
namespace validation {

bool validate_mod10(const uint8_t* digits, size_t count) {
    if (!digits || count < 2) {
        return false;
    }
    uint32_t sum = 0;
    for (size_t i = 0; i < count; ++i) {
        if (digits[i] > 9) {
            return false;
        }
        sum += digits[i];
    }
    return (sum % 10) == 0;
}

} // namespace validation
} // namespace postaldecode
