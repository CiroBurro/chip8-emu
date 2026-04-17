/*
 * CHIP-8 Emulator Core Implementation
 * 
 * Implements the CHIP-8 virtual machine: fetch-decode-execute cycle,
 * opcode handling, timers, and memory management.
 */

#include "../../include/chip8.h"
#include "../../include/stack.h"
#include "../../include/utils.h"
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Initialize CHIP-8 virtual machine state */
Chip8* Chip8Init() {
    Chip8* chip = (Chip8*) malloc(sizeof(Chip8));
    if (chip == NULL) {
        return NULL;
    }

    /* Clear all state structures */
    memset(chip->memory, 0, MEMORY_SIZE);
    memset(chip->display, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT);
    memset(chip->keypad, 0, 16);
    memset(chip->V, 0, 16);
    chip->stack = newStack(STACK_SIZE);

    /* Load built-in fontset at memory address 0x50 */
    memcpy(chip->memory + 0x50, fontset, sizeof(fontset));

    /* Initialize registers and program counter (programs start at 0x200) */
    chip->delay_timer = 0;
    chip->sound_timer = 0;
    chip->pc = 0x200;
    chip->I = 0;

    srand(time(NULL));
    return chip;
}

/* Load ROM file into memory starting at address 0x200 */
void Chip8LoadROM(Chip8* chip8, const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (file == NULL) {
        perror("[!] Failed to open ROM file\n");
        exit(EXIT_FAILURE);
    }

    /* Validate file extension (.ch8 or .sc8) */
    if (!has_valid_extension(filename)) {
        perror("[!] Invalid ROM file extension\n");
        exit(EXIT_FAILURE);
    }

    /* Get file size */
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    /* Check ROM size constraints */
    if (size > MEMORY_SIZE - 0x200) {
        perror("[!] ROM file is too large\n");
        exit(EXIT_FAILURE);
    }
    else if (size == 0) {
        perror("[!] ROM file is empty\n");
        exit(EXIT_FAILURE);
    }

    /* Load ROM into memory (after reserved 0x000-0x1FF region) */
    fread(chip8->memory + 0x200, 1, MEMORY_SIZE - 0x200, file);
    fclose(file);
}

/* Fetch next opcode (2 bytes, big-endian) and advance program counter */
uint16_t fetch(Chip8* chip8) {
    /* Combine two bytes into 16-bit opcode: high byte << 8 | low byte */
    uint16_t opcode = (chip8->memory[chip8->pc] << 8) | chip8->memory[chip8->pc + 1];
    chip8->pc += 2;
    return opcode;
}

/*
 * Execute one CPU cycle: fetch, decode, and execute one opcode.
 * 
 * Opcode format: 0xNNNN (16-bit)
 * - Bits 15-12: Opcode prefix (switch case)
 * - Bits 11-8:  X register index (0-F)
 * - Bits 7-4:   Y register index (0-F) or N (for 0xDXYN)
 * - Bits 3-0:   N (sub-opcode for 0x8XYN) or NN (for 0x00NN)
 */
