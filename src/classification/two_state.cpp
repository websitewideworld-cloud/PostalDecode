#include "classification/two_state.hpp"
#include <algorithm>
#include <cmath>

namespace postaldecode {
namespace classification {

TwoStateResult classify_two_state(const std::vector<detection::BarGeometry>& bars) {
    TwoStateResult res;
    if (bars.size() < 32) {
        return res;
    }

    // Check bar-pitch regularity using median pitch.
    std::vector<float> pitches;
    pitches.reserve(bars.size() - 1);
    for (size_t i = 1; i < bars.size(); ++i) {
        pitches.push_back(bars[i].center_x - bars[i - 1].center_x);
    }
    std::vector<float> sorted_pitches = pitches;
    std::nth_element(sorted_pitches.begin(),
                     sorted_pitches.begin() + sorted_pitches.size() / 2,
                     sorted_pitches.end());
    float median_pitch = sorted_pitches[sorted_pitches.size() / 2];
    if (median_pitch <= 1.0f) {
        return res;
    }

    size_t irregular_count = 0;
    for (float p : pitches) {
        if (p < median_pitch * 0.45f || p > median_pitch * 1.65f) {
            ++irregular_count;
        }
    }
    if (irregular_count > bars.size() / 10) {
        return res;
    }

    // Find min and max heights for 2-state separation.
    int32_t min_h = bars[0].height;
    int32_t max_h = bars[0].height;
    for (const auto& b : bars) {
        if (b.height < min_h) min_h = b.height;
        if (b.height > max_h) max_h = b.height;
    }

    if (max_h < 4 || static_cast<float>(max_h) < static_cast<float>(min_h) * 1.35f) {
        return res;
    }

    const float threshold = 0.5f * static_cast<float>(min_h + max_h);
    res.states.reserve(bars.size());
    float margin_sum = 0.0f;
    for (const auto& b : bars) {
        float h = static_cast<float>(b.height);
        res.states.push_back(h >= threshold ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT);
        margin_sum += std::abs(h - threshold) / static_cast<float>(max_h - min_h);
    }

    res.confidence = std::clamp(margin_sum / static_cast<float>(bars.size()) * 2.0f, 0.0f, 1.0f);
    res.valid = true;
    return res;
}

} // namespace classification
} // namespace postaldecode
