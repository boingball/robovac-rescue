/* The boingball.uk screen shown while the game starts (from AmiCraft):
 * 320 x 200 in pens 1 to 26 over a red gradient, a colour a line. The data
 * is made by AmiCraft's tools/mkbrand.py from art/boingball-loading.png:
 * a byte is length - 1 in the top three bits and the pen in the rest; pen
 * 0, the backdrop, has its length in the next byte. */
#ifndef BRAND_H
#define BRAND_H
#include <stdint.h>
#define BRAND_PENS 26
#define BRAND_LINES 200
extern const uint32_t brand_palette[BRAND_PENS], brand_sky[BRAND_LINES];
extern const uint8_t brand_runs[];
#endif
