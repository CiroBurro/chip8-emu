/*
 * Stack Implementation for CHIP-8 Emulator
 * 
 * LIFO stack used for subroutine return addresses.
 * CHIP-8 supports up to 16 nested subroutines.
 */

#include "../../include/stack.h"
#include "../../include/utils.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Allocate and initialize a new stack */
Stack* newStack(uint8_t capacity) {
    Stack* stack = (Stack*) malloc(sizeof(Stack));
    if (!stack) {
        return NULL;
    }
    stack->top = -1;  /* -1 indicates empty stack */
    stack->capacity = capacity;
    stack->values = (uint16_t*)malloc(sizeof(uint16_t) * capacity);
    if (!stack->values) {
        free(stack);
        return NULL;
    }
    memset(stack->values, 0, capacity * sizeof(uint16_t));
    return stack;
}

/* Push value onto stack, exit on overflow */
uint16_t push(uint16_t value, Stack *stack) {
    if (stack->top >= stack->capacity-1) {
        perror("[!] Stack Overflow Error");
        exit(STACK_OVERFLOW_ERROR);
    }

    stack->top++;
    stack->values[stack->top] = value;
    return 1;
}

/* Pop and return top value, exit on underflow */
uint16_t pop(Stack* stack) {
    if (isEmpty(stack)) {
        perror("[!] Stack Underflow Error");
        exit(STACK_UNDERFLOW_ERROR);
    }

    uint16_t value = peek(stack);
    stack->top--;
    return value;
}

/* Check if stack is empty (top == -1) */
boolean isEmpty(Stack* stack) {
    return stack->top == -1;
}

/* Check if stack is full (top == capacity-1) */
boolean isFull(Stack* stack) {
    return stack->top == stack->capacity-1;
}

/* Return top value without removing, exit on underflow */
uint16_t peek(Stack* stack) {
    if (isEmpty(stack)) {
        perror("[!] Stack Underflow Error");
        exit(STACK_UNDERFLOW_ERROR);
    }
    return stack->values[stack->top];
}

/* Free stack memory (values array and struct) */
void freeStack(Stack* stack) {
    if (stack) {
        free(stack->values);
        free(stack);
    }
}
