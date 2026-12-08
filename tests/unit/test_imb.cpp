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

    // 3. Independently sourced USPS-B-3200 20-digit tracking code vector:
    //    Payload: "01234567094987654321"
    //    Bars:    "AADTFFDFTDADTAADAATFDTDDAAADDTDTTDAFADADDDTFFFDDTTTADFAAADFTDAADA"
    {
        const char* pattern = "AADTFFDFTDADTAADAATFDTDDAAADDTDTTDAFADADDDTFFFDDTTTADFAAADFTDAADA";
        std::vector<PostalBarState> bars;
        bars.reserve(65);
        for (int i = 0; i < 65; ++i) {
            switch (pattern[i]) {
                case 'T': bars.push_back(POSTAL_BAR_TRACKER); break;
                case 'A': bars.push_back(POSTAL_BAR_ASCENDER); break;
                case 'D': bars.push_back(POSTAL_BAR_DESCENDER); break;
                case 'F': bars.push_back(POSTAL_BAR_FULL); break;
                default: break;
            }
        }
        auto res = decode_imb_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "01234567094987654321" || !res.check_digit_valid) {
            std::cerr << "[FAIL] IMb positive vector 01234567094987654321 (status=" << res.status
                      << ", payload=" << res.payload << ")\n";
            ++failures;
        }
    }

    return failures;
}
