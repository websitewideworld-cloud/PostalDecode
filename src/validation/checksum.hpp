#ifndef POSTALDECODE_VALIDATION_CHECKSUM_HPP
#define POSTALDECODE_VALIDATION_CHECKSUM_HPP

#include <cstddef>
#include <cstdint>

namespace postaldecode {
namespace validation {

/**
 * Validates a sequence of decimal digits (0-9) where the last digit is a
 * Modulo-10 check digit: (sum(all digits including check)) % 10 == 0.
 */
bool validate_mod10(const uint8_t* digits, size_t count);

} // namespace validation
} // namespace postaldecode

#endif // POSTALDECODE_VALIDATION_CHECKSUM_HPP
