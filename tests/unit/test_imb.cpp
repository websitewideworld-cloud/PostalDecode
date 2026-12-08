#include "formats/imb/imb_decoder.hpp"
#include <iostream>
#include <vector>

using postaldecode::formats::imb::decode_imb_bars;

int run_imb_tests() {
    int failures = 0;

    // 1. Invalid bar count rejection (64 bars)
    {
        std::vector<PostalBarState> bars(64, POSTAL_BAR_TRACKER);
        auto res = decode_imb_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] IMb invalid bar count rejection\n";
            ++failures;
        }
    }

    // 2. Invalid codeword rejection (all-tracker 65 bars -> 0b0000000000000 not in 1365-entry table)
    {
        std::vector<PostalBarState> bars(65, POSTAL_BAR_TRACKER);
        auto res = decode_imb_bars(bars);
        if (res.status != POSTAL_ERR_INVALID_FORMAT) {
            std::cerr << "[FAIL] IMb invalid codeword rejection\n";
            ++failures;
        }
    }

    // 3. Official USPS-B-3200 Rev H Appendix C Examples 1–4 (20, 25, 29, 31 digits)
    {
        struct ImbCase {
            const char* bars;
            const char* expected;
        };
        const ImbCase cases[4] = {
            {"ATTFATTDTTADTAATTDTDTATTDAFDDFADFDFTFFFFFTATFAAAATDFFTDAADFTFDTDT", "01234567094987654321"},
            {"DTTAFADDTTFTDTFTFDTDDADADAFADFATDDFTAAAFDTTADFAAATDFDTDFADDDTDFFT", "0123456709498765432101234"},
            {"ADFTTAFDTTTTFATTADTAAATFTFTATDAAAFDDADATATDTDTTDFDTDATADADTDFFTFA", "01234567094987654321012345678"},
            {"AADTFFDFTDADTAADAATFDTDDAAADDTDTTDAFADADDDTFFFDDTTTADFAAADFTDAADA", "0123456709498765432101234567891"}
        };
        for (int idx = 0; idx < 4; ++idx) {
            std::vector<PostalBarState> bars;
            bars.reserve(65);
            for (int i = 0; i < 65; ++i) {
                switch (cases[idx].bars[i]) {
                    case 'T': bars.push_back(POSTAL_BAR_TRACKER); break;
                    case 'A': bars.push_back(POSTAL_BAR_ASCENDER); break;
                    case 'D': bars.push_back(POSTAL_BAR_DESCENDER); break;
                    case 'F': bars.push_back(POSTAL_BAR_FULL); break;
                    default: break;
                }
            }
            auto res = decode_imb_bars(bars);
            if (res.status != POSTAL_OK || res.payload != cases[idx].expected || !res.check_digit_valid) {
                std::cerr << "[FAIL] IMb Appendix C Example " << (idx + 1)
                          << " (status=" << res.status << ", payload=" << res.payload << ")\n";
                ++failures;
            }
        }
    }

    return failures;
}
