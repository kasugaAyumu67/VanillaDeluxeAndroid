// Download play: the programs that a parent offers. Three segments of each are sent, in blocks: the card's header, ARM9's and
// ARM7's code.
#include "Nitro/FsInternal.hpp"
#include "Nitro/MbInternal.hpp"

#define ROM_HEADER ((const MBiRomHeader*)0x027FFE00)        // of the running program, and where a child has it
#define ROM_HEADER_SIZE 0x160
#define ROM_SIGNATURE_SIZE 0x88
#define CARD_SIZE_DEFAULT 0x1000000                         // when the header doesn't say what is used
#define CARD_CONTROL_SPEED 0x00406000                       // the usual one of a card

// Where the code may be in a child's memory.
#define MAIN_MEMORY 0x02000000
#define ARM9_CODE_END 0x022C0000
#define ARM7_CODE_TEMPORARY ARM9_CODE_END                   // code for the places that the child's own program uses waits here
#define ARM7_CODE_END 0x02300000
#define ARM7_HIGH_CODE_END 0x023FE800
#define ARM7_HIGH_CODE_SIZE_MAX 0x40000
#define ARM7_MEMORY 0x037F8000                              // its own
#define ARM7_MEMORY_END 0x0380F000
#define HEADER_END 0x027FFF60

// The start of ARM9's code can't be read from the card any more once a program runs.
#define SECURE_AREA 0x4000
#define SECURE_AREA_END 0x8000

#define SEGMENT_SIZE_MIN 0x10000
#define CACHE_PART_SIZE 0x4400                              // when the code doesn't fit into the memory as a whole
#define CACHE_PART_COUNT 3
#define ARCHIVE_NAME_LENGTH 3
#define INSTRUCTION_RETURN 0xE12FFF1E

enum SegmentKind { SEGMENT_ARM9, SEGMENT_ARM7, SEGMENT_HEADER };

struct MBiRomCode {
    u32 offset;                                             // on the card
    u32 entry;
    u32 address;
    u32 size;
};
struct MBiRomHeader {
    u8 title[0x20];
    MBiRomCode arm9;
    MBiRomCode arm7;
    u8 unk40[0x20];
    u32 cardControl;
    u8 unk64[0x1C];
    u32 usedSize;
    u8 unk84[0xDC];
};
CHECK_SIZEOF(MBiRomHeader, ROM_HEADER_SIZE);

// What MB_ReadSegment makes.
struct MBiSegment {
    MBiRomHeader header;
    u8 signature[ROM_SIGNATURE_SIZE];
    MBiCache cache;
    u32 offsets[4];                                         // on the card, of each of the three
    // the code follows
};
CHECK_SIZEOF(MBiSegment, 0x268);

struct MBiRegion {
    u32 offset;
    u32 size;
};
struct MBiCopy {
    u32 offset;                                             // on the card
    u8* from;                                               // both are where the card's start would be
    u8* to;
    u32 size;
};

extern "C" {
void INITi_AutoloadDone();

extern const s32 MBi_SegmentKinds[MB_SEGMENT_COUNT];
extern const MBiRegion MBi_KeptRegions[3];
extern const MBiRegion* MBi_KeptRegionList;
extern const char MBi_RomArchiveName[4];
const s32 MBi_SegmentKinds[MB_SEGMENT_COUNT] = { SEGMENT_HEADER, SEGMENT_ARM9, SEGMENT_ARM7 };
const MBiRegion MBi_KeptRegions[3] = { { 0x4000, 0x1000 }, { 0x7000, 0x1000 }, { 0, 0 } };
const MBiRegion* MBi_KeptRegionList = MBi_KeptRegions;
const char MBi_RomArchiveName[4] = "rom";
u8 MBi_NextFixedSequence;

BOOL MBi_IsAbleToLoad(u32 segment, u32 address, u32 size);
BOOL MBi_IsAbleToRecv(u32 segment, u32 address, u32 size);
BOOL MBi_MakeBlockInfoTable(MBiBlockTable* table, const MBiFileInfo* fileInfo);
void MBi_SetSegmentInfo(const MBiRomHeader* header, const s32* kind, MBiSegmentInfo* to, u32* temporary);
void MBi_MakeDownloadFileInfo(MBiFileInfo* to, const MBiSegment* segment);
void MBi_ReadSegmentHeader(const MBiCopy* copy, u32 from, u32 to, BOOL clear);
}

