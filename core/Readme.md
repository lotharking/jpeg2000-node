## 📖 Overview

The C core of `jp2-to-image`. It converts **JPEG 2000** images (JP2 files and J2K codestreams) to **PNG, JPEG, BMP or TGA** entirely in memory:

- `src/jp2_convert.c` / `.h` – the converter library. Decodes with **OpenJPEG** (custom memory stream, no temporary files), converts any color layout to 8-bit gray / RGB with optional alpha (subsampling, sYCC, 1–31 bit precision; CMYK is converted but not covered by tests yet) and encodes with **stb_image_write** into a heap buffer.
- `src/cli.c` – a native command line front-end for development and testing.
- `third_party/stb_image_write.h` – stb_image_write v1.16 with one patch (signed shift in the JPEG bit writer, marked `jpeg2000-node patch`).
- `scripts/build-wasm.sh` – builds OpenJPEG 2.5.3 (downloaded and checksum-verified) and the converter as a WebAssembly module for the Node package.

---

## 🌐 WebAssembly build (used by the npm package)

```bash
scripts/build-wasm.sh   # or: make wasm, or: (cd ../lib && yarn build:wasm)
```

Needs Emscripten in the `PATH`; otherwise it runs inside the `emscripten/emsdk` Docker image. The output is `lib/src/wasm/jp2.js`, a single file with the WebAssembly embedded.

---

## 🛠️ Native build

Requires a C compiler and OpenJPEG (`apt install libopenjp2-7-dev pkg-config` or `brew install openjpeg pkg-config`).

```bash
make             # builds ./jp2convert
make test        # converts test.jp2 to every format and checks error handling
make asan test   # same with AddressSanitizer and UndefinedBehaviorSanitizer
```

Use `OPENJPEG_CFLAGS` / `OPENJPEG_LIBS` to point to a custom OpenJPEG build.

```bash
./jp2convert jpg 85 < test.jp2 > output.jpg   # format (png, jpg, jpeg, bmp, tga) and optional JPEG quality
./jp2convert png --allow-partial < damaged.jp2 > output.png   # decode truncated files
```
