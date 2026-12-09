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
        st = decode_bars_internal(POSTAL_FORMAT_RM4SCC, bars, bar_count, out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        st = decode_bars_internal(POSTAL_FORMAT_JAPAN_POST, bars, bar_count, out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        st = decode_bars_internal(POSTAL_FORMAT_IMB, bars, bar_count, out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        st = decode_bars_internal(POSTAL_FORMAT_AUSPOST, bars, bar_count, out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        st = decode_bars_internal(POSTAL_FORMAT_MAILMARK, bars, bar_count, out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        st = decode_bars_internal(POSTAL_FORMAT_KOREA_POST, bars, bar_count, out_result);
        if (st == POSTAL_OK) return POSTAL_OK;
        return decode_bars_internal(POSTAL_FORMAT_KIX, bars, bar_count, out_result);
    }
    return POSTAL_ERR_UNSUPPORTED_FORMAT;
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
            target_format != POSTAL_FORMAT_PLANET &&
            target_format != POSTAL_FORMAT_RM4SCC &&
            target_format != POSTAL_FORMAT_KIX &&
            target_format != POSTAL_FORMAT_JAPAN_POST &&
            target_format != POSTAL_FORMAT_IMB &&
            target_format != POSTAL_FORMAT_AUSPOST) {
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

            if (target_format == POSTAL_FORMAT_AUTO || target_format == POSTAL_FORMAT_KOREA_POST) {
                auto kp = postaldecode::formats::korea_post::decode_korea_post_gray(
                    ctx->rotated.data(), rot_w, rot_h);
                if (kp.status == POSTAL_OK) {
                    PostalResult res{};
                    res.format = POSTAL_FORMAT_KOREA_POST;
                    std::strncpy(res.payload, kp.payload.c_str(), sizeof(res.payload) - 1);
                    res.payload_length = static_cast<int32_t>(std::strlen(res.payload));
                    res.check_digit_valid = kp.check_digit_valid ? 1 : 0;
                    res.confidence = kp.confidence;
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

            auto bands = postaldecode::detection::locate_bar_bands(ctx->rotated.data(), rot_w, rot_h);
            for (const auto& band : bands) {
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
                        st = decode_bars_internal(
                            target_format,
                            four.states.data(),
                            static_cast<int32_t>(four.states.size()),
                            &res
                        );
                        conf = four.confidence;
                    }
                }

                if (st == POSTAL_OK) {
                    res.confidence = conf;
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
