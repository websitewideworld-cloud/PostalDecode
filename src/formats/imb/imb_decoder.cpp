#include "formats/imb/imb_decoder.hpp"
#include <algorithm>
#include <array>
#include <cstdint>

namespace postaldecode {
namespace formats {
namespace imb {

namespace {

struct BarBitMap {
    uint8_t desc_char; // 0=A .. 9=J
    uint8_t desc_bit;  // 0..12
    uint8_t asc_char;  // 0=A .. 9=J
    uint8_t asc_bit;   // 0..12
};

// USPS-B-3200 Rev H Appendix E, Table 22: Bar to Character Mapping (65 bars)
constexpr BarBitMap kBarMap[65] = {
    {7, 2,  4, 3},  {1, 10, 0, 0},  {9, 12, 2, 8},  {5, 5,  6, 11}, {8, 9,  3, 1},
    {0, 1,  5, 12}, {2, 5,  1, 8},  {4, 4,  9, 11}, {6, 3,  8, 10}, {3, 9,  7, 6},
    {5, 11, 1, 4},  {8, 5,  2, 12}, {9, 10, 0, 2},  {7, 1,  6, 7},  {3, 6,  4, 9},
    {0, 3,  8, 6},  {6, 4,  2, 7},  {1, 1,  9, 9},  {7, 10, 5, 2},  {4, 0,  3, 8},
    {6, 2,  0, 4},  {8, 11, 1, 0},  {9, 8,  3, 12}, {2, 6,  7, 7},  {5, 1,  4, 10},
    {1, 12, 6, 9},  {7, 3,  8, 0},  {5, 8,  9, 7},  {4, 6,  2, 10}, {3, 4,  0, 5},
    {8, 4,  5, 7},  {7, 11, 1, 9},  {6, 0,  9, 6},  {0, 6,  4, 8},  {2, 1,  3, 2},
    {5, 9,  8, 12}, {4, 11, 6, 1},  {9, 5,  7, 4},  {3, 3,  1, 2},  {0, 7,  2, 0},
    {1, 3,  4, 1},  {6, 10, 3, 5},  {8, 7,  9, 4},  {2, 11, 5, 6},  {0, 8,  7, 12},
    {4, 2,  8, 1},  {5, 10, 3, 0},  {9, 3,  0, 9},  {6, 5,  2, 4},  {7, 8,  1, 7},
    {5, 0,  4, 5},  {2, 3,  0, 10}, {6, 12, 9, 2},  {3, 11, 1, 6},  {8, 8,  7, 9},
    {5, 4,  0, 11}, {1, 5,  2, 2},  {9, 1,  4, 12}, {8, 3,  6, 6},  {7, 0,  3, 7},
    {4, 7,  7, 5},  {0, 12, 1, 11}, {2, 9,  9, 0},  {6, 8,  5, 3},  {3, 10, 8, 2}
};

uint16_t reverse_13_bits(uint16_t v) {
    uint16_t r = 0;
    for (int i = 0; i < 13; ++i) {
        r = static_cast<uint16_t>((r << 1) | ((v >> i) & 1));
    }
    return r;
}

int popcount_13(uint16_t v) {
    int c = 0;
    for (int i = 0; i < 13; ++i) {
        if ((v >> i) & 1) ++c;
    }
    return c;
}

const std::array<uint16_t, 1365>& get_codeword_table() {
    static const std::array<uint16_t, 1365> table = []() {
        std::array<uint16_t, 1365> t{};
        int lo = 0;
        int hi = 1286;
        for (uint16_t v = 0; v < 8192; ++v) {
            if (popcount_13(v) != 5) continue;
            uint16_t rev = reverse_13_bits(v);
            if (rev < v) continue;
            if (v == rev) t[hi--] = v;
            else { t[lo++] = v; t[lo++] = rev; }
        }
        lo = 1287;
        hi = 1364;
        for (uint16_t v = 0; v < 8192; ++v) {
            if (popcount_13(v) != 2) continue;
            uint16_t rev = reverse_13_bits(v);
            if (rev < v) continue;
            if (v == rev) t[hi--] = v;
            else { t[lo++] = v; t[lo++] = rev; }
        }
        return t;
    }();
    return table;
}

int find_codeword(uint16_t bits, bool& out_inverted) {
    const auto& table = get_codeword_table();
    const uint16_t inv = static_cast<uint16_t>((~bits) & 0x1FFFU);
    for (int i = 0; i < 1365; ++i) {
        if (table[i] == bits) {
            out_inverted = false;
            return i;
        }
        if (table[i] == inv) {
            out_inverted = true;
            return i;
        }
    }
    return -1;
}

uint16_t compute_crc11(const uint8_t data[13]) {
    uint16_t fcs = 0x07FF;
    uint16_t b0 = static_cast<uint16_t>(data[0] & 0x3F) << 5;
    fcs ^= b0;
    for (int bit = 0; bit < 6; ++bit) {
        if (fcs & 0x0400) fcs = static_cast<uint16_t>(((fcs << 1) ^ 0x0F35) & 0x07FF);
        else fcs = static_cast<uint16_t>((fcs << 1) & 0x07FF);
    }
    for (int i = 1; i < 13; ++i) {
        fcs ^= static_cast<uint16_t>(data[i]) << 3;
        for (int bit = 0; bit < 8; ++bit) {
            if (fcs & 0x0400) fcs = static_cast<uint16_t>(((fcs << 1) ^ 0x0F35) & 0x07FF);
            else fcs = static_cast<uint16_t>((fcs << 1) & 0x07FF);
        }
    }
    return fcs;
}

uint32_t div_mod_13byte(uint8_t data[13], uint32_t divisor) {
    uint64_t rem = 0;
    for (int i = 0; i < 13; ++i) {
        uint64_t val = (rem << 8) | data[i];
        data[i] = static_cast<uint8_t>(val / divisor);
        rem = val % divisor;
    }
    return static_cast<uint32_t>(rem);
}

void sub_13byte(uint8_t data[13], uint64_t val) {
    uint64_t borrow = val;
    for (int i = 12; i >= 0 && borrow > 0; --i) {
        uint64_t sub = borrow & 0xFF;
        borrow >>= 8;
        if (data[i] >= sub) {
            data[i] = static_cast<uint8_t>(data[i] - sub);
        } else {
            data[i] = static_cast<uint8_t>(256 + data[i] - sub);
            borrow += 1;
        }
    }
}

bool ge_13byte(const uint8_t data[13], uint64_t val) {
    for (int i = 0; i < 5; ++i) {
        if (data[i] != 0) return true;
    }
    uint64_t lo = 0;
    for (int i = 5; i < 13; ++i) {
        lo = (lo << 8) | data[i];
    }
    return lo >= val;
}

} // namespace

ImbDecodeResult decode_imb_bars(const std::vector<PostalBarState>& bars) {
    ImbDecodeResult result;

    if (bars.size() != 65) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    uint16_t char_bits[10] = {};
    for (int i = 0; i < 65; ++i) {
        const PostalBarState s = bars[i];
        if (s != POSTAL_BAR_TRACKER && s != POSTAL_BAR_ASCENDER &&
            s != POSTAL_BAR_DESCENDER && s != POSTAL_BAR_FULL) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        const bool asc = (s == POSTAL_BAR_ASCENDER || s == POSTAL_BAR_FULL);
        const bool desc = (s == POSTAL_BAR_DESCENDER || s == POSTAL_BAR_FULL);
        if (asc)  char_bits[kBarMap[i].asc_char]  |= static_cast<uint16_t>(1U << kBarMap[i].asc_bit);
        if (desc) char_bits[kBarMap[i].desc_char] |= static_cast<uint16_t>(1U << kBarMap[i].desc_bit);
    }

    uint16_t codewords[10] = {};
    uint16_t fcs_extracted = 0;
    for (int c = 0; c < 10; ++c) {
        bool inverted = false;
        int cw = find_codeword(char_bits[c], inverted);
        if (cw < 0) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        if (inverted) {
            fcs_extracted |= static_cast<uint16_t>(1U << c);
        }
        codewords[c] = static_cast<uint16_t>(cw);
    }

    if (codewords[0] >= 659) {
        fcs_extracted |= 0x0400;
        codewords[0] = static_cast<uint16_t>(codewords[0] - 659);
    }

    // Reconstruct 102-bit binary value:
    // val = (((...((cw0 * 1365 + cw1) * 1365 + ...) * 636 + (cw9 / 2))
    uint8_t data[13] = {};
    auto mul_add = [&](uint32_t mul, uint32_t add) {
        uint64_t carry = add;
        for (int i = 12; i >= 0; --i) {
            uint64_t v = static_cast<uint64_t>(data[i]) * mul + carry;
            data[i] = static_cast<uint8_t>(v & 0xFF);
            carry = v >> 8;
        }
    };
    codewords[9] = static_cast<uint16_t>(codewords[9] >> 1);
    for (int c = 0; c < 9; ++c) {
        mul_add(1365, codewords[c]);
    }
    mul_add(636, codewords[9]);

    const uint16_t fcs_calc = compute_crc11(data);
    if (fcs_calc != fcs_extracted) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    // Extract 20-digit tracking code (bottom 20 digits, with digit 1 mod 5/10)
    // First divide out tracking code: 10^19 * 5 = 5e19? No:
    // Tracking code is 20 digits: 2-digit Barcode ID (second digit 0..4), 3-digit STID, 6/9-digit Mailer ID, 9/6-digit Serial.
    std::string tracking(20, '0');
    for (int i = 19; i >= 2; --i) {
        tracking[i] = static_cast<char>('0' + div_mod_13byte(data, 10));
    }
    tracking[1] = static_cast<char>('0' + div_mod_13byte(data, 5));
    tracking[0] = static_cast<char>('0' + div_mod_13byte(data, 10));

    // Remaining value in data[0..12] is routing code + offset
    std::string routing;
    if (ge_13byte(data, 1000100001ULL)) {
        sub_13byte(data, 1000100001ULL);
        routing.resize(11, '0');
        for (int i = 10; i >= 0; --i) {
            routing[i] = static_cast<char>('0' + div_mod_13byte(data, 10));
        }
    } else if (ge_13byte(data, 100001ULL)) {
        sub_13byte(data, 100001ULL);
        routing.resize(9, '0');
        for (int i = 8; i >= 0; --i) {
            routing[i] = static_cast<char>('0' + div_mod_13byte(data, 10));
        }
    } else if (ge_13byte(data, 1ULL)) {
        sub_13byte(data, 1ULL);
        routing.resize(5, '0');
        for (int i = 4; i >= 0; --i) {
            routing[i] = static_cast<char>('0' + div_mod_13byte(data, 10));
        }
    }

    result.status = POSTAL_OK;
    result.payload = tracking + routing;
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

} // namespace imb
} // namespace formats
} // namespace postaldecode
