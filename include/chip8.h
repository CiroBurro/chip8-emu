#pragma once

#ifndef CHIP8_H
#define CHIP8_H

#include "stack.h"
#include <stdint.h>
#include <sys/types.h>

/* CHIP-8 virtual machine constants */
#define MEMORY_SIZE 4096        /* 4KB memory space */
#define STACK_SIZE 16           /* Max stack depth (16 levels) */
#define DISPLAY_WIDTH 64        /* Display width in pixels */
#define DISPLAY_HEIGHT 32       /* Display height in pixels */

/* CHIP-8 virtual machine state */
typedef struct {
    uint8_t memory[MEMORY_SIZE];                    /* 4KB RAM (0x000-0x1FF reserved, programs start at 0x200) */
    uint8_t display[DISPLAY_WIDTH * DISPLAY_HEIGHT];/* 64x32 monochrome display buffer */
    uint8_t keypad[16];                             /* 16-key hexadecimal keypad state */
    uint8_t V[16];                                  /* 16 general-purpose 8-bit registers (V0-VF) */
    uint8_t delay_timer;                            /* Countdown timer, decrements at 60Hz */
    uint8_t sound_timer;                            /* Sound timer, beeps when non-zero */
    uint16_t pc;                                    /* Program counter (current instruction address) */
    uint16_t I;                                     /* Index register (memory address pointer) */
    Stack* stack;                                   /* Call stack for subroutines */
} Chip8;

/* Built-in fontset: 10 sprites (0-F), 5 bytes each, stored at 0x50 */
static const uint8_t fontset[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

Chip8* Chip8Init();

void Chip8LoadROM(Chip8* chip8, const char* filename);

void Chip8Cycle(Chip8* chip8);

void Chip8Free(Chip8* chip8);

uint16_t fetch(Chip8* chip8);

void updateTimers(Chip8* chip8);

#endif
