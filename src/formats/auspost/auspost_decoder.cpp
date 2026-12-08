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

    uint8_t div(uint8_t a, uint8_t b) const {
        if (a == 0) return 0;
        return exp[(log[a] + 63 - log[b]) % 63];
    }
};

const Gf64& gf64() {
    static const Gf64 instance;
    return instance;
}

bool correct_rs_errors(std::vector<uint8_t>& symbols) {
    const auto& gf = gf64();
    const size_t n = symbols.size();
    uint8_t s[5] = {};
    for (int root = 1; root <= 4; ++root) {
        uint8_t acc = 0;
        const uint8_t alpha_r = gf.exp[root];
        for (uint8_t sym : symbols) {
            acc = static_cast<uint8_t>(gf.mul(acc, alpha_r) ^ sym);
        }
        s[root] = acc;
    }

    if (s[1] == 0 && s[2] == 0 && s[3] == 0 && s[4] == 0) {
        return true; // 0 errors
    }

    // Try 1-error correction: det = s1*s3 ^ s2*s2 == 0
    const uint8_t det = static_cast<uint8_t>(gf.mul(s[1], s[3]) ^ gf.mul(s[2], s[2]));
    if (det == 0) {
        if (s[1] == 0) return false;
        const uint8_t x = gf.div(s[2], s[1]);
        const uint8_t y = gf.div(s[1], x);
        for (size_t j = 0; j < n; ++j) {
            const uint8_t pos_x = gf.exp[(n - 1 - j) % 63];
            if (pos_x == x) {
                symbols[j] ^= y;
                // Re-verify all 4 syndromes
                for (int root = 1; root <= 4; ++root) {
                    uint8_t acc = 0;
                    const uint8_t alpha_r = gf.exp[root];
                    for (uint8_t sym : symbols) {
                        acc = static_cast<uint8_t>(gf.mul(acc, alpha_r) ^ sym);
                    }
                    if (acc != 0) return false;
                }
                return true;
            }
        }
        return false;
    }

    // Try 2-error correction
    const uint8_t sigma1 = gf.div(static_cast<uint8_t>(gf.mul(s[1], s[4]) ^ gf.mul(s[2], s[3])), det);
    const uint8_t sigma2 = gf.div(static_cast<uint8_t>(gf.mul(s[2], s[4]) ^ gf.mul(s[3], s[3])), det);

    size_t err_pos[2] = {};
    uint8_t err_x[2] = {};
    int found = 0;
    for (size_t j = 0; j < n && found < 2; ++j) {
        const uint8_t x = gf.exp[(n - 1 - j) % 63];
        const uint8_t val = static_cast<uint8_t>(gf.mul(x, x) ^ gf.mul(sigma1, x) ^ sigma2);
        if (val == 0) {
            err_pos[found] = j;
            err_x[found] = x;
            ++found;
        }
    }
    if (found != 2) return false;

    const uint8_t x1 = err_x[0];
    const uint8_t x2 = err_x[1];
    const uint8_t denom = gf.mul(x2, static_cast<uint8_t>(x2 ^ x1));
    if (denom == 0) return false;
    const uint8_t y2 = gf.div(static_cast<uint8_t>(s[2] ^ gf.mul(s[1], x1)), denom);
    const uint8_t y1 = gf.div(static_cast<uint8_t>(s[1] ^ gf.mul(x2, y2)), x1);

    symbols[err_pos[0]] ^= y1;
    symbols[err_pos[1]] ^= y2;

    for (int root = 1; root <= 4; ++root) {
        uint8_t acc = 0;
        const uint8_t alpha_r = gf.exp[root];
        for (uint8_t sym : symbols) {
            acc = static_cast<uint8_t>(gf.mul(acc, alpha_r) ^ sym);
        }
        if (acc != 0) return false;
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

    if (!correct_rs_errors(symbols)) {
        result.status = POSTAL_ERR_CHECKSUM_FAILED;
        return result;
    }

    // Reconstruct corrected bars for payload extraction
    std::vector<PostalBarState> corrected_bars = bars;
    auto val_to_bar = [](uint8_t v) -> PostalBarState {
        switch (v & 3) {
            case 0: return POSTAL_BAR_FULL;
            case 1: return POSTAL_BAR_ASCENDER;
            case 2: return POSTAL_BAR_DESCENDER;
            default: return POSTAL_BAR_TRACKER;
        }
    };
    for (size_t i = 0; i < sym_count; ++i) {
        corrected_bars[2 + i * 3]     = val_to_bar((symbols[i] >> 4) & 3);
        corrected_bars[2 + i * 3 + 1] = val_to_bar((symbols[i] >> 2) & 3);
        corrected_bars[2 + i * 3 + 2] = val_to_bar(symbols[i] & 3);
    }

    // Decode FCC (bars[2..5], 2 digits) and DPID (bars[6..21], 8 digits) using official N-table:
    // 0->00, 1->01, 2->02, 3->10, 4->11, 5->12, 6->20, 7->21, 8->22, 9->30
    auto decode_n_digit = [&](size_t offset, char& out) -> bool {
        int b0 = bar_to_val(corrected_bars[offset]);
        int b1 = bar_to_val(corrected_bars[offset + 1]);
        if (b0 < 0 || b1 < 0) return false;
        int v = b0 * 4 + b1;
        static constexpr int kNMap[16] = {
            0,  1,  2, -1,
            3,  4,  5, -1,
            6,  7,  8, -1,
            9, -1, -1, -1
        };
        if (kNMap[v] < 0) return false;
        out = static_cast<char>('0' + kNMap[v]);
        return true;
    };

    // Official 64-entry C Encoding Table (Customer Barcoding Technical Specifications, p. 11)
    static constexpr char kCTable[64] = {
        'A', 'B', 'C', ' ',
        'D', 'E', 'F', '#',
        'G', 'H', 'I', 'a',
        'b', 'c', 'd', 'e',
        'J', 'K', 'L', 'f',
        'M', 'N', 'O', 'g',
        'P', 'Q', 'R', 'h',
        'i', 'j', 'k', 'l',
        'S', 'T', 'U', 'm',
        'V', 'W', 'X', 'n',
        'Y', 'Z', '0', 'o',
        'p', 'q', 'r', 's',
        '1', '2', '3', 't',
        '4', '5', '6', 'u',
        '7', '8', '9', 'v',
        'w', 'x', 'y', 'z'
    };

    std::string payload;
    payload.reserve(26);
    for (size_t i = 0; i < 10; ++i) {
        char d = '0';
        if (!decode_n_digit(2 + i * 2, d)) {
            result.status = POSTAL_ERR_INVALID_FORMAT;
            return result;
        }
        payload.push_back(d);
    }

    // Customer Information field for 52-bar (16 bars = 5 C-table chars + 1 filler)
    // and 67-bar (31 bars = 10 C-table chars + 1 filler)
    if (corrected_bars.size() == 52 || corrected_bars.size() == 67) {
        const size_t cust_start = 22;
        const size_t max_chars = (corrected_bars.size() == 52) ? 5 : 10;
        for (size_t c = 0; c < max_chars; ++c) {
            int b0 = bar_to_val(corrected_bars[cust_start + c * 3]);
            int b1 = bar_to_val(corrected_bars[cust_start + c * 3 + 1]);
            int b2 = bar_to_val(corrected_bars[cust_start + c * 3 + 2]);
            if (b0 < 0 || b1 < 0 || b2 < 0) break;
            if (b0 == 3 && b1 == 3 && b2 == 3) break; // Filler triple
            payload.push_back(kCTable[b0 * 16 + b1 * 4 + b2]);
        }
    }

    result.status = POSTAL_OK;
    result.payload = std::move(payload);
    result.check_digit_valid = true;
    result.confidence = 1.0f;
    return result;
}

} // namespace auspost
} // namespace formats
} // namespace postaldecode
