#include "detection/locator.hpp"
#include <algorithm>

namespace postaldecode {
namespace detection {

namespace {

std::vector<BarGeometry> extract_bars_in_band(
    const uint8_t* binary,
    int32_t width,
    int32_t y_start,
    int32_t y_end
) {
    std::vector<BarGeometry> bars;
    const int32_t band_h = y_end - y_start + 1;
    if (band_h < 3) return bars;

    // Column occupancy: a column is active if it has >= 2 dark pixels in the band.
    std::vector<uint8_t> col_active(static_cast<size_t>(width), 0);
    for (int32_t x = 0; x < width; ++x) {
        int32_t dark_count = 0;
        for (int32_t y = y_start; y <= y_end; ++y) {
            dark_count += binary[static_cast<size_t>(y) * width + x];
        }
        if (dark_count >= 2) {
            col_active[x] = 1;
        }
    }

    int32_t x = 0;
    while (x < width) {
        if (!col_active[x]) {
            ++x;
            continue;
        }
        int32_t x_start = x;
        while (x < width && col_active[x]) {
            ++x;
        }
        int32_t x_end = x - 1;
        int32_t bar_w = x_end - x_start + 1;

        int32_t top_y = y_end;
        int32_t bottom_y = y_start;
        for (int32_t bx = x_start; bx <= x_end; ++bx) {
            for (int32_t by = y_start; by <= y_end; ++by) {
                if (binary[static_cast<size_t>(by) * width + bx]) {
                    if (by < top_y) top_y = by;
                    if (by > bottom_y) bottom_y = by;
                }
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

} // namespace

std::vector<CandidateBand> locate_bar_bands(
    const uint8_t* binary,
    int32_t width,
    int32_t height
) {
    std::vector<CandidateBand> candidates;
    if (!binary || width < 32 || height < 5) {
        return candidates;
    }

    // Count horizontal 0->1 transitions per row; postal barcodes have >= 30 bars.
    std::vector<int32_t> row_transitions(static_cast<size_t>(height), 0);
    for (int32_t y = 0; y < height; ++y) {
        const uint8_t* row = binary + static_cast<size_t>(y) * width;
        int32_t transitions = 0;
        for (int32_t x = 1; x < width; ++x) {
            if (row[x] == 1 && row[x - 1] == 0) {
                ++transitions;
            }
        }
        row_transitions[y] = transitions;
    }

    int32_t y = 0;
    while (y < height) {
        if (row_transitions[y] < 20) {
            ++y;
            continue;
        }
        int32_t y_start = y;
        while (y_start > 0 && row_transitions[y_start - 1] >= 10) {
            --y_start;
        }
        while (y < height && row_transitions[y] >= 10) {
            ++y;
        }
        int32_t y_end = y - 1;

        auto bars = extract_bars_in_band(binary, width, y_start, y_end);
        if (bars.size() >= 30) {
            CandidateBand band;
            band.y_start = y_start;
            band.y_end = y_end;
            band.bars = std::move(bars);
            candidates.push_back(std::move(band));
        }
    }

    return candidates;
}

} // namespace detection
} // namespace postaldecode
