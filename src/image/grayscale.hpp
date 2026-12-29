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
    int32_t pixel_stride = 1;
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
    int32_t& out_h,
    int32_t* out_range = nullptr
);

/** Computes global Otsu threshold for a tightly packed 8-bit grayscale buffer. */
uint8_t compute_otsu_threshold(
    const uint8_t* gray,
    int32_t width,
    int32_t height
);

/** Fast global binarization using a precomputed threshold: 1 = dark, 0 = light. */
void binarize_global(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    uint8_t threshold,
    std::vector<uint8_t>& binary
);

/** Local adaptive binarization combined with global Otsu, reusing caller integral buffer. */
void binarize_adaptive(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    uint8_t global_threshold,
    std::vector<uint64_t>& integral,
    std::vector<uint8_t>& binary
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

/** Box-average downscales a tightly packed grayscale buffer by factor 2, 3, or 4. */
bool downscale_box_average(
    const uint8_t* src,
    int32_t src_w,
    int32_t src_h,
    int32_t factor,
    std::vector<uint8_t>& dst,
    int32_t& dst_w,
    int32_t& dst_h
);

/** Inverts a binary buffer (0 <-> 1) in-place with zero extra allocation. */
void invert_binary_inplace(std::vector<uint8_t>& binary);

} // namespace image
} // namespace postaldecode

#endif // POSTALDECODE_IMAGE_GRAYSCALE_HPP
