#ifndef POSTALDECODE_IMAGE_GRAYSCALE_HPP
#define POSTALDECODE_IMAGE_GRAYSCALE_HPP

#include <cstdint>
#include <vector>

namespace postaldecode {
namespace image {

struct GrayView {
    const uint8_t* data;
    int32_t width;
    int32_t height;
    int32_t stride;
};

/** Copies ROI (or full image) into tightly packed dst, normalizing contrast. */
bool extract_and_normalize(
    const GrayView& src,
    int32_t roi_x,
    int32_t roi_y,
    int32_t roi_w,
    int32_t roi_h,
    std::vector<uint8_t>& dst,
    int32_t& out_w,
    int32_t& out_h
);

/** Computes Otsu threshold and binarizes: 1 = dark (foreground), 0 = light (background). */
void binarize_otsu(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    std::vector<uint8_t>& binary
);

/** Rotates a tightly packed binary buffer by 0, 90, 180, or 270 degrees clockwise. */
void rotate_binary(
    const uint8_t* src,
    int32_t src_w,
    int32_t src_h,
    int32_t degrees,
    std::vector<uint8_t>& dst,
    int32_t& dst_w,
    int32_t& dst_h
);

} // namespace image
} // namespace postaldecode

#endif // POSTALDECODE_IMAGE_GRAYSCALE_HPP
