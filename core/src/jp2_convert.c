/*
 * jp2_convert - in-memory JPEG 2000 to PNG / JPEG / BMP / TGA converter.
 * See jp2_convert.h for the public API.
 */
#include "jp2_convert.h"

#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <openjpeg.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
/* stb declares writers we do not use (HDR, stdio). */
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb_image_write.h"

#define JP2C_ERROR_MAX 512
#define JP2C_DEFAULT_QUALITY 90
/* JPEG and TGA store dimensions in 16 bits. */
#define JP2C_MAX_16BIT_DIMENSION 65535u

struct jp2c_result {
    int status;
    char error[JP2C_ERROR_MAX];
    /* Last message reported by OpenJPEG, appended to decode errors. */
    char codec_message[JP2C_ERROR_MAX];
    unsigned char *data;
    size_t size;
    size_t capacity;
    int write_failed;
    int width;
    int height;
    int channels;
};

/* ------------------------------------------------------------------------- */
/* Result helpers                                                             */
/* ------------------------------------------------------------------------- */

static void set_error(jp2c_result *r, int status, const char *fmt, ...) {
    va_list args;
    r->status = status;
    va_start(args, fmt);
    vsnprintf(r->error, sizeof(r->error), fmt, args);
    va_end(args);
}

static void opj_error_handler(const char *msg, void *client_data) {
    jp2c_result *r = (jp2c_result *)client_data;
    size_t len;
    snprintf(r->codec_message, sizeof(r->codec_message), "%s", msg);
    len = strlen(r->codec_message);
    while (len > 0 && (r->codec_message[len - 1] == '\n' || r->codec_message[len - 1] == '\r')) {
        r->codec_message[--len] = '\0';
    }
}

static void opj_quiet_handler(const char *msg, void *client_data) {
    (void)msg;
    (void)client_data;
}

static void set_decode_error(jp2c_result *r, const char *what) {
    if (r->codec_message[0] != '\0') {
        set_error(r, JP2C_ERR_DECODE, "%s: %s", what, r->codec_message);
    } else {
        set_error(r, JP2C_ERR_DECODE, "%s", what);
    }
}

/* ------------------------------------------------------------------------- */
/* OpenJPEG stream reading from memory                                        */
/* ------------------------------------------------------------------------- */

typedef struct {
    const unsigned char *data;
    size_t size;
    size_t pos;
} memory_stream;

static OPJ_SIZE_T memory_read(void *buffer, OPJ_SIZE_T nb_bytes, void *user_data) {
    memory_stream *s = (memory_stream *)user_data;
    size_t available;
    if (s->pos >= s->size) return (OPJ_SIZE_T)-1;
    available = s->size - s->pos;
    if (nb_bytes > available) nb_bytes = available;
    memcpy(buffer, s->data + s->pos, nb_bytes);
    s->pos += nb_bytes;
    return nb_bytes;
}

static OPJ_OFF_T memory_skip(OPJ_OFF_T nb_bytes, void *user_data) {
    memory_stream *s = (memory_stream *)user_data;
    if (nb_bytes < 0) {
        if ((uint64_t)(-nb_bytes) > s->pos) return -1;
        s->pos -= (size_t)(-nb_bytes);
        return nb_bytes;
    }
    if ((uint64_t)nb_bytes > s->size - s->pos) {
        s->pos = s->size;
        return -1;
    }
    s->pos += (size_t)nb_bytes;
    return nb_bytes;
}

static OPJ_BOOL memory_seek(OPJ_OFF_T position, void *user_data) {
    memory_stream *s = (memory_stream *)user_data;
    if (position < 0 || (uint64_t)position > s->size) return OPJ_FALSE;
    s->pos = (size_t)position;
    return OPJ_TRUE;
}

static opj_stream_t *create_memory_stream(memory_stream *ms) {
    opj_stream_t *stream = opj_stream_create(OPJ_J2K_STREAM_CHUNK_SIZE, OPJ_TRUE);
    if (!stream) return NULL;
    opj_stream_set_user_data(stream, ms, NULL);
    opj_stream_set_user_data_length(stream, (OPJ_UINT64)ms->size);
    opj_stream_set_read_function(stream, memory_read);
    opj_stream_set_skip_function(stream, memory_skip);
    opj_stream_set_seek_function(stream, memory_seek);
    return stream;
}

/* ------------------------------------------------------------------------- */
/* Format detection                                                           */
/* ------------------------------------------------------------------------- */

