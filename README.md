# jpeg2000-node

[![npm version](https://img.shields.io/npm/v/jp2-to-image.svg)](https://www.npmjs.com/package/jp2-to-image)
[![CI](https://github.com/lotharking/jpeg2000-node/actions/workflows/continuous-integration.yml/badge.svg)](https://github.com/lotharking/jpeg2000-node/actions/workflows/continuous-integration.yml)
[![license](https://img.shields.io/npm/l/jp2-to-image.svg)](LICENSE)

Source of [`jp2-to-image`](https://www.npmjs.com/package/jp2-to-image), a Node.js library that converts JPEG 2000 images (JP2 files and J2K codestreams) to PNG, JPEG, BMP or TGA.

The conversion is written in C on top of [OpenJPEG](https://github.com/uclouvain/openjpeg) and compiled to WebAssembly. The published package therefore contains no native binaries and has no runtime dependencies: it installs and runs the same way on Linux (glibc and musl/Alpine), macOS and Windows, on any CPU architecture supported by Node.js 18 or newer.

## Usage

```sh
npm install jp2-to-image
```

```typescript
import { convertJpeg2000 } from "jp2-to-image";

const { data, width, height } = await convertJpeg2000(jp2Buffer, {
  format: "jpg",
  quality: 85,
});
```

The full API, the supported image types and the limitations are documented in [lib/README.md](lib/README.md).

## Repository layout

| Path                   | Contents                                                                                                                                                                              |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [`core/`](core/)       | The C converter. It decodes JPEG 2000 from memory with OpenJPEG and encodes the output with [stb_image_write](https://github.com/nothings/stb). See [core/Readme.md](core/Readme.md). |
| [`lib/`](lib/)         | The TypeScript package published to npm as `jp2-to-image`. It loads the WebAssembly module and exposes the public API.                                                                |
| [`.github/`](.github/) | Continuous integration, security scanning and release workflows.                                                                                                                      |

### How the pieces fit together

1. `core/scripts/build-wasm.sh` downloads OpenJPEG 2.5.3, verifies its checksum and compiles it together with `core/src/jp2_convert.c` using Emscripten.
2. The result is a single JavaScript file with the WebAssembly embedded, written to `lib/src/wasm/jp2.js`. It is a build artifact and is not committed.
3. `lib/` wraps that module in a typed API, and `yarn build` copies it next to the compiled TypeScript in `lib/build`.

## Development

### Requirements

- Node.js 18 or newer, with Corepack enabled (`corepack enable`).
- [Emscripten](https://emscripten.org) or Docker, to build the WebAssembly module. Without Emscripten in the `PATH`, the build script runs inside the `emscripten/emsdk` Docker image.
- Optional, for the native command line tool: a C compiler, `pkg-config` and the OpenJPEG development package (`apt install libopenjp2-7-dev` or `brew install openjpeg`).

### Build and test

```sh
cd lib
yarn install
yarn build:wasm   # compiles core/ to lib/src/wasm/jp2.js
yarn test         # unit tests
yarn validate     # lint, type checks and formatting
yarn build        # TypeScript and WebAssembly module in lib/build
```

The C core can also be built and tested natively, with AddressSanitizer and UndefinedBehaviorSanitizer:

```sh
make -C core asan test
```

### Continuous integration

Every pull request runs:

- the native C tests under AddressSanitizer and UndefinedBehaviorSanitizer;
- the WebAssembly build;
- the unit tests on Linux, macOS and Windows, on Node.js 18, 20 and 22 for Linux;
- a smoke test that installs the packed tarball in an empty project and converts an image;
- CodeQL, Grype and Gitleaks scans.

### Releases

Releases are managed by [release-please](https://github.com/googleapis/release-please) from [Conventional Commits](https://www.conventionalcommits.org). It keeps a release pull request up to date with the next version and the changelog. Merging that pull request triggers the `Build and Publish` workflow, which builds the WebAssembly module, runs the tests and publishes the package to npm.

## License

[MIT](LICENSE). The package bundles OpenJPEG (BSD 2-Clause) and stb_image_write (public domain / MIT), compiled to WebAssembly; their notices ship with the package in `THIRD-PARTY-NOTICES`.
