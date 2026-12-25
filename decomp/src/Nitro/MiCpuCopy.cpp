#include "Nitro/Mi.hpp"

// The original is assembly that copies as many registers at once as it can. The sizes are signed there, and what lies
// between two copies that overlap isn't the same here.

struct MIiBlock {
    u32 words[8];
};

void MIi_CpuClear16(u16 value, void* to, u32 size)
{
    for (s32 i = 0; i < (s32)size; i += 2)
        *(u16*)((u8*)to + i) = value;
}

void MIi_CpuCopy16(const void* from, void* to, u32 size)
{
    for (s32 i = 0; i < (s32)size; i += 2)
        *(u16*)((u8*)to + i) = *(const u16*)((const u8*)from + i);
}

void MIi_CpuClear32(u32 value, void* to, u32 size)
{
    s32 end = (s32)to + size;
    for (u32* word = (u32*)to; (s32)word < end; word++)
        *word = value;
}

void MIi_CpuCopy32(const void* from, void* to, u32 size)
{
    s32 end = (s32)to + size;
    const u32* source = (const u32*)from;
    for (u32* word = (u32*)to; (s32)word < end; word++)
        *word = *source++;
}

void MIi_CpuSend32(const void* from, volatile u32* to, u32 size)
{
    s32 end = (s32)from + size;
    for (const u32* word = (const u32*)from; (s32)word < end; word++)
        *to = *word;
}

void MIi_CpuClearFast(u32 value, void* to, u32 size)
{
    s32 end = (s32)to + size;
    s32 blockEnd = (s32)to + (size & ~(sizeof(MIiBlock) - 1));
    u32* word = (u32*)to;
    while ((s32)word < blockEnd) {
        for (s32 i = 0; i < 8; i++)
            *word++ = value;
    }
    while ((s32)word < end)
        *word++ = value;
}

void MIi_CpuCopyFast(const void* from, void* to, u32 size)
{
    s32 end = (s32)to + size;
    s32 blockEnd = (s32)to + (size & ~(sizeof(MIiBlock) - 1));
    const u32* source = (const u32*)from;
    u32* word = (u32*)to;
    for (; (s32)word < blockEnd; word += 8, source += 8)
        *(MIiBlock*)word = *(const MIiBlock*)source;
    while ((s32)word < end)
        *word++ = *source++;
}

template <s32 COUNT>
static inline void copyWords(const void* from, void* to)
{
    const u32* source = (const u32*)from;
    u32* word = (u32*)to;
    for (s32 i = 0; i < COUNT; i++)
        word[i] = source[i];
}

void MI_Copy32B(const void* from, void* to)
{
    copyWords<8>(from, to);
}

void MI_Copy36B(const void* from, void* to)
{
    copyWords<9>(from, to);
}

void MI_Copy48B(const void* from, void* to)
{
    copyWords<12>(from, to);
}

void MI_Copy64B(const void* from, void* to)
{
    copyWords<16>(from, to);
}

// The video memory can't be written by single bytes, so these two always write pairs or words.

static inline u8 readByte(u32 address)
{
    u16 pair = *(const u16*)(address & ~1);
    return address & 1 ? pair >> 8 : pair;
}

static inline void writeByte(u32 address, u8 value)
{
    volatile u16* pair = (volatile u16*)(address & ~1);
    if (address & 1)
        *pair = (*pair & 0xFF) | value << 8;
    else
        *pair = (*pair & 0xFF00) | value;
}

void MI_CpuFill8(void* to, u8 value, u32 size)
{
    u32 address = (u32)to;
    if (size == 0)
        return;
    if (address & 1) {
        writeByte(address, value);
        address++;
        size--;
    }
    u32 values = value * 0x01010101;
    if (size >= 2 && (address & 2)) {
        *(volatile u16*)address = values;
        address += 2;
        size -= 2;
    }
    if (size >= 4) {
        u32 end = address + (size & ~3);
        do {
            *(u32*)address = values;
            address += 4;
        } while (address < end);
    }
    if (size & 2) {
        *(volatile u16*)address = values;
        address += 2;
    }
    if (size & 1)
        writeByte(address, value);
}

void MI_CpuCopy8(const void* from, void* to, u32 size)
{
    u32 source = (u32)from;
    u32 address = (u32)to;
    if (size == 0)
        return;
    if (address & 1) {
        writeByte(address, readByte(source));
        source++;
        address++;
        size--;
    }
    if (size == 0)
        return;

    if (source & 1) {
        const u16* next = (const u16*)(source & ~1);
        u32 pair = *next++ >> 8;
        for (; size >= 2; size -= 2, address += 2) {
            pair |= *next++ << 8;
            *(volatile u16*)address = pair;
            pair >>= 16;
        }
        if (size & 1)
            writeByte(address, pair);
        return;
    }

    if ((address ^ source) & 2) {
        if (size >= 2) {
            u32 end = address + (size & ~1);
            do {
                *(volatile u16*)address = *(const u16*)source;
                source += 2;
                address += 2;
            } while (address < end);
        }
    } else {
        if (size >= 2 && (address & 2)) {
            *(volatile u16*)address = *(const u16*)source;
            source += 2;
            address += 2;
            size -= 2;
        }
        if (size >= 4) {
            u32 end = address + (size & ~3);
            do {
                *(u32*)address = *(const u32*)source;
                source += 4;
                address += 4;
            } while (address < end);
        }
        if (size & 2) {
            *(volatile u16*)address = *(const u16*)source;
            source += 2;
            address += 2;
        }
    }
    if (size & 1)
        writeByte(address, readByte(source));
}

void MI_Zero36B(void* to)
{
    u32* words = (u32*)to;
    for (s32 i = 0; i < 9; i++)
        words[i] = 0;
}
