#ifndef POSTALDECODE_DETECTION_LOCATOR_HPP
#define POSTALDECODE_DETECTION_LOCATOR_HPP

#include <cstdint>
#include <vector>

namespace postaldecode {
namespace detection {

struct BarGeometry {
    float center_x;
    int32_t top_y;
    int32_t bottom_y;
    int32_t height;
    int32_t width;
};

struct CandidateBand {
    int32_t y_start;
    int32_t y_end;
    std::vector<BarGeometry> bars;
};

/**
 * Locates horizontal barcode bands in a binary image (1 = dark, 0 = light)
 * and extracts individual vertical bar geometries.
 */
std::vector<CandidateBand> locate_bar_bands(
    const uint8_t* binary,
    int32_t width,
    int32_t height
);

/**
 * Skew-tolerant variant that projects bars along a tilted direction (degrees)
 * inside candidate bands without rotating the full image.
 */
std::vector<CandidateBand> locate_bar_bands_skewed(
    const uint8_t* binary,
    int32_t width,
    int32_t height,
    float skew_deg
);

} // namespace detection
} // namespace postaldecode

#endif // POSTALDECODE_DETECTION_LOCATOR_HPP