static const unsigned char JP2_SIGNATURE_BOX[12] = {0x00, 0x00, 0x00, 0x0c, 0x6a, 0x50, 0x20, 0x20, 0x0d, 0x0a, 0x87, 0x0a};
static const unsigned char JP2_LEGACY_MAGIC[4] = {0x0d, 0x0a, 0x87, 0x0a};
static const unsigned char J2K_CODESTREAM_MAGIC[4] = {0xff, 0x4f, 0xff, 0x51};

static int detect_codec(const unsigned char *data, size_t size, OPJ_CODEC_FORMAT *codec) {
    if (size >= sizeof(JP2_SIGNATURE_BOX) && memcmp(data, JP2_SIGNATURE_BOX, sizeof(JP2_SIGNATURE_BOX)) == 0) {
        *codec = OPJ_CODEC_JP2;
        return 1;
    }
    if (size >= 4 && memcmp(data, JP2_LEGACY_MAGIC, 4) == 0) {
        *codec = OPJ_CODEC_JP2;
        return 1;
    }
    if (size >= 4 && memcmp(data, J2K_CODESTREAM_MAGIC, 4) == 0) {
        *codec = OPJ_CODEC_J2K;
        return 1;
    }
    return 0;
}

int jp2c_parse_format(const char *name) {
    char lower[8];
    size_t i;
    if (!name) return -1;
    for (i = 0; name[i] != '\0'; ++i) {
        if (i >= sizeof(lower) - 1) return -1;
        lower[i] = (char)tolower((unsigned char)name[i]);
    }
    lower[i] = '\0';
    if (strcmp(lower, "png") == 0) return JP2C_FORMAT_PNG;
    if (strcmp(lower, "jpg") == 0 || strcmp(lower, "jpeg") == 0) return JP2C_FORMAT_JPEG;
    if (strcmp(lower, "bmp") == 0) return JP2C_FORMAT_BMP;
    if (strcmp(lower, "tga") == 0) return JP2C_FORMAT_TGA;
    return -1;
}

/* ------------------------------------------------------------------------- */
/* Pixel conversion                                                           */
/* ------------------------------------------------------------------------- */

/* Per-component sampler: maps output pixels to component samples (handles
 * subsampling and image offsets) and rescales any precision/sign to 0..255. */
typedef struct {
    const opj_image_comp_t *comp;
    int *x_index;        /* output column -> component column */
    unsigned char *lut;  /* only for precisions <= 16 bits */
    int64_t offset;      /* added to signed samples */
    int64_t max_value;
} component_sampler;

static unsigned char scale_to_8bit(int64_t value, int64_t max_value) {
    if (value <= 0) return 0;
    if (value >= max_value) return 255;
    if (max_value == 255) return (unsigned char)value;
    return (unsigned char)((value * 255 + max_value / 2) / max_value);
}

static int sampler_init(component_sampler *s, const opj_image_t *image, const opj_image_comp_t *comp, int width) {
    int x;
    int64_t i, lut_size;
    memset(s, 0, sizeof(*s));
    s->comp = comp;
    s->offset = comp->sgnd ? ((int64_t)1 << (comp->prec - 1)) : 0;
    s->max_value = ((int64_t)1 << comp->prec) - 1;

    s->x_index = (int *)malloc(sizeof(int) * (size_t)width);
    if (!s->x_index) return 0;
    for (x = 0; x < width; ++x) {
        int64_t cx = ((int64_t)image->x0 + x) / comp->dx - comp->x0;
        if (cx < 0) cx = 0;
        if (cx >= (int64_t)comp->w) cx = (int64_t)comp->w - 1;
        s->x_index[x] = (int)cx;
    }

    if (comp->prec <= 16) {
        lut_size = (int64_t)1 << comp->prec;
        s->lut = (unsigned char *)malloc((size_t)lut_size);
        if (!s->lut) return 0;
        for (i = 0; i < lut_size; ++i) s->lut[i] = scale_to_8bit(i, s->max_value);
    }
    return 1;
}

static void sampler_free(component_sampler *s) {
    free(s->x_index);
    free(s->lut);
}

static const OPJ_INT32 *sampler_row(const component_sampler *s, const opj_image_t *image, int y) {
    int64_t cy = ((int64_t)image->y0 + y) / s->comp->dy - s->comp->y0;
    if (cy < 0) cy = 0;
    if (cy >= (int64_t)s->comp->h) cy = (int64_t)s->comp->h - 1;
    return s->comp->data + (size_t)cy * s->comp->w;
}

static unsigned char sampler_get(const component_sampler *s, const OPJ_INT32 *row, int x) {
    int64_t v = (int64_t)row[s->x_index[x]] + s->offset;
    if (v < 0) v = 0;
    if (v > s->max_value) v = s->max_value;
    return s->lut ? s->lut[v] : scale_to_8bit(v, s->max_value);
}

