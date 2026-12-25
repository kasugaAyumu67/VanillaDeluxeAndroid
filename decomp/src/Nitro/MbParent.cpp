// Download play: how the parent talks to each child, from its request to the start of the program.
#include "Nitro/FsInternal.hpp"
#include "Nitro/MbInternal.hpp"

#define NOTHING_TO_SEND 21                  // no WMErrCode has this number
#define NO_GAME_NUMBER -1
#define RELOAD_WAIT 2
#define RELOAD_PRIORITY 4
#define REQUEST_SIZE (MB_REQUEST_SIZE - 1)      // without the last byte, which nothing uses
#define BLOCKS_AHEAD 2

enum Response {                             // to a child's request, in childResponses
    RESPONSE_NONE = 0,
    RESPONSE_DOWNLOAD = 2,
    RESPONSE_ACCEPT = 3,
    RESPONSE_KICK = 4,
    RESPONSE_BOOT = 5
};

extern "C" {
u8 MBi_LastFileInfoGame = MB_NO_GAME;       // whose MB_MESSAGE_FILE_INFO went out last
u32 MBi_AskedGames;                         // of which a child asked for a block just now: bits by their numbers

void MBi_CommCallParentError(u16 aid, u16 error);
u16 MBi_calc_nextsendblock(u16 block, u16 asked);
void MBi_calc_sendblock(u8 game);
s32 MBi_CommParentSendData();
s32 MBi_CommParentSendBlock();
void MBi_ReloadCache(MBiTask* task);
s32 MBi_CommParentSendDLFileInfo();
s32 MBi_CommParentSendMsg(u8 type, u16 receivers);
void MBi_CommParentRecvData(const WMMPReceivedHeader* received);
void MBi_CommParentRecvDataPerChild(const WMMPReceived* received, u16 aid);
}

void MBi_CommCallParentError(u16 aid, u16 error)
{
    MBi_CommChangeParentStateCallbackOnly(aid, MB_COMM_PSTATE_ERROR, &error);
}

BOOL MBi_IsChild(u16 aid)
{
    return aid >= 1 && aid <= MB_CHILD_COUNT;
}

u16 MBi_calc_nextsendblock(u16 block, u16 asked)
{
    return asked > block ? asked : block;
}

// Some blocks go out before the children ask for them.
void MBi_calc_sendblock(u8 number)
{
    if (!(MBi_AskedGames & 1 << number))
        return;
    MBiGame* game = &MBi_ParentWork->games[number];
    if (!game->isUsed)
        return;
    if (game->receivers == 0)
        return;
    if (game->nextBlock <= game->currentBlock && game->currentBlock <= game->nextBlock + BLOCKS_AHEAD)
        game->currentBlock++;
    else
        game->currentBlock = game->nextBlock;
}

struct Receivers {                          // of each message
    u16 waitRequest;
    u16 fileInfo;
    u16 refused;
    u16 boot;
    u16 memberFull;
};

// One message at a time, the most urgent one.
s32 MBi_CommParentSendData()
{
    Receivers receivers;
    MI_CpuClear16(&receivers, sizeof(receivers));
    for (u16 aid = 1; aid <= MB_CHILD_COUNT; aid++) {
        switch (MBi_ParentWork->childStates[aid - 1]) {
        case MB_COMM_PSTATE_CONNECTED:
            receivers.waitRequest |= 1 << aid;
            break;
        case MB_COMM_PSTATE_REQ_ACCEPTED:
            receivers.fileInfo |= 1 << aid;
            break;
        case MB_COMM_PSTATE_KICKED:
            receivers.refused |= 1 << aid;
            break;
        case MB_COMM_PSTATE_BOOT_REQUEST:
            receivers.boot |= 1 << aid;
            break;
        case MB_COMM_PSTATE_MEMBER_FULL:
            receivers.memberFull |= 1 << aid;
            break;
        }
    }

    s32 result;
    if (receivers.boot)
        result = MBi_CommParentSendMsg(MB_MESSAGE_BOOT, receivers.boot);
    else if (receivers.waitRequest)
        result = MBi_CommParentSendMsg(MB_MESSAGE_WAIT_REQUEST, receivers.waitRequest);
    else if (receivers.memberFull)
        result = MBi_CommParentSendMsg(MB_MESSAGE_MEMBER_FULL, receivers.memberFull);
    else if (receivers.refused)
        result = MBi_CommParentSendMsg(MB_MESSAGE_REFUSED, receivers.refused);
    else if (receivers.fileInfo)
        result = MBi_CommParentSendDLFileInfo();
    else
        result = MBi_CommParentSendBlock();
    if (result == NOTHING_TO_SEND)
        result = MBi_CommParentSendMsg(MB_MESSAGE_NONE, WM_ALL_CONSOLES);
    return result;
}

