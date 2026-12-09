#include "formats/korea_post/korea_post_decoder.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace postaldecode {
namespace formats {
namespace korea_post {

namespace {

// Legacy Korea Post 3-of-5 positional encoding (digits 0-9).
// Reference: Zint backend/postal.c KoreaTable (BSD-3-Clause), independent reimplementation.
static constexpr const char* kKoreaPatterns[10] = {
    "11100", // 0
    "00111", // 1
    "01011", // 2
    "10011", // 3
    "01101", // 4
    "10101", // 5
    "11001", // 6
    "01110", // 7
    "10110", // 8
    "11010"  // 9
};

int match_digit(const std::string& bits) {
    for (int d = 0; d < 10; ++d) {
        if (bits == kKoreaPatterns[d]) {
            return d;
        }
    }
    return -1;
}

} // namespace

KoreaPostDecodeResult decode_korea_post_bars(const std::vector<PostalBarState>& bars) {
    KoreaPostDecodeResult result;
    if (bars.size() != 42) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    int digits[7] = {};
    for (int g = 0; g < 7; ++g) {
        std::string pat;
        pat.reserve(5);
        for (int b = 0; b < 5; ++b) {
            PostalBarState s = bars[static_cast<size_t>(g * 6 + b)];
            if (s == POSTAL_BAR_TALL || s == POSTAL_BAR_FULL) {
                pat.push_back('1');
            } else if (s == POSTAL_BAR_SHORT || s == POSTAL_BAR_TRACKER) {
                pat.push_back('0');
            } else {
                result.status = POSTAL_ERR_INVALID_FORMAT;
                return result;
            }
        }
        PostalBarState sep = bars[static_cast<size_t>(g * 6 + 5)];
        if (sep != POSTAL_BAR_TALL && sep != POSTAL_BAR_FULL) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        int d = match_digit(pat);
        if (d < 0) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        digits[g] = d;
    }

    int sum = 0;
    for (int i = 0; i < 6; ++i) {
        sum += digits[i];
    }
    if ((sum + digits[6]) % 10 != 0) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    // Printed in reverse order: least-significant digit first, most-significant 6th, then check digit.
    std::string payload;
    payload.reserve(7);
    for (int i = 5; i >= 0; --i) {
        payload.push_back(static_cast<char>('0' + digits[i]));
    }
    payload.push_back(static_cast<char>('0' + digits[6]));

    result.status = POSTAL_OK;
    result.payload = std::move(payload);
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

KoreaPostDecodeResult decode_korea_post_gray(const uint8_t* binary, int32_t width, int32_t height) {
    KoreaPostDecodeResult result;
    if (!binary || width < 42 || height < 4) {
        return result;
    }

    // Find rows with dark pixels
    int32_t top = -1, bottom = -1;
    for (int32_t y = 0; y < height; ++y) {
        int dark = 0;
        const uint8_t* row = binary + y * width;
        for (int32_t x = 0; x < width; ++x) {
            if (row[x] > 0) ++dark;
        }
        if (dark >= 20) {
            if (top < 0) top = y;
            bottom = y;
        }
    }
    if (top < 0 || bottom - top < 2) {
        return result;
    }

    const int32_t mid_y = (top + bottom) / 2;
    const uint8_t* row = binary + mid_y * width;

    // Locate first and last dark pixel on mid_y
    int32_t first_x = -1, last_x = -1;
    for (int32_t x = 0; x < width; ++x) {
        if (row[x] > 0) {
            if (first_x < 0) first_x = x;
            last_x = x;
        }
    }
    if (first_x < 0 || last_x <= first_x) {
        return result;
    }

    // Measure first bar width
    int32_t bar_w = 0;
    while (first_x + bar_w < width && row[first_x + bar_w] > 0) {
        ++bar_w;
    }
    if (bar_w <= 0) {
        return result;
    }

    const double span = static_cast<double>(last_x - first_x + 1 - bar_w);
    const double pitch = span / 41.0;
    if (pitch < static_cast<double>(bar_w) * 1.5) {
        return result;
    }

    std::vector<PostalBarState> bars(42, POSTAL_BAR_SHORT);
    const int32_t center_off = bar_w / 2;
    for (int i = 0; i < 42; ++i) {
        int32_t cx = first_x + center_off + static_cast<int32_t>(i * pitch + 0.5);
        if (cx < 0 || cx >= width) {
            return result;
        }
        int32_t hits = 0;
        for (int32_t dx = -1; dx <= 1; ++dx) {
            int32_t sx = cx + dx;
            if (sx >= 0 && sx < width && row[sx] > 0) {
                ++hits;
            }
        }
        bars[static_cast<size_t>(i)] = (hits > 0) ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT;
    }

    return decode_korea_post_bars(bars);
}

} // namespace korea_post
} // namespace formats
} // namespace postaldecode
