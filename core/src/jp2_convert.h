/*
 * jp2_convert - in-memory JPEG 2000 (JP2 / J2K) to PNG, JPEG, BMP or TGA converter.
 *
 * The converter never touches the filesystem: the input is decoded from memory
 * with OpenJPEG and the output is encoded into a heap buffer with stb_image_write.
 * This makes it safe to call concurrently (one result per call) and lets the same
 * code run natively (see cli.c) or compiled to WebAssembly for the Node package.
 */
#ifndef JP2_CONVERT_H
#define JP2_CONVERT_H

#include <stddef.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define JP2C_API EMSCRIPTEN_KEEPALIVE
#else
#define JP2C_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Output formats. Keep in sync with lib/src/JPEG2000NodeConverter.ts */
typedef enum {
    JP2C_FORMAT_PNG = 0,
    JP2C_FORMAT_JPEG = 1,
    JP2C_FORMAT_BMP = 2,
    JP2C_FORMAT_TGA = 3
} jp2c_format;

/* Status codes returned by jp2c_result_status(). Keep in sync with the TS wrapper. */
typedef enum {
    JP2C_OK = 0,
    JP2C_ERR_INVALID_ARGUMENT = 1,
    JP2C_ERR_NOT_JPEG2000 = 2,
    JP2C_ERR_DECODE = 3,
    JP2C_ERR_UNSUPPORTED_IMAGE = 4,
    JP2C_ERR_OUT_OF_MEMORY = 5,
    JP2C_ERR_ENCODE = 6
} jp2c_status;

typedef struct jp2c_result jp2c_result;

/* Flags for jp2c_convert(). */
#define JP2C_FLAG_ALLOW_PARTIAL 1u /* decode truncated codestreams (e.g. missing EOC marker) */

/* Default and maximum accepted image size, in pixels (width * height). */
#define JP2C_DEFAULT_MAX_PIXELS (1u << 27) /* ~134 megapixels */
#define JP2C_LIMIT_MAX_PIXELS (1u << 28)   /* ~268 megapixels */

/*
 * Converts a JPEG 2000 image (JP2 file or raw J2K codestream) held in memory.
 *
 * format     one of jp2c_format
 * quality    JPEG quality 1..100 (ignored for other formats, 0 selects the default of 90)
 * max_pixels reject images with more pixels than this before decoding
 *            (0 selects JP2C_DEFAULT_MAX_PIXELS, capped at JP2C_LIMIT_MAX_PIXELS)
 * flags      bitwise OR of JP2C_FLAG_* values
 *
 * Always returns a result object (NULL only if that small allocation fails);
 * check jp2c_result_status() and release it with jp2c_result_free().
 */
JP2C_API jp2c_result *jp2c_convert(const unsigned char *input, size_t input_size, int format, int quality,
                                  unsigned int max_pixels, unsigned int flags);

JP2C_API int jp2c_result_status(const jp2c_result *result);
JP2C_API const char *jp2c_result_error(const jp2c_result *result);
JP2C_API const unsigned char *jp2c_result_data(const jp2c_result *result);
JP2C_API size_t jp2c_result_size(const jp2c_result *result);
JP2C_API int jp2c_result_width(const jp2c_result *result);
JP2C_API int jp2c_result_height(const jp2c_result *result);
/* Channels of the encoded output: 1 gray, 2 gray+alpha, 3 RGB, 4 RGBA. */
JP2C_API int jp2c_result_channels(const jp2c_result *result);
JP2C_API void jp2c_result_free(jp2c_result *result);

/* Parses "png", "jpg", "jpeg", "bmp" or "tga" (case-insensitive). Returns -1 if unknown. */
int jp2c_parse_format(const char *name);

#ifdef __cplusplus
}
#endif

#endif /* JP2_CONVERT_H */
