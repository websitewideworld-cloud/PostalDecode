#include "postaldecode/postaldecode.h"
#include <cstring>
#include <iostream>
#include <vector>

namespace {

void encode_postnet_digit(int digit, std::vector<PostalBarState>& out) {
    static constexpr int kTable[10][5] = {
        {1,1,0,0,0}, // 0 (11)
        {0,0,0,1,1}, // 1
        {0,0,1,0,1}, // 2
        {0,0,1,1,0}, // 3
        {0,1,0,0,1}, // 4
        {0,1,0,1,0}, // 5
        {0,1,1,0,0}, // 6
        {1,0,0,0,1}, // 7
        {1,0,0,1,0}, // 8
        {1,0,1,0,0}  // 9
    };
    for (int i = 0; i < 5; ++i) {
        out.push_back(kTable[digit][i] ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
    }
}

std::vector<PostalBarState> make_postnet(const char* digits) {
    std::vector<PostalBarState> bars;
    bars.push_back(POSTAL_BAR_TALL);
    int sum = 0;
    for (size_t i = 0; digits[i] != '\0'; ++i) {
        int d = digits[i] - '0';
        sum += d;
        encode_postnet_digit(d, bars);
    }
    int check = (10 - (sum % 10)) % 10;
    encode_postnet_digit(check, bars);
    bars.push_back(POSTAL_BAR_TALL);
    return bars;
}

} // namespace

int run_postnet_tests() {
    int failures = 0;
    PostalContext* ctx = postal_create();
    if (!ctx) return 1;

    // 1. Valid 5-digit ZIP
    {
        auto bars = make_postnet("12345");
        PostalResult res{};
        PostalStatus st = postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), static_cast<int32_t>(bars.size()), &res);
        if (st != POSTAL_OK || std::strcmp(res.payload, "12345") != 0 || res.format != POSTAL_FORMAT_POSTNET) {
            std::cerr << "[FAIL] POSTNET 5-digit\n";
            ++failures;
        }
    }

    // 2. Valid 9-digit ZIP+4
    {
        auto bars = make_postnet("902101234");
        PostalResult res{};
        PostalStatus st = postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), static_cast<int32_t>(bars.size()), &res);
        if (st != POSTAL_OK || std::strcmp(res.payload, "902101234") != 0) {
            std::cerr << "[FAIL] POSTNET 9-digit\n";
            ++failures;
        }
    }

    // 3. Valid 11-digit DPBC
    {
        auto bars = make_postnet("12345678901");
        PostalResult res{};
        PostalStatus st = postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), static_cast<int32_t>(bars.size()), &res);
        if (st != POSTAL_OK || std::strcmp(res.payload, "12345678901") != 0) {
            std::cerr << "[FAIL] POSTNET 11-digit\n";
            ++failures;
        }
    }

    // 4. Invalid bar counts (31, 33, 42, 63)
    for (int bad_len : {31, 33, 42, 63}) {
        std::vector<PostalBarState> bad(static_cast<size_t>(bad_len), POSTAL_BAR_TALL);
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bad.data(), bad_len, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] POSTNET invalid bar count " << bad_len << "\n";
            ++failures;
        }
    }

    // 5. Short framing bars (start or stop)
    {
        auto bars = make_postnet("12345");
        bars[0] = POSTAL_BAR_SHORT;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), 32, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] POSTNET short start bar\n";
            ++failures;
        }
        bars[0] = POSTAL_BAR_TALL;
        bars[31] = POSTAL_BAR_SHORT;
        if (postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), 32, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] POSTNET short stop bar\n";
            ++failures;
        }
    }

    // 6. Invalid 2-of-5 pattern (3 tall bars)
    {
        auto bars = make_postnet("12345");
        bars[1] = POSTAL_BAR_TALL;
        bars[2] = POSTAL_BAR_TALL;
        bars[3] = POSTAL_BAR_TALL;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), 32, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] POSTNET invalid 2-of-5 pattern\n";
            ++failures;
        }
    }

    // 7. Invalid bar-state enum value
    {
        auto bars = make_postnet("12345");
        bars[5] = POSTAL_BAR_TRACKER;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), 32, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] POSTNET invalid bar-state enum\n";
            ++failures;
        }
    }

    // 8. Incorrect check digit (valid 2-of-5 pattern, wrong Mod-10)
    {
        auto bars = make_postnet("12345");
        // Replace check digit (5) with 6: {0,1,1,0,0}
        bars[26] = POSTAL_BAR_SHORT;
        bars[27] = POSTAL_BAR_TALL;
        bars[28] = POSTAL_BAR_TALL;
        bars[29] = POSTAL_BAR_SHORT;
        bars[30] = POSTAL_BAR_SHORT;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), 32, &res) != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] POSTNET incorrect check digit\n";
            ++failures;
        }
    }

    // 9. Null pointer checks
    {
        auto bars = make_postnet("12345");
        PostalResult res{};
        if (postal_decode_bars(nullptr, POSTAL_FORMAT_POSTNET, bars.data(), 32, &res) != POSTAL_ERR_INVALID_ARGUMENT ||
            postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, nullptr, 32, &res) != POSTAL_ERR_INVALID_ARGUMENT ||
            postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars.data(), 32, nullptr) != POSTAL_ERR_INVALID_ARGUMENT) {
            std::cerr << "[FAIL] POSTNET null-arg checks\n";
            ++failures;
        }
    }

    postal_destroy(ctx);
    return failures;
}
