#ifndef POSTALDECODE_FORMATS_POSTNET_DECODER_HPP
#define POSTALDECODE_FORMATS_POSTNET_DECODER_HPP

#include "postaldecode/types.h"
#include <cstddef>

namespace postaldecode {
namespace formats {

/**
 * Decodes a US POSTNET bar sequence (32, 52, or 62 bars).
 */
PostalStatus decode_postnet_bars(
    const PostalBarState* bars,
    size_t bar_count,
    PostalResult* out_result
);

} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_POSTNET_DECODER_HPP
