#include "Minigame/Files.hpp"
#include "Minigame/GameInfo.hpp"
#include "Minigame/Message.hpp"
#include "Game/Game.hpp"
#include "Game/VBlank.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define BG_PLTT_SIZE 0x200
#define SPRITE_32X32 0x40000000             // GXOamAttr::attr01

void loadMessageBackground()
{
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG3CharPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    GX_LoadBGPltt(palette, 0, BG_PLTT_SIZE);
    MIi_CpuClear16(0, (void*)GX_PLTT, 2);
    GXS_LoadBGPltt(palette, 0, BG_PLTT_SIZE);
    MIi_CpuClear16(0, (void*)GXS_PLTT, 2);
    FS::unloadFile(palette);
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, G2_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, G2S_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_BOX, G2S_GetBG2ScrPtr());
}

void onPacketPolling()
{
    Game::waitVBlank();
    if (Sound::ready)
        Sound::update();
}

void onRenderSignalStrength(u32 charName, u32 paletteSlot)
{
    drawSprite(TOP_SCREEN, 8, 184, charName, paletteSlot, SPRITE_32X32, 0);
}

BOOL startFakeChild()
{
    Net::ggid = getGgid();
    return Net::startFakeChild();
}

BOOL startMultiBootParent()
{
    Net::ggid = getGgid();
    return Net::startMultiBootParent(getGameInfo());
}

BOOL startChildScan()
{
    Net::ggid = getGgid();
    return Net::Core::startChildScan();
}

void setNetHandlers()
{
    Net::setHandlers(onPacketPolling, onConnectionError, onRenderSignalStrength);
}

}
