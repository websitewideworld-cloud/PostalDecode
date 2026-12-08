#ifndef POSTALDECODE_CLASSIFICATION_FOUR_STATE_HPP
#define POSTALDECODE_CLASSIFICATION_FOUR_STATE_HPP

#include "detection/locator.hpp"
#include "postaldecode/types.h"
#include <vector>

namespace postaldecode {
namespace classification {

struct FourStateResult {
    bool valid = false;
    std::vector<PostalBarState> states;
    float confidence = 0.0f;
};

/**
 * Validates bar-spacing regularity and classifies bars into
 * POSTAL_BAR_TRACKER, POSTAL_BAR_ASCENDER, POSTAL_BAR_DESCENDER, and POSTAL_BAR_FULL.
 */
FourStateResult classify_four_state(const std::vector<detection::BarGeometry>& bars);

} // namespace classification
} // namespace postaldecode

#endif // POSTALDECODE_CLASSIFICATION_FOUR_STATE_HPP
