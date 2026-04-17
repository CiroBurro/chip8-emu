/*
 * CHIP-8 Emulator - PC Version (raylib)
 * 
 * Main entry point for desktop emulator.
 * Implements timing-accurate CPU cycle execution using accumulator pattern.
 */

#include "../../include/chip8.h"
#include "../../include/platform.h"
#include "../include/utils.h"
#include <raylib.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    Chip8* chip8;
    /* Timing variables for accurate CPU emulation */
    double clock_speed, time_per_instruction, delta_time, last_time, current_time, accumulator;

    /* Expect ROM file path as command-line argument */
    if (argc != 2) {
        usage();
    }

    /* Initialize raylib window (64x32 display scaled by factor of 15) */
    InitWindow(64*scale, 32*scale, "Chip-8 Emulator");
    SetTargetFPS(60);

    /* Initialize CHIP-8 virtual machine and load ROM */
    chip8 = Chip8Init();
    Chip8LoadROM(chip8, argv[1]);
    
    /* Configure CPU clock speed (540 Hz = original CHIP-8 speed) */
    clock_speed = 540.0;
    time_per_instruction = 1.0 / clock_speed;
    accumulator = 0.0;
    last_time = GetTime();

    /* Main emulation loop */
    while (!WindowShouldClose()) {
        /* Poll keyboard input and update keypad state */
        updateInput(chip8);

        /* Calculate delta time for accurate cycle timing */
        current_time = GetTime();
        delta_time = current_time - last_time;
        last_time = current_time;
        accumulator += delta_time;
        
        /* Execute CPU cycles at configured clock speed (accumulator pattern) */
        while(accumulator >= time_per_instruction) {
            Chip8Cycle(chip8);
            accumulator -= time_per_instruction;
        }

        /* Update delay and sound timers (60Hz) */
        updateTimers(chip8);

        /* Render display */
        BeginDrawing();
            ClearBackground(BLACK);
            renderDisplay(chip8);
        EndDrawing();
    }

    /* Cleanup resources */
    CloseWindow();
    Chip8Free(chip8);
    return EXIT_SUCCESS;
}
