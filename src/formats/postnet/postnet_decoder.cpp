#include "formats/postnet/postnet_decoder.hpp"
#include "validation/checksum.hpp"
#include <cstring>
#include <vector>

namespace postaldecode {
namespace formats {

namespace {

// POSTNET 2-of-5 weights: 7, 4, 2, 1, 0.
// Returns 0-9, or -1 if invalid.
int decode_postnet_digit(const PostalBarState* five_bars) {
    static constexpr int kWeights[5] = {7, 4, 2, 1, 0};
    int tall_count = 0;
    int sum = 0;
    for (int i = 0; i < 5; ++i) {
        if (five_bars[i] == POSTAL_BAR_TALL) {
            ++tall_count;
            sum += kWeights[i];
        } else if (five_bars[i] != POSTAL_BAR_SHORT) {
            return -1;
        }
    }
    if (tall_count != 2) {
        return -1;
    }
    if (sum == 11) {
        return 0;
    }
    if (sum >= 1 && sum <= 9) {
        return sum;
    }
    return -1;
}

} // namespace

PostalStatus decode_postnet_bars(
    const PostalBarState* bars,
    size_t bar_count,
    PostalResult* out_result
) {
    if (!bars || !out_result) {
        return POSTAL_ERR_INVALID_ARGUMENT;
    }

    // Valid POSTNET lengths: 32 (5-digit), 52 (9-digit), 62 (11-digit).
    if (bar_count != 32 && bar_count != 52 && bar_count != 62) {
        return POSTAL_ERR_INVALID_FORMAT;
    }

    // Framing bars must be TALL.
    if (bars[0] != POSTAL_BAR_TALL || bars[bar_count - 1] != POSTAL_BAR_TALL) {
        return POSTAL_ERR_INVALID_FORMAT;
    }

    const size_t total_digits = (bar_count - 2) / 5;
    std::vector<uint8_t> digits(total_digits);
    for (size_t i = 0; i < total_digits; ++i) {
        int d = decode_postnet_digit(bars + 1 + i * 5);
        if (d < 0) {
            return POSTAL_ERR_INVALID_FORMAT;
        }
        digits[i] = static_cast<uint8_t>(d);
    }

    if (!validation::validate_mod10(digits.data(), total_digits)) {
        return POSTAL_ERR_CHECKSUM_FAILED;
    }

    std::memset(out_result, 0, sizeof(*out_result));
    out_result->format = POSTAL_FORMAT_POSTNET;
    const size_t data_digits = total_digits - 1;
    for (size_t i = 0; i < data_digits; ++i) {
        out_result->payload[i] = static_cast<char>('0' + digits[i]);
    }
    out_result->payload[data_digits] = '\0';
    out_result->payload_length = static_cast<int32_t>(data_digits);
    out_result->check_digit_valid = 1;
    out_result->confidence = 1.0f;
    out_result->orientation_deg = 0;

    return POSTAL_OK;
}

} // namespace formats
} // namespace postaldecode
