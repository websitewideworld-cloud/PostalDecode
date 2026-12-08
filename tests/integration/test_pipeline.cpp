#include "postaldecode/postaldecode.h"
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

    postal_destroy(ctx1);
    postal_destroy(ctx2);

    const char* ver = postal_version();
    if (!ver || std::strcmp(ver, "1.0.0") != 0) {
        std::cerr << "[FAIL] postal_version() expected '1.0.0', got '" << (ver ? ver : "null") << "'\n";
        ++failures;
    }

    return failures;
}
