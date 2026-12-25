#pragma once

// What the parts of the file system library share. An archive does one command after the other; each waits in the FSFile
// that it is for.
#include "Nitro/Fs.hpp"

#define FS_FILE_STAT_CANCEL 2
#define FS_FILE_STAT_SYNC 4                 // its thread waits, and does the work itself when it is its turn
#define FS_FILE_STAT_ASYNC 8
#define FS_FILE_STAT_IS_FILE 0x10
#define FS_FILE_STAT_IS_DIR 0x20
#define FS_FILE_STAT_OPERATING 0x40         // it is its turn

#define FS_ARCHIVE_REGISTERED 1
#define FS_ARCHIVE_LOADED 2
#define FS_ARCHIVE_SUSPEND 8
#define FS_ARCHIVE_RUNNING 0x10
#define FS_ARCHIVE_CANCELING 0x20           // files with FS_FILE_STAT_CANCEL
#define FS_ARCHIVE_SUSPENDING 0x40          // after the command under way
#define FS_ARCHIVE_UNLOADING 0x80
#define FS_ARCHIVE_IS_ASYNC 0x100           // what somebody else does right now, for whom
#define FS_ARCHIVE_IS_SYNC 0x200

#define FS_COMMAND_BIT(command) (1 << (command))

// These give an FSResult. Offsets are in the archive.
typedef s32 (*FSReadFunction)(FSArchive* archive, void* to, u32 from, u32 size);
typedef s32 (*FSWriteFunction)(FSArchive* archive, const void* from, u32 to, u32 size);

struct FSCommandList {
    FSFile* prev;                           // the two as in FSFile
    FSFile* next;
};

struct FSArchive {
    u32 name;                               // up to 3 characters, the first in the lowest byte
    FSArchive* next;
    FSArchive* prev;
    OSThreadQueue syncQueue;                // until FS_ARCHIVE_IS_SYNC is off
    OSThreadQueue suspendQueue;
    u32 flags;
    FSCommandList list;
    u32 base;
    u32 fat;
    u32 fatSize;
    u32 fnt;
    u32 fntSize;
    u32 fatOriginal;
    u32 fntOriginal;
    void* tableMemory;
    FSReadFunction readFunc;
    FSWriteFunction writeFunc;
    FSReadFunction tableFunc;               // for the names and places of the files
    FSArchiveProc proc;
    u32 procFlags;
};
CHECK_SIZEOF(FSArchive, 0x5C);

struct FSDirPos {
    FSArchive* arc;
    u16 own_id;                             // 0 is the root
    u16 index;                              // of the next file
    u32 pos;                                // of the next name, or 0 for the start
};

// An FSFile that walks through a directory has this from own_id on.
struct FSDirState {
    FSDirPos pos;
    u32 parent;                             // the root has the number of directories here
};

#define FS_NAME_MAX 0x7F

struct FSDirEntry {
    union {
        FSFileID file;
        FSDirPos dir;
    } id;
    BOOL isDirectory;
    u32 nameLength;
    char name[FS_NAME_MAX + 1];
};
CHECK_SIZEOF(FSDirEntry, 0x94);

// What the commands take, in an FSFile from readTo on.
struct FSReadDirArgs {
    FSDirEntry* entry;
    BOOL skipName;                          // only its length
};
struct FSFindPathArgs {
    FSDirPos start;
    const char* path;
    BOOL isDir;
    void* result;                           // FSDirPos or FSFileID
};
struct FSGetPathArgs {
    char* buffer;                           // NULL: only the length
    u32 size;
    u16 length;                             // with the end; 0: not known yet
    u16 dirID;                              // where the file is, when the length is known
};
struct FSOpenDirectArgs {
    u32 top;
    u32 bottom;
    u32 index;                              // the file's number, or an invalid one
};

template <typename T>
inline T& FSi_GetArgs(FSFile* file)
{
    return *(T*)&file->readTo;
}

inline FSDirState& FSi_GetDir(FSFile* file)
{
    return *(FSDirState*)&file->own_id;
}

// A table of overlays in memory, which is used instead of the card's.
struct FSOverlayTable {
    const u8* entries;
    u32 size;
};
#define FS_NO_OVERLAY_TABLE ((const u8*)-1)     // and none on a card either

struct FSTableReader {
    FSArchive* arc;
    u32 pos;
};

extern "C" {
s32 FSi_TranslateCommand(FSFile* file, s32 command);
void FSi_ReleaseCommand(FSFile* file, s32 result);
void FSi_ReadTable(FSTableReader* reader, void* to, u32 size);
s32 FSi_SeekDirDirect(FSFile* file, u32 id);
s32 FSi_StrNICmp(const char* a, const char* b, u32 length);

BOOL FSi_SendCommand(FSFile* file, s32 command);
BOOL FSi_ExecuteSyncCommand(FSFile* file);
void FSi_ExecuteAsyncCommand(FSFile* file);
FSFile* FSi_NextCommand(FSArchive* archive);        // starts the next one; NULL: there is none, or a thread waits for it
u32 FSi_GetPackedName(const char* name, s32 length);
BOOL FS_SuspendArchive(FSArchive* archive);         // these two: whether it was running before
BOOL FS_ResumeArchive(FSArchive* archive);

extern FSArchive* FSi_ArchiveList;
extern FSDirPos FSi_CurrentDir;

extern u32 FSi_RomDmaChannel;
extern FSOverlayTable FSi_OverlayTableARM9;
extern FSOverlayTable FSi_OverlayTableARM7;

BOOL FS_WaitAsync(FSFile* file);
BOOL FS_OpenFileDirect(FSFile* file, FSArchive* archive, u32 top, u32 bottom, u32 index);
void FSi_InitRom(u32 dmaChannel);

extern FSArchive FSi_RomArchive;            // the card

// What FS_LoadOverlay does in two steps, and FS_UnloadOverlay in one.
BOOL FS_LoadOverlayImage(FSOverlayInfo* info);
void FS_StartOverlay(FSOverlayInfo* info);
BOOL FS_UnloadOverlayImage(FSOverlayInfo* info);
void FS_EndOverlay(FSOverlayInfo* info);
void FS_ClearOverlayImage(FSOverlayInfo* info);
}
