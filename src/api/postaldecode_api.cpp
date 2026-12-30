#include "postaldecode/postaldecode.h"
#include "core/context.hpp"
#include "image/grayscale.hpp"
#include "detection/locator.hpp"
#include "classification/two_state.hpp"
#include "classification/four_state.hpp"
#include "formats/postnet/postnet_decoder.hpp"
#include "formats/planet/planet_decoder.hpp"
#include "formats/rm4scc/rm4scc_decoder.hpp"
#include "formats/kix/kix_decoder.hpp"
#include "formats/japan_post/japan_post_decoder.hpp"
#include "formats/imb/imb_decoder.hpp"
#include "formats/auspost/auspost_decoder.hpp"
#include "formats/korea_post/korea_post_decoder.hpp"
#include "formats/mailmark/mailmark_decoder.hpp"

#include <cstddef>
#include <cstring>
#include <new>
#include <vector>

namespace {

constexpr uint32_t kLegacyOptsSize = static_cast<uint32_t>(offsetof(PostalDecodeOptions, rotation_hint_deg));
constexpr uint32_t kV11OptsSize = static_cast<uint32_t>(offsetof(PostalDecodeOptions, try_invert));

PostalStatus decode_four_state_auto(
    const PostalBarState* bars,
    int32_t bar_count,
    PostalResult* out_result
);

bool has_duplicate(const std::vector<PostalResult>& found, const PostalResult& candidate) {
    for (const auto& existing : found) {
        if (existing.format == candidate.format &&
            std::strcmp(existing.payload, candidate.payload) == 0) {
            return true;
        }
    }
    return false;
}

int32_t normalize_angle(int32_t deg) {
    if (deg == 90 || deg == 180 || deg == 270) return deg;
    return 0;
}

PostalStatus decode_bars_internal(
    PostalFormat format,
    const PostalBarState* bars,
    int32_t bar_count,
    PostalResult* out_result
) {
    if (format == POSTAL_FORMAT_POSTNET) {
        return postaldecode::formats::decode_postnet_bars(bars, static_cast<size_t>(bar_count), out_result);
    }
    if (format == POSTAL_FORMAT_PLANET) {
        return postaldecode::formats::decode_planet_bars(bars, static_cast<size_t>(bar_count), out_result);
    }
    if (format == POSTAL_FORMAT_RM4SCC) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::rm4scc::decode_rm4scc_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_RM4SCC;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = r.check_digit_valid ? 1 : 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_KIX) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::kix::decode_kix_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_KIX;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_JAPAN_POST) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::japan_post::decode_japan_post_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_JAPAN_POST;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = r.check_digit_valid ? 1 : 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_IMB) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::imb::decode_imb_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_IMB;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = r.check_digit_valid ? 1 : 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_AUSPOST) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::auspost::decode_auspost_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_AUSPOST;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = r.check_digit_valid ? 1 : 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_KOREA_POST) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::korea_post::decode_korea_post_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_KOREA_POST;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = r.check_digit_valid ? 1 : 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_MAILMARK) {
        std::vector<PostalBarState> vec(bars, bars + bar_count);
        auto r = postaldecode::formats::mailmark::decode_mailmark_bars(vec);
        if (r.status == POSTAL_OK) {
            std::memset(out_result, 0, sizeof(PostalResult));
            out_result->format = POSTAL_FORMAT_MAILMARK;
            std::strncpy(out_result->payload, r.payload.c_str(), sizeof(out_result->payload) - 1);
            out_result->payload_length = static_cast<int32_t>(std::strlen(out_result->payload));
            out_result->check_digit_valid = r.check_digit_valid ? 1 : 0;
            out_result->confidence = r.confidence;
        }
        return r.status;
    }
    if (format == POSTAL_FORMAT_AUTO) {
        PostalStatus st = postaldecode::formats::decode_postnet_bars(bars, static_cast<size_t>(bar_count), out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        st = postaldecode::formats::decode_planet_bars(bars, static_cast<size_t>(bar_count), out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        return decode_four_state_auto(bars, bar_count, out_result);
    }
    return POSTAL_ERR_UNSUPPORTED_FORMAT;
}

PostalStatus decode_four_state_auto(
    const PostalBarState* bars,
    int32_t bar_count,
    PostalResult* out_result
) {
    PostalStatus st = decode_bars_internal(POSTAL_FORMAT_RM4SCC, bars, bar_count, out_result);
    if (st == POSTAL_OK) return POSTAL_OK;
    st = decode_bars_internal(POSTAL_FORMAT_JAPAN_POST, bars, bar_count, out_result);
    if (st == POSTAL_OK) return POSTAL_OK;
    st = decode_bars_internal(POSTAL_FORMAT_IMB, bars, bar_count, out_result);
    if (st == POSTAL_OK) return POSTAL_OK;
    st = decode_bars_internal(POSTAL_FORMAT_AUSPOST, bars, bar_count, out_result);
    if (st == POSTAL_OK) return POSTAL_OK;
    st = decode_bars_internal(POSTAL_FORMAT_MAILMARK, bars, bar_count, out_result);
    if (st == POSTAL_OK) return POSTAL_OK;
    return decode_bars_internal(POSTAL_FORMAT_KIX, bars, bar_count, out_result);
}

void try_decode_bands(
    const std::vector<postaldecode::detection::CandidateBand>& bands,
    PostalFormat target_format,
    int32_t angle_deg,
    int32_t max_results,
    std::vector<PostalResult>& found
) {
    for (const auto& band : bands) {
        if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
            return;
        }
        PostalResult res{};
        PostalStatus st = POSTAL_ERR_NOT_FOUND;
        float conf = 0.0f;

        if (target_format == POSTAL_FORMAT_AUTO ||
            target_format == POSTAL_FORMAT_POSTNET ||
            target_format == POSTAL_FORMAT_PLANET) {
            auto classified = postaldecode::classification::classify_two_state(band.bars);
            if (classified.valid) {
                st = decode_bars_internal(
                    target_format == POSTAL_FORMAT_AUTO ? POSTAL_FORMAT_POSTNET : target_format,
                    classified.states.data(),
                    static_cast<int32_t>(classified.states.size()),
                    &res
                );
                if (st != POSTAL_OK && target_format == POSTAL_FORMAT_AUTO) {
                    st = decode_bars_internal(
                        POSTAL_FORMAT_PLANET,
                        classified.states.data(),
                        static_cast<int32_t>(classified.states.size()),
                        &res
                    );
                }
                conf = classified.confidence;
            }
        }

        if (st != POSTAL_OK &&
            (target_format == POSTAL_FORMAT_AUTO ||
             target_format == POSTAL_FORMAT_RM4SCC ||
             target_format == POSTAL_FORMAT_KIX ||
             target_format == POSTAL_FORMAT_JAPAN_POST ||
             target_format == POSTAL_FORMAT_IMB ||
             target_format == POSTAL_FORMAT_AUSPOST ||
             target_format == POSTAL_FORMAT_MAILMARK)) {
            auto four = postaldecode::classification::classify_four_state(band.bars);
            if (four.valid) {
                st = (target_format == POSTAL_FORMAT_AUTO)
                    ? decode_four_state_auto(
                        four.states.data(),
                        static_cast<int32_t>(four.states.size()),
                        &res)
                    : decode_bars_internal(
                        target_format,
                        four.states.data(),
                        static_cast<int32_t>(four.states.size()),
                        &res);
                conf = four.confidence;
            }
        }

        if (st == POSTAL_OK) {
            res.confidence = conf;
            res.orientation_deg = angle_deg;
            if (!has_duplicate(found, res)) {
                found.push_back(res);
            }
        }
    }
}

