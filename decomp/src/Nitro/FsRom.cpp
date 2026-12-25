#include "Nitro/Card.hpp"
#include "Nitro/FsInternal.hpp"

// The card as an archive. A program that came from another console has none.

#define NO_FILE_INDEX 0xFFFF

extern "C" {
void FSi_OnRomReadDone(void* archive);
s32 FSi_ReadRomCallback(FSArchive* archive, void* to, u32 from, u32 size);
s32 FSi_WriteRomCallback(FSArchive* archive, const void* from, u32 to, u32 size);
s32 FSi_RomArchiveProc(FSFile* file, s32 command);
s32 FSi_ReadDummyCallback(FSArchive* archive, void* to, u32 from, u32 size);
s32 FSi_EmptyArchiveProc_0(FSFile* file, s32 command);

s32 FSi_CardLockID;
u32 FSi_RomDmaChannel;
FSOverlayTable FSi_OverlayTableARM9;
FSOverlayTable FSi_OverlayTableARM7;
FSArchive FSi_RomArchive;
}

BOOL FS_CreateFileFromRom(FSFile* file, u32 offset, u32 size)
{
    return FS_OpenFileDirect(file, &FSi_RomArchive, offset, offset + size, NO_FILE_INDEX);
}

static inline bool isValid(u32 offset)
{
    return offset != 0xFFFFFFFF && offset != 0;
}

void FSi_InitRom(u32 dmaChannel)
{
    FSi_RomDmaChannel = dmaChannel;
    FSi_CardLockID = OS_GetLockID();
    FSi_OverlayTableARM9.entries = NULL;
    FSi_OverlayTableARM9.size = 0;
    FSi_OverlayTableARM7.entries = NULL;
    FSi_OverlayTableARM7.size = 0;
    CARD_Init();
    FS_InitArchive(&FSi_RomArchive);
    FS_RegisterArchiveName(&FSi_RomArchive, "rom", 3);

    if (OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT) {
        FSi_OverlayTableARM9.entries = FS_NO_OVERLAY_TABLE;
        FSi_OverlayTableARM9.size = 0;
        FSi_OverlayTableARM7.entries = FS_NO_OVERLAY_TABLE;
        FSi_OverlayTableARM7.size = 0;
        FS_SetArchiveProc(&FSi_RomArchive, FSi_EmptyArchiveProc_0, FS_ARCHIVE_PROC_ALL);
        FS_LoadArchive(&FSi_RomArchive, 0, 0, 0, 0, 0, (void*)FSi_ReadDummyCallback, (void*)FSi_WriteRomCallback);
        return;
    }
    FS_SetArchiveProc(&FSi_RomArchive, FSi_RomArchiveProc,
                      FS_COMMAND_BIT(FS_COMMAND_WRITEFILE) | FS_COMMAND_BIT(FS_COMMAND_ACTIVATE)
                      | FS_COMMAND_BIT(FS_COMMAND_IDLE));
    const FSRomTables* tables = FS_ROM_TABLES;
    if (isValid(tables->fnt.offset) && isValid(tables->fat.offset))
        FS_LoadArchive(&FSi_RomArchive, 0, tables->fat.offset, tables->fat.size, tables->fnt.offset, tables->fnt.size,
                       (void*)FSi_ReadRomCallback, (void*)FSi_WriteRomCallback);
}

s32 FSi_EmptyArchiveProc_0(FSFile*, s32)
{
    return FS_RESULT_UNSUPPORTED;
}

s32 FSi_ReadDummyCallback(FSArchive*, void*, u32, u32)
{
    return FS_RESULT_FAILURE;
}

s32 FSi_RomArchiveProc(FSFile*, s32 command)
{
    switch (command) {
    case FS_COMMAND_ACTIVATE:
        CARD_LockRom(FSi_CardLockID);
        return FS_RESULT_SUCCESS;
    case FS_COMMAND_IDLE:
        CARD_UnlockRom(FSi_CardLockID);
        return FS_RESULT_SUCCESS;
    case FS_COMMAND_WRITEFILE:
        return FS_RESULT_UNSUPPORTED;
    default:
        return FS_RESULT_PROC_UNKNOWN;
    }
}

s32 FSi_WriteRomCallback(FSArchive*, const void*, u32, u32)
{
    return FS_RESULT_FAILURE;
}

s32 FSi_ReadRomCallback(FSArchive* archive, void* to, u32 from, u32 size)
{
    CARDi_ReadRom(FSi_RomDmaChannel, from, to, size, FSi_OnRomReadDone, archive, true);
    return FS_RESULT_PROC_ASYNC;
}

void FSi_OnRomReadDone(void* archive)
{
    FS_NotifyArchiveAsyncEnd((FSArchive*)archive, FS_RESULT_SUCCESS);
}
