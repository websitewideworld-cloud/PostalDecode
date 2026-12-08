#include "postaldecode/postaldecode.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    PostalContext* ctx = postal_create();
    if (!ctx) {
        fprintf(stderr, "Failed to create PostalContext\n");
        return 1;
    }

    const int32_t width = 256;
    const int32_t height = 64;
    uint8_t* pixels = (uint8_t*)malloc((size_t)(width * height));
    if (!pixels) {
        postal_destroy(ctx);
        return 1;
    }
    for (int32_t i = 0; i < width * height; ++i) {
        pixels[i] = 255;
    }

    PostalResultList results = { NULL, 0 };
    PostalStatus status = postal_decode_gray(ctx, pixels, width, height, width, NULL, &results);
    printf("postal_decode_gray status: %d, count: %d\n", (int)status, results.count);

    for (int32_t i = 0; i < results.count; ++i) {
        printf("  Result %d: format=%d payload=%s\n",
               i, (int)results.results[i].format, results.results[i].payload);
    }

    postal_free_results(&results);
    free(pixels);
    postal_destroy(ctx);
    return 0;
}