void Chip8Cycle(Chip8* chip8) {
    uint16_t opcode = fetch(chip8);

    /* Extract opcode components using bitmasks */
    uint16_t X = (opcode & 0x0F00) >> 8;   /* Register X index */
    uint16_t Y = (opcode & 0x00F0) >> 4;   /* Register Y index */
    uint16_t NNN = opcode & 0x0FFF;        /* 12-bit address/immediate */
    uint16_t NN = opcode & 0x00FF;         /* 8-bit immediate */
    uint16_t N = opcode & 0x000F;          /* 4-bit nibble */

    /* Decode and execute based on opcode prefix (bits 15-12) */
    switch (opcode & 0xF000) {
        case 0x0000:
            switch (NN) {
                case 0xE0:  /* 00E0: Clear display */
                    memset(chip8->display, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT);
                    break;
                case 0xEE:  /* 00EE: Return from subroutine */
                    chip8->pc = pop(chip8->stack);
                    break;
                default: printf("[!] Opcode not recognized: %d\n", opcode);
            }
            break;
        case 0x1000:  /* 1NNN: Jump to address NNN */
            chip8->pc = NNN;
            break;
        case 0x2000:  /* 2NNN: Call subroutine at NNN */
            push(chip8->pc, chip8->stack);  /* Save return address */
            chip8->pc = NNN;
            break;
        case 0x3000:  /* 3XNN: Skip if VX == NN */
            if(chip8->V[X] == NN) chip8->pc += 2;
            break;
        case 0x4000:  /* 4XNN: Skip if VX != NN */
            if(chip8->V[X] != NN) chip8->pc += 2;
            break;
        case 0x5000:  /* 5XY0: Skip if VX == VY */
            if(chip8->V[X] == chip8->V[Y]) chip8->pc += 2;
            break;
        case 0x6000:  /* 6XNN: VX = NN */
            chip8->V[X] = NN;
            break;
        case 0x7000:  /* 7XNN: VX += NN (no carry flag) */
            chip8->V[X] += NN;
            break;
        case 0x8000:  /* 8XYN: Arithmetic and logic operations on VX, VY */
            switch (N) {
                case 0x0:  /* 8XY0: VX = VY */
                    chip8->V[X] = chip8->V[Y];
                    break;
                case 0x1:  /* 8XY1: VX |= VY */
                    chip8->V[X] |= chip8->V[Y];
                    break;
                case 0x2:  /* 8XY2: VX &= VY */
                    chip8->V[X] &= chip8->V[Y];
                    break;
                case 0x3:  /* 8XY3: VX ^= VY */
                    chip8->V[X] ^= chip8->V[Y];
                    break;
                case 0x4: {  /* 8XY4: VX += VY, VF = carry */
                    uint16_t sum = (uint16_t) chip8->V[X] + (uint16_t) chip8->V[Y];
                    chip8->V[0xF] = (sum > 0xFF) ? 1 : 0;  /* Set carry flag */

                    chip8->V[X] = (uint8_t) (sum & 0xFF);
                    break;
                }
                case 0x5:  /* 8XY5: VX -= VY, VF = NOT borrow */
                    if (chip8->V[X] >= chip8->V[Y]) chip8->V[0xF] = 0x1;
                    else chip8->V[0xF] = 0x0;

                    chip8->V[X] -= chip8->V[Y];
                    break;
                case 0x6:  /* 8XY6: VX >>= 1, VF = LSB before shift */
                    chip8->V[0xF] = chip8->V[X] & 0x1;  /* Save LSB */
                    chip8->V[X] >>= 1;
                    break;
                case 0x7:  /* 8XY7: VX = VY - VX, VF = NOT borrow */
                    if (chip8->V[Y] >= chip8->V[X]) chip8->V[0xF] = 0x1;
                    else chip8->V[0xF] = 0x0;

                    chip8->V[X] = chip8->V[Y] - chip8->V[X];
                    break;
                case 0xE:  /* 8XYE: VX <<= 1, VF = MSB before shift */
                    chip8->V[0xF] = (chip8->V[X] & 0x80) >> 7;  /* Save MSB */
                    chip8->V[X] <<= 1;
                    break;
                default: printf("[!] Opcode not recognized: %d\n", opcode);
            }
            break;
        case 0x9000:  /* 9XY0: Skip if VX != VY */
            if(chip8->V[X] != chip8->V[Y]) chip8->pc += 2;
            break;
        case 0xA000:  /* ANNN: I = NNN */
            chip8->I = NNN;
            break;
        case 0xB000:  /* BNNN: Jump to NNN + V0 */
            chip8->pc = NNN + chip8->V[0];
            break;
        case 0xC000:  /* CXNN: VX = random & NN */
            chip8->V[X] = (rand() % 256) & NN;
            break;
        case 0xD000: {  /* DXYN: Draw sprite at (VX, VY), height N */
            uint8_t x_coord, y_coord, byte, bit;
            uint16_t index;
            x_coord = chip8->V[X] & 63;   /* Clamp to display width */
            y_coord = chip8->V[Y] & 31;   /* Clamp to display height */
            chip8->V[0xF] = 0x0;          /* Reset collision flag */

            /* Draw N bytes (rows) of sprite data starting at memory[I] */
            for (int i = 0; i < N; i++) {
                if (y_coord + i >= 32) break;  /* Clip to display bounds */
                byte = chip8->memory[chip8->I + i];
                for (int j = 0; j < 8; j++) {
                    if (x_coord + j >= 64) break;  /* Clip to display bounds */

                    if (byte & (0x80 >> j)) {  /* If pixel is set */
                        index = ((x_coord+j) + (y_coord+i) * 64);
                        if (chip8->display[index]) {
                            chip8->V[0xF] = 1;  /* Collision detected */
                        }
                        chip8->display[index] ^= 1;  /* XOR pixel */
                    }
                }
            }
            break;
        }
        case 0xE000:  /* EX9E/EXA1: Keypad input checks */
            switch (NN) {
                case 0x9E:  /* EX9E: Skip if key VX is pressed */
                    if (chip8->keypad[chip8->V[X]]) chip8->pc += 2;
                    break;
                case 0xA1:  /* EXA1: Skip if key VX is NOT pressed */
                    if (!chip8->keypad[chip8->V[X]]) chip8->pc += 2;
                    break;
                default: printf("[!] Opcode not recognized: %d\n", opcode);
            }
            break;
        case 0xF000:  /* FXNN: Miscellaneous operations */
        switch (NN) {
            case 0x07:  /* FX07: VX = delay_timer */
                chip8->V[X] = chip8->delay_timer;
                break;
            case 0x15:  /* FX15: delay_timer = VX */
                chip8->delay_timer = chip8->V[X];
                break;
            case 0x18:  /* FX18: sound_timer = VX */
                chip8->sound_timer = chip8->V[X];
                break;
            case 0x1E:  /* FX1E: I += VX, VF = overflow */
                chip8->I += chip8->V[X];
                if (chip8->I >= 0x0FFF) chip8->V[0xF] = 1;  /* Set overflow flag */
                break;
            case 0x0A: {  /* FX0A: Wait for key press, store in VX */
                int key_pressed = -1;

                for (int i = 0; i < 16; i++) {
                    if (chip8->keypad[i]) {
                        key_pressed = i;
                        break;
                    }
                }
                if (key_pressed != -1) {
                    chip8->V[X] = (uint8_t)key_pressed;
                } else {
                    chip8->pc -= 2;  /* Block: repeat this instruction */
                }
                break;
            }
            case 0x29:  /* FX29: I = sprite address for digit VX */
                chip8->I = 0x50 + (5 * chip8->V[X]);  /* Fontset starts at 0x50 */
                break;
            case 0x33:  /* FX33: Store BCD of VX at I, I+1, I+2 */
                chip8->memory[chip8->I] = chip8->V[X] / 100;        /* Hundreds */
                chip8->memory[chip8->I + 1] = (chip8->V[X] / 10) % 10;  /* Tens */
                chip8->memory[chip8->I + 2] = chip8->V[X] % 10;        /* Ones */
                break;
            case 0x55:  /* FX55: Store V0-VX in memory starting at I */
                for (int i = 0; i <= X; i++) {
                    chip8->memory[chip8->I+i] = chip8->V[i];
                }
                break;
            case 0x65:  /* FX65: Load V0-VX from memory starting at I */
                for (int i = 0; i <= X; i++) {
                    chip8->V[i] = chip8->memory[chip8->I+i];
                }
                break;

            default: printf("[!] Opcode not recognized: %d\n", opcode);
        }
        break;
        default: printf("[!] Opcode not recognized: %d\n", opcode);
    }
}

/* Decrement delay and sound timers at 60Hz */
void updateTimers(Chip8* chip8) {
    if (chip8->delay_timer > 0) chip8->delay_timer--;
    if (chip8->sound_timer > 0) chip8->sound_timer--;
}

/* Free CHIP-8 virtual machine resources */
void Chip8Free(Chip8* chip8) {
    if (chip8) {
        freeStack(chip8->stack);
        free(chip8);
    }
}
