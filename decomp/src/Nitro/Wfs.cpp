#include "Nitro/Fs.hpp"
#include "Nitro/Wbt.hpp"
#include "Nitro/Wm.hpp"

// The parent's file system for children that have no game card. A child gets the tables of the card's files as one block and
// puts them in place of its own archive "rom:". For each read it then asks the parent to open that part of the card; the
// parent registers it as another block, and the child gets it like any.

#define ALIGN_32(size) (((size) + 31) & ~31)

#define WFSi_ROM_NAME "rom"
#define WFSi_TABLES_BLOCK 0x20000
#define WFSi_FILES_BLOCK 0x10001        // the first file's
#define WFSi_CHILD_PACKET_SIZE 14
#define WFSi_PORT_PRIORITY 3
#define WFSi_PARENT 1                   // as a bit
#define WFSi_FILE_COUNT 6               // that the parent has open at a time
#define WFSi_FILE_BUFFER_SIZE 0x400
#define WFSi_NO_BUFFER 2
#define WFSi_CARD_PAGE_SIZE 0x200
#define WFSi_THREAD_PRIORITY 15

enum WFSiMessageType {
    WFSi_MESSAGE_OPEN,                  // id: where on the card. A parent never answers with this
    WFSi_MESSAGE_OPEN_ACK,              // id: the block; without a size: the packets' size has changed
    WFSi_MESSAGE_CLOSE,                 // id: the block
    WFSi_MESSAGE_CLOSE_ACK
};

struct WFSiMessage {
    u32 type : 4;
    u32 packetSizeHigh : 4;             // that the sender knows
    u32 size : 24;
    u32 id;
    u8 packetSizeLow;
    u8 padding[3];                      // not sent
};
CHECK_SIZEOF(WFSiMessage, 0xC);

enum WFSiFileState {
    WFSi_FILE_FREE,
    WFSi_FILE_OPENING,
    WFSi_FILE_ALIVE,
    WFSi_FILE_CLOSING
};

struct WFSiFile {
    WFSiFile* next;
    WBTBlock block;
    FSFile file;
    s32 state;                          // WFSiFileState
    s32 userCount;
    u32 waiting;                        // consoles that hear of it when it is open
    u32 blockId;
    u32 offset;                         // on the card
    u32 size;
    s32 packet;                         // the last one that was asked for
    s32 readingBuffer;                  // or WFSi_NO_BUFFER
    s32 lastBuffer;
    s32 bufferStart[2];                 // from the file's
    u8 paddingAC[0x14];
    u8 buffers[2][WFSi_FILE_BUFFER_SIZE];
};
CHECK_SIZEOF(WFSiFile, 0x8C0);

struct WFSiChild {
    WBTInfoBuffers infoBuffers;
    WBTBuffers blockBuffers;
    WBTPacketBitmaps bitmaps;
    WBTBlockInfo infos[WBT_AID_COUNT];
    WMStatus status;
    u32* bitmap;
    u32 romOffset;                      // of the program on the parent's card
    s32 bitmapBlockSize;                // the largest that bitmap is enough for
    u32 blockId;                        // that is open
};
CHECK_SIZEOF(WFSiChild, 0xB10);

struct WFSiParent {                     // a bit for each console in the masks
    WFSiMessage messages[WBT_AID_COUNT];        // the last one of each console, and then the answer
    WFSiFile files[WFSi_FILE_COUNT];
    WFSiFile* freeFiles;
    WFSiFile* aliveFiles;
    WFSiFile* busyFiles;                // that the thread opens or closes
    u32 answers;                        // consoles that have one to come
    u32 synced;                         // these get theirs together
    BOOL isSending;
    u32 connected;
    u32 readers;                        // consoles that have a file open
    BOOL isPacketSizeChanging;          // when all files are closed
    s32 openCount;
    u32 withOldPacketSize;
    s32 nextPacketSize;
};
CHECK_SIZEOF(WFSiParent, 0x3570);

struct WFSiWork {
    BOOL isParent;
    BOOL canSend;
    BOOL isSending;
    s32 state;                          // WFSState
    WFSEventCallback callback;
    WFSAllocator allocator;
    void* allocatorArg;
    FSFile* reading;                    // the child's
    struct WFSiTables* tables;
    u32 tablesSize;
    s32 parentPacketSize;
    s32 childPacketSize;
    u16 port;
    u8 padding32[0xE];
    u8 sendBuffer[0x400];
    union {
        WFSiChild child;
        WFSiParent parent;
    };
};
CHECK_SIZEOF(WFSiWork, 0x39B0);

// The card's file names, places of files, and the overlays of both processors.
enum { WFSi_TABLE_FAT, WFSi_TABLE_FNT, WFSi_TABLE_OVERLAYS, WFSi_TABLE_COUNT = 4 };

struct WFSiTable {
    u32 size;
    u8 data[4];                         // up to the next multiple of 32 bytes
};

struct WFSiTables {
    u32 romOffset;
    WFSiTable first;                    // the others lie behind it
};

struct WFSiTablePlace {
    const u8* data;
    u32 size;
};

struct WFSiRomHeader {
    u8 programs[0x40];
    FSRomTables tables;
};
CHECK_SIZEOF(WFSiRomHeader, 0x60);

struct WFSiThread {
    u8 stack[0x400];
    OSThread thread;
    OSThreadQueue queue;
};

