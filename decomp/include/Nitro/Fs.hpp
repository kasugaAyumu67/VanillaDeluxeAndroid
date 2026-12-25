#pragma once

// The parts of the DS SDK's file system library, and of the NITRO-System's archives, the game's code uses.
#include "Nitro/Fnd.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"

struct FSArchive;

#define FS_DMA_NOT_USE ((u32)-1)

struct FSFileID {
    FSArchive* arc;
    u32 file_id;
};

struct FSFile {
    FSFile* prev;           // in its archive's queue of commands
    FSFile* next;
    FSArchive* arc;
    u32 stat;
    s32 command;            // FSCommand
    s32 error;              // of the last command: 0 is success
    OSThreadQueue queue;
    u32 own_id;
    u32 top;                // where the file is in its archive
    u32 bottom;
    u32 pos;
    u8* readTo;             // of the command under way
    u32 readAsked;
    u32 readSize;           // to the end of the file at most
    u32 words[3];
};
CHECK_SIZEOF(FSFile, 0x48);
#define FS_FILE_STAT_BUSY 1

enum FSSeek { FS_SEEK_SET, FS_SEEK_CUR, FS_SEEK_END };
enum FSCommand {
    FS_COMMAND_READFILE,
    FS_COMMAND_WRITEFILE,
    FS_COMMAND_SEEKDIR,
    FS_COMMAND_READDIR,
    FS_COMMAND_FINDPATH,
    FS_COMMAND_GETPATH,
    FS_COMMAND_OPENFILEFAST,
    FS_COMMAND_OPENFILEDIRECT,
    FS_COMMAND_CLOSEFILE,
    FS_COMMAND_ACTIVATE,        // for FSArchiveProc: work begins, and is over
    FS_COMMAND_IDLE,
    FS_COMMAND_INVALID = 14
};
enum FSResult {
    FS_RESULT_SUCCESS,
    FS_RESULT_FAILURE,
    FS_RESULT_BUSY,
    FS_RESULT_CANCELED,
    FS_RESULT_UNSUPPORTED,
    FS_RESULT_ERROR,
    FS_RESULT_PROC_ASYNC,       // under way: FS_NotifyArchiveAsyncEnd gives the result
    FS_RESULT_PROC_DEFAULT,
    FS_RESULT_PROC_UNKNOWN      // the library does it
};
// Takes the commands for the files of an archive in place of the library. The flags for FS_SetArchiveProc: a bit for each.
typedef s32 (*FSArchiveProc)(FSFile* file, s32 command);
#define FS_ARCHIVE_PROC_ALL ((u32)-1)

struct FSRomRegion {
    u32 offset;
    u32 size;
};
struct FSRomTables {            // in the header of a program, from 0x40 on
    FSRomRegion fnt;            // the files' names
    FSRomRegion fat;            // where they are
    FSRomRegion overlays[2];    // by MIProcessor
};
#define FS_ROM_TABLES ((const FSRomTables*)0x027FFE40)      // of the card

struct FSOverlayInfo {
    u32 id;
    u8* ram_address;
    u32 ram_size;
    u32 bss_size;           // zeroed memory after it
    void* sinit_init;
    void* sinit_init_end;
    u32 file_id;
    u32 compressed;
    MIProcessor target;
    u32 rom_offset;
    u32 rom_size;
};
CHECK_SIZEOF(FSOverlayInfo, 0x2C);

struct NNSFndArchiveFat {               // where the files of an archive are
    NNSBinaryBlock block;
    u16 fileCount;
    u16 reserved;
    struct {
        u32 top;                        // from the start of the image
        u32 bottom;
    } files[1];
};

struct NNSFndArchive {                  // files in one file in memory, that the file system can open
    u32 fsArchive[23];                  // FSArchive
    NNSBinaryFile* binary;
    NNSFndArchiveFat* fat;
    u8* image;                          // the files' contents
    u32 unk68[2];
};
CHECK_SIZEOF(NNSFndArchive, 0x70);

extern "C" {
void FS_Init(u32 dmaChannel);
void FS_InitArchive(FSArchive* archive);
BOOL FS_RegisterArchiveName(FSArchive* archive, const char* name, u32 length);
void FS_ReleaseArchiveName(FSArchive* archive);
BOOL FS_LoadArchive(FSArchive* archive, u32 base, u32 fat, u32 fatSize, u32 fnt, u32 fntSize, void* readFunc, void* writeFunc);
BOOL FS_UnloadArchive(FSArchive* archive);
FSArchive* FS_FindArchive(const char* name, s32 length);
void FS_SetArchiveProc(FSArchive* archive, FSArchiveProc proc, u32 flags);
void FS_NotifyArchiveAsyncEnd(FSArchive* archive, s32 result);
void FS_AttachOverlayTable(MIProcessor target, const void* table, u32 size);
BOOL FS_ChangeDir(const char* path);
BOOL FS_ConvertPathToFileID(FSFileID* id, const char* path);
void FS_InitFile(FSFile* file);
BOOL FS_OpenFile(FSFile* file, const char* path);
BOOL FS_OpenFileFast(FSFile* file, FSFileID id);
BOOL FS_CloseFile(FSFile* file);
s32 FS_ReadFile(FSFile* file, void* to, s32 size);
s32 FS_ReadFileAsync(FSFile* file, void* to, s32 size);
BOOL FS_SeekFile(FSFile* file, s32 offset, FSSeek from);
BOOL FS_CreateFileFromRom(FSFile* file, u32 offset, u32 size);      // any part of the card

BOOL FS_LoadOverlayInfo(FSOverlayInfo* info, MIProcessor target, u32 id);
FSFileID FS_GetOverlayFileID(const FSOverlayInfo* info);
BOOL FS_LoadOverlay(MIProcessor target, u32 id);
BOOL FS_UnloadOverlay(MIProcessor target, u32 id);

BOOL NNS_FndMountArchive(NNSFndArchive* archive, const char* name, void* binary);
BOOL NNS_FndUnmountArchive(NNSFndArchive* archive);
void* NNS_FndGetArchiveFileByIndex(NNSFndArchive* archive, u32 index);
BOOL NNS_FndOpenArchiveFileByIndex(FSFile* file, NNSFndArchive* archive, u32 index);
}

inline u32 FS_GetLength(const FSFile* file)
{
    return file->bottom - file->top;
}
