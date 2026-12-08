#include "image/grayscale.hpp"
#include <algorithm>
#include <array>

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
    if (!src.data || src.width <= 0 || src.height <= 0 || src.stride < src.width) {
        return false;
    }

    int32_t x0 = (roi_w > 0) ? std::max(0, roi_x) : 0;
    int32_t y0 = (roi_h > 0) ? std::max(0, roi_y) : 0;
    int32_t w = (roi_w > 0) ? std::min(roi_w, src.width - x0) : src.width;
    int32_t h = (roi_h > 0) ? std::min(roi_h, src.height - y0) : src.height;
    if (w <= 0 || h <= 0) {
        return false;
    }

    out_w = w;
    out_h = h;
    dst.resize(static_cast<size_t>(w) * static_cast<size_t>(h));

    uint8_t min_val = 255;
    uint8_t max_val = 0;
    for (int32_t y = 0; y < h; ++y) {
        const uint8_t* row = src.data + static_cast<size_t>(y0 + y) * static_cast<size_t>(src.stride) + x0;
        for (int32_t x = 0; x < w; ++x) {
            uint8_t v = row[x];
            if (v < min_val) min_val = v;
            if (v > max_val) max_val = v;
        }
    }

    const int32_t range = static_cast<int32_t>(max_val) - static_cast<int32_t>(min_val);
    for (int32_t y = 0; y < h; ++y) {
        const uint8_t* row = src.data + static_cast<size_t>(y0 + y) * static_cast<size_t>(src.stride) + x0;
        uint8_t* out_row = dst.data() + static_cast<size_t>(y) * static_cast<size_t>(w);
        if (range <= 10) {
            std::copy_n(row, w, out_row);
        } else {
            for (int32_t x = 0; x < w; ++x) {
                int32_t norm = (static_cast<int32_t>(row[x]) - min_val) * 255 / range;
                out_row[x] = static_cast<uint8_t>(std::clamp(norm, 0, 255));
            }
        }
    }
    return true;
}

void binarize_otsu(
    const uint8_t* gray,
    int32_t width,
    int32_t height,
    std::vector<uint8_t>& binary
) {
    const size_t total = static_cast<size_t>(width) * static_cast<size_t>(height);
    binary.resize(total);
    if (total == 0) return;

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

    // Local adaptive thresholding using an integral image (handles uneven lighting)
    // combined with global Otsu as a floor/ceiling guard.
    std::vector<uint64_t> integral(static_cast<size_t>(width + 1) * static_cast<size_t>(height + 1), 0);
    for (int32_t y = 0; y < height; ++y) {
        uint64_t row_sum = 0;
        for (int32_t x = 0; x < width; ++x) {
            row_sum += gray[static_cast<size_t>(y) * width + x];
            integral[static_cast<size_t>(y + 1) * (width + 1) + (x + 1)] =
                integral[static_cast<size_t>(y) * (width + 1) + (x + 1)] + row_sum;
        }
    }

    const int32_t half_win = 15;
    for (int32_t y = 0; y < height; ++y) {
        int32_t y1 = std::max(0, y - half_win);
        int32_t y2 = std::min(height - 1, y + half_win);
        for (int32_t x = 0; x < width; ++x) {
            int32_t x1 = std::max(0, x - half_win);
            int32_t x2 = std::min(width - 1, x + half_win);
            uint64_t area = static_cast<uint64_t>(x2 - x1 + 1) * static_cast<uint64_t>(y2 - y1 + 1);
            uint64_t sum = integral[static_cast<size_t>(y2 + 1) * (width + 1) + (x2 + 1)]
                         - integral[static_cast<size_t>(y1) * (width + 1) + (x2 + 1)]
                         - integral[static_cast<size_t>(y2 + 1) * (width + 1) + x1]
                         + integral[static_cast<size_t>(y1) * (width + 1) + x1];
            uint8_t local_mean = static_cast<uint8_t>(sum / area);
            uint8_t local_thresh = (local_mean > 12) ? static_cast<uint8_t>(local_mean - 12) : 0;
            uint8_t eff_thresh = std::min(threshold, local_thresh);
            uint8_t px = gray[static_cast<size_t>(y) * width + x];
            binary[static_cast<size_t>(y) * width + x] = (px <= eff_thresh || px <= (threshold > 15 ? threshold - 15 : 0)) ? 1 : 0;
        }
    }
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

} // namespace image
} // namespace postaldecode
