// Download play: with each beacon a parent tells a part of a program's description, or who takes part. The programs take
// turns.
#include "Nitro/MbInternal.hpp"

#define FRAGMENT_COUNT(size) (((size) + MB_BEACON_FRAGMENT_SIZE - 1) / MB_BEACON_FRAGMENT_SIZE)

enum CallbackTime { CALLBACK_BEFORE, CALLBACK_AFTER };

extern "C" {
s32 MBi_BeaconCallbackTime;                 // nothing sets it
MBiBeacon MBi_SentBeacon;

void MBi_SendVolatBeacon(u32 ggid, u16 tgid, u8 attribute);
void MBi_InitSendVolatBeacon();
void MBi_SendFixedBeacon(u32 ggid, u16 tgid, u8 attribute);
void MBi_InitSendFixedBeacon();
BOOL MBi_ReadyBeaconSendStatus();
}

static inline void setHeader(u8 kind)
{
    const MBGameInfo* game = MBi_BeaconSender.current;
    MBi_SentBeacon.kind = kind;
    MBi_SentBeacon.fixedSequence = game->fixedSequence;
    MBi_SentBeacon.volatileSequence = MBi_BeaconSender.volatileSequence;
    MBi_SentBeacon.ggid = game->ggid;
    MBi_SentBeacon.fileNo = game->fileNo;
    MBi_SentBeacon.beaconNo = MBi_BeaconSender.beaconNo++;
}

static inline void setChecksum()
{
    MBi_SentBeacon.checksum = 0;
    MBi_SentBeacon.checksum = MBi_calc_cksum(&MBi_SentBeacon.checksum, MB_BEACON_CHECKED_SIZE);
}

static inline void send(u32 ggid, u16 tgid, u8 attribute)
{
    WM_SetGameInfo(NULL, &MBi_SentBeacon, sizeof(MBi_SentBeacon), ggid, tgid,
                   attribute | WM_ATTRIBUTE_ENTRY | WM_ATTRIBUTE_MULTI_BOOT);
}

void MBi_SendVolatBeacon(u32 ggid, u16 tgid, u8 attribute)
{
    if (MBi_BeaconSender.volatileSequence != MBi_BeaconSender.current->volatileSequence)
        MBi_InitSendVolatBeacon();
    setHeader(MB_GAME_INFO_MEMBERS);
    const MBGameInfoVolatile* info = &MBi_BeaconSender.current->changing;
    MBi_SentBeacon.u.changing.playerCount = info->playerCount;
    MBi_SentBeacon.u.changing.playerBits = info->playerBits;
    MBi_SentBeacon.u.changing.changedPlayerBits = info->changedPlayerBits;
    if (MBi_BeaconCallbackTime == CALLBACK_BEFORE && MBi_BeaconSendCallback != NULL)
        MBi_BeaconSendCallback(MBi_BeaconSender.current->ggid);
    for (s32 i = 0; i < 8; i++)
        MBi_SentBeacon.u.changing.userData[i] = MBi_BeaconSender.current->changing.userData[i];

    // The members that weren't told yet.
    MI_CpuClear16(MBi_SentBeacon.u.changing.members, sizeof(MBi_SentBeacon.u.changing.members));
    u32 count = 0;
    u16 bits = MBi_BeaconSender.current->broadcastPlayerBits ^ MBi_BeaconSender.current->changing.playerBits;
    for (s32 i = 0; i < MB_CHILD_COUNT; i++) {
        if (!(bits & 2 << i))
            continue;
        MIi_CpuCopy16(&MBi_BeaconSender.current->changing.members[i], &MBi_SentBeacon.u.changing.members[count],
                      sizeof(MBUserInfo));
        count++;
        MBi_BeaconSender.current->broadcastPlayerBits |= 2 << i;
        if (count == MB_BEACON_MEMBER_COUNT)
            break;
    }
    if (count < MB_BEACON_MEMBER_COUNT)
        MBi_SentBeacon.u.changing.members[count].playerNo = 0;

    setChecksum();
    if (MBi_BeaconSender.current->broadcastPlayerBits == MBi_BeaconSender.current->changing.playerBits)
        MBi_BeaconSender.state = MB_BEACON_SEND_READY;
    send(ggid, tgid, attribute);
    if (MBi_BeaconCallbackTime == CALLBACK_AFTER && MBi_BeaconSendCallback != NULL)
        MBi_BeaconSendCallback(MBi_BeaconSender.current->ggid);
}

