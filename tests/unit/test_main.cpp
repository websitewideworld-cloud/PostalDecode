#include <iostream>

int run_postnet_tests();
int run_planet_tests();
#ifndef POSTALDECODE_SHARED
int run_four_state_tests();
int run_rm4scc_tests();
int run_kix_tests();
int run_japan_post_tests();
int run_imb_tests();
int run_auspost_tests();
int run_korea_post_tests();
int run_mailmark_tests();
#endif
int run_pipeline_tests();
int run_false_positive_tests();

int main() {
    int failures = 0;
    failures += run_postnet_tests();
    failures += run_planet_tests();
#ifndef POSTALDECODE_SHARED
    failures += run_four_state_tests();
    failures += run_rm4scc_tests();
    failures += run_kix_tests();
    failures += run_japan_post_tests();
    failures += run_imb_tests();
    failures += run_auspost_tests();
    failures += run_korea_post_tests();
    failures += run_mailmark_tests();
#endif
    failures += run_pipeline_tests();
    failures += run_false_positive_tests();

    if (failures == 0) {
        std::cout << "ALL POSTALDECODE PHASE 1 TESTS PASSED.\n";
    } else {
        std::cout << "TOTAL FAILURES: " << failures << "\n";
    }
    return failures == 0 ? 0 : 1;
}
