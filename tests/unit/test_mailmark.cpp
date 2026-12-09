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

    // 3. Original 78-bar Mailmark Barcode L sequence
    {
        const char* seq = "DTTFATTDDTATTTATFTDFFFTFDFDAFTTTADTTFDTFDDDTDFDDFTFAADTFDTDTDTFAATAFDDTAATTDTT";
        std::vector<PostalBarState> bars;
        for (const char* p = seq; *p != '\0'; ++p) {
            if (*p == 'F') bars.push_back(POSTAL_BAR_FULL);
            else if (*p == 'A') bars.push_back(POSTAL_BAR_ASCENDER);
            else if (*p == 'D') bars.push_back(POSTAL_BAR_DESCENDER);
            else bars.push_back(POSTAL_BAR_TRACKER);
        }
        auto res = decode_mailmark_bars(bars);
        if (res.status != POSTAL_OK || !res.check_digit_valid || res.payload.size() != 26 ||
            res.payload.substr(0, 17) != "41038422416563762") {
            std::cerr << "[FAIL] Mailmark 78-bar Barcode L decode (got '" << res.payload << "', status=" << res.status << ")\n";
            ++failures;
        }
    }

    return failures;
}