struct FSRomOverlay {                   // FSOverlayInfo as it is on the card
    u32 id;
    void* address;
    u32 size;
    u32 bssSize;
    void* constructors;
    void* constructorsEnd;
    u32 fileId;
    u32 compressed;
};
CHECK_SIZEOF(FSRomOverlay, 0x20);

struct WFSiFatEntry {
    u32 top;
    u32 bottom;
};

extern "C" {
WFSiWork* WFSi_Work;
BOOL WFSi_IsInitialized;
u32 WFSi_Unused80C;
WFSiThread WFSi_Thread;
extern const u8 WFSi_NoUserInfo[WBT_USER_INFO_SIZE] = {};

void WFSi_EndTaskThread();
void WFSi_CreateTaskThread();
void WFSi_TaskThread(void* arg);
void WFSi_NotifyBusy();
void WFSi_InitCommon(s32 port, WFSEventCallback callback, WFSAllocator allocator, void* allocatorArg);
void WFSi_OnChildSystemCallback(void* arg);
void WFSi_ReallocBitmap(WFSiChild* child, s32 blockSize);
void WFSi_OnParentSystemCallback(void* arg);
void WFSi_PortCallback(void* arg);
void WFSi_OnSetMPDataDone(void* arg);
void WFSi_SetMPData();
void WFSi_ReadRequest(FSFile* file);
void WFSi_FromBusyToFree(WFSiParent* parent, WFSiFile* file);
void WFSi_FromAliveToBusy(WFSiParent* parent, WFSiFile* file);
void WFSi_FromBusyToAlive(WFSiParent* parent, WFSiFile* file);
WFSiFile* WFSi_FromFreeToBusy(WFSiParent* parent);
void WFSi_MoveList(WFSiFile** from, WFSiFile** to, WFSiFile* file);
WFSiFile* WFSi_FindAliveForID(WFSiParent* parent, u32 blockId);
WFSiFile* WFSi_FindBusy(WFSiParent* parent, u32 offset, u32 size);
WFSiFile* WFSi_FindAlive(WFSiParent* parent, u32 offset, u32 size);
void WFSi_SendOpenAck(WFSiParent* parent, WFSiFile* file);
void WFSi_SendAck();
BOOL WFSi_SendMessage(s32 type, u16 targets, u32 id, u32 size);
void WFSi_OnSendMessageDone(void* arg);
u32 WFSi_ReplaceRomArchive(WFSiTables* tables);
void WFSi_LoadTables(FSFile* program, BOOL shareRom);
s32 WFSi_RomArchiveProc(FSFile* file, s32 command);
s32 WFSi_WriteRomCallback(FSArchive* archive, const void* from, u32 to, u32 size);
s32 WFSi_ReadRomCallback(FSArchive* archive, void* to, const void* from, u32 size);
}

static inline void* allocate(u32 size)
{
    u32 irq = OS_DisableInterrupts();
    void* block = WFSi_Work->allocator(WFSi_Work->allocatorArg, size, NULL);
    OS_RestoreInterrupts(irq);
    return block;
}

static inline void release(void* block)
{
    u32 irq = OS_DisableInterrupts();
    WFSi_Work->allocator(WFSi_Work->allocatorArg, 0, block);
    OS_RestoreInterrupts(irq);
}

// ---------------------------------------------------------------- the thread that opens and closes files for the children