void try_decode_binary_orientation(
    PostalContext* ctx,
    int32_t norm_w,
    int32_t norm_h,
    int32_t angle_deg,
    PostalFormat target_format,
    int32_t max_results,
    bool try_skew,
    std::vector<PostalResult>& found
) {
    int32_t rot_w = norm_w;
    int32_t rot_h = norm_h;
    const uint8_t* rot_ptr = ctx->binary.data();
    if (angle_deg != 0) {
        postaldecode::image::rotate_binary(
            ctx->binary.data(), norm_w, norm_h, angle_deg, ctx->rotated, rot_w, rot_h);
        rot_ptr = ctx->rotated.data();
    }

    // In AUTO mode, run 2-state/4-state band localization (with start/stop framing and
    // format-specific checksums) before Korea Post's single-scanline 1D heuristic.
    if (target_format != POSTAL_FORMAT_KOREA_POST) {
        auto bands = postaldecode::detection::locate_bar_bands(rot_ptr, rot_w, rot_h);
        try_decode_bands(bands, target_format, angle_deg, max_results, found);
    }

    if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
        return;
    }

    if (target_format == POSTAL_FORMAT_AUTO || target_format == POSTAL_FORMAT_KOREA_POST) {
        auto kp = postaldecode::formats::korea_post::decode_korea_post_gray(rot_ptr, rot_w, rot_h);
        if (kp.status == POSTAL_OK) {
            PostalResult res{};
            res.format = POSTAL_FORMAT_KOREA_POST;
            std::strncpy(res.payload, kp.payload.c_str(), sizeof(res.payload) - 1);
            res.payload_length = static_cast<int32_t>(std::strlen(res.payload));
            res.check_digit_valid = kp.check_digit_valid ? 1 : 0;
            res.confidence = kp.confidence;
            res.orientation_deg = angle_deg;
            if (!has_duplicate(found, res)) {
                found.push_back(res);
            }
        }
    }

    if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
        return;
    }

    if (target_format != POSTAL_FORMAT_KOREA_POST && try_skew && found.empty()) {
        static constexpr float kSkewAngles[] = {2.0f, -2.0f, 5.0f, -5.0f, 10.0f, -10.0f, 15.0f, -15.0f, 20.0f, -20.0f};
        for (float skew : kSkewAngles) {
            auto sbands = postaldecode::detection::locate_bar_bands_skewed(rot_ptr, rot_w, rot_h, skew);
            try_decode_bands(sbands, target_format, angle_deg, max_results, found);
            if (!found.empty()) {
                break;
            }
        }
    }
}

} // namespace

