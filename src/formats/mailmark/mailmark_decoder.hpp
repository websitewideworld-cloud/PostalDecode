#ifndef POSTALDECODE_MAILMARK_DECODER_HPP
#define POSTALDECODE_MAILMARK_DECODER_HPP

#include "postaldecode/types.h"
#include <string>
#include <vector>

namespace postaldecode {
namespace formats {
namespace mailmark {

struct MailmarkDecodeResult {
    PostalStatus status = POSTAL_ERR_NOT_FOUND;
    std::string payload;
    bool check_digit_valid = false;
    float confidence = 0.0f;
};

MailmarkDecodeResult decode_mailmark_bars(const std::vector<PostalBarState>& bars);

} // namespace mailmark
} // namespace formats
} // namespace postaldecode

#endif
