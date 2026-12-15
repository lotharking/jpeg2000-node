import type { Jp2Module } from './wasm/jp2'

/** Output formats supported by the converter. */
export type OutputFormat = 'png' | 'jpg' | 'jpeg' | 'bmp' | 'tga'

export const SUPPORTED_FORMATS: readonly OutputFormat[] = ['png', 'jpg', 'jpeg', 'bmp', 'tga']

export interface ConvertOptions {
  /** Output format. Defaults to `png`. */
  format?: OutputFormat
  /** JPEG quality between 1 and 100 (ignored for other formats). Defaults to 90. */
  quality?: number
  /**
   * Reject images with more pixels (width x height) than this before decoding, to bound memory use
   * with untrusted input. Defaults to 134,217,728 (~134 MP); the maximum is 268,435,456 (~268 MP).
   */
  maxPixels?: number
  /**
   * Decode truncated or slightly damaged files (for example a missing end-of-codestream marker)
   * instead of failing. Missing data is rendered as empty. Defaults to false.
   */
  allowPartial?: boolean
}

export interface ConversionResult {
  /** Encoded image. */
  data: Buffer
  format: OutputFormat
  width: number
  height: number
  /** Channels of the encoded image: 1 gray, 2 gray + alpha, 3 RGB, 4 RGBA. */
  channels: number
}

export type Jp2ErrorCode =
  | 'INVALID_ARGUMENT'
  | 'NOT_JPEG2000'
  | 'DECODE_FAILED'
  | 'UNSUPPORTED_IMAGE'
  | 'OUT_OF_MEMORY'
  | 'ENCODE_FAILED'
  | 'RUNTIME_ERROR'

export class Jp2ConversionError extends Error {
  public readonly code: Jp2ErrorCode

  public constructor(code: Jp2ErrorCode, message: string, options?: { cause?: unknown }) {
    super(message)
    this.name = 'Jp2ConversionError'
    this.code = code
    if (options?.cause !== undefined) Object.defineProperty(this, 'cause', { value: options.cause })
  }
}

// Must match jp2c_format and jp2c_status in core/src/jp2_convert.h
const FORMAT_IDS: Record<OutputFormat, number> = { png: 0, jpg: 1, jpeg: 1, bmp: 2, tga: 3 }
const STATUS_CODES: Record<number, Jp2ErrorCode> = {
  1: 'INVALID_ARGUMENT',
  2: 'NOT_JPEG2000',
  3: 'DECODE_FAILED',
  4: 'UNSUPPORTED_IMAGE',
  5: 'OUT_OF_MEMORY',
  6: 'ENCODE_FAILED',
}

const DEFAULT_MAX_PIXELS = 2 ** 27
const LIMIT_MAX_PIXELS = 2 ** 28
const FLAG_ALLOW_PARTIAL = 1

// WebAssembly memory can grow but never shrink; drop the instance after very large images.
const MAX_RETAINED_MEMORY = 512 * 1024 * 1024

let modulePromise: Promise<Jp2Module> | undefined

function loadModule(): Promise<Jp2Module> {
  if (!modulePromise) {
    modulePromise = Promise.resolve()
      .then(() => {
        // eslint-disable-next-line @typescript-eslint/no-require-imports
        const exported = require('./wasm/jp2.js')
        const factory: (overrides?: Record<string, unknown>) => Promise<Jp2Module> =
          exported.default ?? exported
        return factory()
      })
      .catch(error => {
        modulePromise = undefined
        throw new Jp2ConversionError(
          'RUNTIME_ERROR',
          `Could not load the JPEG 2000 WebAssembly module: ${error?.message ?? error}`,
          { cause: error },
        )
      })
  }
  return modulePromise
}

function toUint8Array(input: unknown): Uint8Array {
  if (input instanceof Uint8Array) return input
  if (input instanceof ArrayBuffer) return new Uint8Array(input)
  if (ArrayBuffer.isView(input)) return new Uint8Array(input.buffer, input.byteOffset, input.byteLength)
  throw new Jp2ConversionError('INVALID_ARGUMENT', 'Input must be a Buffer, Uint8Array or ArrayBuffer')
}

function normalizeFormat(format: unknown): OutputFormat {
  const normalized = typeof format === 'string' ? format.toLowerCase() : format
  if (typeof normalized !== 'string' || !Object.prototype.hasOwnProperty.call(FORMAT_IDS, normalized)) {
    throw new Jp2ConversionError(
      'INVALID_ARGUMENT',
      `Unsupported output format "${String(format)}". Supported formats: ${SUPPORTED_FORMATS.join(', ')}`,
    )
  }
  return normalized as OutputFormat
}

function normalizeQuality(quality: unknown): number {
  if (quality === undefined) return 0 // native default (90)
  if (typeof quality !== 'number' || !Number.isInteger(quality) || quality < 1 || quality > 100) {
    throw new Jp2ConversionError('INVALID_ARGUMENT', 'Quality must be an integer between 1 and 100')
  }
  return quality
}

function normalizeMaxPixels(maxPixels: unknown): number {
  if (maxPixels === undefined) return DEFAULT_MAX_PIXELS
  if (
    typeof maxPixels !== 'number' ||
    !Number.isInteger(maxPixels) ||
    maxPixels < 1 ||
    maxPixels > LIMIT_MAX_PIXELS
  ) {
    throw new Jp2ConversionError(
      'INVALID_ARGUMENT',
      `maxPixels must be an integer between 1 and ${LIMIT_MAX_PIXELS}`,
    )
  }
  return maxPixels
}

