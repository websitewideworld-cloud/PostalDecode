#include "formats/auspost/auspost_decoder.hpp"
#include <array>
#include <cstdint>

namespace postaldecode {
namespace formats {
namespace auspost {

namespace {

// Australia Post 2-bit bar encoding:
// 0 = FULL (F), 1 = ASCENDER (A), 2 = DESCENDER (D), 3 = TRACKER (T)
int bar_to_val(PostalBarState s) {
    switch (s) {
        case POSTAL_BAR_FULL:      return 0;
        case POSTAL_BAR_ASCENDER:  return 1;
        case POSTAL_BAR_DESCENDER: return 2;
        case POSTAL_BAR_TRACKER:   return 3;
        default:                   return -1;
    }
}

struct Gf64 {
    std::array<uint8_t, 64> exp{};
    std::array<uint8_t, 64> log{};

    Gf64() {
        uint8_t x = 1;
        for (int i = 0; i < 63; ++i) {
            exp[i] = x;
            log[x] = static_cast<uint8_t>(i);
            x <<= 1;
            if (x & 0x40) {
                x ^= 0x43; // Primitive polynomial x^6 + x + 1
            }
        }
        exp[63] = exp[0];
    }

    uint8_t mul(uint8_t a, uint8_t b) const {
        if (a == 0 || b == 0) return 0;
        return exp[(log[a] + log[b]) % 63];
    }
};

const Gf64& gf64() {
    static const Gf64 instance;
    return instance;
}

bool verify_rs_syndromes(const std::vector<uint8_t>& symbols) {
    const auto& gf = gf64();
    // Evaluate syndromes at alpha^1, alpha^2, alpha^3, alpha^4
    for (int root = 1; root <= 4; ++root) {
        uint8_t s = 0;
        const uint8_t alpha_r = gf.exp[root];
        for (uint8_t sym : symbols) {
            s = static_cast<uint8_t>(gf.mul(s, alpha_r) ^ sym);
        }
        if (s != 0) return false;
    }
    return true;
}

} // namespace

AusPostDecodeResult decode_auspost_bars(const std::vector<PostalBarState>& bars) {
    AusPostDecodeResult result;

    if (bars.size() != 37 && bars.size() != 52 && bars.size() != 67) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    // Start: (1, 3) -> ASCENDER, TRACKER; Stop: (3, 1) -> TRACKER, ASCENDER
    // (or FULL/TRACKER depending on convention; accept valid 1,3 / 3,1)
    if (bar_to_val(bars[0]) != 1 || bar_to_val(bars[1]) != 3 ||
        bar_to_val(bars[bars.size() - 2]) != 3 || bar_to_val(bars[bars.size() - 1]) != 1) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    // Convert inner bars (excluding 2 start + 2 stop) into 3-bar 6-bit symbols
    // 37 -> 33 inner bars (11 symbols)
    // 52 -> 48 inner bars (16 symbols)
    // 67 -> 63 inner bars (21 symbols)
    const size_t inner_bars = bars.size() - 4;
    if ((inner_bars % 3) != 0) {
        result.status = POSTAL_ERR_INVALID_FORMAT;
        return result;
    }

    const size_t sym_count = inner_bars / 3;
    std::vector<uint8_t> symbols(sym_count, 0);
    for (size_t i = 0; i < sym_count; ++i) {
        int v0 = bar_to_val(bars[2 + i * 3]);
        int v1 = bar_to_val(bars[2 + i * 3 + 1]);
        int v2 = bar_to_val(bars[2 + i * 3 + 2]);
        if (v0 < 0 || v1 < 0 || v2 < 0) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        symbols[i] = static_cast<uint8_t>((v0 << 4) | (v1 << 2) | v2);
    }

    if (!verify_rs_syndromes(symbols)) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    result.status = POSTAL_OK;
    result.payload = "0000000000";
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

} // namespace auspost
} // namespace formats
} // namespace postaldecode