static unsigned char clamp_byte(double v) {
    if (v <= 0.0) return 0;
    if (v >= 255.0) return 255;
    return (unsigned char)(v + 0.5);
}

typedef enum { COLOR_GRAY, COLOR_RGB, COLOR_YCC, COLOR_CMYK } color_model;

/* ------------------------------------------------------------------------- */
/* Output encoding                                                            */
/* ------------------------------------------------------------------------- */

static void write_callback(void *context, void *data, int size) {
    jp2c_result *r = (jp2c_result *)context;
    size_t needed;
    if (r->write_failed || size <= 0) return;
    needed = r->size + (size_t)size;
    if (needed > r->capacity) {
        size_t capacity = r->capacity ? r->capacity : 64 * 1024;
        unsigned char *grown;
        while (capacity < needed) capacity *= 2;
        grown = (unsigned char *)realloc(r->data, capacity);
        if (!grown) {
            r->write_failed = 1;
            return;
        }
        r->data = grown;
        r->capacity = capacity;
    }
    memcpy(r->data + r->size, data, (size_t)size);
    r->size = needed;
}

static int encode(jp2c_result *r, int format, int quality, const unsigned char *pixels, int width, int height, int channels) {
    int ok = 0;
    switch (format) {
        case JP2C_FORMAT_PNG:
            ok = stbi_write_png_to_func(write_callback, r, width, height, channels, pixels, width * channels);
            break;
        case JP2C_FORMAT_JPEG:
            ok = stbi_write_jpg_to_func(write_callback, r, width, height, channels, pixels, quality);
            break;
        case JP2C_FORMAT_BMP:
            ok = stbi_write_bmp_to_func(write_callback, r, width, height, channels, pixels);
            break;
        case JP2C_FORMAT_TGA:
            ok = stbi_write_tga_to_func(write_callback, r, width, height, channels, pixels);
            break;
        default:
            break;
    }
    if (r->write_failed) {
        set_error(r, JP2C_ERR_OUT_OF_MEMORY, "out of memory while encoding the output image");
        return 0;
    }
    if (!ok || r->size == 0) {
        set_error(r, JP2C_ERR_ENCODE, "failed to encode the output image");
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------------- */
/* Conversion                                                                 */
/* ------------------------------------------------------------------------- */

static int render_and_encode(jp2c_result *r, opj_image_t *image, int format, int quality) {
    component_sampler samplers[5];
    int sampler_count = 0;
    int width, height, x, y, i, ok = 0;
    int numcomps = (int)image->numcomps;
    int has_alpha, out_rgb, out_alpha, channels;
    int alpha_index = -1;
    color_model model;
    OPJ_COLOR_SPACE cs = image->color_space;
    unsigned char *pixels = NULL;

    width = (int)(image->x1 - image->x0);
    height = (int)(image->y1 - image->y0);

    if (numcomps < 1) {
        set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "image has no components");
        return 0;
    }

    /* Same heuristics as opj_decompress for images without an explicit color space. */
    if (cs != OPJ_CLRSPC_SYCC && numcomps == 3 && image->comps[0].dx == image->comps[0].dy && image->comps[1].dx != 1) {
        cs = OPJ_CLRSPC_SYCC;
    } else if (numcomps <= 2) {
        cs = OPJ_CLRSPC_GRAY;
    }

    if (cs == OPJ_CLRSPC_GRAY || numcomps < 3) {
        model = COLOR_GRAY;
        if (numcomps >= 2) alpha_index = 1;
    } else if (cs == OPJ_CLRSPC_CMYK) {
        if (numcomps < 4) {
            set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "CMYK image with only %d components", numcomps);
            return 0;
        }
        model = COLOR_CMYK;
        if (numcomps >= 5) alpha_index = 4;
    } else if (cs == OPJ_CLRSPC_EYCC) {
        set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "e-YCC color space is not supported");
        return 0;
    } else {
        model = (cs == OPJ_CLRSPC_SYCC) ? COLOR_YCC : COLOR_RGB;
        if (numcomps >= 4 && (numcomps == 4 || image->comps[3].alpha)) alpha_index = 3;
    }

    has_alpha = alpha_index >= 0;
    /* JPEG has no alpha: flatten onto white. BMP cannot store gray+alpha: promote to RGBA. */
    out_alpha = has_alpha && format != JP2C_FORMAT_JPEG;
    out_rgb = model != COLOR_GRAY || (out_alpha && format == JP2C_FORMAT_BMP);
    channels = (out_rgb ? 3 : 1) + (out_alpha ? 1 : 0);

    if ((format == JP2C_FORMAT_JPEG || format == JP2C_FORMAT_TGA) &&
        ((unsigned)width > JP2C_MAX_16BIT_DIMENSION || (unsigned)height > JP2C_MAX_16BIT_DIMENSION)) {
        set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "%dx%d is too large for this output format (max 65535 per side)", width, height);
        return 0;
    }

    /* Prepare samplers for the components we use, in order: color..., alpha */
    {
        int needed = model == COLOR_GRAY ? 1 : (model == COLOR_CMYK ? 4 : 3);
        int indices[5];
        for (i = 0; i < needed; ++i) indices[i] = i;
        if (has_alpha) indices[needed++] = alpha_index;

        for (i = 0; i < needed; ++i) {
            const opj_image_comp_t *comp = &image->comps[indices[i]];
            if (!comp->data || comp->w == 0 || comp->h == 0 || comp->dx == 0 || comp->dy == 0) {
                set_error(r, JP2C_ERR_DECODE, "component %d was not decoded", indices[i]);
                goto cleanup;
            }
            if (comp->prec < 1 || comp->prec > 31) {
                set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "unsupported precision of %u bits", comp->prec);
                goto cleanup;
            }
            if (!sampler_init(&samplers[i], image, comp, width)) {
                sampler_free(&samplers[i]);
                set_error(r, JP2C_ERR_OUT_OF_MEMORY, "out of memory");
                goto cleanup;
            }
            sampler_count++;
        }
    }

    pixels = (unsigned char *)malloc((size_t)width * (size_t)height * (size_t)channels);
    if (!pixels) {
        set_error(r, JP2C_ERR_OUT_OF_MEMORY, "out of memory allocating %dx%d pixels", width, height);
        goto cleanup;
    }

    for (y = 0; y < height; ++y) {
        const OPJ_INT32 *rows[5];
        unsigned char *out = pixels + (size_t)y * (size_t)width * (size_t)channels;
        for (i = 0; i < sampler_count; ++i) rows[i] = sampler_row(&samplers[i], image, y);

        for (x = 0; x < width; ++x) {
            unsigned char c[3], a = 255;
            int color_samplers = sampler_count - (has_alpha ? 1 : 0);

            if (model == COLOR_GRAY) {
                c[0] = c[1] = c[2] = sampler_get(&samplers[0], rows[0], x);
            } else if (model == COLOR_RGB) {
                for (i = 0; i < 3; ++i) c[i] = sampler_get(&samplers[i], rows[i], x);
            } else if (model == COLOR_YCC) {
                double yy = sampler_get(&samplers[0], rows[0], x);
                double cb = (double)sampler_get(&samplers[1], rows[1], x) - 128.0;
                double cr = (double)sampler_get(&samplers[2], rows[2], x) - 128.0;
                c[0] = clamp_byte(yy + 1.402 * cr);
                c[1] = clamp_byte(yy - 0.344136 * cb - 0.714136 * cr);
                c[2] = clamp_byte(yy + 1.772 * cb);
            } else { /* CMYK */
                int k = sampler_get(&samplers[3], rows[3], x);
                for (i = 0; i < 3; ++i) {
                    int v = sampler_get(&samplers[i], rows[i], x);
                    c[i] = (unsigned char)(((255 - v) * (255 - k) + 127) / 255);
                }
            }
            if (has_alpha) a = sampler_get(&samplers[color_samplers], rows[color_samplers], x);

            if (has_alpha && !out_alpha) { /* flatten onto white */
                for (i = 0; i < 3; ++i) c[i] = (unsigned char)((c[i] * a + 255 * (255 - a) + 127) / 255);
            }

            if (out_rgb) {
                *out++ = c[0];
                *out++ = c[1];
                *out++ = c[2];
            } else {
                *out++ = c[0];
            }
            if (out_alpha) *out++ = a;
        }
    }

    if (!encode(r, format, quality, pixels, width, height, channels)) goto cleanup;

    r->width = width;
    r->height = height;
    r->channels = channels;
    ok = 1;

