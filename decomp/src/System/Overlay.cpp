#include "Net/Net.hpp"
#include "System/FS.hpp"

namespace FS {
namespace Overlay {

void initLoadedOverlayTable()
{
    for (u32 i = 0; i < 16; i++) {
        loadedOverlays[i].id = FS_NO_OVERLAY;
        loadedOverlays[i].start = 0;
        loadedOverlays[i].size = 0;
    }
}

void untrack(u32 overlayID)
{
    Entry* found = NULL;
    for (u32 i = 0; i < 16; i++) {
        if (loadedOverlays[i].id == overlayID) {
            found = &loadedOverlays[i];
            found->refCount--;
        }
    }
    if (found == NULL)
        OS_Terminate();
}

void load(u32 overlayID)
{
    if (trackAndLoad(overlayID))
        return;
    if (OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT)
        OS_ExitThread();
    else
        OS_Terminate();
}

bool trackAndLoad(u32 overlayID)
{
    Entry* free = NULL;
    for (u32 i = 0; i < 16; i++) {
        Entry& entry = loadedOverlays[i];
        if (entry.id == overlayID) {
            entry.refCount++;
            return true;
        }
        if (entry.id == FS_NO_OVERLAY && free == NULL)
            free = &entry;
    }

    FSOverlayInfo info;
    Internal::loadOverlayInfo(&info, MI_PROCESSOR_ARM9, overlayID);
    if (Net::isWirelessBroken())
        return false;
    FS_GetOverlayFileID(&info);
    u32 start = (u32)info.ram_address;
    u32 size = info.ram_size + info.bss_size;

    // What is in its place and not needed any longer goes.
    for (u32 i = 0; i < 16; i++) {
        Entry& entry = loadedOverlays[i];
        if (entry.id == overlayID || entry.id == FS_NO_OVERLAY)
            continue;
        if (entry.start + entry.size <= start || start + size <= entry.start)
            continue;
        if (entry.refCount != 0) {
            OS_Terminate();
            continue;
        }
        Internal::unloadOverlay(MI_PROCESSOR_ARM9, entry.id);
        Internal::loadOverlayInfo(&info, MI_PROCESSOR_ARM9, entry.id);
        if (Net::isWirelessBroken())
            return false;
        flush(&info);
        entry.id = FS_NO_OVERLAY;
        entry.start = 0;
        entry.size = 0;
        if (free == NULL)
            free = &entry;
    }

    if (free != NULL) {
        free->id = overlayID;
        free->start = start;
        free->size = size;
        free->refCount++;
    }
    BOOL loaded = Internal::loadOverlay(MI_PROCESSOR_ARM9, overlayID);
    Net::isWirelessBroken();
    return loaded != 0;
}

void flush(FSOverlayInfo* info)
{
    u8* start = info->ram_address;
    u32 size = info->ram_size + info->bss_size;
    IC_InvalidateRange(start, size);
    DC_InvalidateRange(start, size);
}

}
}
