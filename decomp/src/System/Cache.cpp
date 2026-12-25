#include "System/Cache.hpp"
#include "Nitro/G3d.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"

u32 FS::Cache::activeFileCache;
u8* FS::Cache::overlayFileDest;
u32 FS::Cache::overlayFileSize;
FS::Cache::CacheEntry FS::Cache::fileCache1[128];
FS::Cache::CacheEntry FS::Cache::fileCache0[128];

#define MAGIC_MODEL 0x30444D42      // "BMD0"
#define MAGIC_TEXTURE 0x30585442    // "BTX0"

namespace FS {
namespace Cache {

void clear()
{
    Internal::clear(fileCache1, CACHE_SIZE);
    Internal::clear(fileCache0, CACHE_SIZE);
}

bool unloadFile(u32 extFileID)
{
    Internal::unloadFile(extFileID, fileCache1, CACHE_SIZE);
    Internal::unloadFile(extFileID, fileCache0, CACHE_SIZE);
    return true;
}

static inline CacheEntry* getActiveCache()
{
    return activeFileCache == 0 ? fileCache0 : fileCache1;
}

void* loadData(u32 size)
{
    return Internal::loadData(size, getActiveCache(), CACHE_SIZE);
}

void* loadFileToOverlay(u32 extFileID, bool compressed)
{
    return Internal::loadFileToOverlay(extFileID, getActiveCache(), CACHE_SIZE, compressed);
}

void* loadFile(u32 extFileID, bool compressed)
{
    return Internal::loadFile(extFileID, getActiveCache(), CACHE_SIZE, compressed);
}

void* getFile(u32 extFileID)
{
    CacheEntry* entry = Internal::findFile(extFileID);
    return entry != NULL ? entry->data : NULL;
}

namespace Internal {

CacheEntry* findFile(u32 extFileID)
{
    CacheEntry* entry = getFile(extFileID, fileCache0, CACHE_SIZE, false, false);
    if (entry == NULL)
        entry = getFile(extFileID, fileCache1, CACHE_SIZE, false, false);
    return entry;
}

void clear(CacheEntry* cache, u32 entries)
{
    for (s32 i = 0; i < (s32)entries; i++)
        cache[i].~CacheEntry();
}

bool unloadFile(u32 extFileID, CacheEntry* cache, u32 entries)
{
    CacheEntry* entry = getFile(extFileID, cache, entries, false, false);
    if (entry == NULL)
        return false;
    entry->refCount--;
    if (entry->refCount == 0)
        entry->~CacheEntry();
    return true;
}

void* loadData(u32 size, CacheEntry* cache, u32 entries)
{
    CacheEntry* entry = getData(size, cache, entries);
    if (entry == NULL)
        return NULL;
    entry->refCount++;
    return entry->data;
}

// A file whose textures are in video memory doesn't need them here any longer: they stand at its end.
bool setup3DFile(void* file, bool unloadTextures)
{
    u32 magic = *(u32*)file;
    if (magic != MAGIC_MODEL && magic != MAGIC_TEXTURE)
        return true;
    if (!NNS_G3dResDefaultSetup(file))
        return false;
    NNSG3dResTex* textures = NNS_G3dGetTex(file);
    if (textures != NULL && unloadTextures)
        Memory::reallocate(Memory::currentHeapPtr, file, (u8*)textures + textures->texInfo.ofsTex - (u8*)file);
    return true;
}

void* loadFileToOverlay(u32 extFileID, CacheEntry* cache, u32 entries, bool compressed)
{
    CacheEntry* entry = getFileInOverlay(extFileID, cache, entries, true, compressed);
    if (entry == NULL)
        return NULL;
    void* data = entry->data;
    if (entry->refCount == 0)
        setup3DFile(data, false);
    entry->refCount++;
    return data;
}

void* loadFile(u32 extFileID, CacheEntry* cache, u32 entries, bool compressed)
{
    CacheEntry* entry = getFile(extFileID, cache, entries, true, compressed);
    if (entry == NULL)
        return NULL;
    void* data = entry->data;
    if (entry->refCount == 0)
        setup3DFile(data, true);
    entry->refCount++;
    return data;
}

CacheEntry* getData(u32 size, CacheEntry* cache, u32 entries)
{
    CacheEntry* free = NULL;
    for (s32 i = 0; i < (s32)entries; i++) {
        if (cache[i].refCount == 0) {
            free = &cache[i];
            break;
        }
    }
    if (free != NULL && free->loadData(size) == NULL)
        return NULL;
    return free;
}

CacheEntry* getFileInOverlay(u32 extFileID, CacheEntry* cache, u32 entries, bool allowUnused, bool compressed)
{
    CacheEntry* free = NULL;
    for (s32 i = 0; i < (s32)entries; i++) {
        if (cache[i].refCount != 0) {
            if ((u16)extFileID == cache[i].fileID)
                return &cache[i];
        } else if (allowUnused) {
            free = &cache[i];
        }
    }
    if (free != NULL && free->loadFileToOverlay(extFileID, compressed) == NULL)
        return NULL;
    return free;
}

CacheEntry* getFile(u32 extFileID, CacheEntry* cache, u32 entries, bool allowUnused, bool compressed)
{
    CacheEntry* free = NULL;
    for (s32 i = 0; i < (s32)entries; i++) {
        if (cache[i].refCount != 0) {
            if ((u16)extFileID == cache[i].fileID)
                return &cache[i];
        } else if (allowUnused) {
            free = &cache[i];
        }
    }
    if (free != NULL && free->loadFile(extFileID, compressed) == NULL)
        return NULL;
    return free;
}

}

void setupCacheEntries()
{
    for (s16 i = 0; i < CACHE_SIZE; i++)
        fileCache0[i].entryID = i;
    for (s16 i = 0; i < CACHE_SIZE; i++)
        fileCache1[i].entryID = CACHE_SIZE + i;
}

void CacheEntry::unload()
{
    if (heap != NULL)
        Memory::deallocate(heap, data);
}

void* CacheEntry::loadData(u32 size)
{
    data = Memory::allocate(size);
    if (data != NULL) {
        fileID = CACHE_DATA_FILE_ID;
        compressed = false;
        heap = Memory::currentHeapPtr;
        this->size = Memory::currentHeapPtr->sizeOf(data);
    }
    return data;
}

void* CacheEntry::loadFileToOverlay(u32 extFileID, bool compressed)
{
    data = overlayFileDest;
    if (compressed)
        size = FS::loadFileLZ77(extFileID, data);
    else
        size = FS::loadExtFile(extFileID, data);
    u32 used = (size + 15) & ~15;
    overlayFileDest = (u8*)data + used;
    overlayFileSize -= used;
    fileID = extFileID;
    this->compressed = compressed;
    heap = NULL;
    DC_StoreRange(data, size);
    return data;
}

void* CacheEntry::loadFile(u32 extFileID, bool compressed)
{
    if (compressed)
        data = FS::loadFileLZ77(extFileID);
    else
        data = FS::loadExtFile(extFileID);
    if (data != NULL) {
        fileID = extFileID;
        this->compressed = compressed;
        heap = Memory::currentHeapPtr;
        size = Memory::currentHeapPtr->sizeOf(data);
        DC_StoreRange(data, size);
    }
    return data;
}

CacheEntry::~CacheEntry()
{
    fileID = 0xFFFF;
    refCount = 0;
    if (data != NULL) {
        unload();
        heap = NULL;
        data = NULL;
        size = 0;
    }
}

CacheEntry::CacheEntry()
{
    refCount = 0;
    fileID = 0xFFFF;
    compressed = false;
    heap = NULL;
    data = NULL;
}

}
}
