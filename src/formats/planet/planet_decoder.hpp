#ifndef POSTALDECODE_FORMATS_PLANET_DECODER_HPP
#define POSTALDECODE_FORMATS_PLANET_DECODER_HPP

#include "postaldecode/types.h"
#include <cstddef>

namespace postaldecode {
namespace formats {

/**
 * Decodes a US PLANET bar sequence (62 or 72 bars).
 */
PostalStatus decode_planet_bars(
    const PostalBarState* bars,
    size_t bar_count,
    PostalResult* out_result
);

} // namespace formats
} // namespace postaldecode

#endif // POSTALDECODE_FORMATS_PLANET_DECODER_HPP
