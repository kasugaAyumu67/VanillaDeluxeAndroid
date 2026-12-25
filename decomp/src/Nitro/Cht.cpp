// PictoChat: whether a console that was found with WM_StartScan is in it.
#include "Nitro/Mi.hpp"
#include "Nitro/Wm.hpp"

#define PICTOCHAT_NUMBER_1 0x2348
#define PICTOCHAT_NUMBER_2 0xBD8A
#define PICTOCHAT_ROOM_COUNT 4

struct CHTGameInfo {
    u16 number;
    u16 unk2[2];
    u16 roomCount;
};

extern "C" {

BOOL CHT_IsPictochatParent(const WMBssDesc* desc)
{
    if (desc == NULL)
        return false;
    if (desc->gameInfoLength == 0)
        return false;

    CHTGameInfo info;
    MI_CpuCopy8(desc->gameInfo.userGameInfo, &info, sizeof(info));
    DC_StoreRange(&info, sizeof(info));
    return desc->gameInfo.ggid == 0 && (info.number == PICTOCHAT_NUMBER_1 || info.number == PICTOCHAT_NUMBER_2)
        && info.roomCount == PICTOCHAT_ROOM_COUNT;
}

}
