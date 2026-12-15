import * as fs from 'fs'
import * as path from 'path'

import {
  convertJpeg2000,
  isJpeg2000,
  Jp2ConversionError,
  JPEG2000NodeConverter,
  SUPPORTED_FORMATS,
} from '../src'

const fixture = (name: string) => fs.readFileSync(path.join(__dirname, 'fixtures', name))
const sample = fs.readFileSync(path.join(__dirname, '..', 'assets', 'test.jp2'))

// Pixel formulas used to generate the fixtures (see tests/fixtures/README.md)
const W = 64
const H = 48
const rgb = (x: number, y: number) => [(x * 4) & 255, (y * 5) & 255, ((x + y) * 2) & 255]
const gray = (x: number, y: number) => (x * 3 + y * 2) & 255
const alpha = (x: number) => (x * 4 + 3) & 255
const gray16 = (x: number, y: number) => Math.round((((x * 1000 + y * 37) % 65536) * 255) / 65535)

interface Pixel {
  r: number
  g: number
  b: number
  a: number
}

/** Minimal reader for the uncompressed 24/32-bit bottom-up BMPs written by the converter. */
function readBmp(data: Buffer) {
  expect(data.toString('ascii', 0, 2)).toBe('BM')
  const offset = data.readUInt32LE(10)
  const width = data.readInt32LE(18)
  const height = Math.abs(data.readInt32LE(22))
  const bottomUp = data.readInt32LE(22) > 0
  const bytesPerPixel = data.readUInt16LE(28) / 8
  const stride = Math.ceil((width * bytesPerPixel) / 4) * 4
  const pixel = (x: number, y: number): Pixel => {
    const row = bottomUp ? height - 1 - y : y
    const i = offset + row * stride + x * bytesPerPixel
    return { r: data[i + 2], g: data[i + 1], b: data[i], a: bytesPerPixel === 4 ? data[i + 3] : 255 }
  }
  return { width, height, bytesPerPixel, pixel }
}

function readPngHeader(data: Buffer) {
  expect(data.subarray(0, 8).toString('hex')).toBe('89504e470d0a1a0a')
  return { width: data.readUInt32BE(16), height: data.readUInt32BE(20), colorType: data[25] }
}

function expectPixels(bmp: ReturnType<typeof readBmp>, expected: (x: number, y: number) => Pixel) {
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const actual = bmp.pixel(x, y)
      const wanted = expected(x, y)
      if (actual.r !== wanted.r || actual.g !== wanted.g || actual.b !== wanted.b || actual.a !== wanted.a) {
        throw new Error(`Pixel (${x}, ${y}) is ${JSON.stringify(actual)}, expected ${JSON.stringify(wanted)}`)
      }
    }
  }
}

async function expectError(promise: Promise<unknown>, code: string) {
  await expect(promise).rejects.toBeInstanceOf(Jp2ConversionError)
  await expect(promise).rejects.toMatchObject({ code })
}