// Whether a segment can be at its last place.
BOOL MBi_IsAbleToLoad(u32 segment, u32 address, u32 size)
{
    u32 end = address + size;
    switch (MBi_SegmentKinds[segment]) {
    case SEGMENT_ARM9:
    case SEGMENT_HEADER:
        return MBi_IsAbleToRecv(segment, address, size);
    case SEGMENT_ARM7:
        if (address >= MAIN_MEMORY && address < ARM7_HIGH_CODE_END) {
            if (address < ARM7_CODE_END && end > ARM7_CODE_END)
                return false;
            if (end <= ARM7_CODE_END)
                return true;
            return end < ARM7_HIGH_CODE_END && size <= ARM7_HIGH_CODE_SIZE_MAX;
        }
        if (address >= ARM7_MEMORY && address < ARM7_MEMORY_END)
            return end <= ARM7_MEMORY_END;
        return false;
    }
    return false;
}

BOOL MBi_IsAbleToRecv(u32 segment, u32 address, u32 size)
{
    u32 end = address + size;
    switch (MBi_SegmentKinds[segment]) {
    case SEGMENT_ARM9:
        return address >= MAIN_MEMORY && end <= ARM9_CODE_END;
    case SEGMENT_ARM7:
        if (address >= ARM7_CODE_TEMPORARY && end <= ARM7_CODE_END)
            return true;
        return address >= MAIN_MEMORY && end <= ARM7_CODE_END;
    case SEGMENT_HEADER:
        return address >= (u32)ROM_HEADER && end <= HEADER_END;
    }
    return false;
}

BOOL MBi_get_blockinfo(MBiBlockInfo* to, const MBiBlockTable* table, u32 block, const MBiFileInfo* fileInfo)
{
    if (block >= table->blockCount)
        return false;
    s8 segment;
    for (segment = MB_SEGMENT_COUNT - 1; segment >= 0; segment--) {
        if (block >= table->firstBlocks[segment])
            break;
    }
    if (segment < 0)
        return false;
    u32 offset = (block - table->firstBlocks[segment]) * MBi_ParentWork->blockSize;
    const MBiSegmentInfo* info = &fileInfo->segments[segment];
    to->size = info->size - offset;
    if (to->size > MBi_ParentWork->blockSize)
        to->size = MBi_ParentWork->blockSize;
    to->offset = offset + table->offsets[segment];
    to->receiveTo = offset + info->receiveTo;
    to->segment = segment;
    return true;
}

BOOL MBi_MakeBlockInfoTable(MBiBlockTable* table, const MBiFileInfo* fileInfo)
{
    if (fileInfo == NULL)
        return false;
    u32 offset = 0;
    for (u8 i = 0; i < MB_SEGMENT_COUNT; i++) {
        table->offsets[i] = offset;
        offset += fileInfo->segments[i].size;
    }
    table->firstBlocks[0] = 0;
    for (u8 i = 0; i < MB_SEGMENT_COUNT; i++) {
        const MBiSegmentInfo* segment = &fileInfo->segments[i];
        u32 blockSize = MBi_ParentWork->blockSize;
        u16 end = table->firstBlocks[i] + (segment->size + blockSize - 1) / blockSize;
        if (!MBi_IsAbleToLoad(i, segment->to, segment->size))
            return false;
        if (i < MB_SEGMENT_COUNT - 1)
            table->firstBlocks[i + 1] = end;
        else
            table->blockCount = end;
    }
    return true;
}

