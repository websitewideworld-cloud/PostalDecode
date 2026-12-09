#include "formats/mailmark/mailmark_decoder.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace postaldecode {
namespace formats {
namespace mailmark {

namespace {

// Royal Mail Mailmark 4-State symbol tables (odd parity for 0..31, even parity for 0..29).
// Reference: Royal Mail Mailmark Barcode Definition Document & Zint backend/mailmark.c (BSD-3-Clause).
static constexpr uint8_t kOddSymbols[32] = {
    0x01, 0x02, 0x04, 0x07, 0x08, 0x0B, 0x0D, 0x0E, 0x10, 0x13, 0x15, 0x16,
    0x19, 0x1A, 0x1C, 0x1F, 0x20, 0x23, 0x25, 0x26, 0x29, 0x2A, 0x2C, 0x2F,
    0x31, 0x32, 0x34, 0x37, 0x38, 0x3B, 0x3D, 0x3E
};

static constexpr uint8_t kEvenSymbols[30] = {
    0x03, 0x05, 0x06, 0x09, 0x0A, 0x0C, 0x0F, 0x11, 0x12, 0x14, 0x17, 0x18,
    0x1B, 0x1D, 0x1E, 0x21, 0x22, 0x24, 0x27, 0x28, 0x2B, 0x2D, 0x2E, 0x30,
    0x33, 0x35, 0x36, 0x39, 0x3A, 0x3C
};

static constexpr uint8_t kExtenderGroupC[22] = {
    3, 5, 7, 11, 13, 14, 16, 17, 19, 0, 1, 2, 4, 6, 8, 9, 10, 12, 15, 18, 20, 21
};

static constexpr uint8_t kExtenderGroupL[26] = {
    2, 5, 7, 8, 13, 14, 15, 16, 21, 22, 23, 0, 1, 3, 4, 6, 9, 10, 11, 12, 17, 18, 19, 20, 24, 25
};

int bar_cluster_to_6bit(PostalBarState b0, PostalBarState b1, PostalBarState b2, size_t group_idx) {
    PostalBarState bs[3] = {b0, b1, b2};
    uint8_t u = 0;
    uint8_t l = 0;
    const bool odd_group = (group_idx % 2) == 1;
    for (int i = 0; i < 3; ++i) {
        bool up = false;
        bool dn = false;
        switch (bs[i]) {
            case POSTAL_BAR_FULL:      up = true; dn = true; break;
            case POSTAL_BAR_ASCENDER:  if (odd_group) dn = true; else up = true; break;
            case POSTAL_BAR_DESCENDER: if (odd_group) up = true; else dn = true; break;
            case POSTAL_BAR_TRACKER:   break;
            default: return -1;
        }
        u = static_cast<uint8_t>((u << 1) | (up ? 1 : 0));
        l = static_cast<uint8_t>((l << 1) | (dn ? 1 : 0));
    }
    return static_cast<int>((u << 3) | l);
}

int decode_symbol(uint8_t val6) {
    for (int i = 0; i < 32; ++i) {
        if (kOddSymbols[i] == val6) return i;
    }
    for (int i = 0; i < 30; ++i) {
        if (kEvenSymbols[i] == val6) return i;
    }
    return -1;
}

struct Gf32 {
    std::array<uint8_t, 32> exp{};
    std::array<uint8_t, 32> log{};

    Gf32() {
        uint8_t x = 1;
        for (int i = 0; i < 31; ++i) {
            exp[i] = x;
            log[x] = static_cast<uint8_t>(i);
            x <<= 1;
            if (x & 0x20) {
                x ^= 0x25; // x^5 + x^2 + 1
            }
        }
        exp[31] = exp[0];
    }

    uint8_t mul(uint8_t a, uint8_t b) const {
        if (a == 0 || b == 0) return 0;
        return exp[(log[a] + log[b]) % 31];
    }
};

const Gf32& gf32() {
    static const Gf32 instance;
    return instance;
}

bool verify_rs_gf32(const std::vector<uint8_t>& syms, int check_count) {
    const auto& gf = gf32();
    for (int root = 1; root <= check_count; ++root) {
        uint8_t acc = 0;
        const uint8_t ar = gf.exp[root];
        for (uint8_t s : syms) {
            acc = static_cast<uint8_t>(gf.mul(acc, ar) ^ s);
        }
        if (acc != 0) {
            return false;
        }
    }
    return true;
}

struct UInt128 {
    uint64_t hi = 0;
    uint64_t lo = 0;

    void mul_add(uint32_t mul, uint32_t add) {
        uint64_t lo_lo = (lo & 0xFFFFFFFFULL) * mul + add;
        uint64_t lo_hi = (lo >> 32) * mul + (lo_lo >> 32);
        lo = (lo_hi << 32) | (lo_lo & 0xFFFFFFFFULL);
        hi = hi * mul + (lo_hi >> 32);
    }

