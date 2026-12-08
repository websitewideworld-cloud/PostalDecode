#include "formats/rm4scc/rm4scc_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::rm4scc::decode_rm4scc_bars;

namespace {

// Helper to encode a single RM4SCC character (0-9, A-Z) into 4 bars for test vectors.
bool encode_char(char ch, std::vector<PostalBarState>& out) {
    int idx = -1;
    if (ch >= '0' && ch <= '9') {
        idx = ch - '0';
    } else if (ch >= 'A' && ch <= 'Z') {
        idx = 10 + (ch - 'A');
    } else {
        return false;
    }

    const int row_val = (idx / 6 + 1) % 6; // 1..5, 0
    const int col_val = (idx % 6 + 1) % 6; // 1..5, 0

    // 2-of-4 bitmasks for values 1,2,3,4,5,0 with weights {4,2,1,0}
    auto val_to_mask = [](int v) -> int {
        switch (v) {
            case 1: return 0b0011; // bars 2,3
            case 2: return 0b0101; // bars 1,3
            case 3: return 0b0110; // bars 1,2
            case 4: return 0b1001; // bars 0,3
            case 5: return 0b1010; // bars 0,2
            case 0: return 0b1100; // bars 0,1
            default: return 0;
        }
    };

    const int u_mask = val_to_mask(row_val);
    const int l_mask = val_to_mask(col_val);

    for (int i = 0; i < 4; ++i) {
        const bool u = (u_mask >> (3 - i)) & 1;
        const bool l = (l_mask >> (3 - i)) & 1;
        if (u && l) out.push_back(POSTAL_BAR_FULL);
        else if (u) out.push_back(POSTAL_BAR_ASCENDER);
        else if (l) out.push_back(POSTAL_BAR_DESCENDER);
        else out.push_back(POSTAL_BAR_TRACKER);
    }
    return true;
}

std::vector<PostalBarState> encode_rm4scc(const std::string& data, char checksum) {
    std::vector<PostalBarState> bars;
    bars.push_back(POSTAL_BAR_ASCENDER); // Start
    for (char c : data) {
        encode_char(c, bars);
    }
    encode_char(checksum, bars);
    bars.push_back(POSTAL_BAR_FULL); // Stop
    return bars;
}

} // namespace

int run_rm4scc_tests() {
    int failures = 0;

    // 1. Valid UK postcode + DPS: "BX11LT1A" -> checksum 'Q' (row 5, col 3)
    // Verify: B(2,0) X(0,4) 1(1,2) 1(1,2) L(4,4) T(5,0) 1(1,2) A(2,5)
    // Upper sum: 2+0+1+1+4+5+1+2 = 16 -> 16 % 6 = 4 ('I'..'N' row)
    // Let's use "SW1A1AA" -> S(5,5) W(0,3) 1(1,2) A(2,5) 1(1,2) A(2,5) A(2,5)
    // Upper: 5+0+1+2+1+2+2 = 13 -> 13 % 6 = 1
    // Lower: 5+3+2+5+2+5+5 = 27 -> 27 % 6 = 3
    // Row 1, Col 3 -> '2'
    {
        auto bars = encode_rm4scc("SW1A1AA", '2');
        auto res = decode_rm4scc_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "SW1A1AA" || !res.check_digit_valid) {
            std::cerr << "[FAIL] RM4SCC valid decode SW1A1AA\n";
            ++failures;
        }
    }

    // 2. Invalid checksum rejection
    {
        auto bars = encode_rm4scc("SW1A1AA", '3');
        auto res = decode_rm4scc_bars(bars);
        if (res.status != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] RM4SCC invalid checksum rejection\n";
            ++failures;
        }
    }

    // 3. Invalid start/stop framing rejection
    {
        auto bars = encode_rm4scc("SW1A1AA", '2');
        bars.front() = POSTAL_BAR_TRACKER;
        auto res = decode_rm4scc_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] RM4SCC invalid start bar rejection\n";
            ++failures;
        }
    }

    // 4. Invalid bar count rejection
    {
        auto bars = encode_rm4scc("SW1A1AA", '2');
        bars.pop_back();
        auto res = decode_rm4scc_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] RM4SCC invalid bar count rejection\n";
            ++failures;
        }
    }

    // 5. Invalid character bar weight (not 2-up/2-down)
    {
        auto bars = encode_rm4scc("SW1A1AA", '2');
        bars[1] = POSTAL_BAR_FULL;
        bars[2] = POSTAL_BAR_FULL;
        bars[3] = POSTAL_BAR_FULL;
        bars[4] = POSTAL_BAR_FULL;
        auto res = decode_rm4scc_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] RM4SCC invalid character pattern rejection\n";
            ++failures;
        }
    }

    return failures;
}
