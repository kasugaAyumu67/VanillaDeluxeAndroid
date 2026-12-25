#include "Runtime/Stdio.hpp"

#define BUFFER_SIZE 256

static char stderrBuffer[BUFFER_SIZE];
static char stdoutBuffer[BUFFER_SIZE];
static char stdinBuffer[BUFFER_SIZE];

#define CONSOLE(number, ioMode, buffered, buffer) \
    { \
        number, 0, ioMode, buffered, FILE_CONSOLE, 0, 0, FILE_NEUTRAL, 0, 0, 0, { 0 }, \
        0, buffer, BUFFER_SIZE, buffer, 0, 0, 0, 0, 0, __read_console, __write_console, __close_console, NULL \
    }

FILE __files[FILE_COUNT] = {
    CONSOLE(0, FILE_READ, 1, stdinBuffer),
    CONSOLE(1, FILE_WRITE, 1, stdoutBuffer),
    CONSOLE(2, FILE_WRITE, 0, stderrBuffer)
};
