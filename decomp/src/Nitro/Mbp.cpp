#include "Net/Wifi.hpp"
#include "Nitro/Fs.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Wm.hpp"
#include "System/Heap.hpp"

// The parent's side of download play: sends the program to the children that ask for it and starts it there.

#define MBPi_CHILD_COUNT 3
#define MBPi_WORK_SIZE 0xC000
#define MBPi_SEND_SIZE 0x100
#define MBPi_DMA_CHANNEL 1

struct MBPChildStatus {
    u16 state;                          // MBPState
    u16 connected;                      // a bit for each console; the next ones are the steps it goes through
    u16 requesting;
    u16 entered;
    u16 downloading;
    u16 bootable;
    u16 rebooting;
};
CHECK_SIZEOF(MBPChildStatus, 0xE);

namespace Wifi {
extern BOOL multiBootEnded;

namespace MB {
void* parentWork;
void* parentSegment;
}
}

extern "C" {
MBPChildStatus MBPi_Status;
MBPChildInfo MBPi_ChildInfos[MBPi_CHILD_COUNT];         // of console 1 and the next ones

const u16* MBPi_ChildBitmaps[6] = {     // by MBPBmpType
    &MBPi_Status.connected,
    &MBPi_Status.requesting,
    &MBPi_Status.entered,
    &MBPi_Status.downloading,
    &MBPi_Status.bootable,
    &MBPi_Status.rebooting
};

void MBP_ChangeState(u16 state);
void ParentStateCallback(u16 aid, u32 status, void* arg);
void MBPi_CheckAllReboot();
void MBP_StartDownload(u16 aid);
void MBP_KickChild(u16 aid);
void MBP_AcceptChild(u16 aid);
BOOL MBP_RegistFile(const MBGameRegistry* game);
}

static inline u16 bitOf(u16 aid) { return 1 << aid; }

static inline void forgetChild(u16 aid)
{
    u16 others = ~(1 << aid);
    u32 irq = OS_DisableInterrupts();
    MBPi_Status.connected &= others;
    MBPi_Status.requesting &= others;
    MBPi_Status.entered &= others;
    MBPi_Status.downloading &= others;
    MBPi_Status.bootable &= others;
    MBPi_Status.rebooting &= others;
    OS_RestoreInterrupts(irq);
}

static inline void disconnectChild(u16 aid)
{
    forgetChild(aid);
    MB_DisconnectChild(aid);
}

