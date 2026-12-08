#include "formats/auspost/auspost_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::auspost::decode_auspost_bars;

namespace {

PostalBarState val_to_bar(int v) {
    switch (v & 3) {
        case 0: return POSTAL_BAR_FULL;
        case 1: return POSTAL_BAR_ASCENDER;
        case 2: return POSTAL_BAR_DESCENDER;
        default: return POSTAL_BAR_TRACKER;
    }
}

} // namespace

int run_auspost_tests() {
    int failures = 0;

    // 1. Valid 37-bar all-zero codeword (all 11 symbols = 0 -> RS syndromes all 0)
    {
        std::vector<PostalBarState> bars;
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        for (int i = 0; i < 33; ++i) {
            bars.push_back(val_to_bar(0));
        }
        bars.push_back(val_to_bar(3));
        bars.push_back(val_to_bar(1));
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_OK || !res.check_digit_valid) {
            std::cerr << "[FAIL] AusPost valid 37-bar decode\n";
            ++failures;
        }
    }

    // 2. Invalid bar count rejection (38 bars)
    {
        std::vector<PostalBarState> bars(38, POSTAL_BAR_FULL);
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] AusPost invalid bar count rejection\n";
            ++failures;
        }
    }

    // 3. 1-symbol error correction
    {
        std::vector<PostalBarState> bars;
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        for (int i = 0; i < 33; ++i) {
            bars.push_back(val_to_bar(0));
        }
        bars[2] = val_to_bar(1); // Corrupt symbol 0
        bars.push_back(val_to_bar(3));
        bars.push_back(val_to_bar(1));
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "0000000000" || !res.check_digit_valid) {
            std::cerr << "[FAIL] AusPost 1-symbol RS error correction\n";
            ++failures;
        }
    }

    // 4. 2-symbol error correction
    {
        std::vector<PostalBarState> bars;
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        for (int i = 0; i < 33; ++i) {
            bars.push_back(val_to_bar(0));
        }
        bars[2] = val_to_bar(1); // Corrupt symbol 0
        bars[5] = val_to_bar(2); // Corrupt symbol 1
        bars.push_back(val_to_bar(3));
        bars.push_back(val_to_bar(1));
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "0000000000" || !res.check_digit_valid) {
            std::cerr << "[FAIL] AusPost 2-symbol RS error correction\n";
            ++failures;
        }
    }

    // 5. 3-symbol uncorrectable error rejection
    {
        std::vector<PostalBarState> bars;
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        for (int i = 0; i < 33; ++i) {
            bars.push_back(val_to_bar(0));
        }
        bars[2] = val_to_bar(1); // Corrupt symbol 0
        bars[5] = val_to_bar(2); // Corrupt symbol 1
        bars[8] = val_to_bar(3); // Corrupt symbol 2
        bars.push_back(val_to_bar(3));
        bars.push_back(val_to_bar(1));
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] AusPost 3-symbol uncorrectable RS rejection\n";
            ++failures;
        }
    }

    return failures;
}
