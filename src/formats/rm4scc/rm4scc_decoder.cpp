#include "formats/rm4scc/rm4scc_decoder.hpp"

namespace postaldecode {
namespace formats {
namespace rm4scc {

namespace {

// 6x6 RM4SCC character table indexed by [row_idx][col_idx] where
// value 1..5 -> index 0..4, value 0 (6) -> index 5.
constexpr char kRm4sccTable[6][6] = {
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

struct CharDecode {
    bool valid = false;
    char ch = '\0';
    int upper_val = 0; // 0..5 (0 represents 6)
    int lower_val = 0; // 0..5 (0 represents 6)
};

CharDecode decode_char(const PostalBarState* b) {
    CharDecode res;
    int upper_count = 0;
    int lower_count = 0;
    constexpr int weights[4] = {4, 2, 1, 0};
    int u_sum = 0;
    int l_sum = 0;

    for (int i = 0; i < 4; ++i) {
        if (!is_valid_four_state(b[i])) {
            return res;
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

    // Every RM4SCC character has exactly 2 ascenders and 2 descenders.
    if (upper_count != 2 || lower_count != 2) {
        return res;
    }

    res.upper_val = u_sum % 6;
    res.lower_val = l_sum % 6;
    const int row_idx = (res.upper_val + 5) % 6;
    const int col_idx = (res.lower_val + 5) % 6;
    res.ch = kRm4sccTable[row_idx][col_idx];
    res.valid = true;
    return res;
}

} // namespace

Rm4sccDecodeResult decode_rm4scc_bars(const std::vector<PostalBarState>& bars) {
    Rm4sccDecodeResult result;

    // Minimum: Start (1) + >=1 data char (4) + Checksum (4) + Stop (1) = 10 bars.
    if (bars.size() < 10 || ((bars.size() - 2) % 4) != 0) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    if (bars.front() != POSTAL_BAR_ASCENDER || bars.back() != POSTAL_BAR_FULL) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    const size_t total_chars = (bars.size() - 2) / 4;
    const size_t data_chars = total_chars - 1;

    std::string payload;
    payload.reserve(data_chars);

    int upper_total = 0;
    int lower_total = 0;

    for (size_t i = 0; i < data_chars; ++i) {
        const CharDecode dc = decode_char(&bars[1 + i * 4]);
        if (!dc.valid) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        payload.push_back(dc.ch);
        upper_total += dc.upper_val;
        lower_total += dc.lower_val;
    }

    const CharDecode chk = decode_char(&bars[1 + data_chars * 4]);
    if (!chk.valid) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    if ((upper_total % 6) != chk.upper_val || (lower_total % 6) != chk.lower_val) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    result.status = POSTAL_OK;
    result.payload = std::move(payload);
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

} // namespace rm4scc
} // namespace formats
} // namespace postaldecode
