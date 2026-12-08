#ifndef POSTALDECODE_FORMATS_RM4SCC_DECODER_HPP
#define POSTALDECODE_FORMATS_RM4SCC_DECODER_HPP

#include "postaldecode/types.h"
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace rm4scc {

struct Rm4sccDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false;
    float confidence = 0.0f;
};

/**
 * @brief Decodes a sequence of four-state bars as Royal Mail RM4SCC.
 *
 * Expects:
 * - Start bar: POSTAL_BAR_ASCENDER
 * - Data characters: N >= 1 characters, each 4 bars (2 ascenders, 2 descenders)
 * - Checksum character: 4 bars (row/column Mod-6 checksum)
 * - Stop bar: POSTAL_BAR_FULL
 */
Rm4sccDecodeResult decode_rm4scc_bars(const std::vector<PostalBarState>& bars);

} // namespace rm4scc
} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_RM4SCC_DECODER_HPP
