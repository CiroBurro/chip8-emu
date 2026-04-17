/*
 * PC Platform Implementation (raylib)
 * 
 * Handles display rendering and keyboard input mapping.
 * Maps PC keyboard keys to CHIP-8 hexadecimal keypad layout.
 */

#include "../../include/platform.h"
#include <raylib.h>

/* Render CHIP-8 display buffer to screen */
void renderDisplay(Chip8 *chip8) {
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 64; x++) {
            if (chip8->display[x + y*64]) {
                DrawRectangle(x * scale, y * scale, scale, scale, GREEN);
            }
        }
    }
}

/* Map PC keyboard to CHIP-8 keypad (0-F) */
void updateInput(Chip8 *chip8) {
    /* Keyboard mapping: CHIP-8 hex keypad layout */
    int keyboard_map[16] = {
        KEY_X, KEY_ONE, KEY_TWO, KEY_THREE,   /* 0, 1, 2, 3 */
        KEY_Q, KEY_W,   KEY_E,   KEY_A,       /* 4, 5, 6, 7 */
        KEY_S, KEY_D,   KEY_Z,   KEY_C,       /* 8, 9, A, B */
        KEY_FOUR, KEY_R, KEY_F,  KEY_V        /* C, D, E, F */
    };

    for (int i = 0; i < 16; i++) {
        chip8->keypad[i] = IsKeyDown(keyboard_map[i]);
    }
}
