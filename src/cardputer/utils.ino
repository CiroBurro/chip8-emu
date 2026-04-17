/*
 * Logging Utilities for Cardputer
 * 
 * Wrappers for Serial.print/println with variadic arguments.
 */

/* Log formatted string to Serial (printf style) */
void printf_log(const char *format, ...) {
    char buf[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buf, 256, format, args);
    va_end(args);
    Serial.print(buf);
}

/* Log string to Serial with newline */
void println_log(const char *str) {
    Serial.println(str);
}