void MBi_InitSendVolatBeacon()
{
    MBi_BeaconSender.current->broadcastPlayerBits = 1;
    MBi_BeaconSender.volatileSequence = MBi_BeaconSender.current->volatileSequence;
    MBi_BeaconSender.state = MB_BEACON_SEND_VOLATILE;
}

void MBi_SendFixedBeacon(u32 ggid, u16 tgid, u8 attribute)
{
    const u8* end = (const u8*)&MBi_BeaconSender.current->changing;
    if (MBi_BeaconSender.fragment + MB_BEACON_FRAGMENT_SIZE <= end) {
        MBi_SentBeacon.u.fixed.size = MB_BEACON_FRAGMENT_SIZE;
    } else {
        MBi_SentBeacon.u.fixed.size = end - MBi_BeaconSender.fragment;
        MI_CpuClear16(&MBi_SentBeacon.u.fixed.data[MBi_SentBeacon.u.fixed.size],
                      MB_BEACON_FRAGMENT_SIZE - MBi_SentBeacon.u.fixed.size);
    }
    MIi_CpuCopy16(MBi_BeaconSender.fragment, MBi_SentBeacon.u.fixed.data, MBi_SentBeacon.u.fixed.size);
    MBi_SentBeacon.u.fixed.fragmentNo = MBi_BeaconSender.fragmentNo;
    MBi_SentBeacon.u.fixed.fragmentCount = MBi_BeaconSender.fragmentCount;
    setHeader(MBi_BeaconSender.current->dataAttribute);
    setChecksum();

    MBi_BeaconSender.fragmentNo++;
    if (MBi_BeaconSender.fragmentNo < MBi_BeaconSender.fragmentCount)
        MBi_BeaconSender.fragment += MB_BEACON_FRAGMENT_SIZE;
    else
        MBi_BeaconSender.state = MB_BEACON_SEND_INIT_VOLATILE;
    send(ggid, tgid, attribute);
}

void MBi_InitSendFixedBeacon()
{
    if (MBi_BeaconSender.state != MB_BEACON_SEND_INIT_FIXED)
        return;
    MBGameInfoFixed* info = &MBi_BeaconSender.current->fixed;
    if (MBi_BeaconSender.current->dataAttribute == MB_GAME_INFO_WITH_ICON) {
        MBi_BeaconSender.fragment = (const u8*)info;
        MBi_BeaconSender.fragmentCount = FRAGMENT_COUNT(sizeof(*info));
    } else {
        MBi_BeaconSender.fragment = (const u8*)&info->parent;
        MBi_BeaconSender.fragmentCount = FRAGMENT_COUNT(sizeof(*info) - sizeof(info->iconPalette) - sizeof(info->iconChar));
    }
    MBi_BeaconSender.state = MB_BEACON_SEND_FIXED;
}

// The next program. False: there is none.
BOOL MBi_ReadyBeaconSendStatus()
{
    MBGameInfo* next = MBi_BeaconSender.games;
    if (next == NULL) {
        u32 ggid = MBi_GetGgid();
        WM_SetGameInfo(NULL, &MBi_SentBeacon, sizeof(MBi_SentBeacon), ggid, MBi_GetTgid(), WM_ATTRIBUTE_CONTINUOUS);
        return false;
    }
    if (MBi_BeaconSender.current != NULL && MBi_BeaconSender.current->next != NULL)
        next = MBi_BeaconSender.current->next;
    MBi_BeaconSender.current = next;
    MBi_ClearSendStatus();
    MBi_BeaconSender.volatileSequence = MBi_BeaconSender.current->volatileSequence;
    MBi_BeaconSender.state = MB_BEACON_SEND_INIT_FIXED;
    return true;
}

void MB_SendGameInfoBeacon(u32 ggid, u16 tgid, u8 attribute)
{
    for (;;) {
        switch (MBi_BeaconSender.state) {
        case 0:
        case MB_BEACON_SEND_READY:
            if (!MBi_ReadyBeaconSendStatus())
                return;
            break;
        case MB_BEACON_SEND_INIT_FIXED:
            MBi_InitSendFixedBeacon();
            break;
        case MB_BEACON_SEND_FIXED:
            MBi_SendFixedBeacon(ggid, tgid, attribute);
            return;
        case MB_BEACON_SEND_INIT_VOLATILE:
            MBi_InitSendVolatBeacon();
            break;
        case MB_BEACON_SEND_VOLATILE:
            MBi_SendVolatBeacon(ggid, tgid, attribute);
            return;
        }
    }
}
