// Download play: a console that looks for programs puts their descriptions together from many beacons. While something is
// missing it stays with that parent.
#include "Nitro/MbInternal.hpp"

#define GAME_LIFETIME 6001
#define LOCK_LIFETIME 801
#define LOCK_MISS_COUNT_MAX 4
#define SAME_BEACON_COUNT_MAX 3
#define STEP_NORMAL 1
#define STEP_LOCKED 22
#define NO_INDEX -1
#define MB_MAGIC_NUMBER 1

extern "C" {
MBiBeacon* MBi_ReceivedBeacon;
WMBssDesc MBi_ReceivedDesc;

void MB_DeleteRecvGameInfoWithoutBssdesc(s32 index);
void MB_DeleteRecvGameInfo(s32 index);
void MBi_UnlockScanTarget();
void MBi_LockScanTarget(s32 index);
void MBi_RecvVolatBeacon(s32 index);
void MBi_RecvFixedBeacon(s32 index);
void MBi_InvalidateGameInfoBssID(const u8* bssid);
void MBi_CheckSeqNoVolat(s32 index);
void MBi_CheckSeqNoFixed(s32 index);
void MBi_CheckTGID(const WMBssDesc* desc, s32 index);
void MBi_AnalyzeBeacon(const WMBssDesc* desc, s32 index, u16 linkLevel);
void MBi_CheckCompleteGameInfoFlagments(s32 index, MBiBeaconCallback callback);
s32 MBi_GetStoreElement(const WMBssDesc* desc, MBiBeaconCallback callback);
void MBi_SetSSIDToBssDesc(WMBssDesc* desc, u32 ggid);
BOOL MBi_CheckMBParent(const WMBssDesc* desc);
}

static inline BOOL isSameBssid(const u8* a, const u8* b)
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3] && a[4] == b[4] && a[5] == b[5];
}

MBiReceivedGame* MB_GetGameInfoRecvList(s32 index)
{
    if (!(MBi_BeaconReceiver->readable & 1 << index))
        return NULL;
    return &MBi_BeaconReceiver->games[index];
}

void MB_DeleteRecvGameInfoWithoutBssdesc(s32 index)
{
    MBi_BeaconReceiver->readable &= ~(1 << index);
    MBi_BeaconReceiver->complete &= ~(1 << index);
    MBiReceivedGame* game = &MBi_BeaconReceiver->games[index];
    game->fragments = 0;
    game->allFragments = 0;
    game->members = 0;
    game->linkLevel = 0;
    MI_CpuClear16(&game->info, sizeof(game->info));
}

void MB_DeleteRecvGameInfo(s32 index)
{
    MBi_BeaconReceiver->readable &= ~(1 << index);
    MBi_BeaconReceiver->complete &= ~(1 << index);
    MI_CpuClear16(&MBi_BeaconReceiver->games[index], sizeof(MBiReceivedGame));
}

void MBi_UnlockScanTarget()
{
    if (MBi_BeaconReceiver->locked == 0)
        return;
    if (MBi_ScanUnlockCallback != NULL)
        MBi_ScanUnlockCallback();
    MBi_BeaconReceiver->step = STEP_NORMAL;
    MBi_BeaconReceiver->locked = 0;
    MBi_BeaconReceiver->lockMissCount = 0;
}

void MBi_LockScanTarget(s32 index)
{
    if (MBi_BeaconReceiver->locked != 0)
        return;
    if (MBi_ScanLockCallback != NULL)
        MBi_ScanLockCallback(MBi_BeaconReceiver->games[index].desc.bssid);
    MBi_BeaconReceiver->step = STEP_LOCKED;
    MBi_BeaconReceiver->locked = 1 << index;
    MBi_BeaconReceiver->lockLifetime = LOCK_LIFETIME;
}

