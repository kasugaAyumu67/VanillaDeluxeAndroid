#include "System/FS.hpp"
#include "Game/Game.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "System/SharedFile.hpp"

const char* FS::Internal::assertSource;
u8 FS::readMode;
u16 FS::fileCount;
u16 FS::fileIDOffset;
FSArchive* FS::romArchive;
FS::Overlay::Entry FS::Overlay::loadedOverlays[16];

extern "C" s32 strncmp(const char* a, const char* b, u32 count);

#define FS_DMA_CHANNEL 2
#define FS_READ_FAILED (-1)
#define LZ77_MARK 0x37375A4C        // "LZ77"
#define LZ77_MARK_SWAPPED 0x4C5A3737

namespace FS {

ReadFunction readFunctionTable[2] = { readFileSafe, readFileFast };
char lz77Mark[] = "LZ77";
char romArchiveName[] = "rom";

namespace Internal {

char openFileCrash[] = "dFS_OpenFile";
char readFileCrash[] = "dFS_ReadFile";
char readFileFastCrash[] = "dFS_OpenFileFast";
char convertPathToFileIDCrash[] = "dFS_ConvertPathToFileID";

BOOL unloadOverlay(MIProcessor target, u32 overlayID)
{
    return FS_UnloadOverlay(target, overlayID);
}

BOOL loadOverlay(MIProcessor target, u32 overlayID)
{
    return FS_LoadOverlay(target, overlayID);
}

BOOL loadOverlayInfo(FSOverlayInfo* info, MIProcessor target, u32 overlayID)
{
    return FS_LoadOverlayInfo(info, target, overlayID);
}

s32 readFile(FSFile* file, void* dest, s32 size)
{
    s32 read = FS_ReadFile(file, dest, size);
    if (read != size) {
        assert(readFileCrash);
        OS_Terminate();
    }
    return read;
}

BOOL openFile(FSFile* file, const char* path)
{
    BOOL opened = FS_OpenFile(file, path);
    if (!opened) {
        assert(openFileCrash);
        OS_Terminate();
    }
    return opened;
}

BOOL openFile(FSFile* file, FSFileID fileID)
{
    BOOL opened = FS_OpenFileFast(file, fileID);
    if (!opened) {
        assert(readFileFastCrash);
        OS_Terminate();
    }
    return opened;
}

BOOL pathToFileID(FSFileID* fileID, const char* path)
{
    BOOL found = FS_ConvertPathToFileID(fileID, path);
    if (!found) {
        assert(convertPathToFileIDCrash);
        OS_Terminate();
    }
    return found;
}

void assert(const char* source)
{
    if (!Net::assert(false))
        return;
    assertSource = source;
    OS_ExitThread();
}

}

static inline void* uncompress(const void* packed, u32* size)
{
    *size = getLZ77DecompressedSize((void*)packed);
    void* data = Memory::allocate(*size);
    MI_UncompressLZ16(packed, data);
    return data;
}

void* loadFileLZ77(u32 extFileID)
{
    u16 fileID = toFileID(extFileID);
    void* packed = Archive::getFile(fileID);
    void* data;
    u32 size;
    if (packed != NULL) {
        data = uncompress(packed, &size);
    } else {
        FSFile file;
        openFile(&file, fileID);
        u32 packedSize = FS_GetLength(&file);
        packed = Memory::allocate(packedSize, -4);
        Game::flushDataCache(packed, packedSize);
        if (Internal::readFile(&file, packed, packedSize) != (s32)packedSize)
            return NULL;
        data = uncompress(packed, &size);
        Memory::deallocate(packed);
        FS_CloseFile(&file);
    }
    Archive::unmountCurrent();
    Game::storeDataCache(data, size);
    return data;
}

u32 loadFileLZ77(u32 extFileID, void* dest)
{
    void* packed = loadExtFileUnflushed(extFileID);
    if (packed == NULL)
        return 0;
    u32 size = getLZ77DecompressedSize(packed);
    MI_UncompressLZ16(packed, dest);
    unloadFile(packed);
    return size;
}

void unloadFile(void* file)
{
    if (file != NULL)
        Memory::deallocate(file);
}

void* loadFile(u16 fileID)
{
    return loadFile(fileID, true);
}

void* loadExtFile(u32 extFileID)
{
    return loadExtFile(extFileID, true);
}

void* loadExtFileUnflushed(u32 extFileID)
{
    return loadExtFile(extFileID, false);
}

void* loadExtFile(u32 extFileID, bool flush)
{
    return loadFile(toFileID(extFileID), flush);
}

void* loadFile(u16 fileID, bool flush)
{
    void* archived = Archive::getFile(fileID);
    if (archived == NULL) {
        FSFile file;
        openFile(&file, fileID);
        return readFile(&file, flush);
    }

    void* data;
    u32 size;
    if (hasLZ77Header(archived)) {
        data = uncompress((u8*)archived + 4, &size);
    } else {
        FSFile file;
        openFile(&file, fileID);
        size = FS_GetLength(&file);
        FS_CloseFile(&file);
        data = Memory::allocate(size, 32);
        MI_CpuCopy8(archived, data, size);
    }
    Archive::unmountCurrent();
    if (flush)
        Game::storeDataCache(data, size);
    return data;
}

s32 loadExtFile(u32 extFileID, void* dest, s32 size)
{
    FSFile file;
    openFile(&file, toFileID(extFileID));
    return readFile(&file, dest, size);
}

s32 loadExtFile(u32 extFileID, void* dest)
{
    return loadExtFile(extFileID, dest, -1);
}

void* readFile(FSFile* file, bool flush)
{
    return readFunctionTable[readMode](file, flush);
}

void setReadModeSafe()
{
    setReadMode(READ_SAFE);
}

void setReadModeFast()
{
    setReadMode(READ_FAST);
}

void setReadMode(ReadMode mode)
{
    readMode = mode;
}

void* readFileFast(FSFile* file, bool flush)
{
    u32 size = FS_GetLength(file);
    void* raw = Memory::allocate(size, -4);
    Game::flushDataCache(raw, size);
    if (Internal::readFile(file, raw, size) != (s32)size)
        return NULL;
    void* data;
    if (hasLZ77Header(raw)) {
        data = uncompress((u8*)raw + 4, &size);
    } else {
        data = Memory::allocate(size);
        MI_CpuCopy8(raw, data, size);
    }
    Memory::deallocate(raw);
    FS_CloseFile(file);
    Archive::unmountCurrent();
    if (flush)
        Game::storeDataCache(data, size);
    return data;
}

// Compressed files are read whole into the root heap when they fit there, otherwise in as large pieces as fit.
void* readFileSafe(FSFile* file, bool flush)
{
    struct {
        u32 mark;
        u32 header;
    } head;
    void* data = NULL;
    Heap* heap = Memory::currentHeapPtr;
    Heap* rootHeap = Memory::rootHeapPtr;
    u32 size = FS_GetLength(file);

    if (size < sizeof(head)) {
        data = Memory::allocate(heap, size, 4);
        if (data != NULL)
            Internal::readFile(file, data, size);
    } else if (Internal::readFile(file, &head, sizeof(head)) != FS_READ_FAILED) {
        if (head.mark == LZ77_MARK || head.mark == LZ77_MARK_SWAPPED) {
            u32 dataSize = MI_GetUncompressedSize(&head.header);
            data = Memory::allocate(heap, dataSize, 4);
            if (data != NULL) {
                u32 flags = rootHeap->setFlags(0);
                rootHeap->setFlags(flags & ~Heap::STOP_WHEN_FULL);
                u8* packed = (u8*)Memory::allocate(rootHeap, size - 4, -4);
                if (packed != NULL) {
                    MI_CpuCopy8(&head.header, packed, sizeof(head.header));
                    DC_StoreAll();
                    DC_FlushAll();
                    if (Internal::readFile(file, packed + 4, size - sizeof(head)) != FS_READ_FAILED)
                        MI_UncompressLZ8(packed, data);
                } else {
                    u32 pieceSize = rootHeap->maxAllocatableSize(-4);
                    packed = (u8*)Memory::allocate(rootHeap, pieceSize, -4);
                    if (packed != NULL) {
                        MIUncompContextLZ context;
                        MI_InitUncompContextLZ(&context, data, &head.header);
                        s32 read;
                        do {
                            read = Internal::readFile(file, packed, pieceSize);
                        } while (read != FS_READ_FAILED && MI_ReadUncompLZ8(&context, packed, read) != 0);
                    }
                }
                if (packed != NULL)
                    Memory::deallocate(rootHeap, packed);
                rootHeap->setFlags(flags);
                size = dataSize;
            }
        } else {
            data = Memory::allocate(heap, size, 4);
            if (data != NULL) {
                MI_CpuCopy8(&head, data, sizeof(head));
                Internal::readFile(file, (u8*)data + sizeof(head), size - sizeof(head));
            }
        }
    }

    if (file->error != 0 && data != NULL) {
        Memory::deallocate(heap, data);
        data = NULL;
    }
    FS_CloseFile(file);
    Archive::unmountCurrent();
    if (flush)
        Game::storeDataCache(data, size);
    return data;
}

s32 loadFile(const char* path, void* dest, s32 size)
{
    FSFileID fileID;
    Internal::pathToFileID(&fileID, path);
    return loadFile(fileID, dest, size);
}

s32 loadFile(FSFileID fileID, void* dest, s32 size)
{
    FSFile file;
    FS_InitFile(&file);
    if (!Internal::openFile(&file, fileID)) {
        OS_Terminate();
        return 0;
    }
    return readFile(&file, dest, size);
}

s32 readFile(FSFile* file, void* dest, s32 size)
{
    u32 length = FS_GetLength(file);
    if (length > (u32)size)
        length = size;
    Game::flushDataCache(dest, length);
    s32 read = Internal::readFile(file, dest, length);
    FS_CloseFile(file);
    Archive::unmountCurrent();
    if ((s32)length != read)
        return 0;
    hasLZ77Header(dest);
    Game::storeDataCache(dest, length);
    return length;
}

bool hasLZ77Header(void* data)
{
    return strncmp((const char*)data, lz77Mark, 4) == 0;
}

FSFileID getFileID(u32 fileID)
{
    FSFileID id;
    id.arc = romArchive;
    id.file_id = fileID;
    return id;
}

// The archive a file is in. One that isn't mounted is, until unmountCurrent().
static inline Archive::Entry* findArchive(u16 fileID)
{
    Archive::Entry* entry = Archive::archives;
    for (u32 i = 0; i < Archive::ARCHIVE_COUNT; i++, entry++) {
        if (fileID < entry->startFileID || fileID >= entry->endFileID)
            continue;
        if (entry->archive == NULL && Archive::mountBack(i, NULL))
            Archive::currentArchiveID = i;
        return entry->archive != NULL ? entry : NULL;
    }
    return NULL;
}

BOOL openFile(FSFile* file, u16 fileID)
{
    BOOL opened = false;
    FS_InitFile(file);
    if (fileID < FS_FIRST_ARCHIVE_FILE) {
        opened = Internal::openFile(file, getFileID((u32)fileID));
    } else {
        Archive::Entry* entry = findArchive(fileID);
        if (entry != NULL)
            opened = NNS_FndOpenArchiveFileByIndex(file, entry->archive, fileID - entry->startFileID);
    }
    if (!opened)
        OS_Terminate();
    return opened;
}

void* Archive::getFile(u16 fileID)
{
    if (fileID < FS_FIRST_ARCHIVE_FILE)
        return NULL;
    Entry* entry = findArchive(fileID);
    if (entry == NULL) {
        OS_Terminate();
        return NULL;
    }
    return NNS_FndGetArchiveFileByIndex(entry->archive, fileID - entry->startFileID);
}

u16 getFileID(const char* path)
{
    FSFileID fileID;
    Internal::pathToFileID(&fileID, path);
    return fileID.file_id;
}

u16 toFileID(u32 extFileID)
{
    if ((extFileID & 0xFFFF0000) != 0)
        extFileID = Game::isVS() ? extFileID >> 16 : extFileID & 0xFFFF;
    if (extFileID < FS_FIRST_ARCHIVE_FILE)
        extFileID += fileIDOffset;
    return extFileID;
}

void setFileIDOffset(int set, u16 firstFileID)
{
    if (set == 1)
        fileIDOffset = firstFileID - 1;
}

bool setFileCount(u16 count)
{
    fileCount = count;
    return true;
}

void init()
{
    if (Wifi::isMultiBootChild())
        FS_Init(FS_DMA_NOT_USE);
    else
        FS_Init(FS_DMA_CHANNEL);
    romArchive = FS_FindArchive(romArchiveName, 3);
    Overlay::initLoadedOverlayTable();
    SharedFile::setLoadFunction();
}

u32 getLZ77DecompressedSize(void* header)
{
    return MI_GetUncompressedSize(header);
}

namespace Archive {

const u32 mainGameArchives[] = { ARCHIVE_MENU_COMMON, ARCHIVE_MESSAGE_COMMON, ARCHIVE_END };
const u32 minigameArchives[] = { ARCHIVE_MGVS_COMMON, ARCHIVE_MG_MENU_COMMON, ARCHIVE_ARC0, ARCHIVE_END };

bool loadMainGameArchives()
{
    return mountList(mainGameArchives, false, NULL);
}

void unloadMinigameArchives()
{
    unmountList(minigameArchives);
}

bool loadMinigameArchives()
{
    return mountList(minigameArchives, false, NULL);
}

}

}

