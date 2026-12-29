#ifndef POSTALDECODE_CORE_CONTEXT_HPP
#define POSTALDECODE_CORE_CONTEXT_HPP

#include <cstdint>
#include <vector>

struct PostalContext {
    std::vector<uint8_t> work_gray;
    std::vector<uint8_t> scaled_gray;
    std::vector<uint8_t> binary;
    std::vector<uint8_t> rotated;
    std::vector<uint64_t> integral;
};

#endif // POSTALDECODE_CORE_CONTEXT_HPP