static inline BOOL isArm7CodeValid(u32 address, u32 size, BOOL* isMoved)
{
    u32 end = address + size;
    *isMoved = false;
    if (address >= MAIN_MEMORY && address < ARM7_HIGH_CODE_END) {
        if (end <= ARM7_CODE_END)
            return true;
        *isMoved = end < ARM7_HIGH_CODE_END && size <= ARM7_HIGH_CODE_SIZE_MAX;
    } else if (address >= ARM7_MEMORY && address < ARM7_MEMORY_END) {
        *isMoved = end <= ARM7_MEMORY_END;
    }
    return *isMoved;
}

void MBi_SetSegmentInfo(const MBiRomHeader* header, const s32* kind, MBiSegmentInfo* to, u32* temporary)
{
    switch (*kind) {
    case SEGMENT_ARM9: {
        u32 address = header->arm9.address;
        u32 size = header->arm9.size;
        if (address < MAIN_MEMORY || address >= ARM9_CODE_END || address + size > ARM9_CODE_END) {
            OS_Terminate();
            break;
        }
        to->size = size;
        to->to = address;
        to->receiveTo = to->to;
        to->isForArm7 = false;
        break;
    }
    case SEGMENT_ARM7: {
        BOOL isMoved;
        if (!isArm7CodeValid(header->arm7.address, header->arm7.size, &isMoved))
            OS_Terminate();
        to->size = header->arm7.size;
        to->to = header->arm7.address;
        if (isMoved) {
            to->receiveTo = *temporary;
            *temporary += to->size;
        } else {
            to->receiveTo = to->to;
        }
        to->isForArm7 = true;
        break;
    }
    case SEGMENT_HEADER:
        to->size = ROM_HEADER_SIZE;
        to->to = (u32)ROM_HEADER;
        to->receiveTo = to->to;
        to->isForArm7 = false;
        break;
    }
}

void MBi_MakeDownloadFileInfo(MBiFileInfo* to, const MBiSegment* segment)
{
    u32 temporary = ARM7_CODE_TEMPORARY;
    to->entryArm9 = segment->header.arm9.entry;
    to->entryArm7 = segment->header.arm7.entry;
    for (s32 i = 0; i < MB_SEGMENT_COUNT; i++)
        MBi_SetSegmentInfo(&segment->header, &MBi_SegmentKinds[i], &to->segments[i], &temporary);
    MI_CpuCopy8(segment->signature, to->signature, sizeof(to->signature));
}

// The memory is MB_ReadSegment's.
BOOL MB_RegisterFile(const MBGameRegistry* registry, const void* memory)
{
    MBiSegment* segment = (MBiSegment*)memory;
    u8 number = MB_NO_GAME;
    u32 irq = OS_DisableInterrupts();
    if (!MBi_IsStarted()) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    if (MBi_ParentWork->gameCount + 1 > MB_GAME_COUNT) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    u8 i;
    for (i = 0; i < MB_GAME_COUNT; i++) {
        if (MBi_ParentWork->games[i].registry == registry) {
            OS_RestoreInterrupts(irq);
            return false;
        }
        if (!MBi_ParentWork->games[i].isUsed) {
            number = i;
            break;
        }
    }
    if (i == MB_GAME_COUNT) {
        OS_RestoreInterrupts(irq);
        return false;
    }

    MBiGame* game = &MBi_ParentWork->games[number];
    game->registry = registry;
    MBi_MakeDownloadFileInfo(&game->fileInfo, segment);
    MI_CpuCopy8(registry->userParam, game->fileInfo.userParam, sizeof(registry->userParam));
    if (!MBi_MakeBlockInfoTable(&game->blocks, &game->fileInfo)) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    MBi_MakeGameInfo(&game->gameInfo, registry, &MBi_ParentWork->user);
    game->gameInfo.fileNo = number;
    MB_AddGameInfo(&game->gameInfo);
    game->gameInfo.fixedSequence = MBi_NextFixedSequence++;
    game->players = 1;
    game->segment = segment;
    game->cache = &segment->cache;
    game->segmentOffsets = segment->offsets;
    // Only a part of the code is there.
    if (game->cache->entries[MB_CACHE_ENTRY_COUNT - 1].state != MB_CACHE_EMPTY && !MBi_IsTaskAvailable()) {
        MBi_InitTaskInfo(&MBi_ParentWork->cacheTask);
        MBi_InitTaskThread(MBi_ParentWork->taskThread, sizeof(MBi_ParentWork->taskThread));
    }
    game->isUsed = true;
    MBi_ParentWork->gameCount++;
    OS_RestoreInterrupts(irq);
    return true;
}

