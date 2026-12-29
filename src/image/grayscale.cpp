#include "image/grayscale.hpp"
#include <algorithm>
#include <array>
#include <limits>

namespace postaldecode {
namespace image {

bool extract_and_normalize(
    const GrayView& src,
    int32_t roi_x,
    int32_t roi_y,
    int32_t roi_w,
    int32_t roi_h,
    std::vector<uint8_t>& dst,
    int32_t& out_w,
    int32_t& out_h
) {
    const int32_t pstride = (src.pixel_stride > 0) ? src.pixel_stride : 1;
    if (!src.data || src.width <= 0 || src.height <= 0 || pstride <= 0) {
        return false;
    }
    const int64_t min_row_bytes = static_cast<int64_t>(src.width - 1) * pstride + 1;
    if (src.stride < min_row_bytes) {
        return false;
    }
    if (roi_x < 0 || roi_y < 0 || roi_w < 0 || roi_h < 0) {
        return false;
    }

    int32_t x0 = (roi_w > 0) ? roi_x : 0;
    int32_t y0 = (roi_h > 0) ? roi_y : 0;
    if (x0 >= src.width || y0 >= src.height) {
        return false;
    }
    int32_t w = (roi_w > 0) ? std::min(roi_w, src.width - x0) : src.width;
    int32_t h = (roi_h > 0) ? std::min(roi_h, src.height - y0) : src.height;
    if (w <= 0 || h <= 0) {
        return false;
    }
    // Overflow guard on buffer allocation size.
    const uint64_t total_u64 = static_cast<uint64_t>(w) * static_cast<uint64_t>(h);
    if (total_u64 > static_cast<uint64_t>(std::numeric_limits<int32_t>::max())) {
        return false;
    }

    out_w = w;
    out_h = h;
    dst.resize(static_cast<size_t>(total_u64));

    uint8_t min_val = 255;
    uint8_t max_val = 0;
    for (int32_t y = 0; y < h; ++y) {
        const uint8_t* row = src.data
            + static_cast<size_t>(y0 + y) * static_cast<size_t>(src.stride)
            + static_cast<size_t>(x0) * static_cast<size_t>(pstride);
        if (pstride == 1) {
            for (int32_t x = 0; x < w; ++x) {
                uint8_t v = row[x];
                if (v < min_val) min_val = v;
                if (v > max_val) max_val = v;
            }
        } else {
            for (int32_t x = 0; x < w; ++x) {
                uint8_t v = row[static_cast<size_t>(x) * static_cast<size_t>(pstride)];
                if (v < min_val) min_val = v;
                if (v > max_val) max_val = v;
            }
        }
    }

    const int32_t range = static_cast<int32_t>(max_val) - static_cast<int32_t>(min_val);
    for (int32_t y = 0; y < h; ++y) {
        const uint8_t* row = src.data
            + static_cast<size_t>(y0 + y) * static_cast<size_t>(src.stride)
            + static_cast<size_t>(x0) * static_cast<size_t>(pstride);
        uint8_t* out_row = dst.data() + static_cast<size_t>(y) * static_cast<size_t>(w);
        if (range <= 10) {
            if (pstride == 1) {
                std::copy_n(row, w, out_row);
            } else {
                for (int32_t x = 0; x < w; ++x) {
                    out_row[x] = row[static_cast<size_t>(x) * static_cast<size_t>(pstride)];
                }
            }
        } else {
            if (pstride == 1) {
                for (int32_t x = 0; x < w; ++x) {
                    int32_t norm = (static_cast<int32_t>(row[x]) - min_val) * 255 / range;
                    out_row[x] = static_cast<uint8_t>(std::clamp(norm, 0, 255));
                }
            } else {
                for (int32_t x = 0; x < w; ++x) {
                    int32_t v = static_cast<int32_t>(row[static_cast<size_t>(x) * static_cast<size_t>(pstride)]);
                    int32_t norm = (v - min_val) * 255 / range;
                    out_row[x] = static_cast<uint8_t>(std::clamp(norm, 0, 255));
                }
            }
        }
    }
    return true;
}

uint8_t compute_otsu_threshold(
    const uint8_t* gray,
    int32_t width,
    int32_t height
) {
    const size_t total = static_cast<size_t>(width) * static_cast<size_t>(height);
    if (total == 0) return 128;

    std::array<uint32_t, 256> hist{};
    for (size_t i = 0; i < total; ++i) {
        hist[gray[i]]++;
    }

    double sum_all = 0.0;
    for (int i = 0; i < 256; ++i) {
        sum_all += static_cast<double>(i) * hist[i];
    }

    double sum_bg = 0.0;
    uint32_t weight_bg = 0;
    double max_var = -1.0;
    uint8_t threshold = 128;

    for (int t = 0; t < 256; ++t) {
        weight_bg += hist[t];
        if (weight_bg == 0) continue;
        uint32_t weight_fg = static_cast<uint32_t>(total) - weight_bg;
        if (weight_fg == 0) break;

        sum_bg += static_cast<double>(t) * hist[t];
        double mean_bg = sum_bg / weight_bg;
        double mean_fg = (sum_all - sum_bg) / weight_fg;
        double diff = mean_bg - mean_fg;
        double var_between = static_cast<double>(weight_bg) * static_cast<double>(weight_fg) * diff * diff;
        if (var_between > max_var) {
            max_var = var_between;
            threshold = static_cast<uint8_t>(t);
        }
    }
    return threshold;
}

void binarize_global(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    uint8_t threshold,
    std::vector<uint8_t>& binary
) {
    const size_t total = static_cast<size_t>(width) * static_cast<size_t>(height);
    binary.resize(total);
    for (size_t i = 0; i < total; ++i) {
        binary[i] = (gray[i] <= threshold) ? 1 : 0;
    }
}

void binarize_adaptive(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    uint8_t threshold,
    std::vector<uint64_t>& integral,
    std::vector<uint8_t>& binary
) {
    const size_t total = static_cast<size_t>(width) * static_cast<size_t>(height);
    binary.resize(total);
    if (total == 0) return;

    const size_t iw = static_cast<size_t>(width) + 1;
    const size_t ih = static_cast<size_t>(height) + 1;
    integral.assign(iw * ih, 0);
    for (int32_t y = 0; y < height; ++y) {
        uint64_t row_sum = 0;
        const size_t row_off = static_cast<size_t>(y) * static_cast<size_t>(width);
        const size_t i_prev = static_cast<size_t>(y) * iw;
        const size_t i_curr = i_prev + iw;
        for (int32_t x = 0; x < width; ++x) {
            row_sum += gray[row_off + static_cast<size_t>(x)];
            integral[i_curr + static_cast<size_t>(x) + 1] =
                integral[i_prev + static_cast<size_t>(x) + 1] + row_sum;
        }
    }

    const int32_t half_win = 15;
    const uint8_t floor_thresh = (threshold > 15) ? static_cast<uint8_t>(threshold - 15) : 0;
    for (int32_t y = 0; y < height; ++y) {
        int32_t y1 = std::max(0, y - half_win);
        int32_t y2 = std::min(height - 1, y + half_win);
        const size_t row_off = static_cast<size_t>(y) * static_cast<size_t>(width);
        const size_t iy1 = static_cast<size_t>(y1) * iw;
        const size_t iy2 = static_cast<size_t>(y2 + 1) * iw;
        for (int32_t x = 0; x < width; ++x) {
            int32_t x1 = std::max(0, x - half_win);
            int32_t x2 = std::min(width - 1, x + half_win);
            uint64_t area = static_cast<uint64_t>(x2 - x1 + 1) * static_cast<uint64_t>(y2 - y1 + 1);
            uint64_t sum = integral[iy2 + static_cast<size_t>(x2) + 1]
                         - integral[iy1 + static_cast<size_t>(x2) + 1]
                         - integral[iy2 + static_cast<size_t>(x1)]
                         + integral[iy1 + static_cast<size_t>(x1)];
            uint8_t local_mean = static_cast<uint8_t>(sum / area);
            uint8_t local_thresh = (local_mean > 12) ? static_cast<uint8_t>(local_mean - 12) : 0;
            uint8_t eff_thresh = std::min(threshold, local_thresh);
            uint8_t px = gray[row_off + static_cast<size_t>(x)];
            binary[row_off + static_cast<size_t>(x)] = (px <= eff_thresh || px <= floor_thresh) ? 1 : 0;
        }
    }
}

void binarize_otsu(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    std::vector<uint8_t>& binary
) {
    uint8_t threshold = compute_otsu_threshold(gray, width, height);
    std::vector<uint64_t> integral;
    binarize_adaptive(gray, width, height, threshold, integral, binary);
}

void rotate_binary(
    const uint8_t* src,
    int32_t src_w,
    int32_t src_h,
    int32_t degrees,
    std::vector<uint8_t>& dst,
    int32_t& dst_w,
    int32_t& dst_h
) {
    if (degrees == 0) {
        dst_w = src_w;
        dst_h = src_h;
        dst.assign(src, src + static_cast<size_t>(src_w) * src_h);
        return;
    }
    if (degrees == 90) {
        dst_w = src_h;
        dst_h = src_w;
        dst.resize(static_cast<size_t>(dst_w) * dst_h);
        for (int32_t y = 0; y < src_h; ++y) {
            for (int32_t x = 0; x < src_w; ++x) {
                dst[static_cast<size_t>(x) * dst_w + (src_h - 1 - y)] =
                    src[static_cast<size_t>(y) * src_w + x];
            }
        }
        return;
    }
    if (degrees == 180) {
        dst_w = src_w;
        dst_h = src_h;
        dst.resize(static_cast<size_t>(dst_w) * dst_h);
        for (int32_t y = 0; y < src_h; ++y) {
            for (int32_t x = 0; x < src_w; ++x) {
                dst[static_cast<size_t>(src_h - 1 - y) * dst_w + (src_w - 1 - x)] =
                    src[static_cast<size_t>(y) * src_w + x];
            }
        }
        return;
    }
    // 270 degrees
    dst_w = src_h;
    dst_h = src_w;
    dst.resize(static_cast<size_t>(dst_w) * dst_h);
    for (int32_t y = 0; y < src_h; ++y) {
        for (int32_t x = 0; x < src_w; ++x) {
            dst[static_cast<size_t>(src_w - 1 - x) * dst_w + y] =
                src[static_cast<size_t>(y) * src_w + x];
        }
    }
}

namespace {

template <int32_t N>
void downscale_box_impl(
    const uint8_t* src,
    int32_t src_w,
    int32_t dst_w,
    int32_t dst_h,
    uint8_t* dst
) {
    constexpr int32_t area = N * N;
    constexpr int32_t round_bias = area / 2;
    for (int32_t dy = 0; dy < dst_h; ++dy) {
        uint8_t* out_row = dst + static_cast<size_t>(dy) * static_cast<size_t>(dst_w);
        const int32_t sy0 = dy * N;
        for (int32_t dx = 0; dx < dst_w; ++dx) {
            int32_t sum = round_bias;
            const int32_t sx0 = dx * N;
            for (int32_t ty = 0; ty < N; ++ty) {
                const uint8_t* in_row = src + static_cast<size_t>(sy0 + ty) * static_cast<size_t>(src_w) + sx0;
                for (int32_t tx = 0; tx < N; ++tx) {
                    sum += in_row[tx];
                }
            }
            out_row[dx] = static_cast<uint8_t>(sum / area);
        }
    }
}

} // namespace

bool downscale_box_average(
    const uint8_t* src,
    int32_t src_w,
    int32_t src_h,
    int32_t factor,
    std::vector<uint8_t>& dst,
    int32_t& dst_w,
    int32_t& dst_h
) {
    if (!src || src_w <= 0 || src_h <= 0) return false;
    if (factor != 2 && factor != 3 && factor != 4) return false;

    dst_w = src_w / factor;
    dst_h = src_h / factor;
    if (dst_w < 32 || dst_h < 5) return false;

    dst.resize(static_cast<size_t>(dst_w) * static_cast<size_t>(dst_h));
    switch (factor) {
        case 2: downscale_box_impl<2>(src, src_w, dst_w, dst_h, dst.data()); break;
        case 3: downscale_box_impl<3>(src, src_w, dst_w, dst_h, dst.data()); break;
        case 4: downscale_box_impl<4>(src, src_w, dst_w, dst_h, dst.data()); break;
        default: return false;
    }
    return true;
}

void invert_binary_inplace(std::vector<uint8_t>& binary) {
    for (uint8_t& b : binary) {
        b = (b == 0) ? 1 : 0;
    }
}

} // namespace image
} // namespace postaldecode
