#include "formats/mailmark/mailmark_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::mailmark::decode_mailmark_bars;

int run_mailmark_tests() {
    int failures = 0;

    // 1. Invalid bar count (65 bars)
    {
        std::vector<PostalBarState> bars(65, POSTAL_BAR_FULL);
        auto res = decode_mailmark_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] Mailmark invalid bar count rejection\n";
            ++failures;
        }
    }

    // 2. Invalid 3-bar cluster (all Tracker = 0x00, not in odd/even symbol tables)
    {
        std::vector<PostalBarState> bars(66, POSTAL_BAR_TRACKER);
        auto res = decode_mailmark_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] Mailmark invalid cluster rejection\n";
            ++failures;
        }
    }

    return failures;
}
