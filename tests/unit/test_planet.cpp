#include "postaldecode/postaldecode.h"
#include <cstring>
#include <iostream>
#include <vector>

namespace {

void encode_planet_digit(int digit, std::vector<PostalBarState>& out) {
    static constexpr int kTable[10][5] = {
        {0,0,1,1,1}, // 0
        {1,1,1,0,0}, // 1
        {1,1,0,1,0}, // 2
        {1,1,0,0,1}, // 3
        {1,0,1,1,0}, // 4
        {1,0,1,0,1}, // 5
        {1,0,0,1,1}, // 6
        {0,1,1,1,0}, // 7
        {0,1,1,0,1}, // 8
        {0,1,0,1,1}  // 9
    };
    for (int i = 0; i < 5; ++i) {
        out.push_back(kTable[digit][i] ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
    }
}

std::vector<PostalBarState> make_planet(const char* digits) {
    std::vector<PostalBarState> bars;
    bars.push_back(POSTAL_BAR_TALL);
    int sum = 0;
    for (size_t i = 0; digits[i] != '\0'; ++i) {
        int d = digits[i] - '0';
        sum += d;
        encode_planet_digit(d, bars);
    }
    int check = (10 - (sum % 10)) % 10;
    encode_planet_digit(check, bars);
    bars.push_back(POSTAL_BAR_TALL);
    return bars;
}

} // namespace

int run_planet_tests() {
    int failures = 0;
    PostalContext* ctx = postal_create();
    if (!ctx) return 1;

    // 1. Valid 12-digit PLANET (62 bars)
    {
        auto bars = make_planet("40123456789");
        PostalResult res{};
        PostalStatus st = postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), static_cast<int32_t>(bars.size()), &res);
        if (st != POSTAL_OK || std::strcmp(res.payload, "40123456789") != 0 || res.format != POSTAL_FORMAT_PLANET) {
            std::cerr << "[FAIL] PLANET 12-digit\n";
            ++failures;
        }
    }

    // 2. Valid 14-digit PLANET (72 bars)
    {
        auto bars = make_planet("4012345678901");
        PostalResult res{};
        PostalStatus st = postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), static_cast<int32_t>(bars.size()), &res);
        if (st != POSTAL_OK || std::strcmp(res.payload, "4012345678901") != 0) {
            std::cerr << "[FAIL] PLANET 14-digit\n";
            ++failures;
        }
    }

    // 3. Invalid bar counts
    for (int bad_len : {32, 52, 61, 63, 71, 73}) {
        std::vector<PostalBarState> bad(static_cast<size_t>(bad_len), POSTAL_BAR_TALL);
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bad.data(), bad_len, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] PLANET invalid bar count " << bad_len << "\n";
            ++failures;
        }
    }

    // 4. Short framing bars
    {
        auto bars = make_planet("40123456789");
        bars[0] = POSTAL_BAR_SHORT;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), 62, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] PLANET short start bar\n";
            ++failures;
        }
        bars[0] = POSTAL_BAR_TALL;
        bars[61] = POSTAL_BAR_SHORT;
        if (postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), 62, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] PLANET short stop bar\n";
            ++failures;
        }
    }

    // 5. Invalid 3-of-5 pattern
    {
        auto bars = make_planet("40123456789");
        bars[1] = POSTAL_BAR_SHORT;
        bars[2] = POSTAL_BAR_SHORT;
        bars[3] = POSTAL_BAR_SHORT;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), 62, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] PLANET invalid 3-of-5 pattern\n";
            ++failures;
        }
    }

    // 6. Incorrect check digit
    {
        auto bars = make_planet("40123456789");
        // Replace last data/check digit with '0' ({0,0,1,1,1})
        bars[56] = POSTAL_BAR_SHORT;
        bars[57] = POSTAL_BAR_SHORT;
        bars[58] = POSTAL_BAR_TALL;
        bars[59] = POSTAL_BAR_TALL;
        bars[60] = POSTAL_BAR_TALL;
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), 62, &res) != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] PLANET incorrect check digit\n";
            ++failures;
        }
    }

    // 7. Null pointers
    {
        auto bars = make_planet("40123456789");
        PostalResult res{};
        if (postal_decode_bars(nullptr, POSTAL_FORMAT_PLANET, bars.data(), 62, &res) != POSTAL_ERR_INVALID_ARGUMENT ||
            postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, nullptr, 62, &res) != POSTAL_ERR_INVALID_ARGUMENT ||
            postal_decode_bars(ctx, POSTAL_FORMAT_PLANET, bars.data(), 62, nullptr) != POSTAL_ERR_INVALID_ARGUMENT) {
            std::cerr << "[FAIL] PLANET null-arg checks\n";
            ++failures;
        }
    }

    postal_destroy(ctx);
    return failures;
}
