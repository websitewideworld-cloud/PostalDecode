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

    // Find min and max heights and check bottom-baseline alignment.
    int32_t min_h = bars[0].height;
    int32_t max_h = bars[0].height;
    int32_t min_top_y = bars[0].top_y;
    int32_t max_top_y = bars[0].top_y;
    int32_t min_bottom_y = bars[0].bottom_y;
    int32_t max_bottom_y = bars[0].bottom_y;
    for (const auto& b : bars) {
        if (b.height < min_h) min_h = b.height;
        if (b.height > max_h) max_h = b.height;
        if (b.top_y < min_top_y) min_top_y = b.top_y;
        if (b.top_y > max_top_y) max_top_y = b.top_y;
        if (b.bottom_y < min_bottom_y) min_bottom_y = b.bottom_y;
        if (b.bottom_y > max_bottom_y) max_bottom_y = b.bottom_y;
    }

    if (max_h < 4 || static_cast<float>(max_h) < static_cast<float>(min_h) * 1.35f) {
        return res;
    }

    const int32_t bottom_spread = max_bottom_y - min_bottom_y;
    const int32_t top_spread = max_top_y - min_top_y;
    if (bottom_spread > std::max(2, max_h / 4) || bottom_spread >= top_spread) {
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
