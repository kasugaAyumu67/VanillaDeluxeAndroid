#include "Nitro/Dgt.hpp"
#include "Nitro/FsInternal.hpp"
#include "Runtime/Exception.hpp"

// Parts of the program that are loaded when they are needed. In a program that came from another console, each has to
// have the digest that it was built with.

#define OVERLAY_ENTRY_SIZE 0x20             // FSOverlayInfo without what the card doesn't have
#define OVERLAY_COUNT 131
#define OVERLAY_SIZE_MASK 0xFFFFFF          // of FSOverlayInfo::compressed: the compressed size
#define OVERLAY_COMPRESSED 0x01000000
#define OVERLAY_HAS_DIGEST 0x02000000
#define NO_FILE_INDEX 0xFFFFFFFF

struct FSDigest {
    u32 words[DGT_HASH2_DIGEST_SIZE / sizeof(u32)];
};

typedef void (*FSStaticInitializer)();

extern "C" {
u32 FSi_GetOverlayBinarySize(const FSOverlayInfo* info);
BOOL FSi_LoadOverlayInfoCore(FSOverlayInfo* info, MIProcessor target, u32 id, FSArchive* archive,
                             u32 offsetARM9, u32 sizeARM9, u32 offsetARM7, u32 sizeARM7);
BOOL FSi_CompareDigest(const FSDigest* digest, const void* data, u32 size);
void MIi_UncompressBackward(void* end);

// These four aren't in the source: they belong to this one build of the game.
extern const FSDigest FSi_OverlayTableDigest;
extern const FSDigest FSi_OverlayDigests[OVERLAY_COUNT];
extern const u8* FSi_DigestKey;
extern u32 FSi_DigestKeySize;
}

static inline FSOverlayTable* getTable(MIProcessor target)
{
    return target == MI_PROCESSOR_ARM9 ? &FSi_OverlayTableARM9 : &FSi_OverlayTableARM7;
}

// NULL: the card's again.
void FS_AttachOverlayTable(MIProcessor target, const void* table, u32 size)
{
    if (table != NULL && target == MI_PROCESSOR_ARM9) {
        BOOL mode = DGT_SetOverlayTableMode(true);
        if (!FSi_CompareDigest(&FSi_OverlayTableDigest, table, size))
            OS_Terminate();
        DGT_SetOverlayTableMode(mode);
    }
    FSOverlayTable* attached = getTable(target);
    u32 state = OS_DisableInterrupts();
    attached->entries = (const u8*)table;
    attached->size = size;
    OS_RestoreInterrupts(state);
}

BOOL FS_UnloadOverlay(MIProcessor target, u32 id)
{
    FSOverlayInfo info;
    return FS_LoadOverlayInfo(&info, target, id) && FS_UnloadOverlayImage(&info);
}

BOOL FS_LoadOverlay(MIProcessor target, u32 id)
{
    FSOverlayInfo info;
    if (!FS_LoadOverlayInfo(&info, target, id) || !FS_LoadOverlayImage(&info))
        return false;
    FS_StartOverlay(&info);
    return true;
}

BOOL FS_UnloadOverlayImage(FSOverlayInfo* info)
{
    FS_EndOverlay(info);
    return true;
}

// The static objects of the overlay: they are in it or, without an object, their destructors are.
static inline DestructorChain* takeDestructors(u32 start, u32 end)
{
    DestructorChain* first = NULL;
    DestructorChain* last = NULL;
    DestructorChain* previous = NULL;
    u32 state = OS_DisableInterrupts();
    DestructorChain* entry = __global_destructor_chain;
    while (entry != NULL) {
        DestructorChain* next = entry->next;
        u32 object = (u32)entry->object;
        u32 destructor = (u32)entry->destructor;
        if ((object == 0 && destructor >= start && destructor < end) || (object >= start && object < end)) {
            if (last != NULL)
                last->next = entry;
            else
                first = entry;
            if (entry == __global_destructor_chain)
                __global_destructor_chain = next;
            entry->next = NULL;
            last = entry;
            if (previous != NULL)
                previous->next = next;
        } else {
            previous = entry;
        }
        entry = next;
    }
    OS_RestoreInterrupts(state);
    return first;
}

// Until there are no more: a destructor may add some.
void FS_EndOverlay(FSOverlayInfo* info)
{
    while (true) {
        u32 start = (u32)info->ram_address;
        DestructorChain* entry = takeDestructors(start, start + info->ram_size + info->bss_size);
        if (entry == NULL)
            return;
        while (entry != NULL) {
            DestructorChain* next = entry->next;
            if (entry->destructor != NULL)
                ((ElementFunc)(void*)entry->destructor)(entry->object);
            entry = next;
        }
    }
}

