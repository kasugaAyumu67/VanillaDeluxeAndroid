#include "Game/VBlank.hpp"
#include "Graphics/MenuText.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteList.hpp"
#include "Net/Net.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"

#define SIGNAL_ICON_X 2
#define SIGNAL_ICON_Y 174


namespace Net {

GXOamAttr signalStrengthSprite[1] = {
    LAST_SPRITE(0, 0, SPRITE_16X16, 0, 0)
};
extern char iconPalettePath[];
extern char iconCharPath[];
u16 gameNameJP[] = {
    'N', 'e', 'w', 0x30B9, 0x30FC, 0x30D1, 0x30FC, 0x30DE, 0x30EA, 0x30AA, 0x30D6, 0x30E9, 0x30B6, 0x30FC, 0x30BA,
    0
};
u16 gameNameEU[] = {
    'N', 'e', 'w', ' ', 'S', 'U', 'P', 'E', 'R', ' ', 'M', 'A', 'R', 'I', 'O', ' ', 'B', 'R', 'O', 'S', '.', 0
};
u16 gameNameUS[] = {
    'N', 'e', 'w', ' ', 'S', 'u', 'p', 'e', 'r', ' ', 'M', 'a', 'r', 'i', 'o', ' ', 'B', 'r', 'o', 's', '.', 0
};
u16 gameIntroductionJP[] = {
    0x3064, 0x304E, 0x3064, 0x304E, 0x3068, 0x3000, 0x3042, 0x3089, 0x308F, 0x308C, 0x308B, 0x3000, 0x30B9,
    0x30BF, 0x30FC, 0x30B3, 0x30A4, 0x30F3, '\n', 0x3042, 0x3064, 0x3081, 0x3066, 0x3000, 0x3046, 0x3070, 0x3063,
    0x3066, 0x3000, 0x3057, 0x3087, 0x3046, 0x308A, 0x3092, 0x3081, 0x3056, 0x305B, 0xFF01, 0xFF01, 0
};
u16 gameIntroductionEU[] = {
    0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7,
    0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7,
    0x00D7, 0x00D7, 0x00D7, 0x00D7, '\n', 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7,
    0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7,
    0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0x00D7, 0
};
u16 gameIntroductionUS[] = {
    'G', 'r', 'a', 'b', ' ', 'a', 'n', 'd', ' ', 's', 't', 'e', 'a', 'l', ' ', 'a', 's', ' ', 'm', 'a', 'n', 'y',
    ' ', 'B', 'i', 'g', ' ', 'S', 't', 'a', 'r', 's', ' ', 'a', 's', ' ', 'y', 'o', 'u', '\n', 'c', 'a', 'n', ' ',
    'f', 'r', 'o', 'm', ' ', 'y', 'o', 'u', 'r', ' ', 'b', 'r', 'o', ' ', 't', 'o', ' ', 'w', 'i', 'n', '!', 0
};

char iconPalettePath[] = "/ipl/d_2d_new_mario_ncl.bin";
char iconCharPath[] = "/ipl/d_2d_new_mario_ncg.bin";
MBGameRegistry gameInfoEU = {
    NULL, gameNameEU, gameIntroductionEU, iconCharPath, iconPalettePath, NET_GGID_EU, 2, { 0 }, { 0 }
};
MBGameRegistry gameInfoJP = {
    NULL, gameNameJP, gameIntroductionJP, iconCharPath, iconPalettePath, NET_GGID_JP, 2, { 0 }, { 0 }
};
MBGameRegistry gameInfoUS = {
    NULL, gameNameUS, gameIntroductionUS, iconCharPath, iconPalettePath, NET_GGID_US, 2, { 0 }, { 0 }
};

void onPacketPollingDefault()
{
    Game::waitVBlank();
    SND::loop();
}

void onRenderSignalStrengthDefault(u32 charName, u32 paletteSlot)
{
    signalStrengthSprite[0].attr2 = charName | paletteSlot << 12;
    OAM::drawSub(signalStrengthSprite, SIGNAL_ICON_X, SIGNAL_ICON_Y, OAM::PRIORITY_1, 0, 0, NULL, 0, NULL,
                 OAM::SETTINGS_NONE);
}

bool checkMultiBootGgid()
{
    u32 ggid = getMultiBootGgid();
    return ggid == NET_GGID_JP || ggid == NET_GGID_US || ggid == NET_GGID_EU;
}

BOOL startMultiBootParent(u8 character)
{
    ggid = getLocalizedGgid();
    MBGameRegistry* gameInfo = getLocalizedGameInfo();
    ((MultiBootUserParam*)gameInfo->userParam)->character = character;
    return startMultiBootParent(gameInfo);
}

BOOL startChildScan()
{
    ggid = getLocalizedGgid();
    return Core::startChildScan();
}

BOOL startParentBroadcast()
{
    ggid = getLocalizedGgid();
    return Core::startParentBroadcast();
}

void setDefaultHandlers()
{
    setHandlers(onPacketPollingDefault, StopScreen::showConnectionError, onRenderSignalStrengthDefault);
}

MBGameRegistry* getLocalizedGameInfo()
{
    switch (App::region) {
    case 'J':
        return &gameInfoJP;
    case 'E':
        return &gameInfoEU;
    default:
        return &gameInfoUS;
    }
}

u32 getLocalizedGgid()
{
    switch (App::region) {
    case 'J':
        return NET_GGID_JP;
    case 'E':
        return NET_GGID_EU;
    default:
        return NET_GGID_US;
    }
}

}
