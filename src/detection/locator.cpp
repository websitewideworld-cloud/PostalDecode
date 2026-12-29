#include "detection/locator.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace postaldecode {
namespace detection {

namespace {

constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;

std::vector<BarGeometry> extract_bars_in_band(
    const uint8_t* binary,
    int32_t width,
    int32_t y_start,
    int32_t y_end,
    float tan_skew = 0.0f
) {
    std::vector<BarGeometry> bars;
    const int32_t band_h = y_end - y_start + 1;
    if (band_h < 3) return bars;

    const float y_mid = 0.5f * static_cast<float>(y_start + y_end);
    const float x_mid = 0.5f * static_cast<float>(width - 1);
    const int32_t min_dark = (band_h >= 5) ? 2 : 1;

    // Column occupancy projected along the skew angle.
    std::vector<uint8_t> col_active(static_cast<size_t>(width), 0);
    std::vector<int32_t> col_dark(static_cast<size_t>(width), 0);
    std::vector<int32_t> col_top(static_cast<size_t>(width), std::numeric_limits<int32_t>::max());
    std::vector<int32_t> col_bot(static_cast<size_t>(width), std::numeric_limits<int32_t>::min());

    for (int32_t y = y_start; y <= y_end; ++y) {
        const int32_t shift = (tan_skew == 0.0f)
            ? 0
            : static_cast<int32_t>(std::lround((static_cast<float>(y) - y_mid) * tan_skew));
        const uint8_t* row = binary + static_cast<size_t>(y) * static_cast<size_t>(width);
        for (int32_t x = 0; x < width; ++x) {
            if (!row[x]) continue;
            const int32_t px = x - shift;
            if (px < 0 || px >= width) continue;
            const int32_t py = (tan_skew == 0.0f)
                ? y
                : y + static_cast<int32_t>(std::lround((static_cast<float>(px) - x_mid) * tan_skew));
            const size_t idx = static_cast<size_t>(px);
            col_dark[idx]++;
            if (py < col_top[idx]) col_top[idx] = py;
            if (py > col_bot[idx]) col_bot[idx] = py;
        }
    }

    for (int32_t x = 0; x < width; ++x) {
        if (col_dark[static_cast<size_t>(x)] >= min_dark) {
            col_active[static_cast<size_t>(x)] = 1;
        }
    }

    int32_t x = 0;
    while (x < width) {
        if (!col_active[static_cast<size_t>(x)]) {
            ++x;
            continue;
        }
        int32_t x_start = x;
        while (x < width && col_active[static_cast<size_t>(x)]) {
            ++x;
        }
        int32_t x_end = x - 1;
        int32_t bar_w = x_end - x_start + 1;

        int32_t top_y = std::numeric_limits<int32_t>::max();
        int32_t bottom_y = std::numeric_limits<int32_t>::min();
        for (int32_t bx = x_start; bx <= x_end; ++bx) {
            const size_t idx = static_cast<size_t>(bx);
            if (col_dark[idx] > 0) {
                if (col_top[idx] < top_y) top_y = col_top[idx];
                if (col_bot[idx] > bottom_y) bottom_y = col_bot[idx];
            }
        }
        if (bottom_y >= top_y) {
            BarGeometry g;
            g.center_x = 0.5f * static_cast<float>(x_start + x_end);
            g.top_y = top_y;
            g.bottom_y = bottom_y;
            g.height = bottom_y - top_y + 1;
            g.width = bar_w;
            bars.push_back(g);
        }
    }
    return bars;
}

std::vector<BarGeometry> extract_bars_in_tilted_band(
    const uint8_t* binary,
    int32_t width,
    int32_t height,
    int32_t y0_start,
    int32_t y0_end,
    float tan_skew
) {
    std::vector<BarGeometry> bars;
    const int32_t band_h = y0_end - y0_start + 1;
    if (band_h < 3) return bars;

    const float x_mid = 0.5f * static_cast<float>(width - 1);
    const int32_t min_dark = (band_h >= 5) ? 2 : 1;

    // Sample directly along the tilted band coordinates (x, y0 + (x - x_mid)*tan_skew).
    // Note: image y increases downward, so a barcode rotated clockwise by theta has
    // y_img(x) = y0 + (x - x_mid) * tan(theta), and bars run perpendicular to that line.
    std::vector<int32_t> col_dark(static_cast<size_t>(width), 0);
    std::vector<int32_t> col_top(static_cast<size_t>(width), std::numeric_limits<int32_t>::max());
    std::vector<int32_t> col_bot(static_cast<size_t>(width), std::numeric_limits<int32_t>::min());

    for (int32_t y0 = y0_start; y0 <= y0_end; ++y0) {
        const float y0_mid = static_cast<float>(y0 - y0_start) - 0.5f * static_cast<float>(band_h - 1);
        const int32_t x_shift = static_cast<int32_t>(std::lround(y0_mid * tan_skew));
        for (int32_t px = 0; px < width; ++px) {
            const int32_t sx = px - x_shift;
            if (sx < 0 || sx >= width) continue;
            const int32_t sy = y0 + static_cast<int32_t>(std::lround((static_cast<float>(sx) - x_mid) * tan_skew));
            if (sy < 0 || sy >= height) continue;
            if (!binary[static_cast<size_t>(sy) * static_cast<size_t>(width) + static_cast<size_t>(sx)]) continue;
            const size_t idx = static_cast<size_t>(px);
            col_dark[idx]++;
            if (y0 < col_top[idx]) col_top[idx] = y0;
            if (y0 > col_bot[idx]) col_bot[idx] = y0;
        }
    }

    int32_t x = 0;
    while (x < width) {
        if (col_dark[static_cast<size_t>(x)] < min_dark) {
            ++x;
            continue;
        }
        int32_t x_start = x;
        while (x < width && col_dark[static_cast<size_t>(x)] >= min_dark) {
            ++x;
        }
        int32_t x_end = x - 1;
        int32_t bar_w = x_end - x_start + 1;

        int32_t top_y = std::numeric_limits<int32_t>::max();
        int32_t bottom_y = std::numeric_limits<int32_t>::min();
        for (int32_t bx = x_start; bx <= x_end; ++bx) {
            const size_t idx = static_cast<size_t>(bx);
            if (col_dark[idx] > 0) {
                if (col_top[idx] < top_y) top_y = col_top[idx];
                if (col_bot[idx] > bottom_y) bottom_y = col_bot[idx];
            }
        }
        if (bottom_y >= top_y) {
            BarGeometry g;
            g.center_x = 0.5f * static_cast<float>(x_start + x_end);
            g.top_y = top_y;
            g.bottom_y = bottom_y;
            g.height = bottom_y - top_y + 1;
            g.width = bar_w;
            bars.push_back(g);
        }
    }
    return bars;
}

std::vector<CandidateBand> locate_impl(
    const uint8_t* binary,
    int32_t width,
    int32_t height,
    float tan_skew
) {
    std::vector<CandidateBand> candidates;
    if (!binary || width < 32 || height < 5) {
        return candidates;
    }

    if (tan_skew == 0.0f) {
        // Fast horizontal row-transition scan.
        std::vector<int32_t> row_transitions(static_cast<size_t>(height), 0);
        for (int32_t y = 0; y < height; ++y) {
            const uint8_t* row = binary + static_cast<size_t>(y) * static_cast<size_t>(width);
            int32_t transitions = 0;
            for (int32_t x = 1; x < width; ++x) {
                if (row[x] == 1 && row[x - 1] == 0) {
                    ++transitions;
                }
            }
            row_transitions[static_cast<size_t>(y)] = transitions;
        }

        int32_t y = 0;
        while (y < height) {
            if (row_transitions[static_cast<size_t>(y)] < 20) {
                ++y;
                continue;
            }
            int32_t y_start = y;
            while (y_start > 0 && row_transitions[static_cast<size_t>(y_start - 1)] >= 10) {
                --y_start;
            }
            while (y < height && row_transitions[static_cast<size_t>(y)] >= 10) {
                ++y;
            }
            int32_t y_end = y - 1;

            auto bars = extract_bars_in_band(binary, width, y_start, y_end, 0.0f);
            if (bars.size() >= 20) {
                CandidateBand band;
                band.y_start = y_start;
                band.y_end = y_end;
                band.bars = std::move(bars);
                candidates.push_back(std::move(band));
            }
        }
        return candidates;
    }

    // Tilted scanline transition scan: handles steep angles (+-10, +-15, +-20 deg)
    // where horizontal rows only slice a fraction of the barcode.
    const float x_mid = 0.5f * static_cast<float>(width - 1);
    std::vector<int32_t> y_offset(static_cast<size_t>(width), 0);
    for (int32_t x = 0; x < width; ++x) {
        y_offset[static_cast<size_t>(x)] = static_cast<int32_t>(std::lround((static_cast<float>(x) - x_mid) * tan_skew));
    }

    std::vector<int32_t> line_trans(static_cast<size_t>(height), 0);
    for (int32_t y0 = 0; y0 < height; ++y0) {
        int32_t transitions = 0;
        uint8_t prev = 0;
        for (int32_t x = 0; x < width; ++x) {
            const int32_t sy = y0 + y_offset[static_cast<size_t>(x)];
            const uint8_t curr = (sy >= 0 && sy < height)
                ? binary[static_cast<size_t>(sy) * static_cast<size_t>(width) + static_cast<size_t>(x)]
                : 0;
            if (curr == 1 && prev == 0) {
                ++transitions;
            }
            prev = curr;
        }
        line_trans[static_cast<size_t>(y0)] = transitions;
    }

    int32_t y0 = 0;
    while (y0 < height) {
        if (line_trans[static_cast<size_t>(y0)] < 18) {
            ++y0;
            continue;
        }
        int32_t y0_start = y0;
        while (y0_start > 0 && line_trans[static_cast<size_t>(y0_start - 1)] >= 10) {
            --y0_start;
        }
        while (y0 < height && line_trans[static_cast<size_t>(y0)] >= 10) {
            ++y0;
        }
        int32_t y0_end = y0 - 1;

        auto bars = extract_bars_in_tilted_band(binary, width, height, y0_start, y0_end, tan_skew);
        if (bars.size() >= 20) {
            CandidateBand band;
            band.y_start = y0_start;
            band.y_end = y0_end;
            band.bars = std::move(bars);
            candidates.push_back(std::move(band));
        }
    }

    return candidates;
}

} // namespace

std::vector<CandidateBand> locate_bar_bands(
    const uint8_t* binary,
    int32_t width,
    int32_t height
) {
    return locate_impl(binary, width, height, 0.0f);
}

std::vector<CandidateBand> locate_bar_bands_skewed(
    const uint8_t* binary,
    int32_t width,
    int32_t height,
    float skew_deg
) {
    const float clamped = std::clamp(skew_deg, -25.0f, 25.0f);
    return locate_impl(binary, width, height, std::tan(clamped * kDegToRad));
}

} // namespace detection
} // namespace postaldecode