// Only what is in the secure area.
void MBi_ReadSegmentHeader(const MBiCopy* copy, u32 from, u32 to, BOOL clear)
{
    u32 start = copy->offset;
    u32 end = start + copy->size;
    if (from < SECURE_AREA)
        from = SECURE_AREA;
    if (to > SECURE_AREA_END)
        to = SECURE_AREA_END;
    if (from < start)
        from = start;
    if (to > end)
        to = end;
    if (from >= to)
        return;
    if (clear)
        MI_CpuClear8(copy->to + from, to - from);
    else
        MI_CpuCopy8(copy->from + from, copy->to + from, to - from);
}

static inline void readAt(FSFile* file, u32 top, u32 offset, void* to, u32 size)
{
    FS_SeekFile(file, offset - top, FS_SEEK_SET);
    FS_ReadFile(file, to, size);
}

// A program from a file (NULL: the running one) with the lists that sending it needs. False: the memory is too small.
BOOL MB_ReadSegment(FSFile* file, void* memory, u32 size)
{
    BOOL isRead = false;
    if (size < ROM_HEADER_SIZE + sizeof(u32))
        return false;

    MBiRomHeader* header = (MBiRomHeader*)memory;
    BOOL isOwn = false;
    MBiCache* cache = NULL;
    u32* offsets = NULL;
    u8* to = (u8*)memory + ROM_HEADER_SIZE;
    u32 rest = size - ROM_HEADER_SIZE;
    u32 start;
    u32 usedSize;
    FSFile own;
    if (file != NULL) {
        start = file->pos - file->top;
        if (FS_ReadFile(file, memory, ROM_HEADER_SIZE) < ROM_HEADER_SIZE)
            rest = 0;
        usedSize = header->usedSize;
        if (usedSize == 0)
            usedSize = CARD_SIZE_DEFAULT;
    } else {
        usedSize = ROM_HEADER->usedSize;
        if (usedSize == 0)
            usedSize = CARD_SIZE_DEFAULT;
        isOwn = true;
        FS_InitFile(&own);
        FS_OpenFileDirect(&own, FS_FindArchive(MBi_RomArchiveName, ARCHIVE_NAME_LENGTH), 0, usedSize + ROM_SIGNATURE_SIZE, -1);
        start = own.pos - own.top;
        file = &own;
        MI_CpuCopy8(ROM_HEADER, memory, ROM_HEADER_SIZE);
        header->cardControl |= CARD_CONTROL_SPEED;
    }

    if (rest < ROM_SIGNATURE_SIZE) {
        rest = 0;
    } else {
        FS_SeekFile(file, start + usedSize, FS_SEEK_SET);
        FS_ReadFile(file, to, ROM_SIGNATURE_SIZE);
        to += ROM_SIGNATURE_SIZE;
        rest -= ROM_SIGNATURE_SIZE;
    }
    if (rest < sizeof(MBiCache)) {
        rest = 0;
    } else {
        cache = (MBiCache*)to;
        MBi_InitCache(cache);
        to += sizeof(MBiCache);
        rest -= sizeof(MBiCache);
        MBi_AttachCacheBuffer(cache, 0, ROM_HEADER_SIZE, memory, MB_CACHE_LOCKED);
        const char* name = (const char*)&file->arc->name;
        s32 length = 0;
        while (length < ARCHIVE_NAME_LENGTH && name[length] != '\0')
            length++;
        MI_CpuCopy8(name, cache->archiveName, length);
        cache->archiveNameLength = length;
    }
    if (rest < sizeof(u32) * 4) {
        rest = 0;
    } else {
        offsets = (u32*)to;
        offsets[0] = 0;
        offsets[1] = header->arm9.offset + (start + file->top);
        offsets[2] = header->arm7.offset + (start + file->top);
        to += sizeof(u32) * 4;
        rest -= sizeof(u32) * 4;
    }

    if (rest >= header->arm9.size + header->arm7.size) {
        u32 top = file->top;
        readAt(file, top, offsets[1], to, header->arm9.size);
        MBi_AttachCacheBuffer(cache, offsets[1], header->arm9.size, to, MB_CACHE_LOCKED);
        to += header->arm9.size;
        readAt(file, top, offsets[2], to, header->arm7.size);
        MBi_AttachCacheBuffer(cache, offsets[2], header->arm7.size, to, MB_CACHE_LOCKED);
        isRead = true;
    } else if (rest >= CACHE_PART_SIZE * CACHE_PART_COUNT) {
        // The secure area stays. MBi_ReloadCache gets the rest while it is sent.
        u32 top = file->top;
        u32 offset = offsets[1];
        readAt(file, top, offset, to, CACHE_PART_SIZE);
        MBi_AttachCacheBuffer(cache, offset, CACHE_PART_SIZE, to, MB_CACHE_LOCKED);
        readAt(file, top, offset + CACHE_PART_SIZE, to + CACHE_PART_SIZE, CACHE_PART_SIZE);
        MBi_AttachCacheBuffer(cache, offset + CACHE_PART_SIZE, CACHE_PART_SIZE, to + CACHE_PART_SIZE, MB_CACHE_READY);
        readAt(file, top, offset + 2 * CACHE_PART_SIZE, to + 2 * CACHE_PART_SIZE, CACHE_PART_SIZE);
        MBi_AttachCacheBuffer(cache, offset + 2 * CACHE_PART_SIZE, CACHE_PART_SIZE, to + 2 * CACHE_PART_SIZE, MB_CACHE_READY);
        isRead = true;
    }
    FS_SeekFile(file, start, FS_SEEK_SET);

    if (isOwn) {
        FS_CloseFile(&own);
        if (isRead) {
            u32 codeOffset = header->arm9.offset;
            u8* code = cache->entries[1].data;
            MBiCopy copy;
            copy.offset = codeOffset;
            copy.from = (u8*)(header->arm9.address - codeOffset);
            copy.to = code - codeOffset;
            copy.size = size;
            MBi_ReadSegmentHeader(&copy, SECURE_AREA, SECURE_AREA_END, true);
            for (const MBiRegion* region = MBi_KeptRegionList; region->size != 0; region++)
                MBi_ReadSegmentHeader(&copy, region->offset, region->offset + region->size, false);
            // It was called before this program changed itself.
            *(u32*)(cache->entries[1].data + ((u32)INITi_AutoloadDone - header->arm9.address)) = INSTRUCTION_RETURN;
        }
    }
    if (isRead)
        DC_FlushRange(memory, size);
    return isRead;
}

u32 MB_GetSegmentLength(FSFile* program)
{
    u8 buffer[0x60];
    const MBiRomHeader* header = NULL;
    u32 size = 0;
    if (program != NULL) {
        u32 start = program->pos - program->top;
        if ((u32)FS_ReadFile(program, buffer, sizeof(buffer)) >= sizeof(buffer))
            header = (const MBiRomHeader*)buffer;
        FS_SeekFile(program, start, FS_SEEK_SET);
    } else {
        header = ROM_HEADER;
    }
    if (header != NULL) {
        size = sizeof(MBiSegment) + header->arm9.size + header->arm7.size;
        if (size < SEGMENT_SIZE_MIN)
            size = SEGMENT_SIZE_MIN;
    }
    return size;
}
