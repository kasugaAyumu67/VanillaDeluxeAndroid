#include "Nitro/Std.hpp"

int strncmp(const char* a, const char* b, u32 maxLength)
{
    for (u32 i = 0; i < maxLength; i++) {
        u8 first = a[i];
        u8 second = b[i];
        if (first != second)
            return first < second ? -1 : 1;
    }
    return 0;
}

// True for some words without a zero byte too: with a byte of 0x81 or more.
static inline bool mayHaveZeroByte(u32 word)
{
    return ((word - 0x01010101) & 0x80808080) != 0;
}

char* strcpy(char* dest, const char* src)
{
    char* to = dest;
    if (((u32)dest & 3) == ((u32)src & 3)) {
        // To a multiple of four, and then in words.
        for (; ((u32)src & 3) != 0; to++, src++) {
            *to = *src;
            if (*to == '\0')
                return dest;
        }
        while (!mayHaveZeroByte(*(const u32*)src)) {
            *(u32*)to = *(const u32*)src;
            to += 4;
            src += 4;
        }
    }
    while ((*to = *src) != '\0') {
        to++;
        src++;
    }
    return dest;
}

u32 strlen(const char* string)
{
    u32 length = 0;
    while (string[length] != '\0')
        length++;
    return length;
}
