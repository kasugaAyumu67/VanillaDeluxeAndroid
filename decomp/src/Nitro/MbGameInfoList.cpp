// Download play: the descriptions of the programs that a parent tells all consoles around it.
#include "Nitro/MbInternal.hpp"

#define ICON_PALETTE_SIZE 0x20
#define ICON_CHAR_SIZE 0x200
#define ICON_SIZE (ICON_PALETTE_SIZE + ICON_CHAR_SIZE)

extern "C" {

void MBi_ClearSendStatus()
{
    MBi_BeaconSender.unkD = 0;
    MBi_BeaconSender.volatileSequence = 0;
    MBi_BeaconSender.fragmentNo = 0;
    MBi_BeaconSender.fragmentCount = 0;
    MBi_BeaconSender.beaconNo = 0;
}

void MB_InitSendGameInfoStatus()
{
    MBi_BeaconSender.games = NULL;
    MBi_BeaconSender.current = NULL;
    MBi_BeaconSender.state = MB_BEACON_SEND_READY;
    MBi_BeaconSendCallback = NULL;
    MBi_ClearSendStatus();
}

void MB_AddGameInfo(MBGameInfo* game)
{
    if (MBi_BeaconSender.games == NULL) {
        MBi_BeaconSender.games = game;
    } else {
        MBGameInfo* last = MBi_BeaconSender.games;
        while (last->next != NULL)
            last = last->next;
        last->next = game;
    }
    game->next = NULL;
}

// Without the 0 at the end.
s32 MBi_GetTextLength(const u16* text)
{
    s32 length = 0;
    while (*text++ != 0)
        length++;
    return length;
}

void MB_UpdateGameInfoMember(MBGameInfo* game, const MBUserInfo* members, u16 players, u16 changed)
{
    u8 count = 1;               // the parent
    MIi_CpuCopy16(members, game->changing.members, sizeof(game->changing.members));
    for (s32 i = 0; i < MB_CHILD_COUNT; i++) {
        if (players & 2 << i)
            count++;
    }
    game->changing.playerCount = count;
    game->changing.playerBits = players | 1;
    game->changing.changedPlayerBits = changed;
    game->volatileSequence++;
}

// The icon's pixels or its colors. False: there is no such file, or it has a wrong size.
BOOL MBi_ReadIconInfo(const char* path, MBGameInfoFixed* info, BOOL isChar)
{
    u32 size = isChar ? ICON_CHAR_SIZE : ICON_PALETTE_SIZE;
    void* to = isChar ? (void*)info->iconChar : (void*)info->iconPalette;
    if (path == NULL)
        return false;

    FSFile file;
    FS_InitFile(&file);
    if (!FS_OpenFile(&file, path))
        return false;
    if (FS_GetLength(&file) != size) {
        FS_CloseFile(&file);
        return false;
    }
    FS_ReadFile(&file, to, size);
    FS_CloseFile(&file);
    return true;
}

void MBi_MakeGameInfo(MBGameInfo* info, const MBGameRegistry* registry, const MBUserInfo* parent)
{
    MI_CpuClear16(info, sizeof(MBGameInfo));

    info->dataAttribute = MB_GAME_INFO_WITH_ICON;
    BOOL hasNoChar = !MBi_ReadIconInfo(registry->iconCharPath, &info->fixed, true);
    BOOL hasNoPalette = !MBi_ReadIconInfo(registry->iconPalettePath, &info->fixed, false);
    if (hasNoChar || hasNoPalette) {
        info->dataAttribute = MB_GAME_INFO_WITHOUT_ICON;
        MIi_CpuClearFast(0, info, ICON_SIZE);
    }

    info->ggid = registry->ggid;
    if (parent != NULL)
        MIi_CpuCopy16(parent, &info->fixed.parent, sizeof(MBUserInfo));
    info->fixed.maxPlayers = registry->maxPlayers;
    MIi_CpuCopy16(registry->gameName, info->fixed.gameName, (u16)(MBi_GetTextLength(registry->gameName) * sizeof(u16)));
    MIi_CpuCopy16(registry->gameIntroduction, info->fixed.gameIntroduction, sizeof(info->fixed.gameIntroduction));

    info->changing.playerCount = 1;
    info->changing.playerBits = 1;
    info->broadcastPlayerBits = 1;
}

void MBi_SetScanLockFunc(MBiScanLockCallback lock, MBiScanUnlockCallback unlock)
{
    MBi_ScanLockCallback = lock;
    MBi_ScanUnlockCallback = unlock;
}

void MBi_SetBeaconRecvStatusBuffer(MBiBeaconReceiver* receiver)
{
    MBi_BeaconReceiver = receiver;
}

}
