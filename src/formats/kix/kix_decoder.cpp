#include "formats/kix/kix_decoder.hpp"

namespace postaldecode {
namespace formats {
namespace kix {

namespace {

constexpr char kKixTable[6][6] = {
    {'0', '1', '2', '3', '4', '5'},
    {'6', '7', '8', '9', 'A', 'B'},
    {'C', 'D', 'E', 'F', 'G', 'H'},
    {'I', 'J', 'K', 'L', 'M', 'N'},
    {'O', 'P', 'Q', 'R', 'S', 'T'},
    {'U', 'V', 'W', 'X', 'Y', 'Z'}
};

bool is_upper_set(PostalBarState s) {
    return s == POSTAL_BAR_ASCENDER || s == POSTAL_BAR_FULL;
}

bool is_lower_set(PostalBarState s) {
    return s == POSTAL_BAR_DESCENDER || s == POSTAL_BAR_FULL;
}

bool is_valid_four_state(PostalBarState s) {
    return s == POSTAL_BAR_TRACKER || s == POSTAL_BAR_ASCENDER ||
           s == POSTAL_BAR_DESCENDER || s == POSTAL_BAR_FULL;
}

bool decode_kix_char(const PostalBarState* b, char& out_ch) {
    int upper_count = 0;
    int lower_count = 0;
    constexpr int weights[4] = {4, 2, 1, 0};
    int u_sum = 0;
    int l_sum = 0;

    for (int i = 0; i < 4; ++i) {
        if (!is_valid_four_state(b[i])) {
            return false;
        }
        if (is_upper_set(b[i])) {
            ++upper_count;
            u_sum += weights[i];
        }
        if (is_lower_set(b[i])) {
            ++lower_count;
            l_sum += weights[i];
        }
    }

    if (upper_count != 2 || lower_count != 2) {
        return false;
    }

    const int row_idx = ((u_sum % 6) + 5) % 6;
    const int col_idx = ((l_sum % 6) + 5) % 6;
    out_ch = kKixTable[row_idx][col_idx];
    return true;
}

} // namespace

KixDecodeResult decode_kix_bars(const std::vector<PostalBarState>& bars) {
    KixDecodeResult result;

    if (bars.empty() || (bars.size() % 4) != 0) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    const size_t char_count = bars.size() / 4;
    std::string payload;
    payload.reserve(char_count);

    for (size_t i = 0; i < char_count; ++i) {
        char ch = '\0';
        if (!decode_kix_char(&bars[i * 4], ch)) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        payload.push_back(ch);
    }

    result.status = POSTAL_OK;
    result.payload = std::move(payload);
    result.check_digit_valid = false; // KIX has no checksum
    result.confidence = 1.0f;
    return result;
}

} // namespace kix
} // namespace formats
} // namespace postaldecode
