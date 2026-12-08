#include "classification/four_state.hpp"
#include <iostream>
#include <vector>

using postaldecode::classification::classify_four_state;
using postaldecode::detection::BarGeometry;

namespace {

BarGeometry make_bar(float cx, int32_t top, int32_t bottom) {
    BarGeometry b;
    b.center_x = cx;
    b.top_y = top;
    b.bottom_y = bottom;
    b.height = bottom - top + 1;
    b.width = 3;
    return b;
}

} // namespace

int run_four_state_tests() {
    int failures = 0;

    // 1. All four bar states (T, A, D, F) repeated across 24 bars
    {
        std::vector<BarGeometry> bars;
        std::vector<PostalBarState> expected;
        for (int i = 0; i < 6; ++i) {
            float x = static_cast<float>(i * 4) * 6.0f;
            bars.push_back(make_bar(x + 0.0f, 20, 26)); expected.push_back(POSTAL_BAR_TRACKER);
            bars.push_back(make_bar(x + 6.0f, 12, 26)); expected.push_back(POSTAL_BAR_ASCENDER);
            bars.push_back(make_bar(x + 12.0f, 20, 34)); expected.push_back(POSTAL_BAR_DESCENDER);
            bars.push_back(make_bar(x + 18.0f, 12, 34)); expected.push_back(POSTAL_BAR_FULL);
        }
        auto res = classify_four_state(bars);
        if (!res.valid || res.states != expected) {
            std::cerr << "[FAIL] Four-state T/A/D/F classification\n";
            ++failures;
        }
    }

    // 2. Outlier bar resilience (1 extreme outlier bar should not corrupt thresholds)
    {
        std::vector<BarGeometry> bars;
        std::vector<PostalBarState> expected;
        for (int i = 0; i < 6; ++i) {
            float x = static_cast<float>(i * 4) * 6.0f;
            bars.push_back(make_bar(x + 0.0f, 20, 26)); expected.push_back(POSTAL_BAR_TRACKER);
            bars.push_back(make_bar(x + 6.0f, 12, 26)); expected.push_back(POSTAL_BAR_ASCENDER);
            bars.push_back(make_bar(x + 12.0f, 20, 34)); expected.push_back(POSTAL_BAR_DESCENDER);
            bars.push_back(make_bar(x + 18.0f, 12, 34)); expected.push_back(POSTAL_BAR_FULL);
        }
        // Corrupt bar 3 (FULL) with an extreme top_y outlier
        bars[3].top_y = 0;
        bars[3].height = bars[3].bottom_y - bars[3].top_y + 1;
        auto res = classify_four_state(bars);
        if (!res.valid || res.states != expected) {
            std::cerr << "[FAIL] Four-state outlier bar resilience\n";
            ++failures;
        }
    }

    // 3. Minor vertical skew + noisy coordinates
    {
        std::vector<BarGeometry> bars;
        std::vector<PostalBarState> expected;
        for (int i = 0; i < 6; ++i) {
            int32_t skew = i / 3; // 0..1 px drift
            int32_t jitter = (i % 2 == 0) ? 1 : -1;
            float x = static_cast<float>(i * 4) * 6.0f;
            bars.push_back(make_bar(x + 0.0f, 20 + skew + jitter, 26 + skew)); expected.push_back(POSTAL_BAR_TRACKER);
            bars.push_back(make_bar(x + 6.0f, 10 + skew, 26 + skew)); expected.push_back(POSTAL_BAR_ASCENDER);
            bars.push_back(make_bar(x + 12.0f, 20 + skew, 36 + skew)); expected.push_back(POSTAL_BAR_DESCENDER);
            bars.push_back(make_bar(x + 18.0f, 10 + skew, 36 + skew)); expected.push_back(POSTAL_BAR_FULL);
        }
        auto res = classify_four_state(bars);
        if (!res.valid || res.states != expected) {
            std::cerr << "[FAIL] Four-state minor skew + noise\n";
            ++failures;
        }
    }

    // 4. Large coordinate scale (3x scale)
    {
        std::vector<BarGeometry> bars;
        std::vector<PostalBarState> expected;
        for (int i = 0; i < 6; ++i) {
            float x = static_cast<float>(i * 4) * 18.0f;
            bars.push_back(make_bar(x + 0.0f, 60, 78)); expected.push_back(POSTAL_BAR_TRACKER);
            bars.push_back(make_bar(x + 18.0f, 36, 78)); expected.push_back(POSTAL_BAR_ASCENDER);
            bars.push_back(make_bar(x + 36.0f, 60, 102)); expected.push_back(POSTAL_BAR_DESCENDER);
            bars.push_back(make_bar(x + 54.0f, 36, 102)); expected.push_back(POSTAL_BAR_FULL);
        }
        auto res = classify_four_state(bars);
        if (!res.valid || res.states != expected) {
            std::cerr << "[FAIL] Four-state large scale\n";
            ++failures;
        }
    }

    // 5. Uniform height stripes (false-positive rejection)
    {
        std::vector<BarGeometry> bars;
        for (int i = 0; i < 24; ++i) {
            bars.push_back(make_bar(static_cast<float>(i) * 6.0f, 10, 30));
        }
        auto res = classify_four_state(bars);
        if (res.valid) {
            std::cerr << "[FAIL] Four-state uniform stripes should be rejected\n";
            ++failures;
        }
    }

    // 6. Too few bars (< 20)
    {
        std::vector<BarGeometry> bars;
        for (int i = 0; i < 16; ++i) {
            bars.push_back(make_bar(static_cast<float>(i) * 6.0f, (i % 2) ? 12 : 20, 26));
        }
        auto res = classify_four_state(bars);
        if (res.valid) {
            std::cerr << "[FAIL] Four-state < 20 bars should be rejected\n";
            ++failures;
        }
    }

    // 7. Irregular pitch (false-positive rejection)
    {
        std::vector<BarGeometry> bars;
        for (int i = 0; i < 24; ++i) {
            float x = (i % 2 == 0) ? static_cast<float>(i) * 6.0f : static_cast<float>(i) * 15.0f;
            bars.push_back(make_bar(x, (i % 2) ? 12 : 20, 26));
        }
        auto res = classify_four_state(bars);
        if (res.valid) {
            std::cerr << "[FAIL] Four-state irregular pitch should be rejected\n";
            ++failures;
        }
    }

    return failures;
}
