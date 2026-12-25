#include "Minigame/GameInfo.hpp"
#include "System/App.hpp"

namespace Minigame {

#define GGID_JP 0x103
#define GGID_EU 0x800056
#define GGID_US 0x400151

extern char iconPalettePath[];
extern char iconCharPath[];
u16 gameNameJP[] = {
    'N', 'e', 'w', 0x30B9, 0x30FC, 0x30D1, 0x30FC, 0x30DE, 0x30EA, 0x30AA, ' ', 0x30DF, 0x30CB, 0x30B2, 0x30FC,
    0x30E0, 0, 0
};
u16 gameName[] = {
    'N', 'e', 'w', ' ', 'S', 'u', 'p', 'e', 'r', ' ', 'M', 'a', 'r', 'i', 'o', ' ', 'B', 'r', 'o', 's', '.', ' ',
    'M', 'i', 'n', 'i', 'g', 'a', 'm', 'e', 's', 0
};
u16 gameIntroductionJP[] = {
    0x30BF, 0x30C3, 0x30C1, 0x30DA, 0x30F3, 0x3092, 0x3064, 0x304B, 0x3046, 0x30DF, 0x30CB, 0x30B2, 0x30FC,
    0x30E0, 0x304C, 0x3044, 0x3063, 0x3071, 0x3044, 0xFF01, '\n', '4', 0x306B, 0x3093, 0x307E, 0x3067, 0x305F,
    0x3044, 0x305B, 0x3093, 0x3067, 0x304D, 0x307E, 0x3059, 0x3002, 0
};
u16 gameIntroduction[] = {
    'P', 'l', 'a', 'y', ' ', 't', 'o', 'n', 's', ' ', 'o', 'f', ' ', 'T', 'o', 'u', 'c', 'h', ' ', 'S', 'c', 'r',
    'e', 'e', 'n', ' ', 'm', 'i', 'n', 'i', 'g', 'a', 'm', 'e', 's', '\n', 'w', 'i', 't', 'h', ' ', 'u', 'p', ' ',
    't', 'o', ' ', 'f', 'o', 'u', 'r', ' ', 'p', 'l', 'a', 'y', 'e', 'r', 's', '!', 0, 0
};

char iconCharPath[] = "/ipl/d_2d_new_mario_ncg.bin";
char iconPalettePath[] = "/ipl/d_2d_new_mario_ncl.bin";
MBGameRegistry gameInfoEU = { NULL, gameName, gameIntroduction, iconCharPath, iconPalettePath, GGID_EU, 4, { 0 }, { 0 } };
MBGameRegistry gameInfoJP = { NULL, gameNameJP, gameIntroductionJP, iconCharPath, iconPalettePath, GGID_JP, 4, { 0 }, { 0 } };
MBGameRegistry gameInfoUS = { NULL, gameName, gameIntroduction, iconCharPath, iconPalettePath, GGID_US, 4, { 0 }, { 0 } };

MBGameRegistry* getGameInfo()
{
    switch (App::region) {
    case 'J':
        return &gameInfoJP;
    case 'E':
        return &gameInfoEU;
    case 'U':
    default:
        return &gameInfoUS;
    }
}

u32 getGgid()
{
    switch (App::region) {
    case 'J':
        return GGID_JP;
    case 'E':
        return GGID_EU;
    case 'U':
    default:
        return GGID_US;
    }
}

}
