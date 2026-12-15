# Test fixtures

Small synthetic 64x48 images encoded with OpenJPEG 2.5.3 `opj_compress` (lossless unless noted).
The tests recompute the expected pixels with the same formulas, so keep them in sync.

| File            | Source                                                                | Pixel formula                                                       |
| --------------- | --------------------------------------------------------------------- | ------------------------------------------------------------------- |
| `rgb.jp2`       | PPM, 8-bit RGB                                                        | `r = 4x`, `g = 5y`, `b = 2(x + y)` (all `& 255`)                    |
| `rgb.j2k`       | same as `rgb.jp2`, raw J2K                                            |                                                                     |
| `rgb-lossy.jp2` | same as `rgb.jp2`, `-r 40`                                            | approximate                                                         |
| `gray.jp2`      | PGM, 8-bit gray                                                       | `(3x + 2y) & 255`                                                   |
| `gray16.jp2`    | PGM, 16-bit gray                                                      | `(1000x + 37y) % 65536`, scaled to 8 bits by `round(v * 255/65535)` |
| `rgba.jp2`      | PAM `RGB_ALPHA`                                                       | RGB as `rgb.jp2`, `alpha = (4x + 3) & 255`                          |
| `ycc420.jp2`    | raw YCbCr, Cb/Cr subsampled 2x2 (`-F 64,48,3,8,u@1x1:2x2:2x2 -mct 0`) | RGB as `rgb.jp2` converted to BT.601 YCbCr (approximate)            |
