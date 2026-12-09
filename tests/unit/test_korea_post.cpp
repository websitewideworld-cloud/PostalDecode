#include "formats/korea_post/korea_post_decoder.hpp"
#include <iostream>
#include <string>
#include <vector>

using postaldecode::formats::korea_post::decode_korea_post_bars;

namespace {

std::vector<PostalBarState> make_korea_bars(const std::string& bits42) {
    std::vector<PostalBarState> bars;
    bars.reserve(bits42.size());
    for (char c : bits42) {
        bars.push_back(c == '1' ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
    }
    return bars;
}

} // namespace

int run_korea_post_tests() {
    int failures = 0;

    // 1. Valid 6-digit legacy Korea Post ("1234569", check digit 9, reversed)
    {
        auto bars = make_korea_bars("110011101011011011100111010111001111110101");
        auto res = decode_korea_post_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "1234569" || !res.check_digit_valid) {
            std::cerr << "[FAIL] KoreaPost valid 149765 decode (got '" << res.payload << "', status=" << res.status << ")\n";
            ++failures;
        }
    }

    // 2. Incorrect Mod-10 check digit (change check digit 9 -> 0: 111001)
    {
        auto bars = make_korea_bars("110011101011011011100111010111001111111001");
        auto res = decode_korea_post_bars(bars);
        if (res.status != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] KoreaPost bad checksum rejection\n";
            ++failures;
        }
    }

    // 3. Invalid bar count (41 bars)
    {
        auto bars = make_korea_bars("11001110101101101110011101011100111111010");
        auto res = decode_korea_post_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] KoreaPost invalid bar count rejection\n";
            ++failures;
        }
    }

    // 4. Invalid 3-of-5 pattern (000001)
    {
        auto bars = make_korea_bars("000001101011011011100111010111001111110101");
        auto res = decode_korea_post_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] KoreaPost invalid 3-of-5 pattern rejection\n";
            ++failures;
        }
    }

    return failures;
}