describe('convertJpeg2000', () => {
  it('converts a real JP2 photo to every supported format', async () => {
    const signatures: Record<string, string> = {
      png: '89504e47',
      jpg: 'ffd8ff',
      jpeg: 'ffd8ff',
      bmp: '424d',
    }
    for (const format of SUPPORTED_FORMATS) {
      const result = await convertJpeg2000(sample, { format })
      expect(result).toMatchObject({ format, width: 2717, height: 3701, channels: 3 })
      if (signatures[format]) {
        expect(result.data.subarray(0, signatures[format].length / 2).toString('hex')).toBe(
          signatures[format],
        )
      }
    }
  }, 60000)

  it('decodes a lossless RGB JP2 pixel for pixel', async () => {
    const result = await convertJpeg2000(fixture('rgb.jp2'), { format: 'bmp' })
    const bmp = readBmp(result.data)
    expect(bmp).toMatchObject({ width: W, height: H, bytesPerPixel: 3 })
    expectPixels(bmp, (x, y) => {
      const [r, g, b] = rgb(x, y)
      return { r, g, b, a: 255 }
    })
  })

  it('decodes raw J2K codestreams', async () => {
    const fromJ2k = await convertJpeg2000(fixture('rgb.j2k'), { format: 'bmp' })
    const fromJp2 = await convertJpeg2000(fixture('rgb.jp2'), { format: 'bmp' })
    expect(fromJ2k.data.equals(fromJp2.data)).toBe(true)
  })

  it('keeps grayscale images as grayscale', async () => {
    const png = await convertJpeg2000(fixture('gray.jp2'), { format: 'png' })
    expect(png.channels).toBe(1)
    expect(readPngHeader(png.data)).toEqual({ width: W, height: H, colorType: 0 })

    const bmp = readBmp((await convertJpeg2000(fixture('gray.jp2'), { format: 'bmp' })).data)
    expectPixels(bmp, (x, y) => ({ r: gray(x, y), g: gray(x, y), b: gray(x, y), a: 255 }))
  })

  it('scales 16-bit images down to 8 bits', async () => {
    const bmp = readBmp((await convertJpeg2000(fixture('gray16.jp2'), { format: 'bmp' })).data)
    expectPixels(bmp, (x, y) => ({ r: gray16(x, y), g: gray16(x, y), b: gray16(x, y), a: 255 }))
  })

  it('preserves the alpha channel where the format supports it', async () => {
    const png = await convertJpeg2000(fixture('rgba.jp2'), { format: 'png' })
    expect(png.channels).toBe(4)
    expect(readPngHeader(png.data).colorType).toBe(6)

    const bmp = readBmp((await convertJpeg2000(fixture('rgba.jp2'), { format: 'bmp' })).data)
    expect(bmp.bytesPerPixel).toBe(4)
    expectPixels(bmp, (x, y) => {
      const [r, g, b] = rgb(x, y)
      return { r, g, b, a: alpha(x) }
    })

    const jpg = await convertJpeg2000(fixture('rgba.jp2'), { format: 'jpg' })
    expect(jpg.channels).toBe(3) // flattened onto white
  })

  it('converts chroma-subsampled YCbCr (4:2:0) images to RGB', async () => {
    const result = await convertJpeg2000(fixture('ycc420.jp2'), { format: 'bmp' })
    expect(result).toMatchObject({ width: W, height: H, channels: 3 })
    const bmp = readBmp(result.data)
    let totalError = 0
    for (let y = 0; y < H; y++) {
      for (let x = 0; x < W; x++) {
        const actual = bmp.pixel(x, y)
        const [r, g, b] = rgb(x, y)
        totalError += Math.abs(actual.r - r) + Math.abs(actual.g - g) + Math.abs(actual.b - b)
      }
    }
    // Chroma subsampling is lossy by design: only check the colors are close on average.
    expect(totalError / (W * H * 3)).toBeLessThan(3)
  })

  it('decodes files without an end-of-codestream marker when allowPartial is set', async () => {
    for (const name of ['rgb.jp2', 'rgb.j2k']) {
      const complete = fixture(name)
      const truncated = complete.subarray(0, complete.length - 2) // drops the EOC marker
      await expectError(convertJpeg2000(truncated, { format: 'bmp' }), 'DECODE_FAILED')
      const partial = await convertJpeg2000(truncated, { format: 'bmp', allowPartial: true })
      const full = await convertJpeg2000(complete, { format: 'bmp' })
      expect(partial.data.equals(full.data)).toBe(true)
    }
    const sampleWithoutEoc = sample.subarray(0, sample.length - 2)
    await expect(
      convertJpeg2000(sampleWithoutEoc, { format: 'jpg', allowPartial: true }),
    ).resolves.toMatchObject({
      width: 2717,
      height: 3701,
    })
  }, 30000)

  it('writes TGA images', async () => {
    const result = await convertJpeg2000(fixture('rgb.jp2'), { format: 'tga' })
    expect(result.data.readUInt16LE(12)).toBe(W)
    expect(result.data.readUInt16LE(14)).toBe(H)
  })

  it('applies the JPEG quality option', async () => {
    const low = await convertJpeg2000(sample, { format: 'jpg', quality: 10 })
    const high = await convertJpeg2000(sample, { format: 'jpg', quality: 95 })
    expect(low.data.length).toBeLessThan(high.data.length)
  }, 30000)

  it('accepts Buffer, Uint8Array and ArrayBuffer inputs', async () => {
    const buffer = fixture('rgb.jp2')
    const copy = new Uint8Array(buffer)
    const expected = (await convertJpeg2000(buffer)).data
    expect((await convertJpeg2000(copy)).data.equals(expected)).toBe(true)
    expect((await convertJpeg2000(copy.buffer)).data.equals(expected)).toBe(true)
  })

  it('handles concurrent conversions without mixing results', async () => {
    const inputs = ['rgb.jp2', 'gray.jp2', 'rgba.jp2', 'gray16.jp2', 'rgb.j2k', 'rgb-lossy.jp2']
    const expected = await Promise.all(inputs.map(name => convertJpeg2000(fixture(name))))
    const results = await Promise.all(
      Array.from({ length: 24 }, (_, i) => convertJpeg2000(fixture(inputs[i % inputs.length]))),
    )
    results.forEach((result, i) => expect(result.data.equals(expected[i % inputs.length].data)).toBe(true))
  })

  describe('errors', () => {
    it('rejects empty input', async () => {
      await expectError(convertJpeg2000(Buffer.alloc(0)), 'INVALID_ARGUMENT')
    })

    it('rejects inputs that are not JPEG 2000', async () => {
      await expectError(convertJpeg2000(Buffer.from('definitely not an image')), 'NOT_JPEG2000')
    })

    it('rejects truncated and corrupted images', async () => {
      await expectError(convertJpeg2000(sample.subarray(0, 2000)), 'DECODE_FAILED')
      const corrupted = Buffer.from(fixture('rgb.jp2'))
      corrupted.fill(0x42, 40, 120)
      await expectError(convertJpeg2000(corrupted), 'DECODE_FAILED')
    })

    it('rejects unknown formats and invalid quality', async () => {
      await expectError(convertJpeg2000(sample, { format: 'gif' as never }), 'INVALID_ARGUMENT')
      for (const quality of [0, 101, 1.5]) {
        await expectError(convertJpeg2000(sample, { format: 'jpg', quality }), 'INVALID_ARGUMENT')
      }
    })

    it('rejects format names inherited from Object.prototype', async () => {
      for (const format of ['constructor', '__proto__', 'toString']) {
        await expectError(
          convertJpeg2000(fixture('rgb.jp2'), { format: format as never }),
          'INVALID_ARGUMENT',
        )
      }
    })

    it('enforces the maxPixels limit before decoding', async () => {
      await expectError(convertJpeg2000(fixture('rgb.jp2'), { maxPixels: W * H - 1 }), 'UNSUPPORTED_IMAGE')
      await expect(convertJpeg2000(fixture('rgb.jp2'), { maxPixels: W * H })).resolves.toMatchObject({
        width: W,
      })
      for (const maxPixels of [0, -1, 1.5, 2 ** 28 + 1]) {
        await expectError(convertJpeg2000(fixture('rgb.jp2'), { maxPixels }), 'INVALID_ARGUMENT')
      }
    })

    it('rejects unsupported input types', async () => {
      await expectError(convertJpeg2000('image.jp2' as never), 'INVALID_ARGUMENT')
    })

    it('keeps working after a failed conversion', async () => {
      await expect(convertJpeg2000(Buffer.from('garbage'))).rejects.toThrow()
      await expect(convertJpeg2000(fixture('rgb.jp2'))).resolves.toMatchObject({ width: W, height: H })
    })
  })
})

