# core

The C core of [`jp2-to-image`](../lib/README.md). It converts JPEG 2000 images (JP2 files and J2K codestreams) to PNG, JPEG, BMP or TGA entirely in memory.

The same source builds in two ways:

- as a **WebAssembly module**, which is what the npm package ships;
- as a **native command line tool**, used to develop and test the converter outside Node.js.

## Layout

| Path                            | Contents                                                                                                                         |
| ------------------------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| `src/jp2_convert.h`             | Public API of the converter, with the output formats, status codes and flags.                                                    |
| `src/jp2_convert.c`             | Implementation: decoding, pixel conversion and encoding.                                                                         |
| `src/cli.c`                     | Native command line front-end. It reads the image from standard input and writes the result to standard output.                  |
| `third_party/stb_image_write.h` | stb_image_write v1.16 with one patch, marked `jpeg2000-node patch`, that removes a signed shift overflow in the JPEG bit writer. |
| `scripts/build-wasm.sh`         | Builds OpenJPEG and the converter as a WebAssembly module.                                                                       |
| `Makefile`                      | Native build and tests.                                                                                                          |
| `test.jp2`                      | Sample photo used by the native tests.                                                                                           |

## How the conversion works

1. The input is identified as JP2 or J2K from its signature.
2. OpenJPEG reads the header through a memory stream. The image size is checked against the pixel limit before any pixel is decoded.
3. OpenJPEG decodes the image.
4. The components are converted to 8-bit grayscale or RGB, with optional alpha. This step handles subsampled components, sYCC and CMYK color, and samples of 1 to 31 bits, signed or unsigned.
5. stb_image_write encodes the pixels into a heap buffer.

`jp2c_convert()` always returns a result object that holds either the encoded image or a status code and an error message. The converter keeps no global state and never touches the filesystem.

CMYK conversion is implemented but not covered by tests. The e-YCC color space is rejected, and ICC profiles are ignored.

## WebAssembly build

```sh
scripts/build-wasm.sh   # or: make wasm, or: (cd ../lib && yarn build:wasm)
```

The script needs Emscripten in the `PATH`. Without it, it runs inside the `emscripten/emsdk` Docker image.

It downloads OpenJPEG 2.5.3, verifies the SHA-256 checksum of the archive, builds it as a static library and links it with the converter. The output is `lib/src/wasm/jp2.js`, a single file for Node.js with the WebAssembly embedded. Set `OUT_DIR` to write it somewhere else.

## Native build

Requires a C compiler, `pkg-config` and OpenJPEG 2.5 or newer (`apt install libopenjp2-7-dev pkg-config` or `brew install openjpeg pkg-config`).

```sh
make             # builds ./jp2convert
make test        # converts test.jp2 to every format and checks the error handling
make asan test   # the same, with AddressSanitizer and UndefinedBehaviorSanitizer
```

Set `OPENJPEG_CFLAGS` and `OPENJPEG_LIBS` to use an OpenJPEG build that `pkg-config` cannot find.

### Command line usage

```sh
jp2convert [png|jpg|jpeg|bmp|tga] [quality] [--allow-partial] < input.jp2 > output
```

```sh
./jp2convert jpg 85 < test.jp2 > output.jpg
./jp2convert png --allow-partial < damaged.jp2 > output.png
```

The format defaults to `png`, and `quality` applies to JPEG only (1 to 100, default 90). `--allow-partial` decodes truncated files. The tool exits with 0 on success, 1 when the conversion fails and 2 when the arguments are not valid. Messages go to standard error.