// In place of the part that is furthest behind.
static inline void beginReload(MBiCache* cache, u32 offset)
{
    MBiTask* task = &MBi_ParentWork->cacheTask;
    if (MBi_IsTaskBusy(task))
        return;
    if (cache->wait != 0) {
        cache->wait--;
        return;
    }
    MBiCacheEntry* lowest = NULL;
    for (s32 i = 0; i < MB_CACHE_ENTRY_COUNT; i++) {
        MBiCacheEntry* entry = &cache->entries[i];
        if (entry->state == MB_CACHE_READY && (lowest == NULL || lowest->offset > entry->offset))
            lowest = entry;
    }
    if (lowest == NULL)
        OS_Terminate();
    cache->wait = RELOAD_WAIT;
    lowest->state = MB_CACHE_LOADING;
    lowest->offset = offset & ~(MB_CACHE_LINE - 1);
    task->args[0] = lowest;
    task->args[1] = cache;
    MBi_SetTask(task, MBi_ReloadCache, NULL, RELOAD_PRIORITY);
}

// The programs take turns.
s32 MBi_CommParentSendBlock()
{
    MBiParentMessage message;
    MBiBlockInfo block;
    if (MBi_ParentWork->gameCount == 0)
        return NOTHING_TO_SEND;
    u8 i;
    for (i = 0; i < MB_GAME_COUNT; i++) {
        MBi_ParentWork->currentGame = (MBi_ParentWork->currentGame + 1) % MB_GAME_COUNT;
        const MBiGame* game = &MBi_ParentWork->games[MBi_ParentWork->currentGame];
        if (game->isUsed && game->receivers != 0)
            break;
    }
    if (i == MB_GAME_COUNT)
        return NOTHING_TO_SEND;

    MBi_calc_sendblock(MBi_ParentWork->currentGame);
    MBiGame* game = &MBi_ParentWork->games[MBi_ParentWork->currentGame];
    if (!MBi_get_blockinfo(&block, &game->blocks, game->currentBlock, &game->fileInfo))
        return NOTHING_TO_SEND;
    message.type = MB_MESSAGE_BLOCK;
    message.fileNo = MBi_ParentWork->currentGame;
    message.block = MBi_ParentWork->games[MBi_ParentWork->currentGame].currentBlock;
    void* to = MBi_MakeParentSendBuffer(&message, MBi_ParentWork->message);

    game = &MBi_ParentWork->games[MBi_ParentWork->currentGame];
    MBiCache* cache = game->cache;
    u32 offset = block.offset - game->blocks.offsets[block.segment] + game->segmentOffsets[block.segment];
    if (!MBi_ReadFromCache(cache, offset, to, block.size)) {
        beginReload(cache, offset);
        return NOTHING_TO_SEND;
    }
    return MBi_BlockHeaderEnd(block.size + MB_PARENT_MESSAGE_SIZE, MBi_ParentWork->games[MBi_ParentWork->currentGame].receivers,
                              MBi_ParentWork->message);
}

void MBi_ReloadCache(MBiTask* task)
{
    MBiCache* cache = (MBiCache*)task->args[1];
    MBiCacheEntry* entry = (MBiCacheEntry*)task->args[0];
    FSFile file;
    FS_InitFile(&file);
    u32 offset = entry->offset;
    if (FS_OpenFileDirect(&file, FS_FindArchive(cache->archiveName, cache->archiveNameLength), offset, offset + entry->size,
                          FS_DMA_NOT_USE)) {
        if (FS_ReadFile(&file, entry->data, entry->size) == (s32)entry->size)
            entry->state = MB_CACHE_READY;
        FS_CloseFile(&file);
    }
    if (entry->state != MB_CACHE_READY)
        OS_Terminate();
}

