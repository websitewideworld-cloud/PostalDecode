#ifndef POSTALDECODE_FORMATS_AUSPOST_DECODER_HPP
#define POSTALDECODE_FORMATS_AUSPOST_DECODER_HPP

#include "postaldecode/types.h"
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace auspost {

struct AusPostDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false;
    float confidence = 0.0f;
};

/**
 * @brief Decodes a 37, 52, or 67-bar four-state sequence as Australia Post 4-State.
 *
 * Validates:
 * - Bar count (37, 52, or 67)
 * - Start/Stop framing bars
 * - GF(64) Reed-Solomon syndromes (primitive polynomial 0x43, 4 parity symbols)
 * - FCC + 8-digit DPID extraction
 */
AusPostDecodeResult decode_auspost_bars(const std::vector<PostalBarState>& bars);

} // namespace auspost
} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_AUSPOST_DECODER_HPP
