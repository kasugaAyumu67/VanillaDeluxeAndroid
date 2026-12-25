#include "Graphics/FontBase.hpp"

void UTF16Character::decode()
{
    u32 c = *charPtr;
    u32 bytes = 2;
    if (c > 0xD7FF && !(c >= 0xE000 && c <= 0xFFFD)) {
        if (c == 0xFFFE || c == 0xFFFF) {
            invalidChar = true;
        } else if (c >= 0xD800 && c <= 0xDFFF) {        // half of a pair
            invalidChar = true;
        } else {                                        // never: 16 bits don't get here
            c = *(u32*)charPtr;
            bytes = 4;
            if (c >= 0x10000 && c <= 0x10FFFF) {
                c -= 0x10000;
                c = (0xD800 | (c >> 10 & 0x3FF)) | (0xDC00 | (c & 0x3FF)) << 16;
            } else {
                invalidChar = true;
            }
        }
    }
    utf16Char = c;
    size = bytes;
}

UTF16Character::UTF16Character(u16* string)
    : charPtr(string), utf16Char(0), size(0), invalidChar(false)
{
    decode();
}