interface NativeOptions {
  format: OutputFormat
  quality: number
  maxPixels: number
  flags: number
}

function runConversion(
  wasm: Jp2Module,
  input: Uint8Array,
  { format, quality, maxPixels, flags }: NativeOptions,
) {
  let inputPtr = 0
  let resultPtr = 0
  try {
    inputPtr = wasm._malloc(input.length)
    if (!inputPtr) throw new Jp2ConversionError('OUT_OF_MEMORY', 'Not enough memory to load the input image')
    wasm.HEAPU8.set(input, inputPtr >>> 0)

    resultPtr = wasm._jp2c_convert(inputPtr, input.length, FORMAT_IDS[format], quality, maxPixels, flags)
    wasm._free(inputPtr)
    inputPtr = 0
    if (!resultPtr) throw new Jp2ConversionError('OUT_OF_MEMORY', 'Not enough memory to convert the image')

    const status = wasm._jp2c_result_status(resultPtr)
    if (status !== 0) {
      const message = wasm.UTF8ToString(wasm._jp2c_result_error(resultPtr))
      throw new Jp2ConversionError(
        STATUS_CODES[status] ?? 'RUNTIME_ERROR',
        message || `Conversion failed (${status})`,
      )
    }

    const dataPtr = wasm._jp2c_result_data(resultPtr) >>> 0
    const size = wasm._jp2c_result_size(resultPtr) >>> 0
    // HEAPU8 is read after the call because memory growth replaces the view.
    const data = Buffer.from(wasm.HEAPU8.subarray(dataPtr, dataPtr + size))
    return {
      data,
      format,
      width: wasm._jp2c_result_width(resultPtr),
      height: wasm._jp2c_result_height(resultPtr),
      channels: wasm._jp2c_result_channels(resultPtr),
    }
  } finally {
    if (inputPtr) wasm._free(inputPtr)
    if (resultPtr) wasm._jp2c_result_free(resultPtr)
  }
}

/**
 * Converts a JPEG 2000 image (JP2 file or J2K codestream) to PNG, JPEG, BMP or TGA.
 *
 * The decoder is OpenJPEG compiled to WebAssembly, so it works on any platform
 * supported by Node.js without native binaries, system libraries or install scripts.
 */
export async function convertJpeg2000(
  input: Buffer | Uint8Array | ArrayBuffer,
  options: ConvertOptions = {},
): Promise<ConversionResult> {
  const bytes = toUint8Array(input)
  const format = normalizeFormat(options.format ?? 'png')
  const quality = normalizeQuality(options.quality)
  const maxPixels = normalizeMaxPixels(options.maxPixels)
  const flags = options.allowPartial ? FLAG_ALLOW_PARTIAL : 0
  if (bytes.length === 0) throw new Jp2ConversionError('INVALID_ARGUMENT', 'Input is empty')

  const wasm = await loadModule()
  try {
    return runConversion(wasm, bytes, { format, quality, maxPixels, flags })
  } catch (error) {
    if (error instanceof Jp2ConversionError) throw error
    // A WebAssembly trap leaves the instance in an undefined state: start fresh next time.
    modulePromise = undefined
    throw new Jp2ConversionError(
      'RUNTIME_ERROR',
      `JPEG 2000 conversion crashed: ${error?.message ?? error}`,
      {
        cause: error,
      },
    )
  } finally {
    if (modulePromise && wasm.HEAPU8.length > MAX_RETAINED_MEMORY) modulePromise = undefined
  }
}

/** Returns true when the bytes start with a JP2 signature or a J2K codestream marker. */
export function isJpeg2000(input: Buffer | Uint8Array | ArrayBuffer): boolean {
  const bytes = toUint8Array(input)
  const jp2 = [0x00, 0x00, 0x00, 0x0c, 0x6a, 0x50, 0x20, 0x20, 0x0d, 0x0a, 0x87, 0x0a]
  const legacyJp2 = [0x0d, 0x0a, 0x87, 0x0a]
  const j2k = [0xff, 0x4f, 0xff, 0x51]
  const startsWith = (magic: number[]) =>
    bytes.length >= magic.length && magic.every((value, index) => bytes[index] === value)
  return startsWith(jp2) || startsWith(legacyJp2) || startsWith(j2k)
}

export class JPEG2000NodeConverter {
  /**
   * Converts a JPEG 2000 image to the requested format.
   * @param inputBuffer The JPEG 2000 image (JP2 or J2K)
   * @param format Target format: png (default), jpg, jpeg, bmp or tga
   * @param options Extra options such as JPEG quality
   * @returns The converted image
   */
  public async convertImage(
    inputBuffer: Buffer | Uint8Array | ArrayBuffer,
    // `string` is accepted for compatibility with previous versions; it is validated at runtime.
    format: OutputFormat | (string & {}) = 'png',
    options: Omit<ConvertOptions, 'format'> = {},
  ): Promise<Buffer> {
    const result = await convertJpeg2000(inputBuffer, { ...options, format: format as OutputFormat })
    return result.data
  }
}