void FS_StartOverlay(FSOverlayInfo* info)
{
    u32 size = FSi_GetOverlayBinarySize(info);
    if (OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT) {
        BOOL isOurs = false;
        if ((info->compressed & OVERLAY_HAS_DIGEST) && info->id < OVERLAY_COUNT)
            isOurs = FSi_CompareDigest(&FSi_OverlayDigests[info->id], info->ram_address, size);
        if (!isOurs) {
            MI_CpuClear8(info->ram_address, size);
            OS_Terminate();
            return;
        }
    }
    if (info->compressed & OVERLAY_COMPRESSED)
        MIi_UncompressBackward(info->ram_address + size);
    DC_FlushRange(info->ram_address, info->ram_size);
    for (FSStaticInitializer* func = (FSStaticInitializer*)info->sinit_init; func < info->sinit_init_end; func++) {
        if (*func != NULL)
            (*func)();
    }
}

BOOL FSi_CompareDigest(const FSDigest* digest, const void* data, u32 size)
{
    u8 key[64];
    FSDigest ours;
    MI_CpuClear8(&ours, sizeof(ours));
    MI_CpuCopy8(FSi_DigestKey, key, FSi_DigestKeySize);
    DGT_Hash2CalcHmac(&ours, data, size, key, FSi_DigestKeySize);
    for (u32 i = 0; i < sizeof(ours.words) / sizeof(u32); i++) {
        if (ours.words[i] != digest->words[i])
            return false;
    }
    return true;
}

BOOL FS_LoadOverlayImage(FSOverlayInfo* info)
{
    FSFile file;
    FS_InitFile(&file);
    if (!FS_OpenFileFast(&file, FS_GetOverlayFileID(info)))
        return false;
    u32 size = FSi_GetOverlayBinarySize(info);
    FS_ClearOverlayImage(info);
    if ((u32)FS_ReadFile(&file, info->ram_address, size) != size) {
        FS_CloseFile(&file);
        return false;
    }
    FS_CloseFile(&file);
    return true;
}

// Where the overlay is in the card's image.
static inline BOOL findOverlayFile(FSOverlayInfo* info, FSFile* file)
{
    if (!FS_OpenFileFast(file, FS_GetOverlayFileID(info)))
        return false;
    info->rom_offset = file->top;
    info->rom_size = file->bottom - file->top;
    FS_CloseFile(file);
    return true;
}

BOOL FS_LoadOverlayInfo(FSOverlayInfo* info, MIProcessor target, u32 id)
{
    const FSOverlayTable* table = getTable(target);
    if (table->entries == NULL) {
        const FSRomTables* tables = FS_ROM_TABLES;
        const FSRomRegion& arm9 = tables->overlays[MI_PROCESSOR_ARM9];
        const FSRomRegion& arm7 = tables->overlays[MI_PROCESSOR_ARM7];
        return FSi_LoadOverlayInfoCore(info, target, id, &FSi_RomArchive, arm9.offset, arm9.size, arm7.offset, arm7.size);
    }
    u32 offset = id * OVERLAY_ENTRY_SIZE;
    if (offset >= table->size)
        return false;
    MI_CpuCopy8(table->entries + offset, info, OVERLAY_ENTRY_SIZE);
    info->target = target;
    FSFile file;
    FS_InitFile(&file);
    return findOverlayFile(info, &file);
}

BOOL FSi_LoadOverlayInfoCore(FSOverlayInfo* info, MIProcessor target, u32 id, FSArchive* archive,
                             u32 offsetARM9, u32 sizeARM9, u32 offsetARM7, u32 sizeARM7)
{
    u32 table = target == MI_PROCESSOR_ARM9 ? offsetARM9 : offsetARM7;
    u32 size = target == MI_PROCESSOR_ARM9 ? sizeARM9 : sizeARM7;
    u32 offset = id * OVERLAY_ENTRY_SIZE;
    if (offset >= size)
        return false;
    FSFile file;
    FS_InitFile(&file);
    if (!FS_OpenFileDirect(&file, archive, table + offset, table + size, NO_FILE_INDEX))
        return false;
    if (FS_ReadFile(&file, info, OVERLAY_ENTRY_SIZE) != OVERLAY_ENTRY_SIZE) {
        FS_CloseFile(&file);
        return false;
    }
    FS_CloseFile(&file);
    info->target = target;
    return findOverlayFile(info, &file);
}

FSFileID FS_GetOverlayFileID(const FSOverlayInfo* info)
{
    FSFileID id;
    id.arc = &FSi_RomArchive;
    id.file_id = info->file_id;
    return id;
}

void FS_ClearOverlayImage(FSOverlayInfo* info)
{
    u32 size = info->ram_size + info->bss_size;
    IC_InvalidateRange(info->ram_address, size);
    DC_InvalidateRange(info->ram_address, size);
    MI_CpuClear8(info->ram_address + info->ram_size, size - info->ram_size);
}

u32 FSi_GetOverlayBinarySize(const FSOverlayInfo* info)
{
    return info->compressed & OVERLAY_COMPRESSED ? info->compressed & OVERLAY_SIZE_MASK : info->ram_size;
}