cleanup:
    for (i = 0; i < sampler_count; ++i) sampler_free(&samplers[i]);
    free(pixels);
    return ok;
}

jp2c_result *jp2c_convert(const unsigned char *input, size_t input_size, int format, int quality,
                          unsigned int max_pixels, unsigned int flags) {
    jp2c_result *r = (jp2c_result *)calloc(1, sizeof(jp2c_result));
    OPJ_CODEC_FORMAT codec_format;
    opj_codec_t *codec = NULL;
    opj_stream_t *stream = NULL;
    opj_image_t *image = NULL;
    opj_dparameters_t params;
    memory_stream ms;
    uint64_t width, height;

    if (!r) return NULL;

    if (!input || input_size == 0) {
        set_error(r, JP2C_ERR_INVALID_ARGUMENT, "input is empty");
        return r;
    }
    if (format < JP2C_FORMAT_PNG || format > JP2C_FORMAT_TGA) {
        set_error(r, JP2C_ERR_INVALID_ARGUMENT, "unknown output format %d", format);
        return r;
    }
    if (quality == 0) quality = JP2C_DEFAULT_QUALITY;
    if (quality < 1 || quality > 100) {
        set_error(r, JP2C_ERR_INVALID_ARGUMENT, "quality must be between 1 and 100");
        return r;
    }
    if (max_pixels == 0) max_pixels = JP2C_DEFAULT_MAX_PIXELS;
    if (max_pixels > JP2C_LIMIT_MAX_PIXELS) {
        set_error(r, JP2C_ERR_INVALID_ARGUMENT, "max_pixels cannot exceed %u", JP2C_LIMIT_MAX_PIXELS);
        return r;
    }
    if (!detect_codec(input, input_size, &codec_format)) {
        set_error(r, JP2C_ERR_NOT_JPEG2000, "input is not a JPEG 2000 image (expected a JP2 file or J2K codestream)");
        return r;
    }

    codec = opj_create_decompress(codec_format);
    if (!codec) {
        set_error(r, JP2C_ERR_OUT_OF_MEMORY, "could not create the JPEG 2000 decoder");
        return r;
    }
    opj_set_error_handler(codec, opj_error_handler, r);
    opj_set_warning_handler(codec, opj_quiet_handler, r);
    opj_set_info_handler(codec, opj_quiet_handler, r);

    opj_set_default_decoder_parameters(&params);
    if (!opj_setup_decoder(codec, &params)) {
        set_decode_error(r, "could not set up the JPEG 2000 decoder");
        goto cleanup;
    }
    if ((flags & JP2C_FLAG_ALLOW_PARTIAL) && !opj_decoder_set_strict_mode(codec, OPJ_FALSE)) {
        set_decode_error(r, "could not enable partial decoding");
        goto cleanup;
    }

    ms.data = input;
    ms.size = input_size;
    ms.pos = 0;
    stream = create_memory_stream(&ms);
    if (!stream) {
        set_error(r, JP2C_ERR_OUT_OF_MEMORY, "could not create the input stream");
        goto cleanup;
    }

    if (!opj_read_header(stream, codec, &image) || !image) {
        set_decode_error(r, "invalid JPEG 2000 header");
        goto cleanup;
    }

    width = (uint64_t)image->x1 - image->x0;
    height = (uint64_t)image->y1 - image->y0;
    if (image->x1 <= image->x0 || image->y1 <= image->y0) {
        set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "image has invalid dimensions");
        goto cleanup;
    }
    if (width * height > max_pixels || width * 4 > (uint64_t)INT_MAX) {
        set_error(r, JP2C_ERR_UNSUPPORTED_IMAGE, "image of %llux%llu pixels exceeds the limit of %u pixels",
                  (unsigned long long)width, (unsigned long long)height, max_pixels);
        goto cleanup;
    }

    if (!opj_decode(codec, stream, image) || !opj_end_decompress(codec, stream)) {
        set_decode_error(r, "failed to decode the JPEG 2000 image");
        goto cleanup;
    }

    render_and_encode(r, image, format, quality);

cleanup:
    if (r->status != JP2C_OK) {
        free(r->data);
        r->data = NULL;
        r->size = 0;
        r->capacity = 0;
    }
    if (stream) opj_stream_destroy(stream);
    if (image) opj_image_destroy(image);
    if (codec) opj_destroy_codec(codec);
    return r;
}

int jp2c_result_status(const jp2c_result *r) { return r ? r->status : JP2C_ERR_OUT_OF_MEMORY; }
const char *jp2c_result_error(const jp2c_result *r) { return r ? r->error : "out of memory"; }
const unsigned char *jp2c_result_data(const jp2c_result *r) { return r ? r->data : NULL; }
size_t jp2c_result_size(const jp2c_result *r) { return r ? r->size : 0; }
int jp2c_result_width(const jp2c_result *r) { return r ? r->width : 0; }
int jp2c_result_height(const jp2c_result *r) { return r ? r->height : 0; }
int jp2c_result_channels(const jp2c_result *r) { return r ? r->channels : 0; }

void jp2c_result_free(jp2c_result *r) {
    if (!r) return;
    free(r->data);
    free(r);
}
