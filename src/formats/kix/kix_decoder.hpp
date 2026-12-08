#ifndef POSTALDECODE_FORMATS_KIX_DECODER_HPP
#define POSTALDECODE_FORMATS_KIX_DECODER_HPP

#include "postaldecode/types.h"
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace kix {

struct KixDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false; // KIX has no checksum
    float confidence = 0.0f;
};

/**
 * @brief Decodes a sequence of four-state bars as PostNL KIX.
 *
 * KIX has no start/stop bars and no checksum character; bar count must be
 * a non-zero multiple of 4, and every 4-bar group must have 2 ascenders
 * and 2 descenders.
 */
KixDecodeResult decode_kix_bars(const std::vector<PostalBarState>& bars);

} // namespace kix
} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_KIX_DECODER_HPP
