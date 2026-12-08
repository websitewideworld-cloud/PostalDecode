#include "formats/japan_post/japan_post_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::japan_post::decode_japan_post_bars;

namespace {

void push_jp_triplet(int v, std::vector<PostalBarState>& out) {
    static const PostalBarState kTbl[19][3] = {
        {POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_TRACKER},   // 0
        {POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER}, // 1
        {POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER},  // 2
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER}, // 3
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER},  // 4
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL},      // 5
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL},      // 6
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER},   // 7
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL},      // 8
        {POSTAL_BAR_FULL,      POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER},   // 9
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL,      POSTAL_BAR_FULL},      // 10 (-)
        {POSTAL_BAR_ASCENDER,  POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL},      // 11 (CC1)
        {POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_ASCENDER},  // 12 (CC2)
        {POSTAL_BAR_DESCENDER, POSTAL_BAR_TRACKER,   POSTAL_BAR_FULL},      // 13 (CC3)
        {POSTAL_BAR_FULL,      POSTAL_BAR_TRACKER,   POSTAL_BAR_DESCENDER}, // 14 (CC4)
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_ASCENDER,  POSTAL_BAR_FULL},      // 15 (CC5)
        {POSTAL_BAR_TRACKER,   POSTAL_BAR_DESCENDER, POSTAL_BAR_FULL},      // 16 (CC6)
        {POSTAL_BAR_FULL,      POSTAL_BAR_ASCENDER,  POSTAL_BAR_TRACKER},   // 17 (CC7)
        {POSTAL_BAR_FULL,      POSTAL_BAR_DESCENDER, POSTAL_BAR_TRACKER}    // 18 (CC8)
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

    return failures;
}