// Who takes part.
void MBi_RecvVolatBeacon(s32 index)
{
    MBiReceivedGame* game = &MBi_BeaconReceiver->games[index];
    MBGameInfoVolatile* info = &game->info.changing;
    if (game->info.volatileSequence != MBi_ReceivedBeacon->volatileSequence) {
        if ((u8)(game->info.volatileSequence + 1) == MBi_ReceivedBeacon->volatileSequence) {
            for (s32 i = 0; i < MB_CHILD_COUNT; i++) {
                if (MBi_ReceivedBeacon->u.changing.changedPlayerBits & 2 << i)
                    MI_CpuClear16(&info->members[i], sizeof(MBUserInfo));
            }
            game->members &= ~MBi_ReceivedBeacon->u.changing.changedPlayerBits;
            MBi_BeaconReceiver->complete &= ~(1 << index);
        } else {
            // It missed a change.
            MI_CpuClear16(info->members, sizeof(info->members));
            game->members = 0;
            MBi_BeaconReceiver->complete &= ~(1 << index);
        }
        game->info.volatileSequence = MBi_ReceivedBeacon->volatileSequence;
    } else if (game->members == MBi_ReceivedBeacon->u.changing.playerBits) {
        return;
    }

    info->playerCount = MBi_ReceivedBeacon->u.changing.playerCount;
    info->playerBits = MBi_ReceivedBeacon->u.changing.playerBits;
    info->changedPlayerBits = MBi_ReceivedBeacon->u.changing.changedPlayerBits;
    game->members |= 1;
    for (s32 i = 0; i < 8; i++)
        info->userData[i] = MBi_ReceivedBeacon->u.changing.userData[i];
    for (u32 i = 0; i < MB_BEACON_MEMBER_COUNT; i++) {
        const MBUserInfo* member = &MBi_ReceivedBeacon->u.changing.members[i];
        u32 number = member->playerNo;
        if (number != 0) {
            MIi_CpuCopy16(member, &info->members[number - 1], sizeof(MBUserInfo));
            game->members |= 1 << number;
        }
    }
}

// A part of the program's description.
void MBi_RecvFixedBeacon(s32 index)
{
    MBiReceivedGame* game = &MBi_BeaconReceiver->games[index];
    const MBiBeacon* beacon = MBi_ReceivedBeacon;
    if (game->info.fixedSequence == beacon->fixedSequence && game->fragments & 1 << beacon->u.fixed.fragmentNo)
        return;
    u8* start = beacon->kind == MB_GAME_INFO_WITH_ICON ? (u8*)&game->info.fixed : (u8*)&game->info.fixed.parent;
    u8* to = start + beacon->u.fixed.fragmentNo * MB_BEACON_FRAGMENT_SIZE;
    if (to + beacon->u.fixed.size > (u8*)&game->info.changing)
        return;
    MIi_CpuCopy16(beacon->u.fixed.data, to, beacon->u.fixed.size);
    game->info.dataAttribute = MBi_ReceivedBeacon->kind;
    game->fragments |= 1 << MBi_ReceivedBeacon->u.fixed.fragmentNo;
    game->allFragments = (1 << MBi_ReceivedBeacon->u.fixed.fragmentCount) - 1;
}

// All programs of that parent go at the next MB_CountGameInfoLifetime.
void MBi_InvalidateGameInfoBssID(const u8* bssid)
{
    for (s32 i = 0; i < MB_PARENT_COUNT; i++) {
        if (MBi_BeaconReceiver->known & 1 << i && isSameBssid(bssid, MBi_BeaconReceiver->games[i].desc.bssid))
            MBi_BeaconReceiver->games[i].lifetime = 0;
    }
}

void MBi_CheckSeqNoVolat(s32 index)
{
    if (MBi_ReceivedBeacon->volatileSequence != MBi_BeaconReceiver->games[index].info.volatileSequence)
        MBi_LockScanTarget(index);
}

void MBi_CheckSeqNoFixed(s32 index)
{
    if (MBi_ReceivedBeacon->fixedSequence == MBi_BeaconReceiver->games[index].info.fixedSequence)
        return;
    MB_DeleteRecvGameInfoWithoutBssdesc(index);
    MBi_LockScanTarget(index);
    MBi_BeaconReceiver->games[index].info.fixedSequence = MBi_ReceivedBeacon->fixedSequence;
}