extern "C" {
// NULL: it isn't connected.
const u8* MBP_GetChildMacAddress(u16 aid)
{
    if (!(MBPi_Status.connected & 1 << aid))
        return NULL;
    return MBPi_ChildInfos[aid - 1].macAddress;
}

// 0: none of them.
u16 MBP_GetPlayerNo(const u8* macAddress)
{
    for (u16 aid = 1; aid < MBPi_CHILD_COUNT + 1; aid++) {
        if (!(MBPi_Status.connected & 1 << aid))
            continue;
        const MBPChildInfo* info = &MBPi_ChildInfos[aid - 1];
        const u8* other = info->macAddress;
        if (macAddress[0] == other[0] && macAddress[1] == other[1] && macAddress[2] == other[2] &&
            macAddress[3] == other[3] && macAddress[4] == other[4] && macAddress[5] == other[5])
            return info->playerNo;
    }
    return 0;
}

const MBPChildInfo* MBP_GetChildInfo(u16 aid)
{
    if (!(MBPi_Status.connected & 1 << aid))
        return NULL;
    return &MBPi_ChildInfos[aid - 1];
}

s32 MBP_GetChildState(u16 aid)
{
    u16 bit = bitOf(aid);
    MBPChildStatus status;
    u32 irq = OS_DisableInterrupts();
    if (!(MBPi_Status.connected & bit)) {
        OS_RestoreInterrupts(irq);
        return MBP_CHILDSTATE_NONE;
    }
    MI_CpuCopy8(&MBPi_Status, &status, sizeof(status));
    OS_RestoreInterrupts(irq);

    if (status.requesting & bit)
        return MBP_CHILDSTATE_REQUEST;
    if (status.entered & bit)
        return MBP_CHILDSTATE_ENTRY;
    if (status.downloading & bit)
        return MBP_CHILDSTATE_DOWNLOADING;
    if (status.bootable & bit)
        return MBP_CHILDSTATE_BOOTABLE;
    if (status.rebooting & bit)
        return MBP_CHILDSTATE_REBOOT;
    return MBP_CHILDSTATE_CONNECTING;
}

u16 MBP_GetChildBmp(s32 type)
{
    return *MBPi_ChildBitmaps[type];
}

u16 MBP_GetState()
{
    return MBPi_Status.state;
}

void MBP_ChangeState(u16 state)
{
    MBPi_Status.state = state;
}

// ---------------------------------------------------------------- what happens

static inline void onConnected(u16 aid, const WMStartParentCallback* arg)
{
    u32 irq = OS_DisableInterrupts();
    MBPi_Status.connected |= 1 << aid;
    OS_RestoreInterrupts(irq);

    MBPChildInfo* info = &MBPi_ChildInfos[aid - 1];
    info->macAddress[0] = arg->macAddress[0];
    info->macAddress[1] = arg->macAddress[1];
    info->macAddress[2] = arg->macAddress[2];
    info->macAddress[3] = arg->macAddress[3];
    info->macAddress[4] = arg->macAddress[4];
    info->macAddress[5] = arg->macAddress[5];
    info->playerNo = aid;
}

void ParentStateCallback(u16 aid, u32 status, void* arg)
{
    switch (status) {
    case MB_COMM_PSTATE_INIT_COMPLETE:
    case MB_COMM_PSTATE_KICKED:
    case MB_COMM_PSTATE_REQ_ACCEPTED:
    case MB_COMM_PSTATE_SEND_PROCEED:
    case MB_COMM_PSTATE_BOOT_REQUEST:
    case MB_COMM_PSTATE_MEMBER_FULL:
        break;

    case MB_COMM_PSTATE_CONNECTED:
        if (MBP_GetState() == MBP_STATE_ENTRY)
            onConnected(aid, (const WMStartParentCallback*)arg);
        break;

    case MB_COMM_PSTATE_DISCONNECTED:
        if (MBP_GetChildState(aid) != MBP_CHILDSTATE_REBOOT) {  // that one has left to start the program
            forgetChild(aid);
            MBPi_CheckAllReboot();
        }
        break;

    case MB_COMM_PSTATE_REQUESTED: {
        if (MBP_GetState() != MBP_STATE_ENTRY) {
            MBP_KickChild(aid);
            break;
        }
        MBPi_Status.requesting |= 1 << aid;
        MBP_AcceptChild(aid);
        const MBUserInfo* user = MB_CommGetChildUser(aid);
        if (user != NULL)
            MI_CpuCopy8(user, &MBPi_ChildInfos[aid - 1].user, sizeof(MBUserInfo));
        break;
    }

    case MB_COMM_PSTATE_WAIT_TO_SEND:
        MBPi_Status.requesting &= ~(1 << aid);
        MBPi_Status.entered |= 1 << aid;
        MBP_StartDownload(aid);
        break;

    case MB_COMM_PSTATE_SEND_COMPLETE:
        MBPi_Status.downloading &= ~(1 << aid);
        MBPi_Status.bootable |= 1 << aid;
        break;

    case MB_COMM_PSTATE_BOOT_STARTABLE:
        MBPi_Status.bootable &= ~(1 << aid);
        MBPi_Status.rebooting |= 1 << aid;
        MBPi_CheckAllReboot();
        break;

    case MB_COMM_PSTATE_END:
        if (MBP_GetState() == MBP_STATE_REBOOTING)
            MBP_ChangeState(MBP_STATE_COMPLETE);
        else
            MBP_ChangeState(MBP_STATE_STOP);
        Wifi::multiBootEnded = true;
        break;

    case MB_COMM_PSTATE_ERROR:
        switch (*(const u16*)arg) {
        case MB_ERRCODE_INVALID_PARAM:
        case MB_ERRCODE_INVALID_STATE:
        case MB_ERRCODE_FATAL:
            MBP_ChangeState(MBP_STATE_ERROR);
            break;
        }
        break;

    default:
        OS_Terminate();
        break;
    }
}

// When the program starts on all consoles, this one has nothing left to do.
void MBPi_CheckAllReboot()
{
    if (MBPi_Status.state == MBP_STATE_REBOOTING && MBPi_Status.connected == MBPi_Status.rebooting)
        MB_End();
}

// ---------------------------------------------------------------- what the game asks for

void MBP_Cancel()
{
    MBP_ChangeState(MBP_STATE_CANCEL);
    MB_End();
}

void MBP_StartRebootAll()
{
    u16 started = 0;
    for (u16 aid = 1; aid < 16; aid++) {
        u32 bit = 1 << aid;
        if (!(MBPi_Status.bootable & bit))
            continue;
        if (MB_CommResponseRequest(aid, MB_COMM_RESPONSE_BOOT))
            started |= bit;
        else
            disconnectChild(aid);
    }
    MBP_ChangeState(started == 0 ? MBP_STATE_ERROR : MBP_STATE_REBOOTING);
}

BOOL MBP_IsBootableAll()
{
    if (MBPi_Status.connected == 0)
        return false;
    for (u16 aid = 1; aid < 16; aid++) {
        if (MBPi_Status.connected & 1 << aid && !MB_CommIsBootable(aid))
            return false;
    }
    return true;
}

// Those that haven't asked for the program yet are left behind.
void MBP_StartDownloadAll()
{
    MBP_ChangeState(MBP_STATE_DATASENDING);
    for (u16 aid = 1; aid < 16; aid++) {
        if (MBPi_Status.connected & 1 << aid && MBP_GetChildState(aid) == MBP_CHILDSTATE_CONNECTING)
            disconnectChild(aid);
    }
}

void MBP_StartDownload(u16 aid)
{
    if (!MB_CommResponseRequest(aid, MB_COMM_RESPONSE_DOWNLOAD)) {
        disconnectChild(aid);
        return;
    }
    u32 irq = OS_DisableInterrupts();
    MBPi_Status.entered &= ~(1 << aid);
    MBPi_Status.downloading |= 1 << aid;
    OS_RestoreInterrupts(irq);
}

void MBP_KickChild(u16 aid)
{
    if (!MB_CommResponseRequest(aid, MB_COMM_RESPONSE_KICK)) {
        disconnectChild(aid);
        return;
    }
    u32 irq = OS_DisableInterrupts();
    MBPi_Status.requesting &= ~(1 << aid);
    MBPi_Status.connected &= ~(1 << aid);
    OS_RestoreInterrupts(irq);
}

void MBP_AcceptChild(u16 aid)
{
    if (!MB_CommResponseRequest(aid, MB_COMM_RESPONSE_ACCEPT))
        disconnectChild(aid);
}

BOOL MBP_RegistFile(const MBGameRegistry* game)
{
    BOOL isRegistered = false;
    FSFile file;
    FSFile* program = NULL;
    if (game->romFilePath != NULL) {
        FS_InitFile(&file);
        if (!FS_OpenFile(&file, game->romFilePath))
            return false;
        program = &file;
    }

    u32 size = MB_GetSegmentLength(program);
    if (size != 0) {
        Wifi::MB::parentSegment = Wifi::heap->allocate(size, 32);
        if (Wifi::MB::parentSegment != NULL) {
            if (MB_ReadSegment(program, Wifi::MB::parentSegment, size) && MB_RegisterFile(game, Wifi::MB::parentSegment))
                isRegistered = true;
            if (!isRegistered)
                Wifi::heap->deallocate(Wifi::MB::parentSegment);
        }
    }
    if (program == &file)
        FS_CloseFile(&file);
    return isRegistered;
}

void MBP_Start(const MBGameRegistry* game, u16 channel)
{
    MBP_ChangeState(MBP_STATE_ENTRY);
    if (MB_StartParent(channel) != 0)
        MBP_ChangeState(MBP_STATE_ERROR);
    else if (!MBP_RegistFile(game))
        OS_Terminate();
}

void MBP_Init(u32 ggid, u32 tgid)
{
    static const MBPChildStatus empty = {};
    MBUserInfo user;
    OSOwnerInfo owner;
    OS_GetOwnerInfo(&owner);
    user.favoriteColor = owner.favoriteColor;
    user.nameLength = owner.nickNameLength;
    MI_CpuCopy8(owner.nickName, user.name, owner.nickNameLength * sizeof(u16));
    user.playerNo = 0;

    MBPi_Status = empty;
    Wifi::MB::parentWork = Wifi::heap->allocate(MBPi_WORK_SIZE, 32);
    if (MB_Init(Wifi::MB::parentWork, &user, ggid, tgid, MBPi_DMA_CHANNEL) != 0)
        OS_Terminate();
    MB_SetParentCommParam(MBPi_SEND_SIZE, MBPi_CHILD_COUNT);
    MB_CommSetParentStateCallback(ParentStateCallback);
    MBP_ChangeState(MBP_STATE_IDLE);
}
}
