#include "Nitro/Os.hpp"

struct OSiStringOutput {
    u32 room;                       // what doesn't fit is only counted
    char* at;
    char* start;
};

enum OSiFormatFlags {
    FORMAT_SPACE = 1,               // before a positive number
    FORMAT_PLUS = 2,
    FORMAT_ALTERNATE = 4,           // with 0x or 0
    FORMAT_LEFT = 8,
    FORMAT_ZEROS = 0x10,
    FORMAT_LONG = 0x20,
    FORMAT_SHORT = 0x40,
    FORMAT_LONG_LONG = 0x80,
    FORMAT_CHAR = 0x100,
    FORMAT_UNSIGNED = 0x1000
};

#define NO_PRECISION (-1)
#define LOWER_CASE_DIGITS ('a' - 10)
#define UPPER_CASE_DIGITS ('A' - 10)

extern "C" {
s32 OS_VSPrintf(char* dest, const char* format, va_list args);
void OSi_PutString(OSiStringOutput* out, const char* string, s32 length);
void OSi_PutChars(OSiStringOutput* out, char c, s32 count);
void OSi_PutChar(OSiStringOutput* out, char c);
}

// The first byte of a character of two, in Shift JIS.
static inline bool isLeadByte(char c)
{
    return (u32)(((u8)c ^ 0x20) - 0xA1) < 0x3C;
}

static inline bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

static inline s32 readNumber(const char*& format)
{
    s32 number = 0;
    while (isDigit(*format))
        number = number * 10 + *format++ - '0';
    return number;
}

// VA_LIST: what a va_list parameter is, which not every compiler has as a class.
template <class VA_LIST>
static inline u32 readWord(VA_LIST& args)
{
    return va_arg(args, u32);
}

template <class VA_LIST>
static inline u64 readLongLong(VA_LIST& args)
{
#ifdef NSMB_PC
    return va_arg(args, u64);
#endif
    u32 low = readWord(args);
    return (u64)readWord(args) << 32 | low;
}

static inline char getPadding(u32 flags)
{
    return flags & FORMAT_ZEROS ? '0' : ' ';
}

