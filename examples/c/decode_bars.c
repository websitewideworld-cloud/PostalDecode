#include "postaldecode/postaldecode.h"
#include <stdio.h>

int main(void) {
    PostalContext* ctx = postal_create();
    if (!ctx) {
        return 1;
    }

    /* Example 32-bar POSTNET sequence for "12345" (check digit 5) */
    const PostalBarState bars[32] = {
        POSTAL_BAR_TALL,
        POSTAL_BAR_SHORT, POSTAL_BAR_SHORT, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_TALL, /* 1 */
        POSTAL_BAR_SHORT, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, /* 2 */
        POSTAL_BAR_SHORT, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, /* 3 */
        POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, /* 4 */
        POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, /* 5 */
        POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, POSTAL_BAR_TALL, POSTAL_BAR_SHORT, /* 5 (check) */
        POSTAL_BAR_TALL
    };

    PostalResult result;
    PostalStatus status = postal_decode_bars(ctx, POSTAL_FORMAT_POSTNET, bars, 32, &result);
    if (status == POSTAL_OK) {
        printf("Decoded POSTNET: %s (check_valid=%d)\n", result.payload, result.check_digit_valid);
    } else {
        printf("Decode failed with status %d\n", (int)status);
    }

    postal_destroy(ctx);
    return 0;
}
