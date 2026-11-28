#ifndef ZNU_FONT8X8_H
#define ZNU_FONT8X8_H

#include <stdint.h>

/* Returns 8 row bytes for an ASCII character; bit 0 is the leftmost pixel. */
const uint8_t *font8x8_glyph(char c);

#endif
