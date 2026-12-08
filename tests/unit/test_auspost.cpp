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

    // 6. Official Table 5 (A Guide to Printing the 4-State Barcode, p. 9)
    //    37-bar FCC=11 DPID=39987520 -> RS parity {50, 25, 52, 50}
    {
        auto push_n = [&](int digit, std::vector<PostalBarState>& out) {
            static const int kN[10][2] = {
                {0,0},{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2},{3,0}
            };
            out.push_back(val_to_bar(kN[digit][0]));
            out.push_back(val_to_bar(kN[digit][1]));
        };
        auto push_sym = [&](int sym, std::vector<PostalBarState>& out) {
            out.push_back(val_to_bar((sym >> 4) & 3));
            out.push_back(val_to_bar((sym >> 2) & 3));
            out.push_back(val_to_bar(sym & 3));
        };
        std::vector<PostalBarState> bars;
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        const char* fcc_dpid = "1139987520";
        for (int i = 0; i < 10; ++i) push_n(fcc_dpid[i] - '0', bars);
        bars.push_back(val_to_bar(3)); // 21st bar filler
        const int parity[4] = {50, 25, 52, 50};
        for (int p : parity) push_sym(p, bars);
        bars.push_back(val_to_bar(3));
        bars.push_back(val_to_bar(1));
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "1139987520" || !res.check_digit_valid) {
            std::cerr << "[FAIL] AusPost Official Table 5 37-bar (1139987520)\n";
            ++failures;
        }
    }

    return failures;
}