s32 MBi_CommParentSendDLFileInfo()
{
    MBiParentMessage message;
    u8 counts[MB_GAME_COUNT];               // children that wait for it
    u16 receivers = 0;
    s8 number = NO_GAME_NUMBER;
    MI_CpuClear8(counts, sizeof(counts));
    for (u16 aid = 1; aid <= MB_CHILD_COUNT; aid++) {
        if (MBi_ParentWork->childStates[aid - 1] == MB_COMM_PSTATE_REQ_ACCEPTED)
            counts[(s8)MBi_ParentWork->childGames[aid - 1]]++;
    }

    u8 next = MBi_LastFileInfoGame;
    for (u8 i = 0; i < MB_GAME_COUNT; i++) {
        next = (next + 1) % MB_GAME_COUNT;
        if (MBi_ParentWork->games[next].isUsed && counts[next] != 0) {
            number = next;
            break;
        }
    }
    if (number == NO_GAME_NUMBER)
        return NOTHING_TO_SEND;
    MBi_LastFileInfoGame = number;

    for (u16 aid = 1; aid <= MB_CHILD_COUNT; aid++) {
        if (MBi_ParentWork->childStates[aid - 1] == MB_COMM_PSTATE_REQ_ACCEPTED
            && (s8)MBi_ParentWork->childGames[aid - 1] == number)
            receivers |= 1 << aid;
    }
    message.type = MB_MESSAGE_FILE_INFO;
    message.fileNo = number;
    void* to = MBi_MakeParentSendBuffer(&message, MBi_ParentWork->message);
    if (to != NULL)
        MI_CpuCopy8(&MBi_ParentWork->games[number].fileInfo, to, sizeof(MBiFileInfo));
    return MBi_BlockHeaderEnd(sizeof(MBiFileInfo) + MB_PARENT_MESSAGE_SIZE, receivers, MBi_ParentWork->message);
}

s32 MBi_CommParentSendMsg(u8 type, u16 receivers)
{
    MBiParentMessage message;
    message.type = type;
    MBi_MakeParentSendBuffer(&message, MBi_ParentWork->message);
    return MBi_BlockHeaderEnd(MB_PARENT_MESSAGE_SIZE, receivers, MBi_ParentWork->message);
}

void MBi_CommParentRecvData(const WMMPReceivedHeader* received)
{
    for (u16 i = 0; i < MB_GAME_COUNT; i++) {
        MBiGame* game = &MBi_ParentWork->games[i];
        if (game->isUsed)
            game->nextBlock = 0;
    }
    MBi_AskedGames = 0;
    for (u16 aid = 1; aid <= MB_CHILD_COUNT; aid++) {
        const WMMPReceived* data = WM_ReadMPData(received, aid);
        if (data != NULL && data->length != 0xFFFF && data->length != 0)
            MBi_CommParentRecvDataPerChild(data, aid);
    }
}

// Whether the child can have the program; when it can, MB_CommResponseRequest decides.
static inline void answerRequest(const MBiRequest* request, u16 aid, u32 i)
{
    u16 console = 1 << aid;
    u8 number = request->fileNo;
    MBiGame* game = &MBi_ParentWork->games[number];
    if (number < MB_GAME_COUNT && game->isUsed && MBi_ParentWork->childGgids[i] == game->registry->ggid) {
        u8 count = 0;
        for (u8 k = 0; k < 16; k++) {
            if (game->players & 1 << k)
                count++;
        }
        if (count >= game->registry->maxPlayers) {
            MBi_ParentWork->childResponses[i] = RESPONSE_NONE;
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_MEMBER_FULL, NULL);
            return;
        }
    } else {
        MBi_ParentWork->childResponses[i] = RESPONSE_KICK;
    }

    switch (MBi_ParentWork->childResponses[i]) {
    case RESPONSE_ACCEPT:
        if (MBi_ParentWork->players & console)
            break;
        MBi_ParentWork->playerCount++;
        MBi_ParentWork->players |= console;
        MBi_ParentWork->childGames[i] = number;
        game->players |= console;
        game->changedPlayers |= console;
        MBi_ParentWork->childResponses[i] = RESPONSE_NONE;
        MBi_CommChangeParentState(aid, MB_COMM_PSTATE_REQ_ACCEPTED, NULL);
        break;
    case RESPONSE_KICK:
        MBi_ParentWork->childResponses[i] = RESPONSE_NONE;
        MBi_CommChangeParentState(aid, MB_COMM_PSTATE_KICKED, NULL);
        break;
    }
}

