#include "Nitro/SndInternal.hpp"

extern "C" {
void NNSi_SndArcDisposeSymbols(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcDisposeFat(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcDisposeInfo(void* memory, u32 size, u32 data1, u32 data2);
BOOL NNS_SndArcSetup(NNSSndArc* arc, NNSSndHeapHandle heap, BOOL loadSymbols);
BOOL NNS_SndArcInitWithResult(NNSSndArc* arc, const char* path, NNSSndHeapHandle heap, BOOL loadSymbols);

NNSSndArc* sCurrent;
}

void NNSi_SndArcDisposeSymbols(void*, u32, u32 data1, u32)
{
    ((NNSSndArc*)data1)->symbols = NULL;
}

void NNSi_SndArcDisposeFat(void*, u32, u32 data1, u32)
{
    ((NNSSndArc*)data1)->fat = NULL;
}

void NNSi_SndArcDisposeInfo(void*, u32, u32 data1, u32)
{
    ((NNSSndArc*)data1)->info = NULL;
}

void NNS_SndArcSetFileAddress(u32 fileNo, void* address)
{
    sCurrent->fat->files[fileNo].address = address;
}

void* NNS_SndArcGetFileAddress(u32 fileNo)
{
    const NNSSndArcFat* fat = sCurrent->fat;
    return fileNo < fat->count ? fat->files[fileNo].address : NULL;
}

s32 NNS_SndArcReadFile(u32 fileNo, void* to, s32 size, s32 offset)
{
    NNSSndArc* arc = sCurrent;
    if (fileNo >= arc->fat->count)
        return -1;
    const NNSSndArcFile& file = arc->fat->files[fileNo];
    u32 rest = file.size - offset;
    if ((u32)size > rest)
        size = rest;
    if (!FS_SeekFile(&arc->file, file.offset + offset, FS_SEEK_SET))
        return -1;
    return FS_ReadFile(&arc->file, to, size);
}

u32 NNS_SndArcGetFileSize(u32 fileNo)
{
    const NNSSndArcFat* fat = sCurrent->fat;
    return fileNo < fat->count ? fat->files[fileNo].size : 0;
}

static inline const void* getByOffset(const void* base, u32 offset)
{
    return offset != 0 ? (const u8*)base + offset : NULL;
}

static inline const void* getInfo(u32 NNSSndArcInfo::*table, s32 index)
{
    const NNSSndArcInfo* info = sCurrent->info;
    const NNSSndArcOffsetTable* offsets = (const NNSSndArcOffsetTable*)getByOffset(info, info->*table);
    if (offsets == NULL || index < 0 || (u32)index >= offsets->count)
        return NULL;
    return getByOffset(info, offsets->offsets[index]);
}

const NNSSndArcGroupInfo* NNS_SndArcGetGroupInfo(s32 groupNo)
{
    return (const NNSSndArcGroupInfo*)getInfo(&NNSSndArcInfo::groupTable, groupNo);
}

const NNSSndArcPlayerInfo* NNS_SndArcGetPlayerInfo(s32 playerNo)
{
    return (const NNSSndArcPlayerInfo*)getInfo(&NNSSndArcInfo::playerTable, playerNo);
}

const NNSSndArcWaveArcInfo* NNS_SndArcGetWaveArcInfo(s32 waveArcNo)
{
    return (const NNSSndArcWaveArcInfo*)getInfo(&NNSSndArcInfo::waveArcTable, waveArcNo);
}

const NNSSndArcBankInfo* NNS_SndArcGetBankInfo(s32 bankNo)
{
    return (const NNSSndArcBankInfo*)getInfo(&NNSSndArcInfo::bankTable, bankNo);
}

const NNSSndArcSeqArcInfo* NNS_SndArcGetSeqArcInfo(s32 seqArcNo)
{
    return (const NNSSndArcSeqArcInfo*)getInfo(&NNSSndArcInfo::seqArcTable, seqArcNo);
}

const NNSSndArcSeqInfo* NNS_SndArcGetSeqInfo(s32 seqNo)
{
    return (const NNSSndArcSeqInfo*)getInfo(&NNSSndArcInfo::seqTable, seqNo);
}

NNSSndArc* NNS_SndArcGetCurrent()
{
    return sCurrent;
}

NNSSndArc* NNS_SndArcSetCurrent(NNSSndArc* arc)
{
    NNSSndArc* before = sCurrent;
    sCurrent = arc;
    return before;
}

void NNS_SndArcInitOnMemory(NNSSndArc* arc, void* data)
{
    MIi_CpuCopy32(data, &arc->head, sizeof(arc->head));
    arc->info = (NNSSndArcInfo*)getByOffset(data, arc->head.infoOffset);
    arc->fat = (NNSSndArcFat*)getByOffset(data, arc->head.fatOffset);
    arc->symbols = (void*)getByOffset(data, arc->head.symbolOffset);
    for (u32 i = 0; i < arc->fat->count; i++)
        arc->fat->files[i].address = (void*)getByOffset(data, arc->fat->files[i].offset);
    arc->isFileOpen = false;
    sCurrent = arc;
}

static inline bool readPart(NNSSndArc* arc, u32 offset, void* to, u32 size)
{
    return FS_SeekFile(&arc->file, offset, FS_SEEK_SET) && (u32)FS_ReadFile(&arc->file, to, size) == size;
}

BOOL NNS_SndArcSetup(NNSSndArc* arc, NNSSndHeapHandle heap, BOOL loadSymbols)
{
    if (!readPart(arc, 0, &arc->head, sizeof(arc->head)))
        return false;
    if (heap == NULL)
        return true;

    arc->info = (NNSSndArcInfo*)NNS_SndHeapAlloc(heap, arc->head.infoSize, NNSi_SndArcDisposeInfo, (u32)arc, 0);
    if (arc->info == NULL || !readPart(arc, arc->head.infoOffset, arc->info, arc->head.infoSize))
        return false;
    arc->fat = (NNSSndArcFat*)NNS_SndHeapAlloc(heap, arc->head.fatSize, NNSi_SndArcDisposeFat, (u32)arc, 0);
    if (arc->fat == NULL || !readPart(arc, arc->head.fatOffset, arc->fat, arc->head.fatSize))
        return false;
    if (loadSymbols && arc->head.symbolSize != 0) {
        arc->symbols = NNS_SndHeapAlloc(heap, arc->head.symbolSize, NNSi_SndArcDisposeSymbols, (u32)arc, 0);
        if (arc->symbols == NULL || !readPart(arc, arc->head.symbolOffset, arc->symbols, arc->head.symbolSize))
            return false;
    }
    return true;
}

// It becomes the current one.
static inline BOOL openArchive(NNSSndArc* arc, const char* path, NNSSndHeapHandle heap, BOOL loadSymbols)
{
    arc->info = NULL;
    arc->fat = NULL;
    arc->symbols = NULL;
    if (!FS_ConvertPathToFileID(&arc->fileID, path))
        return false;
    FS_InitFile(&arc->file);
    if (!FS_OpenFileFast(&arc->file, arc->fileID))
        return false;
    arc->isFileOpen = true;
    if (!NNS_SndArcSetup(arc, heap, loadSymbols))
        return false;
    sCurrent = arc;
    return true;
}

BOOL NNS_SndArcInitWithResult(NNSSndArc* arc, const char* path, NNSSndHeapHandle heap, BOOL loadSymbols)
{
    return openArchive(arc, path, heap, loadSymbols);
}

void NNS_SndArcInit(NNSSndArc* arc, const char* path, NNSSndHeapHandle heap, BOOL loadSymbols)
{
    openArchive(arc, path, heap, loadSymbols);
}