    uint32_t div_mod(uint32_t d) {
        uint64_t r = 0;
        uint64_t q_hi = 0, q_lo = 0;
        for (int i = 63; i >= 0; --i) {
            r = (r << 1) | ((hi >> i) & 1ULL);
            if (r >= d) { r -= d; q_hi |= (1ULL << i); }
        }
        for (int i = 63; i >= 0; --i) {
            r = (r << 1) | ((lo >> i) & 1ULL);
            if (r >= d) { r -= d; q_lo |= (1ULL << i); }
        }
        hi = q_hi;
        lo = q_lo;
        return static_cast<uint32_t>(r);
    }
};

bool unpack_postcode(uint64_t pc, std::string& out_pc) {
    if (pc == 0) {
        out_pc = "         ";
        return true;
    }

    static constexpr const char kSetA[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static constexpr const char kSetL[] = "ABDEFGHJLNPQRSTUWXYZ";
    static constexpr const char kSetN[] = "0123456789";

    static constexpr const char* kFormats[6] = {
        "ANANLLNLS", // type 1
        "AANNLLNLS", // type 2
        "AANNNLLNL", // type 3
        "AANANLLNL", // type 4
        "ANNLLNLSS", // type 5
        "ANNNLLNLS"  // type 6
    };

    static constexpr uint64_t kOffsets[6] = {
        1ULL,
        5408000001ULL,
        10816000001ULL,
        64896000001ULL,
        205504000001ULL,
        205712000001ULL
    };
    static constexpr uint64_t kMaxPc = 205920000001ULL; // 205712000001 + 26*10*10*10*20*20*10*20

    if (pc >= kMaxPc) {
        return false;
    }

    int ptype = 5;
    for (int i = 0; i < 6; ++i) {
        if (pc >= kOffsets[i] && (i == 5 || pc < kOffsets[i + 1])) {
            ptype = i;
            break;
        }
    }

    uint64_t b = pc - kOffsets[ptype];
    const char* fmt = kFormats[ptype];
    std::string out(9, ' ');
    for (int i = 8; i >= 0; --i) {
        char ch = fmt[i];
        if (ch == 'A') {
            out[static_cast<size_t>(i)] = kSetA[b % 26ULL];
            b /= 26ULL;
        } else if (ch == 'L') {
            out[static_cast<size_t>(i)] = kSetL[b % 20ULL];
            b /= 20ULL;
        } else if (ch == 'N') {
            out[static_cast<size_t>(i)] = kSetN[b % 10ULL];
            b /= 10ULL;
        }
    }
    out_pc = std::move(out);
    return true;
}

} // namespace

MailmarkDecodeResult decode_mailmark_bars(const std::vector<PostalBarState>& bars) {
    MailmarkDecodeResult result;
    if (bars.size() != 66 && bars.size() != 78) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    const size_t sym_count = bars.size() / 3;
    std::vector<uint8_t> ext(sym_count, 0);
    for (size_t i = 0; i < sym_count; ++i) {
        int v6 = bar_cluster_to_6bit(bars[i * 3], bars[i * 3 + 1], bars[i * 3 + 2], i);
        if (v6 < 0) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        ext[i] = static_cast<uint8_t>(v6);
    }

    std::vector<uint8_t> data(sym_count, 0);
    const uint8_t* grp = (sym_count == 22) ? kExtenderGroupC : kExtenderGroupL;
    for (size_t i = 0; i < sym_count; ++i) {
        int sym = decode_symbol(ext[grp[i]]);
        if (sym < 0) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        data[i] = static_cast<uint8_t>(sym);
    }

    const int check_count = (sym_count == 22) ? 6 : 7;
    if (!verify_rs_gf32(data, check_count)) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    const bool is_c = (sym_count == 22);
    const size_t data_len = sym_count - static_cast<size_t>(check_count);
    const size_t data_step = is_c ? 8 : 10;

    UInt128 cdv;
    for (size_t i = 0; i < data_len; ++i) {
        cdv.mul_add(i <= data_step ? 30U : 32U, data[i]);
    }

    const uint32_t ver = cdv.div_mod(4);
    const uint32_t fmt = cdv.div_mod(5);
    const uint32_t mclass = cdv.div_mod(15);
    const uint32_t sc_id = cdv.div_mod(is_c ? 100U : 1000000U);
    const uint32_t item_id = cdv.div_mod(100000000U);

    std::string payload;
    payload.reserve(is_c ? 22 : 26);
    payload.push_back(static_cast<char>('0' + fmt));
    payload.push_back(static_cast<char>('1' + ver));
    payload.push_back(static_cast<char>(mclass < 10 ? ('0' + mclass) : ('A' + mclass - 10)));

    const int sc_digits = is_c ? 2 : 6;
    char buf[16];
    for (int i = sc_digits - 1; i >= 0; --i) {
        buf[i] = static_cast<char>('0' + (sc_id / static_cast<uint32_t>(
            i == 0 ? 1 : (i == 1 ? 10 : (i == 2 ? 100 : (i == 3 ? 1000 : (i == 4 ? 10000 : 100000)))))) % 10);
    }
    // Format sc_id and item_id cleanly
    uint32_t sc_tmp = sc_id;
    std::string sc_str(static_cast<size_t>(sc_digits), '0');
    for (int i = sc_digits - 1; i >= 0; --i) {
        sc_str[static_cast<size_t>(i)] = static_cast<char>('0' + (sc_tmp % 10));
        sc_tmp /= 10;
    }
    payload += sc_str;

    uint32_t it_tmp = item_id;
    std::string it_str(8, '0');
    for (int i = 7; i >= 0; --i) {
        it_str[static_cast<size_t>(i)] = static_cast<char>('0' + (it_tmp % 10));
        it_tmp /= 10;
    }
    payload += it_str;

    std::string pc_str;
    if (!unpack_postcode(cdv.lo, pc_str)) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }
    payload += pc_str;

    result.status = POSTAL_OK;
    result.payload = std::move(payload);
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

} // namespace mailmark
} // namespace formats
} // namespace postaldecode