void MBi_CommParentRecvDataPerChild(const WMMPReceived* received, u16 aid)
{
    if (aid == 0 || aid > MB_CHILD_COUNT)
        return;
    MBiChildMessage message;
    const void* data = MBi_SetRecvBufferFromChild((const u8*)received->data, &message, aid);
    u32 i = aid - 1;
    s32 state = MBi_ParentWork->childStates[i];
    switch (message.type) {
    case MB_MESSAGE_REQUEST:
        if (state == MB_COMM_PSTATE_CONNECTED) {
            if (data == NULL)
                return;
            MBiRequest request;
            MI_CpuCopy8(data, &request, REQUEST_SIZE);
            MBi_ParentWork->childGgids[i] = request.ggid;
            MBi_ParentWork->childVersions[i] = request.version;
            MI_CpuCopy8(&request.user, &MBi_ParentWork->childUsers[i], sizeof(request.user));
            MBi_ParentWork->childUsers[i].playerNo = aid;
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_REQUESTED, &request.user);
        }
        if (state == MB_COMM_PSTATE_REQUESTED)
            answerRequest((const MBiRequest*)data, aid, i);
        break;
    case MB_MESSAGE_GOT_FILE_INFO:
        if (state == MB_COMM_PSTATE_REQ_ACCEPTED) {
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_WAIT_TO_SEND, NULL);
        } else if (state == MB_COMM_PSTATE_WAIT_TO_SEND && MBi_ParentWork->childResponses[i] == RESPONSE_DOWNLOAD) {
            u8 number = MBi_ParentWork->childGames[i];
            MBi_ParentWork->games[number].receivers |= 1 << aid;
            MBi_ParentWork->games[number].currentBlock = 0;
            MBi_ParentWork->childResponses[i] = RESPONSE_NONE;
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_SEND_PROCEED, NULL);
        }
        break;
    case MB_MESSAGE_NEXT_BLOCK:
        if (state == MB_COMM_PSTATE_SEND_PROCEED) {
            u8 number = MBi_ParentWork->childGames[i];
            if (number == MB_NO_GAME)
                return;
            u16 next = MBi_calc_nextsendblock(MBi_ParentWork->games[number].nextBlock, message.u.next.block);
            MBi_ParentWork->games[number].nextBlock = next;
            MBi_AskedGames |= 1 << number;
        }
        break;
    case MB_MESSAGE_GOT_ALL:
        if (state == MB_COMM_PSTATE_SEND_PROCEED) {
            u8 number = MBi_ParentWork->childGames[i];
            if (number == MB_NO_GAME)
                return;
            MBi_ParentWork->games[number].receivers &= ~(1 << aid);
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_SEND_COMPLETE, NULL);
        } else if (state == MB_COMM_PSTATE_SEND_COMPLETE && MBi_ParentWork->childResponses[i] == RESPONSE_BOOT) {
            MBi_ParentWork->childResponses[i] = RESPONSE_NONE;
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_BOOT_REQUEST, NULL);
        }
        break;
    }
}

static inline void disconnectChild(void* arg)
{
    const WMStartParentCallback* event = (const WMStartParentCallback*)arg;
    if (!(event->aid >= 1 && event->aid <= MB_CHILD_COUNT))
        return;
    MBi_ForgetChild(event->aid);
    // It starts the program now.
    if (MBi_ParentWork->childStates[event->aid - 1] == MB_COMM_PSTATE_BOOT_REQUEST)
        MBi_CommChangeParentState(event->aid, MB_COMM_PSTATE_BOOT_STARTABLE, NULL);
    MBi_CommChangeParentState(event->aid, MB_COMM_PSTATE_DISCONNECTED, arg);
    MBi_ParentWork->childStates[event->aid - 1] = MB_COMM_PSTATE_NONE;
}

static inline void sendNextBeacon()
{
    for (u8 i = 0; i < MB_GAME_COUNT; i++) {
        MBiGame* game = &MBi_ParentWork->games[i];
        if (game->isUsed && game->changedPlayers != 0) {
            MB_UpdateGameInfoMember(&game->gameInfo, MBi_ParentWork->childUsers, game->players, game->changedPlayers);
            MBi_ParentWork->games[i].changedPlayers = 0;
        }
    }
    u32 ggid = MBi_GetGgid();
    u16 tgid = MBi_GetTgid();
    MB_SendGameInfoBeacon(ggid, tgid, MBi_GetAttribute());
}

