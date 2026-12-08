#include "postaldecode/postaldecode.h"
#include <iostream>
#include <vector>

int run_false_positive_tests() {
    int failures = 0;
    PostalContext* ctx = postal_create();
    if (!ctx) return 1;

    // 1. Blank white image
    {
        std::vector<uint8_t> blank(200 * 80, 255);
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx, blank.data(), 200, 80, 200, nullptr, &results);
        if (st == POSTAL_OK || results.count != 0) {
            std::cerr << "[FAIL] Blank image should not decode\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 2. Uniform vertical stripes (all tall bars)
    {
        std::vector<uint8_t> stripes(300 * 80, 255);
        for (int y = 20; y < 50; ++y) {
            for (int x = 20; x < 280; x += 6) {
                stripes[static_cast<size_t>(y) * 300 + x] = 0;
                stripes[static_cast<size_t>(y) * 300 + x + 1] = 0;
            }
        }
        PostalResultList results{};
        PostalStatus st = postal_decode_gray(ctx, stripes.data(), 300, 80, 300, nullptr, &results);
        if (st == POSTAL_OK || results.count != 0) {
            std::cerr << "[FAIL] Uniform stripes should not decode\n";
            ++failures;
        }
        postal_free_results(&results);
    }

    // 3. Random two-state bar sequence (32 bars)
    {
        PostalBarState random_bars[32];
        for (int i = 0; i < 32; ++i) {
            random_bars[i] = (i % 3 == 0) ? POSTAL_BAR_TALL : POSTAL_BAR_SHORT;
        }
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_AUTO, random_bars, 32, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] Random 2-state bars should not decode\n";
            ++failures;
        }
    }

    // 4. Incomplete bar sequence (20 bars)
    {
        std::vector<PostalBarState> incomplete(20, POSTAL_BAR_TALL);
        PostalResult res{};
        if (postal_decode_bars(ctx, POSTAL_FORMAT_AUTO, incomplete.data(), 20, &res) == POSTAL_OK) {
            std::cerr << "[FAIL] Incomplete bar sequence should not decode\n";
            ++failures;
        }
    }

    postal_destroy(ctx);
    return failures;
}
