#include "Host.hpp"
#include "Nitro/Mi.hpp"

// decomp/src/Nitro/MiCpuCopy.cpp, for memory that may be the hardware's (palettes, video memory, sprites, registers).

static inline bool isHardware(const void* from, const void* to) { return PC_isHardware((u32)from) || PC_isHardware((u32)to); }

void MIi_CpuClear16(u16 value, void* to, u32 size)
{
    if ((s32)size <= 0)
        return;
    if (PC_isHardware((u32)to)) {
        PCH_fill(value, (u32)to, size, 2);
        PC_poll();
        return;
    }
    for (u32 i = 0; i < size; i += 2)
        *(u16*)((u8*)to + i) = value;
}

void MIi_CpuCopy16(const void* from, void* to, u32 size)
{
    if ((s32)size <= 0)
        return;
    if (isHardware(from, to)) {
        PCH_copy((u32)from, (u32)to, size, 2);
        PC_poll();
        return;
    }
    for (u32 i = 0; i < size; i += 2)
        *(u16*)((u8*)to + i) = *(const u16*)((const u8*)from + i);
}

void MIi_CpuClear32(u32 value, void* to, u32 size)
{
    if ((s32)size <= 0)
        return;
    if (PC_isHardware((u32)to)) {
        PCH_fill(value, (u32)to, size, 4);
        PC_poll();
        return;
    }
    for (u32 i = 0; i < size; i += 4)
        *(u32*)((u8*)to + i) = value;
}

void MIi_CpuCopy32(const void* from, void* to, u32 size)
{
    if ((s32)size <= 0)
        return;
    if (isHardware(from, to)) {
        PCH_copy((u32)from, (u32)to, size, 4);
        PC_poll();
        return;
    }
    for (u32 i = 0; i < size; i += 4)
        *(u32*)((u8*)to + i) = *(const u32*)((const u8*)from + i);
}

void MIi_CpuSend32(const void* from, volatile u32* to, u32 size)
{
    if ((s32)size <= 0)
        return;
    PCH_send((u32)from, (u32)to, size);
    PC_poll();
}

void MIi_CpuClearFast(u32 value, void* to, u32 size) { MIi_CpuClear32(value, to, size); }
void MIi_CpuCopyFast(const void* from, void* to, u32 size) { MIi_CpuCopy32(from, to, size); }
void MI_Copy32B(const void* from, void* to) { MIi_CpuCopy32(from, to, 32); }
void MI_Copy36B(const void* from, void* to) { MIi_CpuCopy32(from, to, 36); }
void MI_Copy48B(const void* from, void* to) { MIi_CpuCopy32(from, to, 48); }
void MI_Copy64B(const void* from, void* to) { MIi_CpuCopy32(from, to, 64); }
void MI_Zero36B(void* to) { MIi_CpuClear32(0, to, 36); }

// Bytes. The video memory only takes pairs of them.

static inline u8 readByte(u32 address)
{
    if (!PC_isHardware(address))
        return *(const u8*)address;
    u32 pair = PCH_read16(address & ~1);
    return address & 1 ? pair >> 8 : pair;
}

static inline void writeByte(u32 address, u32 value)
{
    if (!PC_isHardware(address)) {
        *(u8*)address = value;
        return;
    }
    u32 pair = PCH_read16(address & ~1);
    PCH_write16(address & ~1, address & 1 ? (pair & 0xFF) | (value & 0xFF) << 8 : (pair & 0xFF00) | (value & 0xFF));
}

void MI_CpuFill8(void* to, u8 value, u32 size)
{
    u32 address = (u32)to;
    if (!PC_isHardware(address)) {
#ifdef __wasm__
        for (u8* d = (u8*)to; size != 0; size--)   // no rep stosb on wasm
            *d++ = value;
#else
        asm volatile("rep stosb" : "+D"(to), "+c"(size) : "a"(value) : "memory");
#endif
        return;
    }
    if (size != 0 && (address & 1)) {
        writeByte(address++, value);
        size--;
    }
    u32 values = value * 0x01010101u;
    if (size >= 2 && (address & 2)) {
        PCH_write16(address, values & 0xFFFF);
        address += 2;
        size -= 2;
    }
    if (size >= 4)
        PCH_fill(values, address, size & ~3, 4);
    address += size & ~3;
    if (size & 2) {
        PCH_write16(address, values & 0xFFFF);
        address += 2;
    }
    if (size & 1)
        writeByte(address, value);
    PC_poll();
}

#ifdef __wasm__
extern "C" void* memcpy(void* to, const void* from, u32 size);   // System.cpp
#endif

void MI_CpuCopy8(const void* from, void* to, u32 size)
{
    if (!isHardware(from, to)) {
#ifdef __wasm__
        memcpy(to, from, size);
#else
        asm volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(size) : : "memory");
#endif
        return;
    }
    u32 source = (u32)from;
    u32 address = (u32)to;
    if (size != 0 && (address & 1)) {
        writeByte(address++, readByte(source++));
        size--;
    }
    if (source & 1) {
        for (; size >= 2; size -= 2, address += 2, source += 2) {
            u32 pair = readByte(source) | readByte(source + 1) << 8;
            if (PC_isHardware(address))
                PCH_write16(address, pair);
            else
                *(u16*)address = pair;
        }
    } else if (size >= 2) {
        PCH_copy(source, address, size & ~1, 2);
        source += size & ~1;
        address += size & ~1;
    }
    if (size & 1)
        writeByte(address, readByte(source));
    PC_poll();
}
