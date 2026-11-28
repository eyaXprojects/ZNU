/*
 * Early framebuffer text console: 8x8 glyphs drawn with doubled rows (8x16 cells).
 * Scrolling reads back from video memory, which is slow on real hardware;
 * acceptable for boot logs and replaced by a shadow buffer once a heap exists.
 */
#include <stddef.h>
#include <stdint.h>
#include <znu/fbcon.h>
#include <znu/string.h>
#include "font8x8.h"

#define CELL_W 8
#define CELL_H 16

static struct {
    uint8_t *base;
    uint64_t width, height, pitch;
    uint32_t fg, bg;
    uint32_t cols, rows;
    uint32_t cx, cy;
    bool     ready;
} con;

static uint32_t pack_rgb(const struct boot_framebuffer *fb,
                         uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << fb->red_shift) |
           ((uint32_t)g << fb->green_shift) |
           ((uint32_t)b << fb->blue_shift);
}

static void fill_rows(uint64_t y0, uint64_t count, uint32_t color)
{
    for (uint64_t y = y0; y < y0 + count; y++) {
        uint32_t *px = (uint32_t *)(con.base + y * con.pitch);
        for (uint64_t x = 0; x < con.width; x++)
            px[x] = color;
    }
}

static void draw_glyph(uint32_t col, uint32_t row, char ch)
{
    const uint8_t *glyph = font8x8_glyph(ch);
    uint8_t *line = con.base + (uint64_t)row * CELL_H * con.pitch
                             + (uint64_t)col * CELL_W * 4;

    for (unsigned y = 0; y < CELL_H; y++) {
        uint32_t *px = (uint32_t *)line;
        uint8_t bits = glyph[y / 2];
        for (unsigned x = 0; x < CELL_W; x++)
            px[x] = (bits & (1u << x)) ? con.fg : con.bg;   /* LSB = leftmost */
        line += con.pitch;
    }
}

static void newline(void)
{
    con.cx = 0;
    if (con.cy + 1 < con.rows) {
        con.cy++;
        return;
    }
    size_t row_bytes = (size_t)CELL_H * con.pitch;
    memmove(con.base, con.base + row_bytes, row_bytes * (con.rows - 1));
    fill_rows((uint64_t)(con.rows - 1) * CELL_H, CELL_H, con.bg);
}

bool fbcon_init(const struct boot_framebuffer *fb)
{
    if (fb == NULL || fb->addr == NULL || fb->bpp != 32)
        return false;
    if (fb->red_size != 8 || fb->green_size != 8 || fb->blue_size != 8)
        return false;

    con.base   = fb->addr;
    con.width  = fb->width;
    con.height = fb->height;
    con.pitch  = fb->pitch;
    con.cols   = (uint32_t)(fb->width / CELL_W);
    con.rows   = (uint32_t)(fb->height / CELL_H);
    if (con.cols == 0 || con.rows == 0)
        return false;

    con.fg = pack_rgb(fb, 0xE6, 0xE6, 0xE6);
    con.bg = pack_rgb(fb, 0x10, 0x18, 0x28);
    con.cx = 0;
    con.cy = 0;
    fill_rows(0, con.height, con.bg);
    con.ready = true;
    return true;
}

void fbcon_putc(char c)
{
    if (!con.ready)
        return;

    switch (c) {
    case '\n':
        newline();
        return;
    case '\r':
        con.cx = 0;
        return;
    case '\t':
        do {
            fbcon_putc(' ');
        } while (con.cx % 8 != 0);
        return;
    default:
        break;
    }

    draw_glyph(con.cx, con.cy, c);
    if (++con.cx >= con.cols)
        newline();
}
