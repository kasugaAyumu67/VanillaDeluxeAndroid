// ov010
#include "Game/ObjectMemory.hpp"
#include "Game/Stage.hpp"

ObjectMemory::Entry ObjectMemory::entries[ENTRY_COUNT];

void ObjectMemory::store(fx32 x, fx32 y, u32 value)
{
    u8 area = Stage::loadedArea;
    u16 pixelX = x >> 12;
    u16 pixelY = y >> 12;
    s32 freeEntry = ENTRY_COUNT;
    for (s32 i = 0; i < ENTRY_COUNT; i++) {
        Entry& entry = entries[i];
        if (area == entry.area && pixelX == entry.x && pixelY == entry.y) {
            entry.value = value;
            return;
        }
        if (entry.area == NO_AREA)
            freeEntry = i;
    }
    if (freeEntry < ENTRY_COUNT) {
        entries[freeEntry].area = area;
        entries[freeEntry].x = pixelX;
        entries[freeEntry].y = pixelY;
        entries[freeEntry].value = value;
    }
}

u32 ObjectMemory::load(fx32 x, fx32 y)
{
    u8 area = Stage::loadedArea;
    for (s32 i = 0; i < ENTRY_COUNT; i++) {
        const Entry& entry = entries[i];
        if (area == entry.area && (u16)(x >> 12) == entry.x && (u16)(y >> 12) == entry.y)
            return entry.value;
    }
    return 0;
}

void ObjectMemory::clear()
{
    for (s32 i = 0; i < ENTRY_COUNT; i++) {
        entries[i].area = NO_AREA;
        entries[i].x = 0;
        entries[i].y = 0;
        entries[i].value = 0;
    }
}
