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

namespace {

struct RunSegment {
    int32_t start = 0;
    int32_t end = 0;
    float center() const { return 0.5f * static_cast<float>(start + end); }
    int32_t width() const { return end - start + 1; }
};

KoreaPostDecodeResult try_decode_row_cluster(
    const uint8_t* row,
    int32_t width,
    const std::vector<RunSegment>& runs,
    size_t c_start,
    size_t c_end
) {
    KoreaPostDecodeResult invalid;
    const size_t run_count = c_end - c_start;
    // Korea Post always encodes 7 digits (6 data reversed + 1 check) with 4 bars per digit (28 bars).
    if (run_count != 28) {
        return invalid;
    }

    const int32_t first_x = runs[c_start].start;
    const int32_t last_x = runs[c_end - 1].end;
    const int32_t bar_w = runs[c_start].width();
    if (bar_w <= 0 || last_x <= first_x) {
        return invalid;
    }

    // Use median bar width for robustness against single thick/noisy run.
    std::vector<int32_t> widths;
    widths.reserve(run_count);
    for (size_t i = c_start; i < c_end; ++i) {
        widths.push_back(runs[i].width());
    }
    std::nth_element(widths.begin(), widths.begin() + widths.size() / 2, widths.end());
    const int32_t med_w = widths[widths.size() / 2];
    if (med_w <= 0) {
        return invalid;
    }

    const double span = static_cast<double>(last_x - first_x + 1 - med_w);
    const double pitch = span / 41.0;
    if (pitch < static_cast<double>(med_w) * 1.4) {
        return invalid;
    }

    std::vector<PostalBarState> bars(42, POSTAL_BAR_SHORT);
    const int32_t center_off = med_w / 2;
    for (int i = 0; i < 42; ++i) {
        int32_t cx = first_x + center_off + static_cast<int32_t>(i * pitch + 0.5);
        if (cx < 0 || cx >= width) {
            return invalid;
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

KoreaPostDecodeResult decode_korea_post_scanline(const uint8_t* row, int32_t width) {
    KoreaPostDecodeResult result;
    std::vector<RunSegment> runs;
    int32_t x = 0;
    while (x < width) {
        if (!row[x]) {
            ++x;
            continue;
        }
        int32_t s = x;
        while (x < width && row[x]) {
            ++x;
        }
        runs.push_back(RunSegment{s, x - 1});
    }
    if (runs.size() < 28) {
        return result;
    }

    // Compute median inter-run gap to isolate barcode cluster(s) from surrounding clutter/borders.
    std::vector<int32_t> gaps;
    gaps.reserve(runs.size() - 1);
    for (size_t i = 1; i < runs.size(); ++i) {
        gaps.push_back(runs[i].start - runs[i - 1].end - 1);
    }
    std::nth_element(gaps.begin(), gaps.begin() + gaps.size() / 2, gaps.end());
    const int32_t med_gap = std::max(1, gaps[gaps.size() / 2]);
    // Korea Post allows up to 2 consecutive absent ('0') positions between '1' bars (~4x single gap).
    const int32_t split_gap = std::max(16, med_gap * 6);

    size_t c_start = 0;
    while (c_start < runs.size()) {
        size_t c_end = c_start + 1;
        while (c_end < runs.size() &&
               (runs[c_end].start - runs[c_end - 1].end - 1) <= split_gap) {
            ++c_end;
        }
        if (c_end - c_start == 28) {
            auto r = try_decode_row_cluster(row, width, runs, c_start, c_end);
            if (r.status == POSTAL_OK) {
                return r;
            }
        }
        c_start = c_end;
    }

    // Fallback: try whole run range if clutter merged gaps slightly.
    if (runs.size() == 28) {
        return try_decode_row_cluster(row, width, runs, 0, runs.size());
    }
    return result;
}

} // namespace

KoreaPostDecodeResult decode_korea_post_gray(const uint8_t* binary, int32_t width, int32_t height) {
    KoreaPostDecodeResult result;
    if (!binary || width < 42 || height < 4) {
        return result;
    }

    // Locate candidate horizontal bands via 0->1 transitions (ignores solid horizontal lines/borders).
    std::vector<int32_t> row_trans(static_cast<size_t>(height), 0);
    for (int32_t y = 0; y < height; ++y) {
        const uint8_t* row = binary + static_cast<size_t>(y) * static_cast<size_t>(width);
        int32_t t = 0;
        for (int32_t x = 1; x < width; ++x) {
            if (row[x] && !row[x - 1]) ++t;
        }
        row_trans[static_cast<size_t>(y)] = t;
    }

    int32_t y = 0;
    while (y < height) {
        if (row_trans[static_cast<size_t>(y)] < 18) {
            ++y;
            continue;
        }
        int32_t y_start = y;
        while (y < height && row_trans[static_cast<size_t>(y)] >= 15) {
            ++y;
        }
        int32_t y_end = y - 1;
        if (y_end - y_start < 2) {
            continue;
        }

        // Sample multiple scanlines within the band (50%, 30%, 70%) for defect/noise resilience.
        const int32_t sample_ys[3] = {
            (y_start + y_end) / 2,
            y_start + (y_end - y_start) * 3 / 10,
            y_start + (y_end - y_start) * 7 / 10
        };
        for (int32_t sy : sample_ys) {
            const uint8_t* row = binary + static_cast<size_t>(sy) * static_cast<size_t>(width);
            auto r = decode_korea_post_scanline(row, width);
            if (r.status == POSTAL_OK) {
                return r;
            }
        }
    }

    return result;
}

} // namespace korea_post
} // namespace formats
} // namespace postaldecode
