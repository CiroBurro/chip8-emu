#pragma once

#ifndef PLATFORM_H
#define PLATFORM_H

#include "chip8.h"
#include <raylib.h>

/* Display scaling factor (64x32 -> 960x480 with scale=15) */
static const int scale = 15;

/* Platform-specific rendering and input handling */
void renderDisplay(Chip8* chip8);   /* Draw CHIP-8 display to screen */
void updateInput(Chip8 *chip8);     /* Poll keyboard and update keypad state */

#endif
