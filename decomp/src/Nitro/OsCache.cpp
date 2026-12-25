#include "Nitro/Cp15.hpp"
#include "Nitro/Mi.hpp"

// The caches: DC for data, IC for instructions. Other hardware doesn't see what is only in a cache: it has to be stored
// before something else reads it, and invalidated after something else has written.

static inline u32 getLine(const void* address)
{
    return (u32)address & ~(CP15_CACHE_LINE_SIZE - 1);
}

void DC_InvalidateAll()
{
    CP15_InvalidateDataCache();
}

void DC_StoreAll()
{
    u32 set = 0;
    do {
        for (s32 line = 0; line < CP15_DATA_CACHE_SET_SIZE; line += CP15_CACHE_LINE_SIZE)
            CP15_StoreDataSet(set | line);
        set += CP15_DATA_CACHE_SET;
    } while (set != 0);
}

void DC_FlushAll()
{
    u32 set = 0;
    do {
        for (s32 line = 0; line < CP15_DATA_CACHE_SET_SIZE; line += CP15_CACHE_LINE_SIZE) {
            CP15_WaitWriteBufferEmpty();
            CP15_FlushDataSet(set | line);
        }
        set += CP15_DATA_CACHE_SET;
    } while (set != 0);
}

void DC_InvalidateRange(void* start, u32 size)
{
    s32 end = (s32)start + size;
    s32 address = getLine(start);
    do {
        CP15_InvalidateDataLine(address);
        address += CP15_CACHE_LINE_SIZE;
    } while (address < end);
}

void DC_StoreRange(const void* start, u32 size)
{
    s32 end = (s32)start + size;
    s32 address = getLine(start);
    do {
        CP15_StoreDataLine(address);
        address += CP15_CACHE_LINE_SIZE;
    } while (address < end);
}

void DC_FlushRange(const void* start, u32 size)
{
    s32 end = (s32)start + size;
    s32 address = getLine(start);
    do {
        CP15_WaitWriteBufferEmpty();
        CP15_FlushDataLine(address);
        address += CP15_CACHE_LINE_SIZE;
    } while (address < end);
}

void DC_WaitWriteBufferEmpty()
{
    CP15_WaitWriteBufferEmpty();
}

void IC_InvalidateAll()
{
    CP15_InvalidateInstructionCache();
}

void IC_InvalidateRange(void* start, u32 size)
{
    s32 end = (s32)start + size;
    s32 address = getLine(start);
    do {
        CP15_InvalidateInstructionLine(address);
        address += CP15_CACHE_LINE_SIZE;
    } while (address < end);
}