void* SharedFile::loadFile(u16 fileID)
{
    return FS::loadFile(fileID);
}

void SharedFile::initExtFile(u32 extFileID)
{
    init(FS::toFileID(extFileID));
}

void SharedFile::setLoadFunction()
{
    loadFunction = loadFile;
}

SharedFile::SharedFile(u32 extFileID)
{
    initExtFile(extFileID);
}

namespace FS {

static inline void* loadPalette(u32 extFileID, bool compressed)
{
    return compressed ? loadFileLZ77(extFileID) : loadExtFile(extFileID);
}

void loadBGSubPalette(u32 extFileID, u32 offset)
{
    void* palette = loadExtFile(extFileID);
    u32 size = Memory::currentHeapPtr->sizeOf(palette);
    if (palette == NULL)
        return;
    GXS_LoadBGPltt(palette, offset, size);
    unloadFile(palette);
}

void loadBGExtPaletteCached(u32 extFileID, u32 offset)
{
    void* palette = Cache::getFile(extFileID);
    u32 size = Memory::currentHeapPtr->sizeOf(palette);
    if (palette == NULL)
        return;
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(palette, offset, size);
    GX_EndLoadBGExtPltt();
}

void loadBGPalette(u32 extFileID, u32 offset, bool compressed)
{
    void* palette = loadPalette(extFileID, compressed);
    if (palette == NULL)
        return;
    GX_LoadBGPltt(palette, offset, Memory::currentHeapPtr->sizeOf(palette));
    unloadFile(palette);
}

void loadOBJExtPaletteCached(u32 extFileID, u32 offset)
{
    void* palette = Cache::getFile(extFileID);
    if (palette == NULL)
        return;
    u32 size = Memory::currentHeapPtr->sizeOf(palette);
    GX_BeginLoadOBJExtPltt();
    GX_LoadOBJExtPltt(palette, offset, size);
    GX_EndLoadOBJExtPltt();
}

void loadOBJExtPalette(u32 extFileID, u32 offset, bool compressed)
{
    void* palette = loadPalette(extFileID, compressed);
    if (palette == NULL)
        return;
    u32 size = Memory::currentHeapPtr->sizeOf(palette);
    GX_BeginLoadOBJExtPltt();
    GX_LoadOBJExtPltt(palette, offset, size);
    GX_EndLoadOBJExtPltt();
    unloadFile(palette);
}

void loadOBJPalette(u32 extFileID, u32 offset, bool compressed)
{
    void* palette = loadPalette(extFileID, compressed);
    if (palette == NULL)
        return;
    GX_LoadOBJPltt(palette, offset, Memory::currentHeapPtr->sizeOf(palette));
    unloadFile(palette);
}

void loadFileToOBJVram(u32 extFileID, u32 offset)
{
    void* file = Cache::getFile(extFileID);
    if (file == NULL)
        return;
    MI_CpuCopy8(file, (void*)(GX_VRAM_OBJ + offset), Cache::Internal::findFile(extFileID)->size);
}

u32 getDecompressedFileSize(u32 extFileID)
{
    u32 header;
    loadExtFile(extFileID, &header, sizeof(header));
    return MI_GetUncompressedSize(&header);
}

u32 getFileSize(u32 extFileID)
{
    u32 size = 0;
    FSFile file;
    FS_InitFile(&file);
    if (Internal::openFile(&file, getFileID((u32)toFileID(extFileID)))) {
        size = FS_GetLength(&file);
        FS_CloseFile(&file);
    }
    return size;
}

}