extern "C" {
void WFSi_EndTaskThread()
{
    while (!OS_IsThreadTerminated(&WFSi_Thread.thread)) {
        OS_WakeupThreadDirect(&WFSi_Thread.thread);
        OS_JoinThread(&WFSi_Thread.thread);
    }
}

void WFSi_CreateTaskThread()
{
    OS_InitThreadQueue(&WFSi_Thread.queue);
    OS_CreateThread(&WFSi_Thread.thread, WFSi_TaskThread, &WFSi_Thread, WFSi_Thread.stack + sizeof(WFSi_Thread.stack),
                    sizeof(WFSi_Thread.stack), WFSi_THREAD_PRIORITY);
    OS_WakeupThreadDirect(&WFSi_Thread.thread);
}

void WFSi_TaskThread(void* arg)
{
    WFSiParent* parent = &WFSi_Work->parent;
    for (;;) {
        u32 irq = OS_DisableInterrupts();
        WFSiFile* file;
        while ((file = parent->busyFiles) == NULL) {
            if (WFSi_Work->state == WFS_STATE_STOP) {
                OS_RestoreInterrupts(irq);
                return;
            }
            OS_SleepThread(NULL);
        }
        OS_RestoreInterrupts(irq);

        if (file->state == WFSi_FILE_OPENING) {
            FS_CreateFileFromRom(&file->file, file->offset, file->size);
            for (s32 i = 0; i < 2; i++) {
                file->bufferStart[i] = i * WFSi_FILE_BUFFER_SIZE;
                FS_ReadFile(&file->file, file->buffers[i], WFSi_FILE_BUFFER_SIZE);
            }
            file->packet = 0;
            file->lastBuffer = 1;
            file->readingBuffer = WFSi_NO_BUFFER;
            irq = OS_DisableInterrupts();
            WFSi_SendOpenAck(parent, file);
            OS_RestoreInterrupts(irq);
        } else {
            FS_CloseFile(&file->file);
            irq = OS_DisableInterrupts();
            WFSi_FromBusyToFree(parent, file);
            OS_RestoreInterrupts(irq);
        }
    }
}

void WFSi_NotifyBusy()
{
    OS_WakeupThreadDirect(&WFSi_Thread.thread);
}

// ---------------------------------------------------------------- for the game

// These children read the same at the same time: they get their answers together.
void WFS_EnableSync(u32 consoles)
{
    u32 irq = OS_DisableInterrupts();
    WFSi_Work->parent.synced = consoles & ~WFSi_PARENT;
    OS_RestoreInterrupts(irq);
}

// A parent's: the consoles that are connected, 0 for a child.
u32 WFS_GetCurrentBitmap()
{
    if (WFSi_IsInitialized && WFSi_Work->isParent)
        return WFSi_Work->parent.connected;
    return 0;
}

s32 WFS_GetStatus()
{
    return WFSi_Work != NULL ? WFSi_Work->state : WFS_STATE_STOP;
}

void WFS_End()
{
    WFSiWork* work = WFSi_Work;
    u32 irq = OS_DisableInterrupts();
    if (WFSi_IsInitialized) {
        if (work->tables != NULL) {
            release(work->tables);
            work->tables = NULL;
            work->tablesSize = 0;
        }
        work->state = WFS_STATE_STOP;
        if (!WFSi_Work->isParent) {
            FSFile* reading = work->reading;
            if (reading != NULL) {
                FSArchive* archive = reading->arc;
                work->reading = NULL;
                FS_NotifyArchiveAsyncEnd(archive, FS_RESULT_ERROR);
            }
            if (work->child.bitmap != NULL)
                release(work->child.bitmap);
        } else {
            WFSi_EndTaskThread();
        }
        WBT_End();
        WM_SetPortCallback(WFSi_Work->port, NULL, NULL);
        if (WFSi_Work != NULL)
            release(WFSi_Work);
        WFSi_Work = NULL;
        WFSi_IsInitialized = false;
    }
    OS_RestoreInterrupts(irq);
}

void WFS_Start()
{
    WFSi_Work->canSend = true;
    if (!WFSi_Work->isParent) {
        WMStatus* status = &WFSi_Work->child.status;
        WM_ReadStatus(status);
        WBT_SetOwnAid(status->aid);
        WBT_RequestSync(WFSi_PARENT, WFSi_OnChildSystemCallback);
    } else {
        WFSi_Work->state = WFS_STATE_READY;
        if (WFSi_Work->callback != NULL)
            WFSi_Work->callback(NULL);
    }
    WFSi_SetMPData();
}

void WFS_InitChild(s32 port, WFSEventCallback callback, WFSAllocator allocator, void* allocatorArg)
{
    u32 irq = OS_DisableInterrupts();
    if (WFSi_IsInitialized) {
        OS_RestoreInterrupts(irq);
        return;
    }
    WFSi_IsInitialized = true;
    WFSi_InitCommon(port, callback, allocator, allocatorArg);
    OS_RestoreInterrupts(irq);

    WFSiWork* work = WFSi_Work;
    WFSiChild* child = &work->child;
    work->isParent = false;
    DC_FlushRange(child, sizeof(*child));
    DC_WaitWriteBufferEmpty();
    for (s32 i = 0; i < WBT_AID_COUNT; i++) {
        child->infoBuffers.of[i] = &child->infos[i];
        child->blockBuffers.of[i] = NULL;
        child->bitmaps.of[i] = NULL;
    }
    child->bitmap = NULL;
    child->bitmapBlockSize = 0;
    child->blockId = 0;
    DC_FlushRange(child, sizeof(*child));
    DC_WaitWriteBufferEmpty();
    WBT_InitChild(WFSi_OnChildSystemCallback);
    work->state = WFS_STATE_IDLE;
}

// table: the program that the children run, NULL: the one on the card.
void WFS_InitParent(s32 port, WFSEventCallback callback, WFSAllocator allocator, void* allocatorArg, s32 packetSize,
                    void* table, BOOL shareRom)
{
    u32 irq = OS_DisableInterrupts();
    if (WFSi_IsInitialized) {
        OS_RestoreInterrupts(irq);
        return;
    }
    WFSi_IsInitialized = true;
    WFSi_InitCommon(port, callback, allocator, allocatorArg);
    OS_RestoreInterrupts(irq);

    WFSiWork* work = WFSi_Work;
    WFSiParent* parent = &work->parent;
    work->isParent = true;
    MI_CpuFill8(parent, 0, sizeof(*parent));
    DC_FlushRange(parent, sizeof(*parent));
    DC_WaitWriteBufferEmpty();

    parent->freeFiles = parent->files;
    for (WFSiFile* file = parent->files;; file = file->next) {
        file->next = file + 1;
        FS_InitFile(&file->file);
        file->userCount = 0;
        file->state = WFSi_FILE_FREE;
        file->blockId = file - parent->files + WFSi_FILES_BLOCK;
        if (file->next >= parent->files + WFSi_FILE_COUNT) {
            file->next = NULL;
            break;
        }
    }
    parent->synced = 0;
    parent->answers = 0;
    parent->isSending = false;
    parent->aliveFiles = NULL;
    parent->busyFiles = NULL;
    work->parentPacketSize = packetSize;
    parent->connected = WFSi_PARENT;
    parent->readers = 0;
    parent->isPacketSizeChanging = false;
    parent->withOldPacketSize = 0;
    parent->openCount = 0;
    parent->nextPacketSize = work->parentPacketSize;
    DC_FlushRange(parent, sizeof(*parent));
    DC_WaitWriteBufferEmpty();

    WBT_InitParent(work->parentPacketSize, work->childPacketSize, WFSi_OnParentSystemCallback);
    WFSi_LoadTables((FSFile*)table, shareRom);

    // The tables take one of the files for good.
    WFSiFile* file = parent->freeFiles;
    parent->freeFiles = file->next;
    file->next = parent->aliveFiles;
    parent->aliveFiles = file;
    file->userCount = 1;
    MI_CpuFill8(file, 0, sizeof(*file));
    WBT_RegisterBlock(&file->block, WFSi_TABLES_BLOCK, WFSi_NoUserInfo, work->tables, WFSi_Work->tablesSize, 0);
    work->state = WFS_STATE_IDLE;
    WFSi_CreateTaskThread();
}

void WFSi_InitCommon(s32 port, WFSEventCallback callback, WFSAllocator allocator, void* allocatorArg)
{
    WFSiWork* work = (WFSiWork*)allocator(allocatorArg, ALIGN_32(sizeof(WFSiWork)), NULL);
    if (work == NULL)
        OS_Terminate();
    WFSi_Work = work;
    FS_Init(FS_DMA_NOT_USE);
    work->port = port;
    work->canSend = false;
    work->isSending = false;
    work->state = WFS_STATE_STOP;
    work->callback = callback;
    work->allocator = allocator;
    work->allocatorArg = allocatorArg;
    work->reading = NULL;
    work->tablesSize = 0;
    work->tables = NULL;
    work->parentPacketSize = 0;
    work->childPacketSize = WFSi_CHILD_PACKET_SIZE;
    WFSi_Unused80C = 0;
    if (WM_SetPortCallback(work->port, WFSi_PortCallback, NULL) != WM_ERRCODE_SUCCESS)
        OS_Terminate();
}

// ---------------------------------------------------------------- the child

static inline void onChildMessage(WFSiChild* child, const WFSiMessage* message, s32 parentAid)
{
    if (message->type == WFSi_MESSAGE_OPEN_ACK) {
        if (message->size == 0) {
            WBT_RequestSync(WFSi_PARENT, WFSi_OnChildSystemCallback);
            return;
        }
        child->blockId = message->id;
        child->blockBuffers.of[parentAid] = WFSi_Work->reading->readTo;
        WBT_GetBlock(WFSi_PARENT, child->blockId, &child->blockBuffers, WFSi_Work->reading->readSize, &child->bitmaps,
                     WFSi_OnChildSystemCallback);
    } else if (message->type == WFSi_MESSAGE_CLOSE_ACK) {
        FSFile* file = WFSi_Work->reading;
        WFSi_Work->reading = NULL;
        file->pos += file->readSize;
        FS_NotifyArchiveAsyncEnd(file->arc, FS_RESULT_SUCCESS);
    }
}

// First the packets' sizes, then what the tables' block is, then the tables; after that a file for each read.
void WFSi_OnChildSystemCallback(void* arg)
{
    WBTCommand* command = (WBTCommand*)arg;
    s32 aid = WBT_AidbitmapToAid(command->peers);
    WFSiChild* child = &WFSi_Work->child;

    switch (command->type) {
    case WBT_COMMAND_SYNC:
        if (command->targets != 0)
            break;
        WFSi_Work->parentPacketSize = command->data.sync.peerPacketSize + WBT_PACKET_HEADER_SIZE;
        WFSi_Work->childPacketSize = command->data.sync.ownPacketSize + WBT_PACKET_HEADER_SIZE;
        if (WFSi_Work->tables == NULL) {
            WBT_GetBlockInfo(WFSi_PARENT, 0, &child->infoBuffers, WFSi_OnChildSystemCallback);
        } else if (WFSi_Work->reading != NULL) {
            WFSi_ReallocBitmap(child, -1);
            WFSi_ReadRequest(WFSi_Work->reading);
        }
        break;

    case WBT_COMMAND_GET_BLOCK_INFO:
        WFSi_Work->tablesSize = child->infoBuffers.of[aid]->size;
        WFSi_Work->tables = (WFSiTables*)allocate(WFSi_Work->tablesSize);
        WFSi_ReallocBitmap(child, WFSi_Work->tablesSize);
        child->blockBuffers.of[aid] = WFSi_Work->tables;
        WBT_GetBlock(WFSi_PARENT, WFSi_TABLES_BLOCK, &child->blockBuffers, WFSi_Work->tablesSize, &child->bitmaps,
                     WFSi_OnChildSystemCallback);
        break;

    case WBT_COMMAND_GET_BLOCK:
        if (command->targets != 0)
            break;
        if (WFSi_Work->state != WFS_STATE_READY) {
            DC_FlushRange(WFSi_Work->tables, WFSi_Work->tablesSize);
            child->romOffset = WFSi_ReplaceRomArchive(WFSi_Work->tables);
            WFSi_Work->state = WFS_STATE_READY;
            if (WFSi_Work->callback != NULL)
                WFSi_Work->callback(NULL);
        } else if (!WFSi_SendMessage(WFSi_MESSAGE_CLOSE, WFSi_PARENT, child->blockId, 1)) {
            OS_Terminate();
        }
        break;

    case WBT_COMMAND_SYSTEM:
        if (command->event == WBT_EVENT_USER_DATA)
            onChildMessage(child, (const WFSiMessage*)command->data.userData, aid);
        break;
    }
}

// For a block of this size. -1: the packets' size has changed, the last block counts.
void WFSi_ReallocBitmap(WFSiChild* child, s32 blockSize)
{
    if (blockSize < 0) {
        blockSize = child->bitmapBlockSize;
        child->bitmapBlockSize = 0;
    }
    if ((u32)child->bitmapBlockSize < (u32)blockSize) {
        child->bitmapBlockSize = blockSize;
        if (child->bitmap != NULL)
            release(child->bitmap);
        u32 packetSize = WFSi_Work->parentPacketSize - WBT_PACKET_HEADER_SIZE;
        u32 packetCount = (child->bitmapBlockSize + packetSize - 1) / packetSize;
        child->bitmap = (u32*)allocate((packetCount + 31) / 4 * 16);        // far more than a bit for each
        child->bitmaps.of[0] = child->bitmap;
    }
}

// ---------------------------------------------------------------- the parent

static inline void onOpen(WFSiParent* parent, const WFSiMessage* message, s32 aid)
{
    u32 size = message->size;
    u32 offset = message->id;
    u32 packetSize = message->packetSizeLow | message->packetSizeHigh << 8;
    u32 console = 1 << aid;
    if (parent->isPacketSizeChanging || packetSize != (u32)WFSi_Work->parentPacketSize) {
        parent->isPacketSizeChanging = true;
        parent->withOldPacketSize |= console;
        parent->readers |= console;
        return;
    }

    WFSiFile* file = WFSi_FindAlive(parent, offset, size);
    if (file != NULL) {
        parent->answers |= console;
        parent->messages[aid].id = file->blockId;
        file->userCount++;
    } else {
        WFSi_FindBusy(parent, offset, size)->waiting |= console;
    }
    parent->readers |= console;
}

static inline void onClose(WFSiParent* parent, const WFSiMessage* message, s32 aid)
{
    u32 irq = OS_DisableInterrupts();
    parent->answers |= 1 << aid;
    WFSiFile* file = WFSi_FindAliveForID(parent, message->id);
    if (file != NULL && --file->userCount <= 0) {
        file->waiting = 0;
        WBT_UnregisterBlock(message->id);
        WFSi_FromAliveToBusy(parent, file);
        WFSi_NotifyBusy();
    }
    OS_RestoreInterrupts(irq);
}

static inline bool isInBuffer(const WFSiFile* file, s32 buffer, s32 offset, s32 size)
{
    s32 at = offset - file->bufferStart[buffer];
    return at >= 0 && at + size <= WFSi_FILE_BUFFER_SIZE;
}

// Gives the packet that was asked for the last time, and reads ahead for this one.
static inline void onRequestData(WFSiParent* parent, WBTDataRequest* request)
{
    request->data = NULL;
    WFSiFile* file = WFSi_FindAliveForID(parent, request->blockId);
    if (file == NULL)
        return;
    s32 packet = file->packet;
    s32 nextPacket = request->packet;
    s32 packetSize = request->packetSize;
    if (file->readingBuffer != WFSi_NO_BUFFER && !(file->file.stat & FS_FILE_STAT_BUSY))
        file->readingBuffer = WFSi_NO_BUFFER;
    file->packet = nextPacket;

    s32 used;
    for (used = 0; used < 2; used++) {
        if (used != file->readingBuffer && isInBuffer(file, used, packet * packetSize, packetSize)) {
            request->packet = packet;
            request->data = file->buffers[used] + (packet * packetSize - file->bufferStart[used]);
            break;
        }
    }
    if (file->readingBuffer != WFSi_NO_BUFFER)
        return;

    s32 offset = nextPacket * packetSize;
    for (s32 i = 0; i < 2; i++) {
        if (isInBuffer(file, i, offset, packetSize))
            return;
    }
    s32 buffer = file->lastBuffer;
    do {
        if (++buffer >= 2)
            buffer = 0;
    } while (buffer == used);
    file->lastBuffer = buffer;
    file->readingBuffer = buffer;
    file->bufferStart[buffer] = offset & ~(WFSi_CARD_PAGE_SIZE - 1);
    FS_SeekFile(&file->file, file->bufferStart[buffer], FS_SEEK_SET);
    FS_ReadFileAsync(&file->file, file->buffers[buffer], WFSi_FILE_BUFFER_SIZE);
}

void WFSi_OnParentSystemCallback(void* arg)
{
    WBTCommand* command = (WBTCommand*)arg;
    s32 aid = WBT_AidbitmapToAid(command->peers);
    if (command->type != WBT_COMMAND_SYSTEM)
        return;

    WFSiParent* parent = &WFSi_Work->parent;
    if (command->event == WBT_EVENT_USER_DATA) {
        const WFSiMessage* message = (const WFSiMessage*)command->data.userData;
        parent->messages[aid] = *message;
        if (message->type == WFSi_MESSAGE_OPEN)
            onOpen(parent, message, aid);
        else if (message->type == WFSi_MESSAGE_CLOSE)
            onClose(parent, message, aid);
    } else if (command->event == WBT_EVENT_REQUEST_DATA) {
        onRequestData(parent, &command->data.request);
    }
}

// ---------------------------------------------------------------- packets

void WFSi_PortCallback(void* arg)
{
    const WMPortCallback* event = (const WMPortCallback*)arg;
    if (WFSi_Work == NULL || WFSi_Work->state == WFS_STATE_STOP)
        return;
    WFSiParent* parent = &WFSi_Work->parent;
    switch (event->state) {
    case WM_STATECODE_CONNECTED:
        if (WFSi_Work->isParent && !WFSi_Work->isSending)
            WFSi_SetMPData();
        break;

    case WM_STATECODE_DISCONNECTED:
        if (WFSi_Work->isParent) {
            parent->connected &= ~(1 << event->aid);
            WBT_CancelCurrentCommand(1 << event->aid);
        }
        break;

    case WM_STATECODE_PORT_RECV:
        if (WFSi_Work->isParent) {
            parent->connected |= 1 << event->aid;
            WBT_MpParentRecvHook(event->data, event->length, event->aid);
        } else {
            WBT_MpChildRecvHook(event->data, event->length);
        }
        break;
    }
}

void WFSi_OnSetMPDataDone(void* arg)
{
    if (WFSi_Work == NULL || WFSi_Work->state == WFS_STATE_STOP)
        return;
    WFSi_Work->canSend = true;
    WFSi_SendAck();
    WFSi_SetMPData();
}

void WFSi_SetMPData()
{
    WFSiWork* work = WFSi_Work;
    u16 size = work->isParent ? work->parentPacketSize : work->childPacketSize;
    if (!work->canSend)
        return;
    if (work->isParent)
        size = WBT_MpParentSendHook(work->sendBuffer, size);
    else
        size = WBT_MpChildSendHook(work->sendBuffer, size);
    s32 result = WM_SetMPDataToPortEx(WFSi_OnSetMPDataDone, NULL, work->sendBuffer, size, WM_ALL_CONSOLES, work->port,
                                      WFSi_PORT_PRIORITY);
    work->isSending = result == WM_ERRCODE_OPERATING;
    work->canSend = !WFSi_Work->isSending;
}

// Asks the parent to open what the file wants to read.
void WFSi_ReadRequest(FSFile* file)
{
    WFSiChild* child = &WFSi_Work->child;
    WFSi_ReallocBitmap(child, file->readSize);
    WFSi_Work->reading = file;
    if (!WFSi_SendMessage(WFSi_MESSAGE_OPEN, WFSi_PARENT, child->romOffset + file->pos, file->readSize))
        OS_Terminate();
}

// ---------------------------------------------------------------- the parent's files

void WFSi_FromBusyToFree(WFSiParent* parent, WFSiFile* file)
{
    WFSi_MoveList(&parent->busyFiles, &parent->freeFiles, file);
    file->state = WFSi_FILE_FREE;
    parent->openCount--;
}

void WFSi_FromAliveToBusy(WFSiParent* parent, WFSiFile* file)
{
    WFSi_MoveList(&parent->aliveFiles, &parent->busyFiles, file);
    file->state = WFSi_FILE_CLOSING;
}

void WFSi_FromBusyToAlive(WFSiParent* parent, WFSiFile* file)
{
    WFSi_MoveList(&parent->busyFiles, &parent->aliveFiles, file);
    file->state = WFSi_FILE_ALIVE;
}

WFSiFile* WFSi_FromFreeToBusy(WFSiParent* parent)
{
    WFSiFile* file = parent->freeFiles;
    WFSi_MoveList(&parent->freeFiles, &parent->busyFiles, file);
    file->state = WFSi_FILE_OPENING;
    parent->openCount++;
    return file;
}

// To the end of the other list.
void WFSi_MoveList(WFSiFile** from, WFSiFile** to, WFSiFile* file)
{
    u32 irq = OS_DisableInterrupts();
    for (; *from != NULL; from = &(*from)->next) {
        if (*from == file) {
            *from = file->next;
            while (*to != NULL)
                to = &(*to)->next;
            *to = file;
            file->next = NULL;
            break;
        }
    }
    OS_RestoreInterrupts(irq);
}

WFSiFile* WFSi_FindAliveForID(WFSiParent* parent, u32 blockId)
{
    WFSiFile* file;
    for (file = parent->aliveFiles; file != NULL; file = file->next) {
        if (file->state == WFSi_FILE_ALIVE && file->block.info.id == blockId)
            break;
    }
    return file;
}

// When nobody has asked for it yet, the thread begins to open it.
WFSiFile* WFSi_FindBusy(WFSiParent* parent, u32 offset, u32 size)
{
    WFSiFile* file;
    for (file = parent->busyFiles; file != NULL; file = file->next) {
        if (file->state == WFSi_FILE_OPENING && file->offset == offset && file->size == size)
            break;
    }
    if (file == NULL) {
        file = WFSi_FromFreeToBusy(parent);
        file->userCount = 0;
        file->offset = offset;
        file->size = size;
        WFSi_NotifyBusy();
    }
    return file;
}

WFSiFile* WFSi_FindAlive(WFSiParent* parent, u32 offset, u32 size)
{
    WFSiFile* file;
    for (file = parent->aliveFiles; file != NULL; file = file->next) {
        if (file->state == WFSi_FILE_ALIVE && offset == file->file.top && size == FS_GetLength(&file->file))
            break;
    }
    return file;
}

// ---------------------------------------------------------------- messages

// The file is open: all that wait for it get the block's number.
void WFSi_SendOpenAck(WFSiParent* parent, WFSiFile* file)
{
    u32 irq = OS_DisableInterrupts();
    if (WFSi_Work != NULL && WFSi_Work->state != WFS_STATE_STOP) {
        s32 waiting = file->waiting;
        file->waiting = 0;
        parent->answers |= waiting;
        if (file->userCount <= 0) {
            u32 size = FS_GetLength(&file->file);
            const void* data = size <= WFSi_FILE_BUFFER_SIZE ? file->buffers[0] : NULL;
            WBT_RegisterBlock(&file->block, file->blockId, WFSi_NoUserInfo, data, size, 0);
            WFSi_FromBusyToAlive(parent, file);
        }
        for (s32 i = 0; 1 << i <= waiting; i++) {
            if (waiting & 1 << i) {
                file->userCount++;
                parent->messages[i].id = file->blockId;
            }
        }
    }
    OS_RestoreInterrupts(irq);
}

// One message goes to all consoles that get the same answer.
void WFSi_SendAck()
{
    WFSiWork* work = WFSi_Work;
    if (work == NULL || !work->isParent)
        return;
    WFSiParent* parent = &work->parent;
    if (parent->isSending)
        return;
    parent->answers &= parent->connected;
    parent->synced &= parent->connected;
    parent->readers &= parent->connected;
    parent->withOldPacketSize &= parent->connected;

    if (parent->isPacketSizeChanging && parent->openCount == 0) {
        parent->isPacketSizeChanging = false;
        work->parentPacketSize = parent->nextPacketSize;
        WBT_SetPacketSize(work->parentPacketSize, work->childPacketSize);
        if (parent->withOldPacketSize != 0 && WFSi_SendMessage(WFSi_MESSAGE_OPEN_ACK, parent->withOldPacketSize, 0, 0)) {
            parent->isSending = true;
            parent->withOldPacketSize = 0;
        }
        return;
    }

    s32 targets = parent->answers;
    if (targets == 0)
        return;
    s32 synced = parent->synced;
    bool isTogether = synced != 0 && synced == (synced & targets);
    if (isTogether)
        targets = synced;
    else
        targets &= ~synced;

    WFSiMessage* answer = NULL;
    for (s32 i = 0; 1 << i <= targets; i++) {
        if (!(targets & 1 << i))
            continue;
        WFSiMessage* message = &parent->messages[i];
        if (answer == NULL)
            answer = message;
        else if (answer->type != message->type || answer->id != message->id)
            targets &= ~(1 << i);
    }
    if (isTogether && targets != synced)
        parent->synced = 0;             // they don't read the same after all
    if (answer == NULL)
        return;

    if (answer->type == WFSi_MESSAGE_OPEN) {
        answer->type = WFSi_MESSAGE_OPEN_ACK;
    } else if (answer->type == WFSi_MESSAGE_CLOSE) {
        answer->type = WFSi_MESSAGE_CLOSE_ACK;
        parent->readers &= ~targets;
    }
    if (WFSi_SendMessage(answer->type, targets, answer->id, 1)) {
        parent->isSending = true;
        parent->answers &= ~targets;
    }
}

BOOL WFSi_SendMessage(s32 type, u16 targets, u32 id, u32 size)
{
    WFSiMessage message;
    message.type = type;
    message.size = size;
    message.id = id;
    message.packetSizeHigh = (u8)(WFSi_Work->parentPacketSize >> 8);
    message.packetSizeLow = WFSi_Work->parentPacketSize;
    return WBT_PutUserData(targets, &message, sizeof(message) - sizeof(message.padding), WFSi_OnSendMessageDone);
}

void WFSi_OnSendMessageDone(void* arg)
{
    if (WFSi_Work == NULL || WFSi_Work->state == WFS_STATE_STOP || !WFSi_Work->isParent)
        return;
    if (((const WBTCommand*)arg)->targets != 0)
        return;
    WFSi_Work->parent.isSending = false;
    WFSi_SendAck();
}

// ---------------------------------------------------------------- the tables

// Returns where the program is on the parent's card.
u32 WFSi_ReplaceRomArchive(WFSiTables* tables)
{
    WFSiTablePlace places[WFSi_TABLE_COUNT];
    FSArchive* rom = FS_FindArchive(WFSi_ROM_NAME, sizeof(WFSi_ROM_NAME) - 1);
    FS_UnloadArchive(rom);
    FS_SetArchiveProc(rom, WFSi_RomArchiveProc, FS_ARCHIVE_PROC_ALL);

    u32 romOffset = tables->romOffset;
    const WFSiTable* table = &tables->first;
    for (s32 i = 0; i < WFSi_TABLE_COUNT; i++) {
        places[i].data = table->data;
        places[i].size = table->size;
        table = (const WFSiTable*)(table->data + ALIGN_32(table->size));
    }
    FS_LoadArchive(rom, 0, (u32)places[WFSi_TABLE_FAT].data, places[WFSi_TABLE_FAT].size, (u32)places[WFSi_TABLE_FNT].data,
                   places[WFSi_TABLE_FNT].size, (void*)WFSi_ReadRomCallback, (void*)WFSi_WriteRomCallback);
    FS_AttachOverlayTable(MI_PROCESSOR_ARM9, places[WFSi_TABLE_OVERLAYS].data, places[WFSi_TABLE_OVERLAYS].size);
    FS_AttachOverlayTable(MI_PROCESSOR_ARM7, places[WFSi_TABLE_OVERLAYS + 1].data, places[WFSi_TABLE_OVERLAYS + 1].size);
    return romOffset;
}

// The files that the overlays of the children's own program are in, behind those of the card.
static inline void addOverlayFiles(FSFile* rom, WFSiTable* const* tables, const FSRomTables* romTables, u32 programOffset)
{
    WFSiFatEntry* files = (WFSiFatEntry*)tables[WFSi_TABLE_FAT]->data;
    u32 fileCount = tables[WFSi_TABLE_FAT]->size / sizeof(WFSiFatEntry);
    for (s32 i = WFSi_TABLE_OVERLAYS; i < WFSi_TABLE_COUNT; i++) {
        FSRomOverlay* overlays = (FSRomOverlay*)tables[i]->data;
        s32 count = tables[i]->size / sizeof(FSRomOverlay);
        for (s32 j = 0; j < count; j++) {
            FS_SeekFile(rom, programOffset + romTables->fat.offset + overlays[j].fileId * sizeof(WFSiFatEntry), FS_SEEK_SET);
            FS_ReadFile(rom, &files[fileCount], sizeof(WFSiFatEntry));
            files[fileCount].top += programOffset;
            files[fileCount].bottom += programOffset;
            overlays[j].fileId = fileCount++;
        }
    }
    tables[WFSi_TABLE_FAT]->size = fileCount * sizeof(WFSiFatEntry);
}

// program: a file on the card with the program that the children run, NULL: the card's own. shareRom: that program uses the
// card's files, not its own.
void WFSi_LoadTables(FSFile* program, BOOL shareRom)
{
    FSRomRegion regions[WFSi_TABLE_COUNT];
    s32 sizes[WFSi_TABLE_COUNT];
    WFSiTable* tables[WFSi_TABLE_COUNT];
    WFSiRomHeader ownHeader;
    FSFile rom;
    bool isShared = program != NULL && shareRom;

    FS_InitFile(&rom);
    FS_CreateFileFromRom(&rom, 0, 0x7FFFFFFF);

    const FSRomTables* romTables;
    u32 programOffset;
    u32 filesOffset;
    if (program == NULL) {
        programOffset = 0;
        filesOffset = 0;
        romTables = FS_ROM_TABLES;
    } else {
        u32 position = program->pos - program->top;
        programOffset = program->pos;
        filesOffset = programOffset;
        FS_ReadFile(program, &ownHeader, sizeof(ownHeader));
        FS_SeekFile(program, position, FS_SEEK_SET);
        romTables = &ownHeader.tables;
    }

    if (!isShared) {
        regions[WFSi_TABLE_FAT] = romTables->fat;
        regions[WFSi_TABLE_FNT] = romTables->fnt;
        regions[WFSi_TABLE_OVERLAYS] = romTables->overlays[MI_PROCESSOR_ARM9];
        regions[WFSi_TABLE_OVERLAYS + 1] = romTables->overlays[MI_PROCESSOR_ARM7];
    } else {
        filesOffset = 0;
        regions[WFSi_TABLE_FAT] = FS_ROM_TABLES->fat;
        regions[WFSi_TABLE_FNT] = FS_ROM_TABLES->fnt;
        regions[WFSi_TABLE_OVERLAYS].offset = romTables->overlays[MI_PROCESSOR_ARM9].offset + programOffset;
        regions[WFSi_TABLE_OVERLAYS].size = romTables->overlays[MI_PROCESSOR_ARM9].size;
        regions[WFSi_TABLE_OVERLAYS + 1].offset = romTables->overlays[MI_PROCESSOR_ARM7].offset + programOffset;
        regions[WFSi_TABLE_OVERLAYS + 1].size = romTables->overlays[MI_PROCESSOR_ARM7].size;
    }

    s32 size = sizeof(u32);
    for (s32 i = 0; i < WFSi_TABLE_COUNT; i++) {
        sizes[i] = ALIGN_32(regions[i].size);
        size += sizeof(u32) + sizes[i];
    }
    if (isShared) {
        for (s32 i = WFSi_TABLE_OVERLAYS; i < WFSi_TABLE_COUNT; i++) {
            u32 more = ALIGN_32(regions[i].size / sizeof(FSRomOverlay) * sizeof(WFSiFatEntry));
            sizes[WFSi_TABLE_FAT] += more;
            size += more;
        }
    }

    WFSiTables* block = (WFSiTables*)allocate(size);
    block->romOffset = filesOffset;
    WFSiTable* table = &block->first;
    for (s32 i = 0; i < WFSi_TABLE_COUNT; i++) {
        tables[i] = table;
        table->size = regions[i].size;
        FS_SeekFile(&rom, filesOffset + regions[i].offset, FS_SEEK_SET);
        FS_ReadFile(&rom, table->data, table->size);
        table = (WFSiTable*)(table->data + sizes[i]);
    }
    if (isShared)
        addOverlayFiles(&rom, tables, romTables, programOffset);

    DC_FlushRange(block, size);
    DC_WaitWriteBufferEmpty();
    FS_CloseFile(&rom);
    WFSi_Work->tables = block;
    WFSi_Work->tablesSize = size;
}

// The child's archive: reads go to the parent.
s32 WFSi_RomArchiveProc(FSFile* file, s32 command)
{
    switch (command) {
    case FS_COMMAND_READFILE:
        if (WFSi_Work == NULL || WFSi_Work->state != WFS_STATE_READY)
            return FS_RESULT_ERROR;
        if (file->readSize == 0)
            return FS_RESULT_SUCCESS;
        WFSi_ReadRequest(file);
        return FS_RESULT_PROC_ASYNC;
    case FS_COMMAND_WRITEFILE:
        return FS_RESULT_UNSUPPORTED;
    default:
        return FS_RESULT_PROC_UNKNOWN;
    }
}

s32 WFSi_WriteRomCallback(FSArchive* archive, const void* from, u32 to, u32 size)
{
    return FS_RESULT_FAILURE;
}

// For the tables, which are in memory.
s32 WFSi_ReadRomCallback(FSArchive* archive, void* to, const void* from, u32 size)
{
    MI_CpuCopy8(from, to, size);
    return FS_RESULT_SUCCESS;
}
}
