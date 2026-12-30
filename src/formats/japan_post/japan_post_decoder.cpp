#include "formats/japan_post/japan_post_decoder.hpp"

namespace postaldecode {
namespace formats {
namespace japan_post {

namespace {

// Japan Post 3-bar encoding table for values 0..18:
// State 1 = FULL, State 2 = ASCENDER, State 3 = DESCENDER, State 4 = TRACKER
struct BarTriplet {
    PostalBarState b[3];
};

constexpr BarTriplet kJapanPostTable[19] = {
    {{POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_TRACKER}},   // 0:  '0' (1,4,4)
    {{POSTAL_BAR_FULL,      POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER}},   // 1:  '1' (1,1,4)
    {{POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER}},  // 2:  '2' (1,3,2)
    {{POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER}},  // 3:  '3' (3,1,2)
    {{POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER}}, // 4:  '4' (1,2,3)
    {{POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL}},      // 5:  '5' (1,4,1)
    {{POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL}},      // 6:  '6' (3,2,1)
    {{POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER}}, // 7:  '7' (2,1,3)
    {{POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL}},      // 8:  '8' (2,3,1)
    {{POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL,      POSTAL_BAR_FULL}},      // 9:  '9' (4,1,1)
    {{POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER}},   // 10: '-' (4,1,4)
    {{POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER,  POSTAL_BAR_TRACKER}},   // 11: CC1 (3,2,4)
    {{POSTAL_BAR_DESCENDER, POSTAL_BAR_TRACKER,   POSTAL_BAR_ASCENDER}},  // 12: CC2 (3,4,2)
    {{POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER, POSTAL_BAR_TRACKER}},   // 13: CC3 (2,3,4)
    {{POSTAL_BAR_TRACKER,   POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER}},  // 14: CC4 (4,3,2)
    {{POSTAL_BAR_TRACKER,   POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER}}, // 15: CC5 (4,2,3)
    {{POSTAL_BAR_ASCENDER,  POSTAL_BAR_TRACKER,   POSTAL_BAR_DESCENDER}}, // 16: CC6 (2,4,3)
    {{POSTAL_BAR_TRACKER,   POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL}},      // 17: CC7 (4,4,1)
    {{POSTAL_BAR_FULL,      POSTAL_BAR_FULL,      POSTAL_BAR_FULL}}       // 18: CC8 (1,1,1)
};

int decode_triplet(const PostalBarState* b) {
    for (int v = 0; v < 19; ++v) {
        if (kJapanPostTable[v].b[0] == b[0] &&
            kJapanPostTable[v].b[1] == b[1] &&
            kJapanPostTable[v].b[2] == b[2]) {
            return v;
        }
    }
    return -1;
}

} // namespace

JapanPostDecodeResult decode_japan_post_bars(const std::vector<PostalBarState>& bars) {
    JapanPostDecodeResult result;

    if (bars.size() != 67) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    // Start: FULL, DESCENDER (1, 3); Stop: DESCENDER, FULL (3, 1)
    if (bars[0] != POSTAL_BAR_FULL || bars[1] != POSTAL_BAR_DESCENDER ||
        bars[65] != POSTAL_BAR_DESCENDER || bars[66] != POSTAL_BAR_FULL) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    int values[21] = {};
    int sum = 0;
    for (int i = 0; i < 20; ++i) {
        int v = decode_triplet(&bars[2 + i * 3]);
        if (v < 0) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        values[i] = v;
        sum += v;
    }

    values[20] = decode_triplet(&bars[62]);
    if (values[20] < 0) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    if (((sum + values[20]) % 19) != 0) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    std::string payload;
    payload.reserve(20);
    for (int i = 0; i < 20; ++i) {
        int v = values[i];
        if (v >= 0 && v <= 9) {
            payload.push_back(static_cast<char>('0' + v));
        } else if (v == 10) {
            payload.push_back('-');
        } else if (v == 11 && i + 1 < 20 && values[i + 1] <= 9) {
            payload.push_back(static_cast<char>('A' + values[++i]));
        } else if (v == 12 && i + 1 < 20 && values[i + 1] <= 9) {
            payload.push_back(static_cast<char>('K' + values[++i]));
        } else if (v == 13 && i + 1 < 20 && values[i + 1] <= 5) {
            payload.push_back(static_cast<char>('U' + values[++i]));
        } else if (v == 14) {
            // CC4: padding character — all remaining symbols must also be CC4
            for (int j = i + 1; j < 20; ++j) {
                if (values[j] != 14) {
                    result.status = POSTAL_ERR_INVALID_FORMAT;
                    return result;
                }
            }
            break;
        } else {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
    }

    result.status = POSTAL_OK;
    result.payload = std::move(payload);
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

} // namespace japan_post
} // namespace formats
} // namespace postaldecode
