#include "formats/imb/imb_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::imb::decode_imb_bars;

int run_imb_tests() {
    int failures = 0;

    // 1. Invalid bar count rejection (64 bars)
    {
        std::vector<PostalBarState> bars(64, POSTAL_BAR_TRACKER);
        auto res = decode_imb_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] IMb invalid bar count rejection\n";
            ++failures;
        }
    }

    // 2. Invalid codeword rejection (all-tracker 65 bars -> 0b0000000000000 not in 1365-entry table)
    {
        std::vector<PostalBarState> bars(65, POSTAL_BAR_TRACKER);
        auto res = decode_imb_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] IMb invalid codeword rejection\n";
            ++failures;
        }
    }

    return failures;
}
