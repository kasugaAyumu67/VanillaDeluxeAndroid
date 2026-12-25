#pragma once

// What the libraries use of the compiler's C library.
#include "Types.hpp"

extern "C" {
int abs(int value);
u32 strlen(const char* string);
char* strcpy(char* dest, const char* src);
int strncmp(const char* a, const char* b, u32 maxLength);
}
