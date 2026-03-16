/***************************************************************************
--   Mandelbrot Set for Commodore 64 - Hi-res Bitmap Mode (320*200)
--
--           Copyright (C) 2026 By Ulrik Hørlyk Hjort
--
-- Permission is hereby granted, free of charge, to any person obtaining
-- a copy of this software and associated documentation files (the
-- "Software"), to deal in the Software without restriction, including
-- without limitation the rights to use, copy, modify, merge, publish,
-- distribute, sublicense, and/or sell copies of the Software, and to
-- permit persons to whom the Software is furnished to do so, subject to
-- the following conditions:
--
-- The above copyright notice and this permission notice shall be
-- included in all copies or substantial portions of the Software.
--
-- THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
-- EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
-- MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
-- NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
-- LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
-- OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
-- WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
-- ***************************************************************************/

/*
 * VIC-II setup: bank 1 ($4000-$7FFF)
 *   Cell colour RAM  at $4400  (40*25 bytes, high nibble = fg, low nibble = bg)
 *   Bitmap           at $6000  (8000 bytes for 320*200 pixels)
 *
 * Build: cl65 -t c64 mandelbrot.c -o mandelbrot.prg
 */
#include <conio.h>
#include <string.h>

/* Bitmap and cell-colour RAM locations inside VIC bank 1 */
#define BITMAP    ((unsigned char *)0x6000)   /* 8000 bytes */
#define CELL_COLS ((unsigned char *)0x4400)   /* 1000 bytes */

/* Bitmap dimensions */
#define BMP_W  320
#define BMP_H  200

/* Fixed-point: 1.0 = FP_ONE = 2^FP_BITS */
#define FP_BITS  8
#define FP_ONE   256L

/* Iterations before declaring a point to be "inside" the set */
#define MAX_ITER  16

/*
 * C64 colour codes (0-15) cycled over escape bands.
 *  3=cyan  14=lt.blue  6=blue  4=purple  2=red   8=orange
 *  7=yellow  1=white  13=lt.green  5=green
 */
static const unsigned char BAND_COL[MAX_ITER] = {
     3, 14,  6,  4,   2,  8,  7,  1,
    13,  5,  3, 14,   6,  4,  2,  8
};

/* ------------------------------------------------------------------ */
/*  Return Mandelbrot iteration count for fixed-point point (cx, cy)   */
/* ------------------------------------------------------------------ */
static int mandel(long cx, long cy) {
    long zx = 0L, zy = 0L, zx2, zy2;
    int  iter;

    for (iter = 0; iter < MAX_ITER; ++iter) {
        zx2 = (zx * zx) >> FP_BITS;
        zy2 = (zy * zy) >> FP_BITS;
        if (zx2 + zy2 > 4L * FP_ONE) break;
        zy = ((zx * zy) >> (FP_BITS - 1)) + cy;   /* 2*zx*zy + cy */
        zx = zx2 - zy2 + cx;
    }
    return iter;
}

/* ------------------------------------------------------------------ */
/*  Set one pixel in the hires bitmap                                  */
/* ------------------------------------------------------------------ */
static void plot(unsigned int x, unsigned int y) {
    unsigned int off = ((unsigned int)(y >> 3) * 40u + (x >> 3)) * 8u
                       + (y & 7u);
    BITMAP[off] |= (unsigned char)(0x80u >> (x & 7u));
}

/* ================================================================== */
int main(void) {
    unsigned int  x, y;
    unsigned int  cell_x, cell_y, cell;
    long          cx, cy;
    int           iter;

    /* ---- Switch VIC-II to bank 1 ($4000-$7FFF) ---- */
    CIA2.ddra |= 0x03;                          /* bits 0-1 -> output      */
    CIA2.pra   = (CIA2.pra & 0xFC) | 0x02;     /* select VIC bank 1      */

    /*
     * $D018 (VIC.addr):
     *   bits 7-4 -> 0001 -> screen RAM at bank offset $0400 -> $4400
     *   bit  3   -> 1    -> bitmap    at bank offset $2000 -> $6000
     */
    VIC.addr = 0x18;

    VIC.ctrl1    |= 0x20;                       /* BMM = 1: bitmap mode   */
    VIC.ctrl2    &= (unsigned char)~0x10;       /* MCM = 0: hires         */
    VIC.bordercolor = 0;                        /* black border           */
    VIC.bgcolor0    = 0;                        /* black background       */

    /* Clear bitmap and cell-colour RAM */
    memset(BITMAP,    0x00, 8000u);
    memset(CELL_COLS, 0x00, 1000u);

    /* ---- Pass 1: assign a foreground colour to every 8*8 cell ----
     *
     * Use the cell's centre pixel to pick the escape band.
     * high nibble of CELL_COLS byte = foreground (set-bit) colour
     * low  nibble                   = background (clear-bit) colour = 0 (black)
     */
    for (cell_y = 0u; cell_y < 25u; ++cell_y) {
        for (cell_x = 0u; cell_x < 40u; ++cell_x) {
            x  = cell_x * 8u + 4u;
            y  = cell_y * 8u + 4u;
            cy = -320L + (640L * (long)y) / (BMP_H - 1);
            cx = -512L + (768L * (long)x) / (BMP_W - 1);

            iter = mandel(cx, cy);
            cell = cell_y * 40u + cell_x;

            /* Inside the set -> both nibbles black; escaped -> fg = band colour */
            CELL_COLS[cell] = (iter < MAX_ITER)
                              ? (unsigned char)(BAND_COL[iter] << 4)
                              : 0x00u;
        }
    }

    /* ---- Pass 2: plot every pixel ---- */
    for (y = 0u; y < BMP_H; ++y) {

        /* Flash border colour to show rendering progress (one colour per row) */
        VIC.bordercolor = (unsigned char)(y >> 3);

        cy = -320L + (640L * (long)y) / (BMP_H - 1);

        for (x = 0u; x < BMP_W; ++x) {
            cx = -512L + (768L * (long)x) / (BMP_W - 1);
            if (mandel(cx, cy) < MAX_ITER) plot(x, y);
        }
    }

    VIC.bordercolor = 0;    /* black border when done */

    /* Wait for a keypress before returning to BASIC */
    cgetc();

    /* ---- Restore text mode ---- */
    VIC.ctrl1 &= (unsigned char)~0x20;          /* clear BMM              */
    VIC.addr   = 0x15;                          /* default screen+chargen */
    CIA2.pra   = (CIA2.pra & 0xFC) | 0x03;     /* switch back to bank 0  */

    clrscr();
    return 0;
}
