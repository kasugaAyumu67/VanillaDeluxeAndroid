#include "Host.hpp"

// How the game reaches the console's other parts.

extern "C" {
u64 PC_hostTable[32];
PCShared PC_shared;
u32 PC_status;
}

// Loops that wait for a variable read it here too: after this many reads the other processor and the rest get their time.
#define SPIN_READS 32
#define SPIN_CYCLES 128

static inline void spin()
{
    if (PC_shared.spin-- == 0) {
        PC_shared.spin = SPIN_READS;
        PCH_wait(SPIN_CYCLES);
    }
    PC_poll();
}

// ---------------------------------------------------------------- the unit that divides and takes roots
// It is worked out here. Nothing comes between the writing of the numbers and the reading of the result, as no interrupt is
// taken at these registers: a thread doesn't have to keep them.

#define CP_START 0x04000280
#define CP_END 0x040002C0

static union {
    u8 bytes[CP_END - CP_START];
    u16 halves[(CP_END - CP_START) / 2];
    u32 words[(CP_END - CP_START) / 4];
    u64 longs[(CP_END - CP_START) / 8];
} cp;

#define DIV_CONTROL cp.halves[0]
#define DIV_NUMERATOR cp.longs[2]
#define DIV_DENOMINATOR cp.longs[3]
#define DIV_QUOTIENT cp.longs[4]
#define DIV_REMAINDER cp.longs[5]
#define SQRT_CONTROL cp.halves[0x18]
#define SQRT_RESULT cp.words[0xD]
#define SQRT_PARAMETER cp.longs[7]
#define DIV_BY_ZERO 0x4000

static void divide()
{
    s64 numerator, denominator;
    u32 mode = DIV_CONTROL & 3;
    DIV_CONTROL = mode | (DIV_DENOMINATOR == 0 ? DIV_BY_ZERO : 0);
    numerator = mode == 0 ? (s64)(s32)DIV_NUMERATOR : (s64)DIV_NUMERATOR;
    denominator = mode == 2 ? (s64)DIV_DENOMINATOR : (s64)(s32)DIV_DENOMINATOR;
    if (denominator == 0) {
        s64 quotient = numerator < 0 ? 1 : -1;
        if (mode == 0)
            quotient ^= 0xFFFFFFFF00000000ull;              // its upper half has the other sign
        DIV_QUOTIENT = quotient;
        DIV_REMAINDER = numerator;
    } else if (denominator == -1) {
        DIV_QUOTIENT = mode == 0 && numerator == -0x80000000ll ? 0x80000000ull : 0 - (u64)numerator;
        DIV_REMAINDER = 0;
    } else {
        DIV_QUOTIENT = numerator / denominator;
        DIV_REMAINDER = numerator % denominator;
    }
}

static void takeRoot()
{
    u64 value = SQRT_CONTROL & 1 ? SQRT_PARAMETER : (u32)SQRT_PARAMETER;
    SQRT_CONTROL &= 1;
    u64 root = 0;
    for (u64 bit = 1ull << 62; bit != 0; bit >>= 2) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
    }
    SQRT_RESULT = root;
}

static inline bool isCp(u32 address) { return address - CP_START < CP_END - CP_START; }

static inline void cpWritten(u32 address)
{
    if (address < 0x040002B0)
        divide();
    else
        takeRoot();
}

// ---------------------------------------------------------------- every volatile access

u8 PC_read8(u32 address)
{
    if (!PC_isHardware(address)) {
        spin();
        return *(u8*)address;
    }
    if (isCp(address))
        return cp.bytes[address - CP_START];
    u8 value = PCH_read8(address);
    PC_poll();
    return value;
}

u16 PC_read16(u32 address)
{
    if (!PC_isHardware(address)) {
        spin();
        return *(u16*)address;
    }
    if (isCp(address))
        return cp.halves[(address - CP_START) / 2];
    u16 value = PCH_read16(address);
    PC_poll();
    return value;
}

u32 PC_read32(u32 address)
{
    if (!PC_isHardware(address)) {
        spin();
        return *(u32*)address;
    }
    if (isCp(address))
        return cp.words[(address - CP_START) / 4];
    u32 value = PCH_read32(address);
    PC_poll();
    return value;
}

u64 PC_read64(u32 address)
{
    if (!PC_isHardware(address)) {
        spin();
        return *(u64*)address;
    }
    if (isCp(address))
        return cp.longs[(address - CP_START) / 8];
    u32 low = PCH_read32(address);
    u64 value = (u64)PCH_read32(address + 4) << 32 | low;
    PC_poll();
    return value;
}

void PC_write8(u32 address, u8 value)
{
    if (!PC_isHardware(address)) {
        *(u8*)address = value;
        return;
    }
    PCH_write8(address, value);
    PC_poll();
}

void PC_write16(u32 address, u16 value)
{
    if (!PC_isHardware(address)) {
        *(u16*)address = value;
        return;
    }
    if (isCp(address)) {
        cp.halves[(address - CP_START) / 2] = value;
        cpWritten(address);
        return;
    }
    PCH_write16(address, value);
    PC_poll();
}

void PC_write32(u32 address, u32 value)
{
    if (!PC_isHardware(address)) {
        *(u32*)address = value;
        return;
    }
    if (isCp(address)) {
        cp.words[(address - CP_START) / 4] = value;
        cpWritten(address);
        return;
    }
    PCH_write32(address, value);
    PC_poll();
}

void PC_write64(u32 address, u64 value)
{
    if (!PC_isHardware(address)) {
        *(u64*)address = value;
        return;
    }
    if (isCp(address)) {
        cp.longs[(address - CP_START) / 8] = value;
        cpWritten(address);
        return;
    }
    PCH_write32(address, (u32)value);
    PCH_write32(address + 4, value >> 32);
    PC_poll();
}

void PC_halt()
{
    PCH_halt();
    PC_poll();
}

void PC_wait(u32 cycles)
{
    PCH_wait(cycles);
    PC_poll();
}

void PC_reset(u32 parameter) { PCH_reset(parameter); }
void PC_stop(const char* why) { PCH_stop(why); }
void PC_log(const char* text) { PCH_log(text); }

// ---------------------------------------------------------------- division, as decomp/src/Runtime/Division.cpp has it

extern "C" {
u32 PC_sdiv32(u32 a, u32 b) { return b == 0 ? a : b == 0xFFFFFFFF ? 0 - a : (u32)((s32)a / (s32)b); }
u32 PC_srem32(u32 a, u32 b) { return b == 0 || b == 0xFFFFFFFF ? 0 : (u32)((s32)a % (s32)b); }
u32 PC_udiv32(u32 a, u32 b) { return b == 0 ? a : a / b; }
u32 PC_urem32(u32 a, u32 b) { return b == 0 ? 0 : a % b; }
u64 PC_udiv64(u64 a, u64 b) { return b == 0 ? a : a / b; }
u64 PC_urem64(u64 a, u64 b) { return b == 0 ? a : a % b; }
s64 PC_srem64(s64 a, s64 b) { return b == 0 ? a : b == -1 ? 0 : a % b; }

s64 PC_sdiv64(s64 a, s64 b)
{
    if (b == 0)
        return a;
    if (b == -1)
        return a == -0x80000000ll ? a : 0 - (u64)a;
    return a / b;
}
}
