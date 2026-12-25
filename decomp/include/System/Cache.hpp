#pragma once

#include "Types.hpp"

class Heap;

namespace FS {

// Files that stay loaded until the stage ends. Each is loaded once, however often it is asked for. There are two caches:
// what is loaded goes to the active one, but is found in both.
namespace Cache {

class CacheEntry {
public:
    s16 entryID;
    s16 refCount;                   // 0: free
    u16 fileID;
    bool compressed;
    u32 size;
    Heap* heap;                     // NULL: the memory isn't ours
    void* data;

    CacheEntry();
    virtual ~CacheEntry();

    void* loadFile(u32 extFileID, bool compressed);
    void* loadFileToOverlay(u32 extFileID, bool compressed);
    void* loadData(u32 size);
    void unload();
};
CHECK_SIZEOF(CacheEntry, 0x18);

#define CACHE_SIZE 128
#define CACHE_DATA_FILE_ID 0x7A5    // memory without a file

extern CacheEntry fileCache0[CACHE_SIZE];
extern CacheEntry fileCache1[CACHE_SIZE];
extern u32 activeFileCache;         // 0 or 1
extern u8* overlayFileDest;         // memory of an overlay for files
extern u32 overlayFileSize;

void setupCacheEntries();
void clear();
void* loadFile(u32 extFileID, bool compressed);
void* loadFileToOverlay(u32 extFileID, bool compressed);
void* loadData(u32 size);           // only memory
void* getFile(u32 extFileID);       // NULL: not loaded
bool unloadFile(u32 extFileID);

namespace Internal {

CacheEntry* findFile(u32 extFileID);
void clear(CacheEntry* cache, u32 entries);
bool unloadFile(u32 extFileID, CacheEntry* cache, u32 entries);
void* loadData(u32 size, CacheEntry* cache, u32 entries);
bool setup3DFile(void* file, bool unloadTextures);      // unless it is something else
void* loadFileToOverlay(u32 extFileID, CacheEntry* cache, u32 entries, bool compressed);
void* loadFile(u32 extFileID, CacheEntry* cache, u32 entries, bool compressed);
CacheEntry* getData(u32 size, CacheEntry* cache, u32 entries);
CacheEntry* getFileInOverlay(u32 extFileID, CacheEntry* cache, u32 entries, bool allowUnused, bool compressed);
CacheEntry* getFile(u32 extFileID, CacheEntry* cache, u32 entries, bool allowUnused, bool compressed);

}
}
}
