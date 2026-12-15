# jp2-to-image

[![npm version](https://img.shields.io/npm/v/jp2-to-image.svg)](https://www.npmjs.com/package/jp2-to-image)
[![CI](https://github.com/lotharking/jpeg2000-node/actions/workflows/continuous-integration.yml/badge.svg)](https://github.com/lotharking/jpeg2000-node/actions/workflows/continuous-integration.yml)
[![license](https://img.shields.io/npm/l/jp2-to-image.svg)](LICENSE)

Convert JPEG 2000 images (JP2 files and J2K codestreams) to PNG, JPEG, BMP or TGA in Node.js.

The decoder is [OpenJPEG](https://github.com/uclouvain/openjpeg) compiled to WebAssembly and embedded in the package. There are no native binaries, system libraries, install scripts or runtime dependencies, so the same package works on Linux (glibc and musl/Alpine), macOS and Windows on any CPU architecture.

## Contents

- [Features](#features)
- [Installation](#installation)
- [Quick start](#quick-start)
- [API](#api)
- [Supported images](#supported-images)
- [Error handling](#error-handling)
- [Performance and memory](#performance-and-memory)
- [Untrusted input](#untrusted-input)
- [Limitations](#limitations)
- [Migrating from 0.0.x](#migrating-from-00x)
- [License](#license)

## Features

- Reads JP2 files and raw J2K codestreams; writes PNG, JPEG, BMP and TGA.
- Handles RGB, grayscale, alpha, sYCC with chroma subsampling, and samples of up to 31 bits (scaled to 8 bits).
- Works entirely in memory: no temporary files and no child processes, so it runs on read-only filesystems and in containers.
- Reports failures as a typed `Jp2ConversionError` with a stable `code`.
- Limits the accepted image size before decoding, to bound memory use with untrusted input.
- Can decode truncated files, such as those missing the end-of-codestream marker.
- Ships with TypeScript declarations.

## Installation

```sh
npm install jp2-to-image
# or
yarn add jp2-to-image
# or
pnpm add jp2-to-image
```

Requires Node.js 18 or newer. The package targets Node.js only; it does not run in browsers.

## Quick start

```typescript
import { readFile, writeFile } from 'node:fs/promises'
import { convertJpeg2000 } from 'jp2-to-image'

const input = await readFile('photo.jp2')
const { data, width, height } = await convertJpeg2000(input, { format: 'jpg', quality: 85 })

await writeFile('photo.jpg', data)
console.log(`Converted a ${width}x${height} image`)
```

The package is published as CommonJS and can be loaded with `require` or `import`.

## API

### `convertJpeg2000(input, options?)`

Converts a JPEG 2000 image and resolves with a [`ConversionResult`](#conversionresult). It rejects with a [`Jp2ConversionError`](#error-handling) on any failure.

`input` is a `Buffer`, `Uint8Array` or `ArrayBuffer` holding a JP2 file or a J2K codestream.

| Option         | Type      | Default     | Description                                                                                                                                                  |
| -------------- | --------- | ----------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `format`       | `string`  | `'png'`     | Output format: `'png'`, `'jpg'`, `'jpeg'`, `'bmp'` or `'tga'`. Case-insensitive.                                                                             |
| `quality`      | `number`  | `90`        | JPEG quality, an integer from 1 to 100. Ignored for other formats.                                                                                           |
| `maxPixels`    | `number`  | `134217728` | Largest accepted image, in pixels (width × height). Larger images are rejected before decoding. The highest value allowed is `268435456`.                    |
| `allowPartial` | `boolean` | `false`     | Decode truncated or slightly damaged files instead of failing with `DECODE_FAILED`. Areas with missing data are left empty. See [Limitations](#limitations). |

#### `ConversionResult`

| Property   | Type     | Description                                                           |
| ---------- | -------- | --------------------------------------------------------------------- |
| `data`     | `Buffer` | The encoded image.                                                    |
| `format`   | `string` | The output format, as requested.                                      |
| `width`    | `number` | Image width in pixels.                                                |
| `height`   | `number` | Image height in pixels.                                               |
| `channels` | `number` | Channels of the encoded image: 1 gray, 2 gray + alpha, 3 RGB, 4 RGBA. |

### `isJpeg2000(input)`

Returns `true` when the bytes start with a JP2 signature or a J2K codestream marker. It checks the first bytes only and does not decode the image, so it is a cheap way to route files before converting them.

```typescript
import { isJpeg2000 } from 'jp2-to-image'

if (isJpeg2000(buffer)) {
  // convert it
}
```

### `SUPPORTED_FORMATS`

A read-only array with the accepted output formats: `['png', 'jpg', 'jpeg', 'bmp', 'tga']`.

### `JPEG2000NodeConverter`

The class-based API of earlier versions. It is kept for compatibility and calls `convertJpeg2000` internally.

```typescript
import { JPEG2000NodeConverter } from 'jp2-to-image'

const converter = new JPEG2000NodeConverter()
const png = await converter.convertImage(input) // PNG by default
const jpg = await converter.convertImage(input, 'jpg', { quality: 90 })
```

`convertImage(input, format?, options?)` resolves with the encoded image as a `Buffer`. `options` accepts `quality`, `maxPixels` and `allowPartial`.

### Types

The package exports the TypeScript types `OutputFormat`, `ConvertOptions`, `ConversionResult` and `Jp2ErrorCode`.

## Supported images

### Input

| Feature       | Support                                                                                       |
| ------------- | --------------------------------------------------------------------------------------------- |
| Containers    | JP2 files and raw J2K codestreams, detected from the file signature.                          |
| Compression   | Lossless and lossy.                                                                           |
| Color         | Grayscale, RGB and sYCC (YCbCr), including chroma-subsampled components such as 4:2:0.        |
| Alpha         | Grayscale + alpha and RGB + alpha.                                                            |
| Bit depth     | 1 to 31 bits per sample, signed or unsigned. Samples deeper than 8 bits are scaled to 8 bits. |
| CMYK          | Converted to RGB with a simple formula. This path is not covered by the test suite.           |
| Not supported | The e-YCC color space. ICC color profiles are ignored (see [Limitations](#limitations)).      |

### Output

| Format | Notes                                                                                        |
| ------ | -------------------------------------------------------------------------------------------- |
| PNG    | 8 bits per channel. Grayscale stays grayscale and alpha is preserved.                        |
| JPEG   | Quality set by `quality`. JPEG has no alpha, so transparent images are flattened onto white. |
| BMP    | Alpha is preserved. Grayscale images with alpha are written as RGBA.                         |
| TGA    | Grayscale stays grayscale and alpha is preserved.                                            |

JPEG and TGA store each dimension in 16 bits, so images larger than 65,535 pixels on either side are rejected for those formats.

## Error handling

Every failure rejects with a `Jp2ConversionError`. Its `code` is stable and meant for program logic; its `message` is meant for logs and includes the decoder's own message when there is one.

```typescript
import { convertJpeg2000, Jp2ConversionError } from 'jp2-to-image'

try {
  await convertJpeg2000(input)
} catch (error) {
  if (error instanceof Jp2ConversionError && error.code === 'NOT_JPEG2000') {
    // not a JPEG 2000 image: handle it some other way
  } else {
    throw error
  }
}
```

| Code                | Meaning                                                                                                                                                     |
| ------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `INVALID_ARGUMENT`  | The input is empty or is not a `Buffer`, `Uint8Array` or `ArrayBuffer`; or `format`, `quality` or `maxPixels` is not valid.                                 |
| `NOT_JPEG2000`      | The input does not start with a JP2 signature or a J2K codestream marker.                                                                                   |
| `DECODE_FAILED`     | The image is truncated or corrupted and could not be decoded.                                                                                               |
| `UNSUPPORTED_IMAGE` | The image is valid but cannot be converted: it exceeds `maxPixels`, is too large for the output format, or uses an unsupported color space or bit depth.    |
| `OUT_OF_MEMORY`     | There was not enough memory to decode or encode the image.                                                                                                  |
| `ENCODE_FAILED`     | The output image could not be encoded.                                                                                                                      |
| `RUNTIME_ERROR`     | The WebAssembly module failed to load or stopped unexpectedly. The original error is available as `cause`, and the module is loaded again on the next call. |

## Performance and memory

The WebAssembly module is loaded on the first call and reused afterwards.

Conversion runs synchronously on the calling thread. Although `convertJpeg2000` returns a promise, the event loop is blocked while an image is being converted, and concurrent calls are processed one after another.

As a reference, a 2717 × 3701 (10-megapixel) RGB photo converts in about 0.4 s to JPEG, BMP or TGA and in about 2.3 s to PNG on an Apple M3 Pro laptop. PNG is slower because of its lossless compression. Small images convert in a few milliseconds. Times vary with the hardware and the image.

WebAssembly memory grows to fit the largest image converted and cannot shrink, so the module keeps it for reuse. Converting that 10-megapixel photo leaves a few hundred megabytes allocated. To keep long-running processes from holding it indefinitely, the module is discarded and loaded again once its memory exceeds 512 MB.

### Converting in a worker thread

Servers that convert large images under load should move the work to a [worker thread](https://nodejs.org/api/worker_threads.html) so that the event loop stays responsive.

```javascript
// worker.js
const { parentPort } = require('node:worker_threads')
const { convertJpeg2000 } = require('jp2-to-image')

parentPort.on('message', async ({ id, input, options }) => {
  try {
    const result = await convertJpeg2000(input, options)
    parentPort.postMessage({ id, result })
  } catch (error) {
    parentPort.postMessage({ id, error: { code: error.code, message: error.message } })
  }
})
```

The result crosses the thread boundary as a structured clone, so `result.data` arrives as a `Uint8Array`. Wrap it with `Buffer.from(result.data)` if a `Buffer` is needed.

## Untrusted input

The decoder runs inside the WebAssembly sandbox, so a malformed image cannot read or write the memory of the Node.js process. In the worst case the conversion fails with a `Jp2ConversionError`.

When converting images from untrusted sources:

- Set `maxPixels` to the largest image the application needs. The image size is read from the header and checked before any pixel is decoded. The default of about 134 megapixels suits trusted input and can require more than 1 GB of memory.
- Convert in a worker thread, so that a slow conversion cannot stall the rest of the application.
- Keep `allowPartial` disabled unless damaged files have to be accepted.

## Limitations

- ICC color profiles are ignored. Images in CIELab or with a custom profile are converted with approximate colors.
- Output is always 8 bits per channel. Deeper images lose precision.
- Premultiplied alpha is not un-multiplied.
- Metadata such as EXIF, XMP and resolution is not copied to the output.
- With `allowPartial`, the result of a damaged file may be incomplete, and no warning is reported.
- Only decoding is supported. The package does not write JPEG 2000.

## Migrating from 0.0.x

Version 0.1.0 replaced the per-platform executables with WebAssembly. Existing code that uses `JPEG2000NodeConverter` keeps working. The differences are:

- Conversion runs in the calling process instead of a child process. See [Performance and memory](#performance-and-memory).
- Errors are `Jp2ConversionError` instances with a `code`, and they are no longer logged to the console by the library.
- Output formats other than PNG, JPEG, BMP and TGA are rejected with `INVALID_ARGUMENT`.
- The package no longer needs executable permissions, a writable install directory or a supported platform list.

## License

[MIT](LICENSE). The package bundles OpenJPEG (BSD 2-Clause) and stb_image_write (public domain / MIT); their notices are included in `THIRD-PARTY-NOTICES`.
