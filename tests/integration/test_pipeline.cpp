#include "postaldecode/postaldecode.h"
#include <cstddef>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

std::vector<PostalBarState> build_postnet_bars(const char* digits) {
    static constexpr int kTable[10][5] = {
        {1,1,0,0,0},{0,0,0,1,1},{0,0,1,0,1},{0,0,1,1,0},{0,1,0,0,1},
        {0,1,0,1,0},{0,1,1,0,0},{1,0,0,0,1},{1,0,0,1,0},{1,0,1,0,0}
    };
    std::vector<PostalBarState> bars = { POSTAL_BAR_TALL };
    int sum = 0;
    for (size_t i = 0; digits[i] != '\0'; ++i) {
        int d = digits[i] - '0';
        sum += d;
        for (int b = 0; b < 5; ++b) {
            bars.push_back(kTable[d][b] ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
        }
    }
    int check = (10 - (sum % 10)) % 10;
    for (int b = 0; b < 5; ++b) {
        bars.push_back(kTable[check][b] ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
    }
    bars.push_back(POSTAL_BAR_TALL);
    return bars;
}

std::vector<PostalBarState> build_planet_bars(const char* digits) {
    static constexpr int kTable[10][5] = {
        {0,0,1,1,1},{1,1,1,0,0},{1,1,0,1,0},{1,1,0,0,1},{1,0,1,1,0},
        {1,0,1,0,1},{1,0,0,1,1},{0,1,1,1,0},{0,1,1,0,1},{0,1,0,1,1}
    };
    std::vector<PostalBarState> bars = { POSTAL_BAR_TALL };
    int sum = 0;
    for (size_t i = 0; digits[i] != '\0'; ++i) {
        int d = digits[i] - '0';
        sum += d;
        for (int b = 0; b < 5; ++b) {
            bars.push_back(kTable[d][b] ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
        }
    }
    int check = (10 - (sum % 10)) % 10;
    for (int b = 0; b < 5; ++b) {
        bars.push_back(kTable[check][b] ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
    }
    bars.push_back(POSTAL_BAR_TALL);
    return bars;
}

void render_bars_to_gray(
    const std::vector<PostalBarState>& bars,
    std::vector<uint8_t>& img,
    int32_t& width,
    int32_t& height,
    int32_t stride_pad = 0,
    uint8_t bg_val = 255,
    uint8_t fg_val = 0
) {
    const int32_t pitch = 6;
    const int32_t bar_w = 3;
    const int32_t margin_x = 20;
    const int32_t margin_y = 20;
    const int32_t tall_h = 24;
    const int32_t short_h = 10;

    width = margin_x * 2 + static_cast<int32_t>(bars.size()) * pitch;
    height = margin_y * 2 + tall_h;
    int32_t stride = width + stride_pad;
    img.assign(static_cast<size_t>(stride) * height, bg_val);

    for (size_t i = 0; i < bars.size(); ++i) {
        int32_t x0 = margin_x + static_cast<int32_t>(i) * pitch;
        int32_t h = (bars[i] == POSTAL_BAR_TALL) ? tall_h : short_h;
        int32_t y0 = margin_y + (tall_h - h);
        for (int32_t y = y0; y < y0 + h; ++y) {
            for (int32_t x = x0; x < x0 + bar_w; ++x) {
                img[static_cast<size_t>(y) * stride + x] = fg_val;
            }
        }
    }
}

std::vector<uint8_t> rotate_gray_90(const std::vector<uint8_t>& src, int32_t w, int32_t h, int32_t& out_w, int32_t& out_h) {
    out_w = h;
    out_h = w;
    std::vector<uint8_t> dst(static_cast<size_t>(out_w) * out_h);
    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            dst[static_cast<size_t>(x) * out_w + (h - 1 - y)] = src[static_cast<size_t>(y) * w + x];
        }
    }
    return dst;
}

} // namespace

int run_pipeline_tests() {
    int failures = 0;
    PostalContext* ctx1 = postal_create();
    PostalContext* ctx2 = postal_create();
    if (!ctx1 || !ctx2) return 1;

    // 1. POSTNET 0-degree + non-tight stride
    {
        auto bars = build_postnet_bars("12345");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        const int32_t pad = 17;
        render_bars_to_gray(bars, img, w, h, pad);
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w + pad, nullptr, &results);
        if (st != POSTAL_OK || results.count != 1 || std::strcmp(results.results[0].payload, "12345") != 0) {
            std::cerr << "[FAIL] Pipeline POSTNET with stride padding\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 2. PLANET 0-degree + low contrast
    {
        auto bars = build_planet_bars("40123456789");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h, 0, 180, 110);
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx2, img.data(), w, h, w, nullptr, &results);
        if (st != POSTAL_OK || results.count != 1 ||
            results.results[0].format != POSTAL_FORMAT_PLANET ||
            std::strcmp(results.results[0].payload, "40123456789") != 0) {
            std::cerr << "[FAIL] Pipeline PLANET low contrast\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 3. 90-degree rotated POSTNET
    {
        auto bars = build_postnet_bars("902101234");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h);
        int32_t rw = 0, rh = 0;
        auto rot = rotate_gray_90(img, w, h, rw, rh);
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, rot.data(), rw, rh, rw, nullptr, &results);
        if (st != POSTAL_OK || results.count != 1 || std::strcmp(results.results[0].payload, "902101234") != 0) {
            std::cerr << "[FAIL] Pipeline POSTNET 90-degree rotation\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 4. Invalid image buffers
    {
        uint8_t dummy[16] = {0};
        PostalResultList results{};
        if (postal_decode_gray(ctx1, nullptr, 10, 10, 10, nullptr, &results) != POSTAL_ERR_INVALID_ARGUMENT ||
            postal_decode_gray(ctx1, dummy, 0, 10, 10, nullptr, &results) != POSTAL_ERR_INVALID_ARGUMENT ||
            postal_decode_gray(ctx1, dummy, 10, 10, 5, nullptr, &results) != POSTAL_ERR_INVALID_ARGUMENT) {
            std::cerr << "[FAIL] Pipeline invalid buffer checks\n";
            ++failures;
        }
    }

    // 5. Public C API RM4SCC & KIX bar-sequence decoding + AUTO disambiguation
    {
        // RM4SCC "0" = T T F F (row 1, col 1), checksum "0" = T T F F, Start=A, Stop=F
        const PostalBarState rm4scc_0[] = {
            POSTAL_BAR_ASCENDER,
            POSTAL_BAR_TRACKER, POSTAL_BAR_TRACKER, POSTAL_BAR_FULL, POSTAL_BAR_FULL,
            POSTAL_BAR_TRACKER, POSTAL_BAR_TRACKER, POSTAL_BAR_FULL, POSTAL_BAR_FULL,
            POSTAL_BAR_FULL
        };
        PostalResult res{};
        PostalStatus st = postal_decode_bars(ctx1, POSTAL_FORMAT_AUTO, rm4scc_0, 10, &res);
        if (st != POSTAL_OK || res.format != POSTAL_FORMAT_RM4SCC ||
            std::strcmp(res.payload, "0") != 0 || res.check_digit_valid != 1) {
            std::cerr << "[FAIL] Pipeline RM4SCC AUTO decode\n";
            ++failures;
        }

        // KIX "00" = T T F F T T F F (8 bars, no start/stop, no checksum)
        const PostalBarState kix_00[] = {
            POSTAL_BAR_TRACKER, POSTAL_BAR_TRACKER, POSTAL_BAR_FULL, POSTAL_BAR_FULL,
            POSTAL_BAR_TRACKER, POSTAL_BAR_TRACKER, POSTAL_BAR_FULL, POSTAL_BAR_FULL
        };
        res = PostalResult{};
        st = postal_decode_bars(ctx1, POSTAL_FORMAT_AUTO, kix_00, 8, &res);
        if (st != POSTAL_OK || res.format != POSTAL_FORMAT_KIX ||
            std::strcmp(res.payload, "00") != 0 || res.check_digit_valid != 0) {
            std::cerr << "[FAIL] Pipeline KIX AUTO decode\n";
            ++failures;
        }

        // AusPost 37-bar all-zero codeword via public API
        std::vector<PostalBarState> aus_37;
        aus_37.push_back(POSTAL_BAR_ASCENDER);
        aus_37.push_back(POSTAL_BAR_TRACKER);
        for (int i = 0; i < 33; ++i) aus_37.push_back(POSTAL_BAR_FULL);
        aus_37.push_back(POSTAL_BAR_ASCENDER);
        aus_37.push_back(POSTAL_BAR_TRACKER);
        res = PostalResult{};
        st = postal_decode_bars(ctx1, POSTAL_FORMAT_AUSPOST, aus_37.data(), 37, &res);
        if (st != POSTAL_OK || res.format != POSTAL_FORMAT_AUSPOST ||
            std::strcmp(res.payload, "0000000000") != 0 || res.check_digit_valid != 1) {
            std::cerr << "[FAIL] Pipeline AusPost public API decode\n";
            ++failures;
        }
    }

    // 6. Explicit POSTAL_FORMAT_MAILMARK and POSTAL_FORMAT_KOREA_POST must be accepted (not UNSUPPORTED_FORMAT)
    {
        std::vector<uint8_t> blank(120 * 40, 255);
        PostalDecodeOptions opts{};
        opts.struct_size = sizeof(PostalDecodeOptions);
        opts.format = POSTAL_FORMAT_MAILMARK;
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, blank.data(), 120, 40, 120, &opts, &results);
        if (st == POSTAL_ERR_UNSUPPORTED_FORMAT) {
            std::cerr << "[FAIL] Explicit POSTAL_FORMAT_MAILMARK returned UNSUPPORTED_FORMAT\n";
            ++failures;
        }
        postal_free_results(&results);

        opts.format = POSTAL_FORMAT_KOREA_POST;
        st = postal_decode_gray(ctx1, blank.data(), 120, 40, 120, &opts, &results);
        if (st == POSTAL_ERR_UNSUPPORTED_FORMAT) {
            std::cerr << "[FAIL] Explicit POSTAL_FORMAT_KOREA_POST returned UNSUPPORTED_FORMAT\n";
            ++failures;
        }
        postal_free_results(&results);

        // Truly unsupported format value must still be rejected.
        opts.format = static_cast<PostalFormat>(999);
        st = postal_decode_gray(ctx1, blank.data(), 120, 40, 120, &opts, &results);
        if (st != POSTAL_ERR_UNSUPPORTED_FORMAT) {
            std::cerr << "[FAIL] Invalid format 999 should return UNSUPPORTED_FORMAT\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 7. 180-degree and 270-degree rotation tests
    {
        auto bars = build_postnet_bars("54321");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h);

        int32_t w180 = 0, h180 = 0, w90 = 0, h90 = 0, w270 = 0, h270 = 0;
        auto r90 = rotate_gray_90(img, w, h, w90, h90);
        auto r180 = rotate_gray_90(r90, w90, h90, w180, h180);
        auto r270 = rotate_gray_90(r180, w180, h180, w270, h270);

        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, r180.data(), w180, h180, w180, nullptr, &results);
        if (st != POSTAL_OK || results.count < 1 || std::strcmp(results.results[0].payload, "54321") != 0) {
            std::cerr << "[FAIL] Pipeline POSTNET 180-degree rotation\n";
            ++failures;
        }
        postal_free_results(&results);

        st = postal_decode_gray(ctx1, r270.data(), w270, h270, w270, nullptr, &results);
        if (st != POSTAL_OK || results.count < 1 || std::strcmp(results.results[0].payload, "54321") != 0) {
            std::cerr << "[FAIL] Pipeline POSTNET 270-degree rotation\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 8. Legacy 28-byte PostalDecodeOptions ABI compatibility
    {
        auto bars = build_postnet_bars("12345");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h);
        PostalDecodeOptions legacy_opts{};
        legacy_opts.struct_size = static_cast<uint32_t>(offsetof(PostalDecodeOptions, rotation_hint_deg));
        legacy_opts.format = POSTAL_FORMAT_AUTO;
        legacy_opts.try_rotations = 1;
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, &legacy_opts, &results);
        if (st != POSTAL_OK || results.count != 1 || std::strcmp(results.results[0].payload, "12345") != 0) {
            std::cerr << "[FAIL] Legacy 28-byte PostalDecodeOptions compatibility\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 9. Extended options: pixel_stride=2, FAST mode, max_results=1, invalid ROI
    {
        auto bars = build_postnet_bars("12345");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h);

        std::vector<uint8_t> interleaved(static_cast<size_t>(w) * 2 * static_cast<size_t>(h), 99);
        for (int32_t y = 0; y < h; ++y) {
            for (int32_t x = 0; x < w; ++x) {
                interleaved[static_cast<size_t>(y) * w * 2 + static_cast<size_t>(x) * 2] =
                    img[static_cast<size_t>(y) * w + x];
            }
        }
        PostalDecodeOptions opts{};
        opts.struct_size = sizeof(PostalDecodeOptions);
        opts.format = POSTAL_FORMAT_POSTNET;
        opts.try_rotations = 1;
        opts.rotation_hint_deg = 0;
        opts.max_results = 1;
        opts.scan_mode = POSTAL_SCAN_MODE_FAST;
        opts.pixel_stride = 2;
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, interleaved.data(), w, h, w * 2, &opts, &results);
        if (st != POSTAL_OK || results.count != 1 || std::strcmp(results.results[0].payload, "12345") != 0) {
            std::cerr << "[FAIL] Extended options pixel_stride=2 / FAST mode\n";
            ++failures;
        }
        postal_free_results(&results);

        // Negative ROI must return INVALID_ARGUMENT.
        opts.pixel_stride = 1;
        opts.roi_x = -5;
        st = postal_decode_gray(ctx1, img.data(), w, h, w, &opts, &results);
        if (st != POSTAL_ERR_INVALID_ARGUMENT) {
            std::cerr << "[FAIL] Negative ROI should return INVALID_ARGUMENT\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 10. Inverted barcode (light bars on dark background) + inverted 90-degree rotation
    {
        auto bars = build_postnet_bars("12345");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h, 0, 20, 235);
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, nullptr, &results);
        if (st != POSTAL_OK || results.count < 1 || std::strcmp(results.results[0].payload, "12345") != 0) {
            std::cerr << "[FAIL] Inverted POSTNET decode\n";
            ++failures;
        }
        postal_free_results(&results);

        int32_t rw = 0, rh = 0;
        auto rot = rotate_gray_90(img, w, h, rw, rh);
        st = postal_decode_gray(ctx1, rot.data(), rw, rh, rw, nullptr, &results);
        if (st != POSTAL_OK || results.count < 1 || std::strcmp(results.results[0].payload, "12345") != 0) {
            std::cerr << "[FAIL] Inverted 90-deg POSTNET decode\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 11. Explicit downscaled scanning (2x)
    {
        auto bars = build_postnet_bars("902101234");
        const int32_t pitch = 12;
        const int32_t bar_w = 6;
        const int32_t margin_x = 40;
        const int32_t margin_y = 40;
        const int32_t tall_h = 48;
        const int32_t short_h = 20;
        const int32_t w = margin_x * 2 + static_cast<int32_t>(bars.size()) * pitch;
        const int32_t h = margin_y * 2 + tall_h;
        std::vector<uint8_t> big(static_cast<size_t>(w) * h, 255);
        for (size_t i = 0; i < bars.size(); ++i) {
            int32_t x0 = margin_x + static_cast<int32_t>(i) * pitch;
            int32_t bh = (bars[i] == POSTAL_BAR_TALL) ? tall_h : short_h;
            int32_t y0 = margin_y + (tall_h - bh);
            for (int32_t y = y0; y < y0 + bh; ++y) {
                for (int32_t x = x0; x < x0 + bar_w; ++x) {
                    big[static_cast<size_t>(y) * w + x] = 0;
                }
            }
        }
        PostalDecodeOptions opts{};
        opts.struct_size = sizeof(PostalDecodeOptions);
        opts.format = POSTAL_FORMAT_POSTNET;
        opts.try_rotations = 1;
        opts.try_downscale = 1;
        opts.max_results = 1;
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, big.data(), w, h, w, &opts, &results);
        if (st != POSTAL_OK || results.count != 1 || std::strcmp(results.results[0].payload, "902101234") != 0) {
            std::cerr << "[FAIL] Downscaled 2x POSTNET decode\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 12. Legacy v1.1 44-byte PostalDecodeOptions ABI compatibility
    {
        auto bars = build_postnet_bars("12345");
        std::vector<uint8_t> img;
        int32_t w = 0, h = 0;
        render_bars_to_gray(bars, img, w, h);
        PostalDecodeOptions v11_opts{};
        v11_opts.struct_size = static_cast<uint32_t>(offsetof(PostalDecodeOptions, try_invert));
        v11_opts.format = POSTAL_FORMAT_AUTO;
        v11_opts.try_rotations = 1;
        v11_opts.rotation_hint_deg = 0;
        v11_opts.max_results = 1;
        v11_opts.scan_mode = POSTAL_SCAN_MODE_FAST;
        v11_opts.pixel_stride = 1;
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, &v11_opts, &results);
        if (st != POSTAL_OK || results.count != 1 || std::strcmp(results.results[0].payload, "12345") != 0) {
            std::cerr << "[FAIL] v1.1 44-byte PostalDecodeOptions compatibility\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 13. Japan Post vs Korea Post AUTO disambiguation & check digits CC7 (17) / CC8 (18)
    {
        auto render_four_state = [](const char* seq, std::vector<uint8_t>& img, int32_t& w, int32_t& h) {
            const size_t n = std::strlen(seq);
            const int32_t pitch = 4;
            const int32_t bar_w = 2;
            const int32_t mx = 16;
            const int32_t my = 16;
            const int32_t full_h = 24;
            w = mx * 2 + static_cast<int32_t>(n) * pitch;
            h = my * 2 + full_h;
            img.assign(static_cast<size_t>(w) * h, 255);
            for (size_t i = 0; i < n; ++i) {
                int32_t y0 = my;
                int32_t y1 = my + full_h;
                if (seq[i] == 'A') {
                    y1 = my + 16;
                } else if (seq[i] == 'D') {
                    y0 = my + 8;
                } else if (seq[i] == 'T') {
                    y0 = my + 8;
                    y1 = my + 16;
                }
                int32_t x0 = mx + static_cast<int32_t>(i) * pitch;
                for (int32_t y = y0; y < y1; ++y) {
                    for (int32_t x = x0; x < x0 + bar_w; ++x) {
                        img[static_cast<size_t>(y) * w + x] = 0;
                    }
                }
            }
        };

        auto render_korea = [](const char* bits42, std::vector<uint8_t>& img, int32_t& w, int32_t& h) {
            const size_t n = std::strlen(bits42);
            const int32_t pitch = 6;
            const int32_t bar_w = 2;
            const int32_t mx = 16;
            const int32_t my = 16;
            const int32_t bar_h = 24;
            w = mx * 2 + static_cast<int32_t>(n) * pitch;
            h = my * 2 + bar_h;
            img.assign(static_cast<size_t>(w) * h, 255);
            for (size_t i = 0; i < n; ++i) {
                if (bits42[i] != '1') continue;
                int32_t x0 = mx + static_cast<int32_t>(i) * pitch;
                for (int32_t y = my; y < my + bar_h; ++y) {
                    for (int32_t x = x0; x < x0 + bar_w; ++x) {
                        img[static_cast<size_t>(y) * w + x] = 0;
                    }
                }
            }
        };

        struct JpCase {
            const char* name;
            const char* seq;
            const char* expected;
        };
        const JpCase jp_cases[] = {
            {"6540123789-A-K-Z", "FDDAFFTFFADFTTFFTFDADFAAFDADFTFFTFTDATFTTTFTDTAFTTTFTADTFTFTDADFADF", "6540123789-A-K-Z"},
            {"1234567 (CC8)",    "FDFFTFDADFAFADFTFDAFAFDTDATDATDATDATDATDATDATDATDATDATDATDATDAFFFDF", "1234567"},
            {"1234568 (CC7)",    "FDFFTFDADFAFADFTFDAFADFTDATDATDATDATDATDATDATDATDATDATDATDATDATTFDF", "1234568"}
        };
        for (const auto& tc : jp_cases) {
            std::vector<uint8_t> img;
            int32_t w = 0, h = 0;
            render_four_state(tc.seq, img, w, h);
            PostalResultList results{};
            PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, nullptr, &results);
            if (st != POSTAL_OK || results.count != 1 ||
                results.results[0].format != POSTAL_FORMAT_JAPAN_POST ||
                std::strcmp(results.results[0].payload, tc.expected) != 0) {
                std::cerr << "[FAIL] Pipeline AUTO Japan Post " << tc.name << " decode (st=" << st
                          << ", count=" << results.count
                          << ", fmt=" << (results.count > 0 ? static_cast<int>(results.results[0].format) : -1)
                          << ", payload=" << (results.count > 0 ? results.results[0].payload : "") << ")\n";
                ++failures;
            }
            postal_free_results(&results);
        }

        // Invalid Japan Post checksum must be rejected in AUTO mode.
        {
            std::vector<uint8_t> img;
            int32_t w = 0, h = 0;
            render_four_state("FDFFTFDADFAFADFTFDAFAFDTDATDATDATDATDATDATDATDATDATDATDATDATDATTFDF", img, w, h);
            PostalResultList results{};
            PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, nullptr, &results);
            if (st == POSTAL_OK) {
                std::cerr << "[FAIL] Pipeline AUTO bad-checksum Japan Post should be rejected\n";
                ++failures;
            }
            postal_free_results(&results);
        }

        // Genuine Korea Post "1234569" must still decode as POSTAL_FORMAT_KOREA_POST in AUTO mode.
        {
            std::vector<uint8_t> img;
            int32_t w = 0, h = 0;
            render_korea("110011101011011011100111010111001111110101", img, w, h);
            PostalResultList results{};
            PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, nullptr, &results);
            if (st != POSTAL_OK || results.count != 1 ||
                results.results[0].format != POSTAL_FORMAT_KOREA_POST ||
                std::strcmp(results.results[0].payload, "1234569") != 0) {
                std::cerr << "[FAIL] Pipeline AUTO Korea Post 1234569 decode (st=" << st
                          << ", count=" << results.count
                          << ", fmt=" << (results.count > 0 ? static_cast<int>(results.results[0].format) : -1)
                          << ", payload=" << (results.count > 0 ? results.results[0].payload : "") << ")\n";
                ++failures;
            }
            postal_free_results(&results);
        }

        // Invalid Korea Post checksum must be rejected in AUTO mode.
        {
            std::vector<uint8_t> img;
            int32_t w = 0, h = 0;
            render_korea("110011101011011011100111010111001111111001", img, w, h);
            PostalResultList results{};
            PostalStatus st = postal_decode_gray(ctx1, img.data(), w, h, w, nullptr, &results);
            if (st == POSTAL_OK) {
                std::cerr << "[FAIL] Pipeline AUTO bad-checksum Korea Post should be rejected\n";
                ++failures;
            }
            postal_free_results(&results);
        }
    }

    postal_destroy(ctx1);
    postal_destroy(ctx2);

    const char* ver = postal_version();
    if (!ver || std::strcmp(ver, "1.0.0") != 0) {
        std::cerr << "[FAIL] postal_version() expected '1.0.0', got '" << (ver ? ver : "null") << "'\n";
        ++failures;
    }

    return failures;
}
