#pragma once

#ifndef UTILS_H
#define UTILS_H

#include "string.h"

/* Boolean type for C99 compatibility */
#define boolean int
#define TRUE 1
#define FALSE 0

/* Utility functions */
void usage();                                          /* Print usage message and exit */
boolean has_valid_extension(const char* filename);     /* Check if filename ends with .ch8 or .sc8 */

#endif
