#ifndef POSTALDECODE_CLASSIFICATION_TWO_STATE_HPP
#define POSTALDECODE_CLASSIFICATION_TWO_STATE_HPP

#include "detection/locator.hpp"
#include "postaldecode/types.h"
#include <vector>

namespace postaldecode {
namespace classification {

struct TwoStateResult {
    bool valid = false;
    std::vector<PostalBarState> states;
    float confidence = 0.0f;
};

/**
 * Validates bar-spacing regularity and classifies bars into POSTAL_BAR_TALL
 * and POSTAL_BAR_SHORT using adaptive height thresholding.
 */
TwoStateResult classify_two_state(const std::vector<detection::BarGeometry>& bars);

} // namespace classification
} // namespace postaldecode

#endif // POSTALDECODE_CLASSIFICATION_TWO_STATE_HPP
