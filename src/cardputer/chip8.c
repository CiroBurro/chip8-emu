#include "../../include/chip8.h"
#include "../../include/stack.h"
#include "../../include/utils.h"
#include <time.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Chip8* Chip8Init() {
    Chip8* chip = (Chip8*) malloc(sizeof(Chip8));
    if (chip == NULL) {
        return NULL;
    }

    memset(chip->memory, 0, MEMORY_SIZE);
    memset(chip->display, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT);
    memset(chip->keypad, 0, 16);
    memset(chip->V, 0, 16);
    chip->stack = newStack(STACK_SIZE);

    memcpy(chip->memory + 0x50, fontset, sizeof(fontset));

    chip->delay_timer = 0;
    chip->sound_timer = 0;
    chip->pc = 0x200;
    chip->I = 0;

    srand(time(NULL));
    return chip;
}

void Chip8LoadROM(Chip8* chip8, const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (file == NULL) {
        perror("[!] Failed to open ROM file\n");
        exit(EXIT_FAILURE);
    }

    if (!has_valid_extension(filename)) {
        perror("[!] Invalid ROM file extension\n");
        exit(EXIT_FAILURE);
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    if (size > MEMORY_SIZE - 0x200) {
        perror("[!] ROM file is too large\n");
        exit(EXIT_FAILURE);
    }
    else if (size == 0) {
        perror("[!] ROM file is empty\n");
        exit(EXIT_FAILURE);
    }

    fread(chip8->memory + 0x200, 1, MEMORY_SIZE - 0x200, file);
    fclose(file);
}

uint16_t fetch(Chip8* chip8) {
    uint16_t opcode = (chip8->memory[chip8->pc] << 8) | chip8->memory[chip8->pc + 1];
    chip8->pc += 2;
    return opcode;
}

void Chip8Cycle(Chip8* chip8) {
    uint16_t opcode = fetch(chip8);

    uint16_t X = (opcode & 0x0F00) >> 8;
    uint16_t Y = (opcode & 0x00F0) >> 4;
    uint16_t NNN = opcode & 0x0FFF;
    uint16_t NN = opcode & 0x00FF;
    uint16_t N = opcode & 0x000F;

    switch (opcode & 0xF000) {
        case 0x0000:
            switch (NN) {
                case 0xE0:
                    memset(chip8->display, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT);
                    break;
                case 0xEE:
                    chip8->pc = pop(chip8->stack);
                    break;
                default: printf("[!] Opcode not recognized: %d\n", opcode);
            }
            break;
        case 0x1000:
            chip8->pc = NNN;
            break;
        case 0x2000:
            push(chip8->pc, chip8->stack);
            chip8->pc = NNN;
            break;
        case 0x3000:
            if(chip8->V[X] == NN) chip8->pc += 2;
            break;
        case 0x4000:
            if(chip8->V[X] != NN) chip8->pc += 2;
            break;
        case 0x5000:
            if(chip8->V[X] == chip8->V[Y]) chip8->pc += 2;
            break;
        case 0x6000:
            chip8->V[X] = NN;
            break;
        case 0x7000:
            chip8->V[X] += NN;
            break;
        case 0x8000:
            switch (N) {
                case 0x0:
                    chip8->V[X] = chip8->V[Y];
                    break;
                case 0x1:
                    chip8->V[X] |= chip8->V[Y];
                    break;
                case 0x2:
                    chip8->V[X] &= chip8->V[Y];
                    break;
                case 0x3:
                    chip8->V[X] ^= chip8->V[Y];
                    break;
                case 0x4: {
                    uint16_t sum = (uint16_t) chip8->V[X] + (uint16_t) chip8->V[Y];
                    chip8->V[0xF] = (sum > 0xFF) ? 1 : 0;

                    chip8->V[X] = (uint8_t) (sum & 0xFF);
                    break;
                }
                case 0x5:
                    if (chip8->V[X] >= chip8->V[Y]) chip8->V[0xF] = 0x1;
                    else chip8->V[0xF] = 0x0;

                    chip8->V[X] -= chip8->V[Y];
                    break;
                case 0x6:
                    chip8->V[0xF] = chip8->V[X] & 0x1;
                    chip8->V[X] >>= 1;
                    break;
                case 0x7:
                    if (chip8->V[Y] >= chip8->V[X]) chip8->V[0xF] = 0x1;
                    else chip8->V[0xF] = 0x0;

                    chip8->V[X] = chip8->V[Y] - chip8->V[X];
                    break;
                case 0xE:
                    chip8->V[0xF] = (chip8->V[X] & 0x80) >> 7;
                    chip8->V[X] <<= 1;
                    break;
                default: printf("[!] Opcode not recognized: %d\n", opcode);
            }
            break;
        case 0x9000:
            if(chip8->V[X] != chip8->V[Y]) chip8->pc += 2;
            break;
        case 0xA000:
            chip8->I = NNN;
            break;
        case 0xB000:
            chip8->pc = NNN + chip8->V[0];
            break;
        case 0xC000:
            chip8->V[X] = (rand() % 256) & NN;
            break;
        case 0xD000: {
            uint8_t x_coord, y_coord, byte, bit;
            uint16_t index;
            x_coord = chip8->V[X] & 63;
            y_coord = chip8->V[Y] & 31;
            chip8->V[0xF] = 0x0;

            for (int i = 0; i < N; i++) {

                if (y_coord + i >= 32) break;
                byte = chip8->memory[chip8->I + i];
                for (int j = 0; j < 8; j++) {

                    if (x_coord + j >= 64) break;

                    if (byte & (0x80 >> j)) {
                    index = ((x_coord+j) + (y_coord+i) * 64);

                        if (chip8->display[index]) {
                            chip8->V[0xF] = 1;
                        }

                        chip8->display[index] ^= 1;
                    }
                }
            }
            break;
        }
        case 0xE000:
            switch (NN) {
                case 0x9E:
                    if (chip8->keypad[chip8->V[X]]) chip8->pc += 2;
                    break;
                case 0xA1:
                    if (!chip8->keypad[chip8->V[X]]) chip8->pc += 2;
                    break;
                default: printf("[!] Opcode not recognized: %d\n", opcode);
            }
            break;
        case 0xF000:
        switch (NN) {
            case 0x07:
                chip8->V[X] = chip8->delay_timer;
                break;
            case 0x15:
                chip8->delay_timer = chip8->V[X];
                break;
            case 0x18:
                chip8->sound_timer = chip8->V[X];
                break;
            case 0x1E:
                chip8->I += chip8->V[X];
                if (chip8->I >= 0x0FFF) chip8->V[0xF] = 1;
                break;
            case 0x0A: {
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
                    chip8->pc -= 2;
                }
                break;
            }
            case 0x29:
                chip8->I = 0x50 + (5 * chip8->V[X]);
                break;
            case 0x33:
                chip8->memory[chip8->I] = chip8->V[X] / 100;
                chip8->memory[chip8->I + 1] = (chip8->V[X] / 10) % 10;
                chip8->memory[chip8->I + 2] = chip8->V[X] % 10;
                break;
            case 0x55:
                for (int i = 0; i <= X; i++) {
                    chip8->memory[chip8->I+i] = chip8->V[i];
                }
                break;
            case 0x65:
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

void updateTimers(Chip8* chip8) {
    if (chip8->delay_timer > 0) chip8->delay_timer--;
    if (chip8->sound_timer > 0) chip8->sound_timer--;
}

void Chip8Free(Chip8* chip8) {
    if (chip8) {
        freeStack(chip8->stack);
        free(chip8);
    }
}
