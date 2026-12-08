#include "postaldecode/postaldecode.h"
#include "core/context.hpp"
#include "image/grayscale.hpp"
#include "detection/locator.hpp"
#include "classification/two_state.hpp"
#include "formats/postnet/postnet_decoder.hpp"
#include "formats/planet/planet_decoder.hpp"

#include <cstring>
#include <new>
#include <vector>

namespace {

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
    if (format == POSTAL_FORMAT_AUTO) {
        PostalStatus st = postaldecode::formats::decode_postnet_bars(bars, static_cast<size_t>(bar_count), out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        return postaldecode::formats::decode_planet_bars(bars, static_cast<size_t>(bar_count), out_result);
    }
    return POSTAL_ERR_UNSUPPORTED_FORMAT;
}

} // namespace

extern "C" {

POSTAL_API const char* POSTAL_CALL postal_version(void) {
    return "0.1.0";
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

        if (opts) {
            if (opts->struct_size != 0 && opts->struct_size != sizeof(PostalDecodeOptions)) {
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
        }

        if (target_format != POSTAL_FORMAT_AUTO &&
            target_format != POSTAL_FORMAT_POSTNET &&
            target_format != POSTAL_FORMAT_PLANET) {
            return POSTAL_ERR_UNSUPPORTED_FORMAT;
        }

        postaldecode::image::GrayView view{pixels, width, height, stride};
        int32_t norm_w = 0, norm_h = 0;
        if (!postaldecode::image::extract_and_normalize(
                view, roi_x, roi_y, roi_w, roi_h, ctx->work_gray, norm_w, norm_h)) {
            return POSTAL_ERR_INVALID_ARGUMENT;
        }

        postaldecode::image::binarize_otsu(ctx->work_gray.data(), norm_w, norm_h, ctx->binary);

        const int32_t angles[4] = {0, 90, 180, 270};
        const int32_t num_angles = try_rotations ? 4 : 1;

        std::vector<PostalResult> found;
        for (int32_t a = 0; a < num_angles; ++a) {
            int32_t rot_w = 0, rot_h = 0;
            postaldecode::image::rotate_binary(
                ctx->binary.data(), norm_w, norm_h, angles[a], ctx->rotated, rot_w, rot_h);

            auto bands = postaldecode::detection::locate_bar_bands(ctx->rotated.data(), rot_w, rot_h);
            for (const auto& band : bands) {
                auto classified = postaldecode::classification::classify_two_state(band.bars);
                if (!classified.valid) continue;

                PostalResult res{};
                PostalStatus st = decode_bars_internal(
                    target_format,
                    classified.states.data(),
                    static_cast<int32_t>(classified.states.size()),
                    &res
                );
                if (st == POSTAL_OK) {
                    res.confidence = classified.confidence;
                    res.orientation_deg = angles[a];
                    bool duplicate = false;
                    for (const auto& existing : found) {
                        if (existing.format == res.format &&
                            std::strcmp(existing.payload, res.payload) == 0) {
                            duplicate = true;
                            break;
                        }
                    }
                    if (!duplicate) {
                        found.push_back(res);
                    }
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
