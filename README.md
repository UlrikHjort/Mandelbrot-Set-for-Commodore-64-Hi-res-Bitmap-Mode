# Mandelbrot Set for Commodore 64

A **[Mandelbrot set](https://en.wikipedia.org/wiki/Mandelbrot_set)** renderer for the C64, written in C and compiled with [cc65](https://cc65.github.io/).  
Renders in **hi-res bitmap mode** at the full 320*200 pixel resolution using fixed-point arithmetic.



![Mandelbrot](mandelbrot.png)

## How it works

- **Fixed-point math** with 8 fractional bits (scale = 256)
- 
- **VIC-II bank 1** (0x4000-0x7FFF): bitmap at 0x6000, cell colour RAM at 0x4400.
- 
- **Two-pass rendering:**
  1. Evaluate the centre of each 8*8 cell -> set the cell's foreground colour by escape band.
  2. Evaluate every pixel -> set bits in the bitmap for escaped points.
- The border colour cycles during rendering to show progress.
- Press any key to return to BASIC when done.

## Build

Requires [cc65](https://cc65.github.io/) and [VICE](https://vice-emu.sourceforge.io/) (`c1541`).

```bash
make
```

This produces `mandelbrot.prg` (load and run on a real C64 or emulator) and `mandelbrot_disk.d64` (a D64 disk image).

## Running

### In VICE or another emulator

Attach `mandelbrot_disk.d64` as drive 8 and type:

```
LOAD"MANDELBROT",8,1
RUN
```

### On real hardware

Transfer `mandelbrot_disk.d64` to a real disk or use an SD-card device (e.g. SD2IEC, 1541 Ultimate).

## Performance

Rendering takes about 1.5 hours. 

## Parameters

| Symbol | Value | Description |
|--------|-------|-------------|
| `BMP_W` / `BMP_H` | 320 / 200 | Bitmap resolution |
| `MAX_ITER` | 16 | Maximum iterations before a point is declared inside the set |
| `FP_BITS` | 8 | Fractional bits in fixed-point representation |
| Real axis | -2.0 ... 1.0 | Horizontal extent of the complex plane |
| Imaginary axis | -1.25 ... 1.25 | Vertical extent of the complex plane |
