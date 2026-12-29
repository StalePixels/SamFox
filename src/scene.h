#ifndef SCENE_H
#define SCENE_H

#include <stdint.h>

/* The pictures of Sam. They are not in the original and have no mask: the NEX
 * has them whole, packed, after the program (tools/art/pack.py). */
#define SCENE_TITLE 0           /* 1 to 6 are the pictures that the player wins */
#define SCENES 7

/* Shows a picture on Layer 2, 256x192, in the colours of the set title or fox.
 * Returns SPO_OK or SPO_PROGRAM. */
uint8_t scene_show(uint8_t n);

#endif
