#pragma once

#ifndef STACK_H
#define STACK_H

#include "utils.h"
#include <stdint.h>

/* Stack error codes (returned on failure) */
#define STACK_UNDERFLOW_ERROR INT16_MIN  /* Pop from empty stack */
#define STACK_OVERFLOW_ERROR INT16_MAX   /* Push to full stack */

/* LIFO stack for CHIP-8 subroutine calls (max 16 levels) */
typedef struct {
    int top;              /* Index of top element (-1 when empty) */
    uint8_t capacity;     /* Maximum stack size */
    uint16_t* values;     /* Array of 16-bit values (return addresses) */
} Stack;

/* Stack operations - all operations exit on error */
Stack* newStack(uint8_t capacity);           /* Allocate and initialize stack */
uint16_t push(uint16_t value, Stack *stack); /* Push value, exit on overflow */
uint16_t pop(Stack* stack);                  /* Pop and return value, exit on underflow */
boolean isEmpty(Stack* stack);               /* Check if stack is empty */
boolean isFull(Stack* stack);                /* Check if stack is full */
uint16_t peek(Stack* stack);                 /* Return top value without removing */
void freeStack(Stack* stack);                /* Free stack memory */

#endif
