#ifndef POSTALDECODE_FORMATS_IMB_DECODER_HPP
#define POSTALDECODE_FORMATS_IMB_DECODER_HPP

#include "postaldecode/types.h"
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace imb {

struct ImbDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false;
    float confidence = 0.0f;
};

/**
 * @brief Decodes a 65-bar four-state sequence as a USPS Intelligent Mail Barcode (IMb).
 *
 * Validates bar count (65), 13-bit codeword structure (USPS-B-3200),
 * and CRC-11 Frame Check Sequence (polynomial 0xF35).
 */
ImbDecodeResult decode_imb_bars(const std::vector<PostalBarState>& bars);

} // namespace imb
} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_IMB_DECODER_HPP
