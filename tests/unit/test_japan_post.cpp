#include "formats/japan_post/japan_post_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::japan_post::decode_japan_post_bars;

namespace {

void push_jp_triplet(int v, std::vector<PostalBarState>& out) {
    static const PostalBarState kTbl[19][3] = {
        {POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_TRACKER},   // 0
        {POSTAL_BAR_FULL,      POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER},   // 1
        {POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER},  // 2
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER},  // 3
        {POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER}, // 4
        {POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL},      // 5
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL},      // 6
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER}, // 7
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL},      // 8
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL,      POSTAL_BAR_FULL},      // 9
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER},   // 10 (-)
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER,  POSTAL_BAR_TRACKER},   // 11 (CC1)
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_TRACKER,   POSTAL_BAR_ASCENDER},  // 12 (CC2)
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER, POSTAL_BAR_TRACKER},   // 13 (CC3)
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER},  // 14 (CC4)
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER}, // 15 (CC5)
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_TRACKER,   POSTAL_BAR_DESCENDER}, // 16 (CC6)
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL},      // 17 (CC7)
        {POSTAL_BAR_FULL,      POSTAL_BAR_FULL,      POSTAL_BAR_FULL}       // 18 (CC8)
    };
    out.push_back(kTbl[v][0]);
    out.push_back(kTbl[v][1]);
    out.push_back(kTbl[v][2]);
}

std::vector<PostalBarState> encode_jp(const std::vector<int>& vals20) {
    std::vector<PostalBarState> bars;
    bars.push_back(POSTAL_BAR_FULL);
    bars.push_back(POSTAL_BAR_DESCENDER);
    int sum = 0;
    for (int v : vals20) {
        push_jp_triplet(v, bars);
        sum += v;
    }
    int chk = (19 - (sum % 19)) % 19;
    push_jp_triplet(chk, bars);
    bars.push_back(POSTAL_BAR_DESCENDER);
    bars.push_back(POSTAL_BAR_FULL);
    return bars;
}

} // namespace

int run_japan_post_tests() {
    int failures = 0;

    // 1. Valid 67-bar Japan Post: "1000001-1-2-3" padded with CC4 (14)
    {
        std::vector<int> vals = {1,0,0,0,0,0,1, 10, 1, 10, 2, 10, 3, 14,14,14,14,14,14,14};
        auto bars = encode_jp(vals);
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "1000001-1-2-3" || !res.check_digit_valid) {
            std::cerr << "[FAIL] Japan Post valid 67-bar decode\n";
            ++failures;
        }
    }

    // 2. Invalid bar count rejection
    {
        std::vector<int> vals(20, 0);
        auto bars = encode_jp(vals);
        bars.pop_back();
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] Japan Post invalid bar count rejection\n";
            ++failures;
        }
    }

    // 3. Invalid Mod-19 checksum rejection
    {
        std::vector<int> vals(20, 0);
        auto bars = encode_jp(vals);
        // Corrupt check digit from 0 (F,T,T) to 1 (F,A,D)
        bars[63] = POSTAL_BAR_ASCENDER;
        bars[64] = POSTAL_BAR_DESCENDER;
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_ERR_CHECKSUM_FAILED) {
            std::cerr << "[FAIL] Japan Post invalid checksum rejection\n";
            ++failures;
        }
    }

    // 4. Regression test for real-world Japan Post 67-bar sequence ("6540123789-A-K-Z")
    {
        const char* seq = "FDDAFFTFFADFTTFFTFDADFAAFDADFTFFTFTDATFTTTFTDTAFTTTFTADTFTFTDADFADF";
        std::vector<PostalBarState> bars;
        bars.reserve(67);
        for (int i = 0; i < 67; ++i) {
            if (seq[i] == 'F') bars.push_back(POSTAL_BAR_FULL);
            else if (seq[i] == 'A') bars.push_back(POSTAL_BAR_ASCENDER);
            else if (seq[i] == 'D') bars.push_back(POSTAL_BAR_DESCENDER);
            else bars.push_back(POSTAL_BAR_TRACKER);
        }
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "6540123789-A-K-Z" || !res.check_digit_valid) {
            std::cerr << "[FAIL] Japan Post 6540123789-A-K-Z decode (status=" << res.status
                      << ", payload=" << res.payload << ")\n";
            ++failures;
        }
    }

    // 5. Regression test for numeric-only "1234567" (check digit 18 = CC8: F,F,F)
    {
        const char* seq = "FDFFTFDADFAFADFTFDAFAFDTDATDATDATDATDATDATDATDATDATDATDATDATDAFFFDF";
        std::vector<PostalBarState> bars;
        bars.reserve(67);
        for (int i = 0; i < 67; ++i) {
            if (seq[i] == 'F') bars.push_back(POSTAL_BAR_FULL);
            else if (seq[i] == 'A') bars.push_back(POSTAL_BAR_ASCENDER);
            else if (seq[i] == 'D') bars.push_back(POSTAL_BAR_DESCENDER);
            else bars.push_back(POSTAL_BAR_TRACKER);
        }
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "1234567" || !res.check_digit_valid) {
            std::cerr << "[FAIL] Japan Post 1234567 (CC8 check digit) decode (status=" << res.status
                      << ", payload=" << res.payload << ")\n";
            ++failures;
        }
    }

    // 6. Regression test for numeric-only "1234568" (check digit 17 = CC7: T,T,F)
    {
        std::vector<int> vals = {1,2,3,4,5,6,8, 14,14,14,14,14,14,14,14,14,14,14,14,14};
        auto bars = encode_jp(vals);
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_OK || res.payload != "1234568" || !res.check_digit_valid) {
            std::cerr << "[FAIL] Japan Post 1234568 (CC7 check digit) decode (status=" << res.status
                      << ", payload=" << res.payload << ")\n";
            ++failures;
        }
    }

    // 7. Reject non-padding symbol after CC4 padding
    {
        std::vector<int> vals = {1,2,3,4,5,6,7, 14, 1, 14,14,14,14,14,14,14,14,14,14,14};
        auto bars = encode_jp(vals);
        auto res = decode_japan_post_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] Japan Post non-padding after CC4 should fail\n";
            ++failures;
        }
    }

    return failures;
}
