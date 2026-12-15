/*
 * Native command line front-end for jp2_convert, used to develop and test the
 * C core outside Node (the npm package uses the WebAssembly build instead).
 *
 *   jp2convert [png|jpg|jpeg|bmp|tga] [quality] [--allow-partial] < input.jp2 > output.ext
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "jp2_convert.h"

static unsigned char *read_all(FILE *f, size_t *size) {
    size_t capacity = 1 << 16, length = 0, n;
    unsigned char *data = (unsigned char *)malloc(capacity);
    if (!data) return NULL;
    while ((n = fread(data + length, 1, capacity - length, f)) > 0) {
        length += n;
        if (length == capacity) {
            unsigned char *grown = (unsigned char *)realloc(data, capacity * 2);
            if (!grown) {
                free(data);
                return NULL;
            }
            data = grown;
            capacity *= 2;
        }
    }
    if (ferror(f)) {
        free(data);
        return NULL;
    }
    *size = length;
    return data;
}

int main(int argc, char *argv[]) {
    const char *format_name = "png";
    int quality = 0, positional = 0, i;
    unsigned int flags = 0;
    int format, status;
    size_t input_size = 0;
    unsigned char *input;
    jp2c_result *result;

#ifdef _WIN32
    /* Without this Windows translates \n <-> \r\n and corrupts binary data. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            fprintf(stderr, "usage: %s [png|jpg|jpeg|bmp|tga] [quality 1-100] [--allow-partial] < input.jp2 > output\n",
                    argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--allow-partial") == 0) {
            flags |= JP2C_FLAG_ALLOW_PARTIAL;
        } else if (positional == 0) {
            format_name = argv[i];
            positional++;
        } else if (positional == 1) {
            quality = atoi(argv[i]);
            positional++;
        } else {
            fprintf(stderr, "Unexpected argument: %s\n", argv[i]);
            return 2;
        }
    }

    format = jp2c_parse_format(format_name);
    if (format < 0) {
        fprintf(stderr, "Unsupported format: %s (supported: png, jpg, jpeg, bmp, tga)\n", format_name);
        return 2;
    }

    input = read_all(stdin, &input_size);
    if (!input) {
        fprintf(stderr, "Could not read stdin\n");
        return 1;
    }

    result = jp2c_convert(input, input_size, format, quality, 0, flags);
    free(input);
    if (!result) {
        fprintf(stderr, "Out of memory\n");
        return 1;
    }

    status = jp2c_result_status(result);
    if (status != JP2C_OK) {
        fprintf(stderr, "Error: %s\n", jp2c_result_error(result));
        jp2c_result_free(result);
        return 1;
    }

    if (fwrite(jp2c_result_data(result), 1, jp2c_result_size(result), stdout) != jp2c_result_size(result) ||
        fflush(stdout) != 0) {
        fprintf(stderr, "Could not write stdout\n");
        jp2c_result_free(result);
        return 1;
    }

    fprintf(stderr, "Converted %dx%d image to %s (%zu bytes)\n", jp2c_result_width(result), jp2c_result_height(result),
            format_name, jp2c_result_size(result));
    jp2c_result_free(result);
    return 0;
}