void MBi_CommParentCallback(s32 event, void* arg)
{
    switch (event) {
    case MB_EVENT_INIT_COMPLETE:
        MBi_CommChangeParentState(0, MB_COMM_PSTATE_INIT_COMPLETE, arg);
        break;
    case MB_EVENT_CHILD_CONNECTED: {
        u16 aid = ((const WMStartParentCallback*)arg)->aid;
        if (aid >= 1 && aid <= MB_CHILD_COUNT)
            MBi_CommChangeParentState(aid, MB_COMM_PSTATE_CONNECTED, arg);
        break;
    }
    case MB_EVENT_CHILD_DISCONNECTED:
        disconnectChild(arg);
        break;
    case MB_EVENT_PARENT_RECEIVED:
        MBi_CommParentRecvData((const WMMPReceivedHeader*)arg);
        break;
    case MB_EVENT_SEND_ENABLED:
        MBi_CommParentSendData();
        break;
    case MB_EVENT_BEACON_SENT:
        sendNextBeacon();
        break;
    case MB_EVENT_API_ERROR:
        MBi_CommCallParentError(0, MBi_GetErrorOfCode(((const WMCallback*)arg)->errcode));
        break;
    case MB_EVENT_CALLBACK_ERROR:
        MBi_CommCallParentError(0, MBi_GetErrorOfApi(((const WMCallback*)arg)->apiid));
        break;
    }

    if (event == MB_EVENT_END_COMPLETE) {
        MBCommPStateCallback callback = MBi_ParentWork->stateCallback;
        MIi_CpuClearFast(0, MBi_ParentWork, sizeof(MBiParentWork));
        MBi_ParentWork = NULL;
        if (callback != NULL)
            callback(0, MB_COMM_PSTATE_END, NULL);
    }
}

void MBi_CommChangeParentStateCallbackOnly(u16 aid, s32 state, void* arg)
{
    if (MBi_ParentWork->stateCallback != NULL)
        MBi_ParentWork->stateCallback(aid, state, arg);
}

void MBi_CommChangeParentState(u16 aid, s32 state, void* arg)
{
    if (MBi_IsChild(aid))
        MBi_ParentWork->childStates[aid - 1] = state;
    MBi_CommChangeParentStateCallbackOnly(aid, state, arg);
}

// False: the child doesn't wait for this.
BOOL MB_CommResponseRequest(u16 aid, u32 response)
{
    u32 irq = OS_DisableInterrupts();
    s32 state;
    u16 value;
    switch (response) {
    case MB_COMM_RESPONSE_KICK:
        state = MB_COMM_PSTATE_REQUESTED;
        value = RESPONSE_KICK;
        break;
    case MB_COMM_RESPONSE_ACCEPT:
        state = MB_COMM_PSTATE_REQUESTED;
        value = RESPONSE_ACCEPT;
        break;
    case MB_COMM_RESPONSE_DOWNLOAD:
        state = MB_COMM_PSTATE_WAIT_TO_SEND;
        value = RESPONSE_DOWNLOAD;
        break;
    case MB_COMM_RESPONSE_BOOT:
        state = MB_COMM_PSTATE_SEND_COMPLETE;
        value = RESPONSE_BOOT;
        break;
    default:
        OS_RestoreInterrupts(irq);
        return false;
    }
    if (MBi_ParentWork == NULL || !MBi_IsChild(aid) || MBi_ParentWork->childStates[aid - 1] != state) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    MBi_ParentWork->childResponses[aid - 1] = value;
    OS_RestoreInterrupts(irq);
    return true;
}

BOOL MB_CommIsBootable(u16 aid)
{
    return MBi_ParentWork != NULL && MBi_IsChild(aid) && MBi_ParentWork->childStates[aid - 1] == MB_COMM_PSTATE_SEND_COMPLETE;
}

const MBUserInfo* MB_CommGetChildUser(u16 aid)
{
    u32 irq = OS_DisableInterrupts();
    if (MBi_ParentWork == NULL || !MBi_IsChild(aid)) {
        OS_RestoreInterrupts(irq);
        return NULL;
    }
    MI_CpuCopy8(&MBi_ParentWork->childUsers[aid - 1], &MBi_ParentWork->askedUser, sizeof(MBUserInfo));
    OS_RestoreInterrupts(irq);
    return &MBi_ParentWork->askedUser;
}

void MB_CommSetParentStateCallback(MBCommPStateCallback callback)
{
    u32 irq = OS_DisableInterrupts();
    MBi_ParentWork->stateCallback = callback;
    OS_RestoreInterrupts(irq);
}