// The parent has started again.
void MBi_CheckTGID(const WMBssDesc* desc, s32 index)
{
    if (desc->gameInfo.tgid == MBi_BeaconReceiver->games[index].desc.gameInfo.tgid)
        return;
    MB_DeleteRecvGameInfoWithoutBssdesc(index);
    MIi_CpuCopy16(desc, &MBi_BeaconReceiver->games[index].desc, sizeof(WMBssDesc));
    MBi_LockScanTarget(index);
}

void MBi_AnalyzeBeacon(const WMBssDesc* desc, s32 index, u16 linkLevel)
{
    MBi_CheckTGID(desc, index);
    MBi_CheckSeqNoFixed(index);
    MBi_CheckSeqNoVolat(index);

    MBiReceivedGame* game = &MBi_BeaconReceiver->games[index];
    if (game->beaconNo == MBi_ReceivedBeacon->beaconNo) {
        // A parent that always sends the same doesn't do download play any more.
        game->sameBeaconCount++;
        if (game->sameBeaconCount > SAME_BEACON_COUNT_MAX) {
            game->lifetime = 0;
            MBi_InvalidateGameInfoBssID(game->desc.bssid);
            return;
        }
    } else {
        game->sameBeaconCount = 0;
    }
    game->beaconNo = MBi_ReceivedBeacon->beaconNo;
    game->lifetime = GAME_LIFETIME;
    game->info.ggid = MBi_ReceivedBeacon->ggid;
    game->info.fileNo = MBi_ReceivedBeacon->fileNo;
    game->linkLevel = linkLevel;
    MBi_SetSSIDToBssDesc(&game->desc, game->info.ggid);
    if (MBi_ReceivedBeacon->kind == MB_GAME_INFO_MEMBERS)
        MBi_RecvVolatBeacon(index);
    else
        MBi_RecvFixedBeacon(index);
}

// Once a scan.
void MB_CountGameInfoLifetime(MBiBeaconCallback callback, BOOL foundParent)
{
    BOOL isLockOver = false;
    for (s32 i = 0; i < MB_PARENT_COUNT; i++) {
        u16 bit = 1 << i;
        MBiReceivedGame* game = &MBi_BeaconReceiver->games[i];
        if (!(MBi_BeaconReceiver->known & bit))
            continue;
        game->lifetime -= MBi_BeaconReceiver->step;
        if (game->lifetime >= 0)
            continue;
        game->lifetime = 0;
        if (MBi_BeaconReceiver->complete & bit && callback != NULL)
            callback(MB_BEACON_EVENT_LOST, NULL, i);
        if (MBi_BeaconReceiver->locked & bit)
            isLockOver = true;
        MBi_BeaconReceiver->known &= ~bit;
        MB_DeleteRecvGameInfo(i);
    }

    if (MBi_BeaconReceiver->locked != 0 && MBi_BeaconReceiver->lockLifetime > 0) {
        MBi_BeaconReceiver->lockLifetime -= MBi_BeaconReceiver->step;
        if (MBi_BeaconReceiver->lockLifetime < 0) {
            isLockOver = true;
        } else if (!foundParent) {
            MBi_BeaconReceiver->lockMissCount++;
            if (MBi_BeaconReceiver->lockMissCount > LOCK_MISS_COUNT_MAX)
                isLockOver = true;
        } else {
            MBi_BeaconReceiver->lockMissCount = 0;
        }
    }
    if (isLockOver) {
        MBi_BeaconReceiver->lockLifetime = 0;
        MBi_UnlockScanTarget();
    }
}

