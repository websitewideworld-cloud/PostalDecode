#ifndef POSTALDECODE_KOREA_POST_DECODER_HPP
#define POSTALDECODE_KOREA_POST_DECODER_HPP

#include "postaldecode/types.h"
#include <cstdint>
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace korea_post {

struct KoreaPostDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false;
    float confidence = 0.0f;
};

KoreaPostDecodeResult decode_korea_post_bars(const std::vector<PostalBarState>& bars);
KoreaPostDecodeResult decode_korea_post_gray(const uint8_t* binary, int32_t width, int32_t height);

} // namespace korea_post
} // namespace formats
} // namespace postaldecode

#endif
