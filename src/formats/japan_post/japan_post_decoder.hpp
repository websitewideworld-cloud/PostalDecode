#ifndef POSTALDECODE_FORMATS_JAPAN_POST_DECODER_HPP
#define POSTALDECODE_FORMATS_JAPAN_POST_DECODER_HPP

#include "postaldecode/types.h"
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace japan_post {

struct JapanPostDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false;
    float confidence = 0.0f;
};

/**
 * @brief Decodes a 67-bar four-state sequence as a Japan Post Customer Barcode.
 *
 * Structure:
 * - Start pattern: 2 bars (FULL, DESCENDER)
 * - 20 data characters (3 bars each = 60 bars)
 * - 1 Mod-19 check character (3 bars)
 * - Stop pattern: 2 bars (DESCENDER, FULL)
 */
JapanPostDecodeResult decode_japan_post_bars(const std::vector<PostalBarState>& bars);

} // namespace japan_post
} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_JAPAN_POST_DECODER_HPP
