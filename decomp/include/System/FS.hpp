#pragma once

#include "Nitro/Fs.hpp"
#include "System/Heap.hpp"

// The game's files. Code names them by a number of 32 bits, "extFileID": the lower half is the file, the upper half the
// one to take instead in Mario vs. Luigi, if any. Numbers from 0x8000 are files of an archive.
namespace FS {

#define FS_EXT_FILE_ID(file, vsFile) ((vsFile) << 16 | (file))
#define FS_FIRST_ARCHIVE_FILE 0x8000

enum ReadMode {
    READ_SAFE,                      // compressed files need no more memory than there is
    READ_FAST                       // compressed files are read whole
};
typedef void* (*ReadFunction)(FSFile* file, bool flush);

extern ReadFunction readFunctionTable[2];
extern u8 readMode;                 // ReadMode
extern u16 fileCount;
extern u16 fileIDOffset;            // where the game's files begin among those of the card
extern FSArchive* romArchive;
extern char lz77Mark[];
extern char romArchiveName[];

void init();
bool setFileCount(u16 count);
void setFileIDOffset(int set, u16 firstFileID);
void setupFileIDs();                // both, for the files on this card (ov001)
void setReadMode(ReadMode mode);
void setReadModeSafe();
void setReadModeFast();

u16 toFileID(u32 extFileID);
u16 getFileID(const char* path);
FSFileID getFileID(u32 fileID);

// These allocate from the current heap; give the file back with unloadFile. With flush, the file can go to video memory
// by DMA at once.
void* loadFile(u16 fileID);
void* loadFile(u16 fileID, bool flush);
void* loadExtFile(u32 extFileID);
void* loadExtFile(u32 extFileID, bool flush);
void* loadExtFileUnflushed(u32 extFileID);
void* loadFileLZ77(u32 extFileID);          // a compressed file without the mark "LZ77"
void unloadFile(void* file);

// These read it into memory that is there, and return how much they read.
s32 loadFile(const char* path, void* dest, s32 size);
s32 loadFile(FSFileID fileID, void* dest, s32 size);
s32 loadExtFile(u32 extFileID, void* dest);
s32 loadExtFile(u32 extFileID, void* dest, s32 size);
u32 loadFileLZ77(u32 extFileID, void* dest);

BOOL openFile(FSFile* file, u16 fileID);
void* readFile(FSFile* file, bool flush);
s32 readFile(FSFile* file, void* dest, s32 size);
void* readFileFast(FSFile* file, bool flush);
void* readFileSafe(FSFile* file, bool flush);

bool hasLZ77Header(void* data);
u32 getLZ77DecompressedSize(void* header);
u32 getDecompressedFileSize(u32 extFileID);
u32 getFileSize(u32 extFileID);

// From a file to video memory. "Cached" ones are in the cache already.
void loadBGPalette(u32 extFileID, u32 offset, bool compressed);
void loadBGSubPalette(u32 extFileID, u32 offset);
void loadBGExtPaletteCached(u32 extFileID, u32 offset);
void loadOBJPalette(u32 extFileID, u32 offset, bool compressed);
void loadOBJExtPalette(u32 extFileID, u32 offset, bool compressed);
void loadOBJExtPaletteCached(u32 extFileID, u32 offset);
void loadFileToOBJVram(u32 extFileID, u32 offset);

// The SDK's functions, which end the program's thread when a console without a card loses the connection.
namespace Internal {

extern const char* assertSource;
extern char openFileCrash[];         // what assert() is called with
extern char readFileCrash[];
extern char readFileFastCrash[];
extern char convertPathToFileIDCrash[];

BOOL unloadOverlay(MIProcessor target, u32 overlayID);
BOOL loadOverlay(MIProcessor target, u32 overlayID);
BOOL loadOverlayInfo(FSOverlayInfo* info, MIProcessor target, u32 overlayID);
s32 readFile(FSFile* file, void* dest, s32 size);
BOOL openFile(FSFile* file, const char* path);
BOOL openFile(FSFile* file, FSFileID fileID);
BOOL pathToFileID(FSFileID* fileID, const char* path);
void assert(const char* source);

}

// Code that is only in memory when it is needed.
namespace Overlay {

struct Entry {
    u32 id;
    u32 start;
    u32 size;
    u32 refCount;                   // 0: loaded, but may be replaced
};

#define FS_NO_OVERLAY 0xFFFFFFFF

extern Entry loadedOverlays[16];

void initLoadedOverlayTable();
void load(u32 overlayID);           // stops the program when it fails
bool trackAndLoad(u32 overlayID);
void untrack(u32 overlayID);        // not needed any longer
void flush(FSOverlayInfo* info);

}

// Files in one file, mounted as a whole.
namespace Archive {

enum ArchiveID {
    ARCHIVE_2D,
    ARCHIVE_BASEMENT,
    ARCHIVE_FIELD,
    ARCHIVE_FORT,
    ARCHIVE_ICE,
    ARCHIVE_INIT,
    ARCHIVE_PIPE,
    ARCHIVE_ENEMY,
    ARCHIVE_MENU_COMMON,
    ARCHIVE_MENU_TITLE,
    ARCHIVE_MESSAGE_COMMON,
    ARCHIVE_ARC0,
    ARCHIVE_BOMTHROW,               // the minigames', by the files' names
    ARCHIVE_CARD,
    ARCHIVE_CASINO,
    ARCHIVE_FLOWER_YOSHI,
    ARCHIVE_HANASAGASE,
    ARCHIVE_JUMP,
    ARCHIVE_MG_LUIGI_MODEL,
    ARCHIVE_MG_MARIO_MODEL,
    ARCHIVE_MG_COMMON,
    ARCHIVE_MG_ENTRY,
    ARCHIVE_MG_FLOWER,
    ARCHIVE_MG_LUIGI,
    ARCHIVE_MG_MENU_COMMON,
    ARCHIVE_MG_TERESA,
    ARCHIVE_MG_TRAMPOLINE,
    ARCHIVE_MGVS_COMMON,
    ARCHIVE_P_HEYHO,
    ARCHIVE_PACHINKO,
    ARCHIVE_PAZZLE_PANEL,
    ARCHIVE_SNOWBALL,
    ARCHIVE_SNOWWAR,
    ARCHIVE_TRANPU,
    ARCHIVE_VS_AMIDA,
    ARCHIVE_VS_BALLOON_FIGHT,
    ARCHIVE_VS_ESCAPE,
    ARCHIVE_VS_FLOWER,
    ARCHIVE_VS_MOGURA,
    ARCHIVE_VS_PACHINKO,
    ARCHIVE_VS_RIVERSI,
    ARCHIVE_VS_SNOWBALL,
    ARCHIVE_VS_STEP_ON,
    ARCHIVE_VS_TAMAIRE,
    ARCHIVE_VS_TERESA,
    ARCHIVE_VS_WRECKING_CREW,
    ARCHIVE_WRECKING_CREW,
    ARCHIVE_END,                    // also at the end of a list
    ARCHIVE_COUNT
};

struct Entry {
    NNSFndArchive* archive;         // NULL: not mounted
    Heap* heap;
    u16 startFileID;
    u16 endFileID;
    const char* arcName;
    const char* fileName;
    const void* binary;             // an archive that is part of the program
};
CHECK_SIZEOF(Entry, 0x18);

extern char path[];
extern const u32 mainGameArchives[];
extern const u32 minigameArchives[];
extern s8 currentArchiveID;         // mounted for one file only, -1: none
extern Entry archives[ARCHIVE_COUNT];
extern const u8 menuCommonBinary[];
extern const u8 messageCommonBinary[];

bool loadMainGameArchives();
bool loadMinigameArchives();
void unloadMinigameArchives();

// Archives go to the front or the back of a heap, by default the root heap.
bool mountFront(u32 id, Heap* heap);
bool mountBack(u32 id, Heap* heap);
bool mount(u32 id, bool allocFront, Heap* heap);
bool mountList(const u32* list, bool allocFront, Heap* heap);
NNSFndArchive* mount(const char* arcName, const char* fileName, Heap* heap, s32 align);
void unmount(u32 id);
void unmount(NNSFndArchive* archive, Heap* heap);
void unmountList(const u32* list);
void unmountAll();
void unmountCurrent();
bool unmountAndMountLists(const u32* mountIDs, const u32* unmountIDs, bool allocFront, Heap* heap);     // but not what both begin with

void* getFile(u16 fileID);          // NULL: not in an archive

}
}

#include "System/Cache.hpp"
