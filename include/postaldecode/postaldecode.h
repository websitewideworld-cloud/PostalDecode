#ifndef POSTALDECODE_H
#define POSTALDECODE_H

#include "postaldecode/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Returns the library semantic version string (e.g. "0.1.0").
 */
POSTAL_API const char* POSTAL_CALL postal_version(void);

/**
 * @brief Creates a new independent decoder context.
 * @return Pointer to PostalContext, or NULL on allocation failure.
 * @note Each context is independent; concurrent calls on separate contexts are thread-safe.
 */
POSTAL_API PostalContext* POSTAL_CALL postal_create(void);

/**
 * @brief Destroys a decoder context and frees its internal resources.
 * @param ctx Context handle (safe to pass NULL).
 */
POSTAL_API void POSTAL_CALL postal_destroy(PostalContext* ctx);

/**
 * @brief Decodes postal barcodes from an 8-bit grayscale image buffer.
 *
 * @param ctx         Valid decoder context.
 * @param pixels      Pointer to top-left pixel of 8-bit grayscale buffer (not owned by library).
 * @param width       Image width in pixels (> 0).
 * @param height      Image height in pixels (> 0).
 * @param stride      Row stride in bytes (>= width).
 * @param opts        Optional decode options (NULL for defaults).
 * @param out_results Output result list; caller must free with postal_free_results().
 * @return POSTAL_OK if at least one valid barcode was decoded, or an error code.
 */
POSTAL_API PostalStatus POSTAL_CALL postal_decode_gray(
    PostalContext* ctx,
    const uint8_t* pixels,
    int32_t width,
    int32_t height,
    int32_t stride,
    const PostalDecodeOptions* opts,
    PostalResultList* out_results
);

/**
 * @brief Decodes a pre-extracted sequence of bar states for a specified format.
 *
 * @param ctx        Valid decoder context.
 * @param format     Target format (POSTAL_FORMAT_POSTNET, POSTAL_FORMAT_PLANET, or POSTAL_FORMAT_AUTO).
 * @param bars       Array of bar states.
 * @param bar_count  Number of bars in the array.
 * @param out_result Output result structure.
 * @return POSTAL_OK on success, or an error code.
 */
POSTAL_API PostalStatus POSTAL_CALL postal_decode_bars(
    PostalContext* ctx,
    PostalFormat format,
    const PostalBarState* bars,
    int32_t bar_count,
    PostalResult* out_result
);

/**
 * @brief Frees memory allocated inside a PostalResultList by postal_decode_gray().
 * @param results Pointer to result list (safe to pass NULL).
 */
POSTAL_API void POSTAL_CALL postal_free_results(PostalResultList* results);

#ifdef __cplusplus
}
#endif

#endif /* POSTALDECODE_H */
