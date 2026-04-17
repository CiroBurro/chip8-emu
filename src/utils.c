/*
 * Utility Functions
 * 
 * Command-line usage helper and ROM file validation.
 */

#include "../include/utils.h"
#include <stdio.h>
#include <stdlib.h>

/* Print usage message and exit */
void usage() {
    printf("Usage: chip8-8-emu <rom_file>\n");
    exit(EXIT_FAILURE);
}

/* Check if filename has valid ROM extension (.ch8 or .sc8) */
boolean has_valid_extension(const char* filename) {
    const char *dot = strrchr(filename, '.');
    if (!dot || dot == filename) return FALSE;

    return (strcasecmp(dot, ".ch8") == 0 || strcasecmp(dot, ".sc8") == 0);
}
