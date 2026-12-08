#include "formats/kix/kix_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::kix::decode_kix_bars;

namespace {

bool encode_kix_char(char ch, std::vector<PostalBarState>& out) {
    int idx = -1;
    if (ch >= '0' && ch <= '9') {
        idx = ch - '0';
    } else if (ch >= 'A' && ch <= 'Z') {
        idx = 10 + (ch - 'A');
    } else {
        return false;
    }

    const int row_val = (idx / 6 + 1) % 6;
    const int col_val = (idx % 6 + 1) % 6;

    auto val_to_mask = [](int v) -> int {
        switch (v) {
            case 1: return 0b0011;
            case 2: return 0b0101;
            case 3: return 0b0110;
            case 4: return 0b1001;
            case 5: return 0b1010;
            case 0: return 0b1100;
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

std::vector<PostalBarState> encode_kix(const std::string& data) {
    std::vector<PostalBarState> bars;
    for (char c : data) {
        encode_kix_char(c, bars);
    }
    return bars;
}

} // namespace

int run_kix_tests() {
    int failures = 0;

    // 1. Standard PostNL KIX: "1231FZ13XHS" (no start/stop, no checksum)
    {
        auto bars = encode_kix("1231FZ13XHS");
        auto res = decode_kix_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "1231FZ13XHS" || res.check_digit_valid) {
            std::cerr << "[FAIL] KIX valid decode 1231FZ13XHS\n";
            ++failures;
        }
    }

    // 2. Empty input rejection
    {
        std::vector<PostalBarState> empty;
        auto res = decode_kix_bars(empty);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] KIX empty input rejection\n";
            ++failures;
        }
    }

    // 3. Non-multiple-of-4 bar count rejection
    {
        auto bars = encode_kix("1231FZ");
        bars.pop_back();
        auto res = decode_kix_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] KIX non-multiple-of-4 rejection\n";
            ++failures;
        }
    }

    // 4. Invalid character bar weight rejection
    {
        auto bars = encode_kix("1231FZ");
        bars[0] = POSTAL_BAR_TRACKER;
        bars[1] = POSTAL_BAR_TRACKER;
        bars[2] = POSTAL_BAR_TRACKER;
        bars[3] = POSTAL_BAR_TRACKER;
        auto res = decode_kix_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] KIX invalid character pattern rejection\n";
            ++failures;
        }
    }

    return failures;
}
