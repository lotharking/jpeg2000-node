# JPEG2000 Node Wrapper

## Overview

**jp2-to-image** converts JPEG 2000 images (JP2 files and J2K codestreams) to PNG, JPEG, BMP or TGA from Node.js, so they can be shown or processed anywhere, even where JPEG 2000 is not supported.

The conversion is written in C on top of [OpenJPEG](https://github.com/uclouvain/openjpeg) and compiled to **WebAssembly**. The npm package therefore contains no native binaries: it installs and runs the same way on Linux (glibc or musl/Alpine), macOS (Intel or Apple Silicon) and Windows, with no compiler, system library, Java or install script.

This repository has two parts:

1. **core/** – the C converter (`core/src/jp2_convert.c`): decodes JPEG 2000 from memory with OpenJPEG and encodes the output with [stb_image_write](https://github.com/nothings/stb). It builds as a WebAssembly module (for the package) and as a native CLI (for development and testing).
2. **lib/** – the TypeScript package published to npm as `jp2-to-image`.

---

## Features

✅ Works right after `npm install` on any OS and CPU architecture supported by Node.js 18+
✅ JP2 and raw J2K input; PNG, JPEG (configurable quality), BMP and TGA output
✅ RGB, grayscale, alpha, 16-bit and chroma-subsampled (sYCC) images
✅ Runs in memory: no temporary files, safe for concurrent conversions and read-only filesystems
✅ Typed errors (`Jp2ConversionError` with a `code`) instead of crashes
✅ MIT licensed (OpenJPEG is BSD, stb is public domain)

---

## Usage

```sh
npm install jp2-to-image
```

```typescript
import { convertJpeg2000 } from 'jp2-to-image'

const { data, width, height } = await convertJpeg2000(jp2Buffer, { format: 'jpg', quality: 85 })
```

See [lib/README.md](lib/README.md) for the full API.

---

## Development

### Requirements

- Node.js 18+ with Corepack (`corepack enable`)
- To build the WebAssembly module: [Emscripten](https://emscripten.org) **or** Docker (the build script uses the `emscripten/emsdk` image automatically)
- Optional, for the native CLI: a C compiler and the OpenJPEG development package (`apt install libopenjp2-7-dev` / `brew install openjpeg`)

### Build and test

```sh
cd lib
yarn install
yarn build:wasm   # compiles core/ (OpenJPEG + converter) to lib/src/wasm/jp2.js
yarn test
yarn build        # TypeScript + WebAssembly module in lib/build
```

The C core can also be built and tested natively, optionally with sanitizers:

```sh
make -C core asan test
```

### Release

Releases are managed by release-please. When a release PR is merged, the `Build and Publish` workflow compiles the WebAssembly module, runs the tests and publishes the package to npm.

---

## License

This project is licensed under the **MIT License** (see [LICENSE](LICENSE)). It bundles **OpenJPEG** (BSD 2-clause) compiled to WebAssembly and **stb_image_write** (public domain / MIT); their notices ship with the package in `THIRD-PARTY-NOTICES`.
