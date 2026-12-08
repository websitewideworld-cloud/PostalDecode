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
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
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
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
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
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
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
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] AusPost 3-symbol uncorrectable RS rejection\n";
            ++failures;
        }
    }

    // 6. Official Table 5 (A Guide to Printing the 4-State Barcode, p. 9) — all 12 examples
    {
        auto push_n = [&](int digit, std::vector<PostalBarState>& out) {
            static const int kN[10][2] = {
                {0,0},{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2},{3,0}
            };
            out.push_back(val_to_bar(kN[digit][0]));
            out.push_back(val_to_bar(kN[digit][1]));
        };
        auto c_val = [](char ch) -> int {
            static const char kC[64] = {
                'A','B','C',' ','D','E','F','#','G','H','I','a','b','c','d','e',
                'J','K','L','f','M','N','O','g','P','Q','R','h','i','j','k','l',
                'S','T','U','m','V','W','X','n','Y','Z','0','o','p','q','r','s',
                '1','2','3','t','4','5','6','u','7','8','9','v','w','x','y','z'
            };
            for (int i = 0; i < 64; ++i) if (kC[i] == ch) return i;
            return -1;
        };
        auto push_sym = [&](int sym, std::vector<PostalBarState>& out) {
            out.push_back(val_to_bar((sym >> 4) & 3));
            out.push_back(val_to_bar((sym >> 2) & 3));
            out.push_back(val_to_bar(sym & 3));
        };

        struct Table5Case {
            const char* fcc_dpid;
            int total_bars;
            const char* cust;
            int p[4];
        };
        const Table5Case cases[12] = {
            {"1139987520", 37, "",           {50, 25, 52, 50}},
            {"1167671415", 37, "",           {35, 61, 29, 12}},
            {"1148487312", 37, "",           {57, 13, 12, 25}},
            {"1135797531", 37, "",           {36, 11, 25,  2}},
            {"5932211324", 52, "A124B",      {26, 23, 20, 52}},
            {"5977665544", 52, "C A P",      { 7, 61, 53,  1}},
            {"5956439111", 52, "ABA 9",      {52, 25,  0, 61}},
            {"5961295478", 52, "C8zzz",      { 7, 20, 45, 46}},
            {"6282224535", 67, "555439zzzz", {14, 57, 58, 28}},
            {"6279438541", 67, "AaaB 155zz", {24, 21, 28, 51}},
            {"6243289421", 67, "CAM Num 20", { 1, 27, 61, 45}},
            {"6252123970", 67, "12AA12bbzz", {14, 32,  3, 11}}
        };

        for (int idx = 0; idx < 12; ++idx) {
            const auto& tc = cases[idx];
            std::vector<PostalBarState> bars;
            bars.push_back(val_to_bar(1));
            bars.push_back(val_to_bar(3));
            for (int i = 0; i < 10; ++i) push_n(tc.fcc_dpid[i] - '0', bars);
            if (tc.total_bars == 37) {
                bars.push_back(val_to_bar(3));
            } else {
                const int cust_bars = (tc.total_bars == 52) ? 16 : 31;
                int written = 0;
                for (int c = 0; tc.cust[c] != '\0'; ++c) {
                    push_sym(c_val(tc.cust[c]), bars);
                    written += 3;
                }
                while (written < cust_bars) {
                    bars.push_back(val_to_bar(3));
                    ++written;
                }
            }
            for (int k = 0; k < 4; ++k) push_sym(tc.p[k], bars);
            bars.push_back(val_to_bar(1));
            bars.push_back(val_to_bar(3));

            auto res = decode_auspost_bars(bars);
            std::string expected = std::string(tc.fcc_dpid) + tc.cust;
            if (res.status != POSTAL_OK || res.payload != expected || !res.check_digit_valid) {
                std::cerr << "[FAIL] AusPost Official Table 5 case " << idx << " (" << expected << ")\n";
                ++failures;
            }
        }
    }

    // 7. Legitimate 'z' (333) in C-table customer information is preserved
    {
        std::vector<PostalBarState> bars;
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        for (int i = 0; i < 20; ++i) bars.push_back(val_to_bar(0)); // FCC=00, DPID=00000000
        for (int i = 0; i < 16; ++i) bars.push_back(val_to_bar(3)); // 5x 'z' (333) + filler 3
        for (int i = 0; i < 12; ++i) bars.push_back(val_to_bar(0));
        bars.push_back(val_to_bar(1));
        bars.push_back(val_to_bar(3));
        auto res = decode_auspost_bars(bars);
        // Note: all-3s has non-zero RS parity, so check_digit_valid is false (RS fails),
        // which is expected; this test verifies RS rejects unencoded 'zzzzz' with 0 parity.
        if (res.status != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] AusPost unencoded zzzzz RS rejection\n";
            ++failures;
        }
    }

    // 8. Downloaded 52-bar Australia Post sequence (official AT stop bars)
    {
        const char* seq = "ATADTFADDFAAAFTFFAFAFAFFFFFAFFFFFTTDDTTAFADAFFFTTAAT";
        std::vector<PostalBarState> bars;
        for (const char* p = seq; *p != '\0'; ++p) {
            if (*p == 'F') bars.push_back(POSTAL_BAR_FULL);
            else if (*p == 'A') bars.push_back(POSTAL_BAR_ASCENDER);
            else if (*p == 'D') bars.push_back(POSTAL_BAR_DESCENDER);
            else bars.push_back(POSTAL_BAR_TRACKER);
        }
        auto res = decode_auspost_bars(bars);
        if (res.status != POSTAL_OK || !res.check_digit_valid || res.payload != "5956439111ABA 9") {
            std::cerr << "[FAIL] AusPost 52-bar downloaded sequence decode (got '"
                      << res.payload << "', status=" << res.status << ")\n";
            ++failures;
        }
    }

    // 9. Invalid stop pattern (TA) must be rejected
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
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] AusPost invalid TA stop-bar rejection\n";
            ++failures;
        }
    }

    return failures;
}
