#pragma once

#ifndef STACK_H
#define STACK_H

#include <stdint.h>

#define bool int
#define TRUE 1
#define FALSE 0

#define EMPTY_STACK_ERROR INT16_MIN
#define STACK_OVERFLOW_ERROR INT16_MAX

typedef struct {
    int top;
    uint8_t capacity;
    uint16_t* values;
} Stack;

Stack* newStack(uint8_t capacity);
uint16_t push(uint16_t value, Stack *stack);
uint16_t pop(Stack* stack);
bool isEmpty(Stack* stack);
bool isFull(Stack* stack);
uint16_t peek(Stack* stack);
void freeStack(Stack* stack);

#endif