extern "C" {

#ifndef POSTALDECODE_VERSION
#define POSTALDECODE_VERSION "1.0.0"
#endif

POSTAL_API const char* POSTAL_CALL postal_version(void) {
    return POSTALDECODE_VERSION;
}

POSTAL_API PostalContext* POSTAL_CALL postal_create(void) {
    try {
        return new (std::nothrow) PostalContext();
    } catch (...) {
        return nullptr;
    }
}

POSTAL_API void POSTAL_CALL postal_destroy(PostalContext* ctx) {
    delete ctx;
}

POSTAL_API PostalStatus POSTAL_CALL postal_decode_bars(
    PostalContext* ctx,
    PostalFormat format,
    const PostalBarState* bars,
    int32_t bar_count,
    PostalResult* out_result
) {
    if (!ctx || !bars || bar_count <= 0 || !out_result) {
        return POSTAL_ERR_INVALID_ARGUMENT;
    }
    try {
        return decode_bars_internal(format, bars, bar_count, out_result);
    } catch (...) {
        return POSTAL_ERR_INTERNAL;
    }
}

POSTAL_API PostalStatus POSTAL_CALL postal_decode_gray(
    PostalContext* ctx,
    const uint8_t* pixels,
    int32_t width,
    int32_t height,
    int32_t stride,
    const PostalDecodeOptions* opts,
    PostalResultList* out_results
) {
    if (!ctx || !pixels || width <= 0 || height <= 0 || stride < width || !out_results) {
        return POSTAL_ERR_INVALID_ARGUMENT;
    }

    out_results->results = nullptr;
    out_results->count = 0;

    try {
        PostalFormat target_format = POSTAL_FORMAT_AUTO;
        int32_t roi_x = 0, roi_y = 0, roi_w = 0, roi_h = 0;
        int32_t try_rotations = 1;
        int32_t rotation_hint_deg = 0;
        int32_t max_results = 0;
        int32_t scan_mode = POSTAL_SCAN_MODE_DEFAULT;
        int32_t pixel_stride = 1;
        int32_t try_invert = 0;
        int32_t try_downscale = 0;

        if (opts) {
            if (opts->struct_size != 0 &&
                opts->struct_size != kLegacyOptsSize &&
                opts->struct_size != kV11OptsSize &&
                opts->struct_size != sizeof(PostalDecodeOptions)) {
                return POSTAL_ERR_INVALID_ARGUMENT;
            }
            if (opts->format != POSTAL_FORMAT_UNKNOWN) {
                target_format = opts->format;
            }
            roi_x = opts->roi_x;
            roi_y = opts->roi_y;
            roi_w = opts->roi_width;
            roi_h = opts->roi_height;
            try_rotations = opts->try_rotations;

            if (opts->struct_size >= kV11OptsSize) {
                rotation_hint_deg = normalize_angle(opts->rotation_hint_deg);
                max_results = opts->max_results > 0 ? opts->max_results : 0;
                scan_mode = opts->scan_mode;
                pixel_stride = (opts->pixel_stride > 0) ? opts->pixel_stride : 1;
            }
            if (opts->struct_size >= sizeof(PostalDecodeOptions)) {
                try_invert = opts->try_invert;
                try_downscale = opts->try_downscale;
            }
        }

        if (target_format != POSTAL_FORMAT_AUTO &&
            target_format != POSTAL_FORMAT_POSTNET &&
            target_format != POSTAL_FORMAT_PLANET &&
            target_format != POSTAL_FORMAT_RM4SCC &&
            target_format != POSTAL_FORMAT_KIX &&
            target_format != POSTAL_FORMAT_JAPAN_POST &&
            target_format != POSTAL_FORMAT_IMB &&
            target_format != POSTAL_FORMAT_AUSPOST &&
            target_format != POSTAL_FORMAT_MAILMARK &&
            target_format != POSTAL_FORMAT_KOREA_POST) {
            return POSTAL_ERR_UNSUPPORTED_FORMAT;
        }

        postaldecode::image::GrayView view{pixels, width, height, stride, pixel_stride};
        int32_t norm_w = 0, norm_h = 0;
        int32_t contrast_range = 255;
        if (!postaldecode::image::extract_and_normalize(
                view, roi_x, roi_y, roi_w, roi_h, ctx->work_gray, norm_w, norm_h, &contrast_range)) {
            return POSTAL_ERR_INVALID_ARGUMENT;
        }
        // Empty/uniform frame early exit: zero plausible contrast for any barcode.
        if (contrast_range <= 10) {
            return POSTAL_ERR_NOT_FOUND;
        }

        // Order orientations starting from rotation_hint_deg.
        int32_t angles[4] = {0, 90, 180, 270};
        if (rotation_hint_deg != 0) {
            angles[0] = rotation_hint_deg;
            int idx = 1;
            for (int32_t cand : {0, 90, 180, 270}) {
                if (cand != rotation_hint_deg) {
                    angles[idx++] = cand;
                }
            }
        }
        const int32_t num_angles = try_rotations ? 4 : 1;

        const uint8_t otsu_thresh = postaldecode::image::compute_otsu_threshold(
            ctx->work_gray.data(), norm_w, norm_h);

        std::vector<PostalResult> found;

        // Stage 1: Fast path — global Otsu threshold (no integral-image allocation).
        postaldecode::image::binarize_global(
            ctx->work_gray.data(), norm_w, norm_h, otsu_thresh, ctx->binary);
        for (int32_t a = 0; a < num_angles; ++a) {
            try_decode_binary_orientation(
                ctx, norm_w, norm_h, angles[a], target_format, max_results, false, found);
            if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
                break;
            }
        }

        const bool enable_invert =
            (try_invert > 0) ||
            (try_invert == 0 && scan_mode != POSTAL_SCAN_MODE_FAST);

        // Stage 1b: Cheap inverted global Otsu fast path (before expensive adaptive integral image).
        if (found.empty() && enable_invert) {
            postaldecode::image::invert_binary_inplace(ctx->binary);
            for (int32_t a = 0; a < num_angles; ++a) {
                try_decode_binary_orientation(
                    ctx, norm_w, norm_h, angles[a], target_format, max_results, false, found);
                if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
                    break;
                }
            }
        }

        // Stage 2: Downscaled fast path for large images (2x/3x/4x box-average).
        const bool enable_downscale =
            (try_downscale > 0) ||
            (try_downscale == 0 && scan_mode != POSTAL_SCAN_MODE_FAST);
        if (found.empty() && enable_downscale) {
            const int32_t min_dim = std::min(norm_w, norm_h);
            static constexpr int32_t kScales[] = {2, 3, 4};
            for (int32_t factor : kScales) {
                if (try_downscale <= 0 && min_dim < factor * 240) {
                    continue;
                }
                int32_t sw = 0, sh = 0;
                if (!postaldecode::image::downscale_box_average(
                        ctx->work_gray.data(), norm_w, norm_h, factor, ctx->scaled_gray, sw, sh)) {
                    continue;
                }
                const uint8_t s_thresh = postaldecode::image::compute_otsu_threshold(
                    ctx->scaled_gray.data(), sw, sh);
                postaldecode::image::binarize_global(
                    ctx->scaled_gray.data(), sw, sh, s_thresh, ctx->binary);
                for (int32_t a = 0; a < num_angles; ++a) {
                    try_decode_binary_orientation(
                        ctx, sw, sh, angles[a], target_format, max_results, false, found);
                    if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
                        break;
                    }
                }
                if (!found.empty()) {
                    break;
                }
            }
        }

        // Stage 3: Adaptive threshold fallback (reusing ctx->integral) when fast path
        // found nothing (or when explicitly running ROBUST mode).
        const bool want_adaptive =
            (scan_mode != POSTAL_SCAN_MODE_FAST) &&
            (found.empty() || scan_mode == POSTAL_SCAN_MODE_ROBUST);
        const bool want_skew = (scan_mode == POSTAL_SCAN_MODE_ROBUST) ||
                               (scan_mode == POSTAL_SCAN_MODE_DEFAULT && found.empty());

        if (want_adaptive && (max_results == 0 || static_cast<int32_t>(found.size()) < max_results)) {
            postaldecode::image::binarize_adaptive(
                ctx->work_gray.data(), norm_w, norm_h, otsu_thresh, ctx->integral, ctx->binary);
            for (int32_t a = 0; a < num_angles; ++a) {
                try_decode_binary_orientation(
                    ctx, norm_w, norm_h, angles[a], target_format, max_results, false, found);
                if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
                    break;
                }
            }

            // Stage 4: Inverted barcode fallback (light bars on dark background).
            if (found.empty() && enable_invert) {
                postaldecode::image::invert_binary_inplace(ctx->binary);
                for (int32_t a = 0; a < num_angles; ++a) {
                    try_decode_binary_orientation(
                        ctx, norm_w, norm_h, angles[a], target_format, max_results, false, found);
                    if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
                        break;
                    }
                }
                if (found.empty() && want_skew) {
                    for (int32_t a = 0; a < num_angles; ++a) {
                        try_decode_binary_orientation(
                            ctx, norm_w, norm_h, angles[a], target_format, max_results, true, found);
                        if (!found.empty()) {
                            break;
                        }
                    }
                }
                // Restore normal polarity before Stage 5 if still not found.
                if (found.empty()) {
                    postaldecode::image::invert_binary_inplace(ctx->binary);
                }
            }

            // Stage 5: Skew-tolerant fallback if still no barcode found.
            if (want_skew && found.empty()) {
                for (int32_t a = 0; a < num_angles; ++a) {
                    try_decode_binary_orientation(
                        ctx, norm_w, norm_h, angles[a], target_format, max_results, true, found);
                    if (!found.empty()) {
                        break;
                    }
                }
            }
        } else if (found.empty() && try_invert > 0) {
            // Even in FAST mode, honor explicit try_invert = 1.
            postaldecode::image::binarize_global(
                ctx->work_gray.data(), norm_w, norm_h, otsu_thresh, ctx->binary);
            postaldecode::image::invert_binary_inplace(ctx->binary);
            for (int32_t a = 0; a < num_angles; ++a) {
                try_decode_binary_orientation(
                    ctx, norm_w, norm_h, angles[a], target_format, max_results, false, found);
                if (max_results > 0 && static_cast<int32_t>(found.size()) >= max_results) {
                    break;
                }
            }
        }

        if (found.empty()) {
            return POSTAL_ERR_NOT_FOUND;
        }

        out_results->results = new (std::nothrow) PostalResult[found.size()];
        if (!out_results->results) {
            return POSTAL_ERR_OUT_OF_MEMORY;
        }
        std::memcpy(out_results->results, found.data(), found.size() * sizeof(PostalResult));
        out_results->count = static_cast<int32_t>(found.size());
        return POSTAL_OK;
    } catch (...) {
        postal_free_results(out_results);
        return POSTAL_ERR_INTERNAL;
    }
}

POSTAL_API void POSTAL_CALL postal_free_results(PostalResultList* results) {
    if (!results) return;
    delete[] results->results;
    results->results = nullptr;
    results->count = 0;
}

} // extern "C"