void MBi_CheckCompleteGameInfoFlagments(s32 index, MBiBeaconCallback callback)
{
    MBiReceivedGame* game = &MBi_BeaconReceiver->games[index];
    u16 bit = 1 << index;
    if (game->fragments == game->allFragments && game->fragments != 0 && game->info.changing.playerBits != 0
        && game->members == game->info.changing.playerBits) {
        if (MBi_BeaconReceiver->complete & bit)
            return;
        MBi_BeaconReceiver->complete |= bit;
        MBi_BeaconReceiver->readable |= bit;
        MBi_UnlockScanTarget();
        if (callback != NULL)
            callback(MB_BEACON_EVENT_COMPLETE, game, index);
    } else {
        if (!(MBi_BeaconReceiver->complete & bit))
            return;
        MBi_BeaconReceiver->complete ^= bit;
        if (callback != NULL)
            callback(MB_BEACON_EVENT_INCOMPLETE, game, index);
    }
}

// The place of the beacon's program, a free one when it is new. NO_INDEX: there is none.
s32 MBi_GetStoreElement(const WMBssDesc* desc, MBiBeaconCallback callback)
{
    for (s32 i = 0; i < MB_PARENT_COUNT; i++) {
        const MBiReceivedGame* game = &MBi_BeaconReceiver->games[i];
        if (MBi_BeaconReceiver->known & 1 << i && game->info.ggid == MBi_ReceivedBeacon->ggid
            && isSameBssid(game->desc.bssid, desc->bssid) && MBi_ReceivedBeacon->fileNo == game->info.fileNo) {
            if (!(MBi_BeaconReceiver->complete & 1 << i))
                MBi_LockScanTarget(i);
            return i;
        }
    }
    for (s32 i = 0; i < MB_PARENT_COUNT; i++) {
        if (!(MBi_BeaconReceiver->known & 1 << i)) {
            MIi_CpuCopy16(desc, &MBi_BeaconReceiver->games[i].desc, sizeof(WMBssDesc));
            MBi_BeaconReceiver->games[i].info.fixedSequence = MBi_ReceivedBeacon->fixedSequence;
            MBi_BeaconReceiver->known |= 1 << i;
            MBi_LockScanTarget(i);
            return i;
        }
    }
    if (callback != NULL)
        callback(MB_BEACON_EVENT_LIST_FULL, NULL, 0);
    return NO_INDEX;
}

// What a child needs to connect to the parent.
void MBi_SetSSIDToBssDesc(WMBssDesc* desc, u32 ggid)
{
    u16* ssid = (u16*)desc->ssid;
    desc->ssidLength = WM_SIZE_SSID;
    ssid[0] = ggid;
    ssid[1] = ggid >> 16;
    ssid[2] = desc->gameInfo.tgid;
}

BOOL MBi_CheckMBParent(const WMBssDesc* desc)
{
    return desc->gameInfo.attributes & WM_ATTRIBUTE_MULTI_BOOT && desc->gameInfo.magicNumber == MB_MAGIC_NUMBER;
}

// False: it isn't one of download play, or there is no place for its program.
BOOL MB_RecvGameInfoBeacon(MBiBeaconCallback callback, u16 linkLevel, WMBssDesc* desc)
{
    if (!MBi_CheckMBParent(desc))
        return false;
    MIi_CpuCopy16(desc, &MBi_ReceivedDesc, sizeof(WMBssDesc));
    MBi_ReceivedBeacon = (MBiBeacon*)MBi_ReceivedDesc.gameInfo.userGameInfo;
    if (MBi_calc_cksum(&((MBiBeacon*)MBi_ReceivedDesc.gameInfo.userGameInfo)->checksum, MB_BEACON_CHECKED_SIZE) != 0)
        return false;
    s32 index = MBi_GetStoreElement(&MBi_ReceivedDesc, callback);
    if (index < 0)
        return false;
    MBi_AnalyzeBeacon(&MBi_ReceivedDesc, index, linkLevel);
    MBi_CheckCompleteGameInfoFlagments(index, callback);
    return true;
}

void MB_InitRecvGameInfoStatus()
{
    MIi_CpuClearFast(0, MBi_BeaconReceiver, sizeof(MBiBeaconReceiver));
    MBi_BeaconReceiver->step = STEP_NORMAL;
}
