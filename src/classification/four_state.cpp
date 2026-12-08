#include "classification/four_state.hpp"
#include <algorithm>
#include <cmath>

namespace postaldecode {
namespace classification {

FourStateResult classify_four_state(const std::vector<detection::BarGeometry>& bars) {
    FourStateResult res;
    if (bars.size() < 20) {
        return res;
    }

    // 1. Check bar-pitch regularity using median pitch.
    std::vector<float> pitches;
    pitches.reserve(bars.size() - 1);
    for (size_t i = 1; i < bars.size(); ++i) {
        pitches.push_back(bars[i].center_x - bars[i - 1].center_x);
    }
    std::vector<float> sorted_pitches = pitches;
    std::nth_element(sorted_pitches.begin(),
                     sorted_pitches.begin() + sorted_pitches.size() / 2,
                     sorted_pitches.end());
    const float median_pitch = sorted_pitches[sorted_pitches.size() / 2];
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

    // 2. Estimate ascender and descender envelopes using 10th/90th percentiles
    //    so isolated outlier bars cannot corrupt the thresholds.
    std::vector<int32_t> tops;
    std::vector<int32_t> bottoms;
    tops.reserve(bars.size());
    bottoms.reserve(bars.size());
    int32_t max_h = bars[0].height;
    for (const auto& b : bars) {
        tops.push_back(b.top_y);
        bottoms.push_back(b.bottom_y);
        if (b.height > max_h) max_h = b.height;
    }
    std::sort(tops.begin(), tops.end());
    std::sort(bottoms.begin(), bottoms.end());

    const size_t idx_low = bars.size() / 10;
    const size_t idx_high = bars.size() - 1 - idx_low;
    const int32_t low_top_y = tops[idx_low];
    const int32_t high_top_y = tops[idx_high];
    const int32_t low_bottom_y = bottoms[idx_low];
    const int32_t high_bottom_y = bottoms[idx_high];

    const int32_t top_spread = high_top_y - low_top_y;
    const int32_t bottom_spread = high_bottom_y - low_bottom_y;
    if (max_h < 5 || (top_spread < 2 && bottom_spread < 2)) {
        return res;
    }

    const float top_thresh = 0.5f * static_cast<float>(low_top_y + high_top_y);
    const float bottom_thresh = 0.5f * static_cast<float>(low_bottom_y + high_bottom_y);

    res.states.reserve(bars.size());
    float margin_sum = 0.0f;
    for (const auto& b : bars) {
        const bool has_asc = (top_spread >= 2) && (static_cast<float>(b.top_y) < top_thresh);
        const bool has_desc = (bottom_spread >= 2) && (static_cast<float>(b.bottom_y) > bottom_thresh);

        if (has_asc && has_desc) {
            res.states.push_back(POSTAL_BAR_FULL);
        } else if (has_asc) {
            res.states.push_back(POSTAL_BAR_ASCENDER);
        } else if (has_desc) {
            res.states.push_back(POSTAL_BAR_DESCENDER);
        } else {
            res.states.push_back(POSTAL_BAR_TRACKER);
        }

        float m_top = (top_spread >= 2)
            ? std::abs(static_cast<float>(b.top_y) - top_thresh) / static_cast<float>(top_spread)
            : 0.5f;
        float m_bot = (bottom_spread >= 2)
            ? std::abs(static_cast<float>(b.bottom_y) - bottom_thresh) / static_cast<float>(bottom_spread)
            : 0.5f;
        margin_sum += (m_top + m_bot);
    }

    res.confidence = std::clamp(margin_sum / static_cast<float>(bars.size()), 0.0f, 1.0f);
    res.valid = true;
    return res;
}

} // namespace classification
} // namespace postaldecode