describe('isJpeg2000', () => {
  it('detects JP2 files and J2K codestreams', () => {
    expect(isJpeg2000(sample)).toBe(true)
    expect(isJpeg2000(fixture('rgb.j2k'))).toBe(true)
    expect(isJpeg2000(Buffer.from([0xff, 0xd8, 0xff, 0xe0]))).toBe(false)
    expect(isJpeg2000(Buffer.alloc(0))).toBe(false)
  })
})

describe('JPEG2000NodeConverter (legacy API)', () => {
  it('accepts the format as a plain string, as previous versions did', async () => {
    const format: string = 'JPG'
    const jpg = await new JPEG2000NodeConverter().convertImage(fixture('rgb.jp2'), format)
    expect(jpg.subarray(0, 3).toString('hex')).toBe('ffd8ff')
  })

  it('returns a buffer in the requested format, PNG by default', async () => {
    const converter = new JPEG2000NodeConverter()
    const jpg = await converter.convertImage(fixture('rgb.jp2'), 'jpg', { quality: 80 })
    expect(jpg.subarray(0, 3).toString('hex')).toBe('ffd8ff')
    const png = await converter.convertImage(fixture('rgb.jp2'))
    expect(readPngHeader(png)).toMatchObject({ width: W, height: H })
  })
})
