## Overview

`jp2-to-image` converts JPEG 2000 images (JP2 files and J2K codestreams) to PNG, JPEG, BMP or TGA.

It uses OpenJPEG compiled to WebAssembly, so it works on Linux (including Alpine), macOS and Windows on any CPU architecture, with no native binaries, system libraries or install scripts. 🚀

## Installation

```sh
npm install jp2-to-image
# or
yarn add jp2-to-image
# or
pnpm add jp2-to-image
```

Requires Node.js 18 or newer.

## Usage

```typescript
import { readFile, writeFile } from 'fs/promises'
import { convertJpeg2000, Jp2ConversionError } from 'jp2-to-image'

const input = await readFile('photo.jp2')

try {
  const { data, width, height } = await convertJpeg2000(input, { format: 'jpg', quality: 85 })
  await writeFile('photo.jpg', data)
  console.log(`Converted ${width}x${height} image`)
} catch (error) {
  if (error instanceof Jp2ConversionError) console.error(error.code, error.message)
  else throw error
}
```

The previous class-based API keeps working:

```typescript
import { JPEG2000NodeConverter } from 'jp2-to-image'

const png = await new JPEG2000NodeConverter().convertImage(input) // PNG by default
const jpg = await new JPEG2000NodeConverter().convertImage(input, 'jpg', { quality: 90 })
```

### API

#### `convertJpeg2000(input, options?) => Promise<ConversionResult>`

- `input`: `Buffer`, `Uint8Array` or `ArrayBuffer` with a JP2 file or J2K codestream.
- `options.format`: `'png'` (default), `'jpg'`, `'jpeg'`, `'bmp'` or `'tga'`.
- `options.quality`: JPEG quality from 1 to 100 (default 90).
- `options.maxPixels`: reject images larger than this many pixels (width × height) before decoding, to bound memory with untrusted input. Default 134,217,728 (~134 MP), maximum 268,435,456.
- `options.allowPartial`: decode truncated or slightly damaged files (for example a missing end-of-codestream marker, common in the wild) instead of failing with `DECODE_FAILED`. Missing data is rendered empty. Default `false`.

Returns `{ data: Buffer, format, width, height, channels }`, where `channels` is 1 (gray), 2 (gray + alpha), 3 (RGB) or 4 (RGBA).

Grayscale images stay grayscale, alpha is kept in PNG, BMP and TGA, and flattened onto white for JPEG. Images with more than 8 bits per sample are scaled to 8 bits.

#### `isJpeg2000(input) => boolean`

Checks the JP2 / J2K signature without decoding.

#### `Jp2ConversionError`

Thrown for every failure, with a `code`: `INVALID_ARGUMENT`, `NOT_JPEG2000`, `DECODE_FAILED`, `UNSUPPORTED_IMAGE`, `OUT_OF_MEMORY`, `ENCODE_FAILED` or `RUNTIME_ERROR`.

### Notes

- The conversion runs synchronously on the calling thread once the module is loaded. For a 10-megapixel photo it takes about 0.35 s to JPEG, BMP or TGA and about 2.3 s to PNG (lossless compression is the slow part). For servers converting large images under load, call it from a [worker thread](https://nodejs.org/api/worker_threads.html).
- WebAssembly memory grows with the largest image converted and is kept for reuse (about 280 MB after a 10-megapixel photo); it is released once it exceeds 512 MB.
- ICC color profiles are ignored, so images in CIELab or with a custom profile come out with approximate colors. Premultiplied alpha is not un-multiplied.