s32 OS_VSNPrintf(char* dest, u32 size, const char* format, va_list args)
{
    OSiStringOutput out = { size, dest, dest };
    while (*format != '\0') {
        if (isLeadByte(*format)) {
            OSi_PutChar(&out, *format++);
            if (*format != '\0')
                OSi_PutChar(&out, *format++);
            continue;
        }
        if (*format != '%') {
            OSi_PutChar(&out, *format++);
            continue;
        }

        const char* start = format;
        u32 flags = 0;
        for (bool isFlag = true; isFlag;) {
            format++;
            switch (*format) {
            case ' ':
                flags |= FORMAT_SPACE;
                break;
            case '+':
                if (format[-1] == ' ')      // "% +d" is known, but "%+d" comes out as it is
                    flags |= FORMAT_PLUS;
                else
                    isFlag = false;
                break;
            case '-':
                flags |= FORMAT_LEFT;
                break;
            case '0':
                flags |= FORMAT_ZEROS;
                break;
            default:
                isFlag = false;
                break;
            }
        }

        s32 width;
        if (*format == '*') {
            format++;
            width = readWord(args);
            if (width < 0) {
                width = -width;
                flags |= FORMAT_LEFT;
            }
        } else {
            width = readNumber(format);
        }

        s32 precision = NO_PRECISION;
        if (*format == '.') {
            format++;
            if (*format == '*') {
                format++;
                precision = readWord(args);
                if (precision < 0)
                    precision = NO_PRECISION;
            } else {
                precision = readNumber(format);
            }
        }

        if (*format == 'h') {
            if (*++format == 'h') {
                format++;
                flags |= FORMAT_CHAR;
            } else {
                flags |= FORMAT_SHORT;
            }
        } else if (*format == 'l') {
            if (*++format == 'l') {
                format++;
                flags |= FORMAT_LONG_LONG;
            } else {
                flags |= FORMAT_LONG;
            }
        }

        s32 base = 10;
        char letters = LOWER_CASE_DIGITS;
        char conversion = *format;
        if ((conversion == 'c' && precision >= 0) || (conversion == '%' && format != start + 1))
            conversion = '\0';
        switch (conversion) {
        case 'd':
        case 'i':
            break;
        case 'u':
            flags |= FORMAT_UNSIGNED;
            break;
        case 'o':
            base = 8;
            flags |= FORMAT_UNSIGNED;
            break;
        case 'X':
            letters = UPPER_CASE_DIGITS;
            base = 16;
            flags |= FORMAT_UNSIGNED;
            break;
        case 'p':
            flags |= FORMAT_ALTERNATE;
            precision = 8;
            // fall through
        case 'x':
            base = 16;
            flags |= FORMAT_UNSIGNED;
            break;

        case 'c': {
            char c = readWord(args);
            if (flags & FORMAT_LEFT) {
                OSi_PutChar(&out, c);
                OSi_PutChars(&out, ' ', width - 1);
            } else {
                OSi_PutChars(&out, getPadding(flags), width - 1);
                OSi_PutChar(&out, c);
            }
            format++;
            continue;
        }
        case 's': {
            const char* string = (const char*)readWord(args);
            s32 length = 0;
            while ((precision < 0 || length < precision) && string[length] != '\0')
                length++;
            if (flags & FORMAT_LEFT) {
                OSi_PutString(&out, string, length);
                OSi_PutChars(&out, ' ', width - length);
            } else {
                OSi_PutChars(&out, getPadding(flags), width - length);
                OSi_PutString(&out, string, length);
            }
            format++;
            continue;
        }
        case 'n': {
            s32 count = out.at - out.start;
            if (flags & FORMAT_CHAR) {
                // not done
            } else if (flags & FORMAT_SHORT) {
                *(s16*)readWord(args) = count;
            } else if (flags & FORMAT_LONG_LONG) {
                *(s64*)readWord(args) = count;
            } else {
                *(s32*)readWord(args) = count;
            }
            format++;
            continue;
        }
        case '%':
            OSi_PutChar(&out, *format++);
            continue;
        default:
            OSi_PutString(&out, start, format - start);
            continue;
        }

        // A number.
        if (flags & FORMAT_LEFT)
            flags &= ~FORMAT_ZEROS;
        if (precision >= 0)
            flags &= ~FORMAT_ZEROS;
        else
            precision = 1;

        char prefix[2];                     // both from the end
        char digits[24];
        s32 prefixLength = 0;
        u64 value;
        if (flags & FORMAT_UNSIGNED) {
            if (flags & FORMAT_CHAR)
                value = (u8)readWord(args);
            else if (flags & FORMAT_SHORT)
                value = (u16)readWord(args);
            else if (flags & FORMAT_LONG_LONG)
                value = readLongLong(args);
            else
                value = readWord(args);
            flags &= ~(FORMAT_PLUS | FORMAT_SPACE);
            if (flags & FORMAT_ALTERNATE) {
                if (base == 16) {
                    if (value != 0) {
                        prefix[0] = letters + ('X' - UPPER_CASE_DIGITS);
                        prefix[1] = '0';
                        prefixLength = 2;
                    }
                } else if (base == 8) {
                    prefix[0] = '0';
                    prefixLength = 1;
                }
            }
        } else {
            if (flags & FORMAT_CHAR)
                value = (s64)(s8)readWord(args);
            else if (flags & FORMAT_SHORT)
                value = (s64)(s16)readWord(args);
            else if (flags & FORMAT_LONG_LONG)
                value = readLongLong(args);
            else
                value = (s64)(s32)readWord(args);
            if ((s64)value < 0) {
                value = -value;
                prefix[0] = '-';
                prefixLength = 1;
            } else if (value != 0 || precision != 0) {
                if (flags & FORMAT_PLUS) {
                    prefix[0] = '+';
                    prefixLength = 1;
                } else if (flags & FORMAT_SPACE) {
                    prefix[0] = ' ';
                    prefixLength = 1;
                }
            }
        }

        s32 length = 0;
        switch (base) {
        case 8:
            for (; value != 0; value >>= 3)
                digits[length++] = '0' + ((u32)value & 7);
            break;
        case 10:
            if (value >> 32 == 0) {         // the CPU divides 32 bits faster
                for (u32 rest = value; rest != 0; rest /= 10)
                    digits[length++] = '0' + rest % 10;
            } else {
                for (; value != 0; value /= 10)
                    digits[length++] = '0' + (u32)(value % 10);
            }
            break;
        case 16:
            for (; value != 0; value >>= 4) {
                s32 digit = (u32)value & 0xF;
                digits[length++] = digit < 10 ? '0' + digit : letters + digit;
            }
            break;
        }
        if (prefixLength > 0 && prefix[0] == '0') {
            digits[length++] = '0';         // it counts as a digit
            prefixLength = 0;
        }

        s32 zeros = precision - length;
        if ((flags & FORMAT_ZEROS) && zeros < width - length - prefixLength)
            zeros = width - length - prefixLength;
        if (zeros > 0)
            width -= zeros;
        width -= prefixLength + length;
        if (!(flags & FORMAT_LEFT))
            OSi_PutChars(&out, ' ', width);
        while (prefixLength > 0)
            OSi_PutChar(&out, prefix[--prefixLength]);
        OSi_PutChars(&out, '0', zeros);
        while (length > 0)
            OSi_PutChar(&out, digits[--length]);
        if (flags & FORMAT_LEFT)
            OSi_PutChars(&out, ' ', width);
        format++;
    }

    if (out.room != 0)
        *out.at = '\0';
    else if (size != 0)
        out.start[size - 1] = '\0';
    return out.at - out.start;
}

s32 OS_VSPrintf(char* dest, const char* format, va_list args)
{
    return OS_VSNPrintf(dest, 0x7FFFFFFF, format, args);
}

s32 OS_SPrintf(char* dest, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    s32 length = OS_VSPrintf(dest, format, args);
    va_end(args);
    return length;
}

void OSi_PutString(OSiStringOutput* out, const char* string, s32 length)
{
    if (length <= 0)
        return;
    u32 written = out->room > (u32)length ? length : out->room;
    for (u32 i = 0; i < written; i++)
        out->at[i] = string[i];
    out->room -= written;
    out->at += length;
}

void OSi_PutChars(OSiStringOutput* out, char c, s32 count)
{
    if (count <= 0)
        return;
    u32 written = out->room > (u32)count ? count : out->room;
    for (u32 i = 0; i < written; i++)
        out->at[i] = c;
    out->room -= written;
    out->at += count;
}

void OSi_PutChar(OSiStringOutput* out, char c)
{
    if (out->room != 0) {
        *out->at = c;
        out->room--;
    }
    out->at++;
}
