#include "Game/LoadingAnimation.hpp"
#include "Game/Game.hpp"
#include "Graphics/UI.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"

#define FILE_SCREEN_TILES 0xC800            // of menu_common, the archive that is part of the program
#define FILE_SCREEN_PALETTE 0xC801
#define FILE_SCREEN 0xC802
#define FILE_SPRITE_PALETTE 0xC803
#define FILE_LAYOUT 0xC80B
#define FILE_SPRITE_TILES 0xC80C

#define SFX_LOADING 0xE4
#define SFX_LOADING_MULTIBOOT 0x1C2         // in the archive for consoles without a card

#define MUSHROOM_TOUCH_X 13                 // from the player to where the things reach him
#define GOOMBA_TOUCH_X 15
#define GOOMBA_GONE_X -8
#define SPEED 1

#define BLINK_FRAMES 5                      // for giants, who don't have pictures of their own
#define BLINK_COUNT 8
#define GROW_FRAMES 44
#define SHRINK_FRAMES 40
#define INVINCIBLE_FRAMES 32                // once small again

enum LayoutObject { LAYOUT_TEXT, LAYOUT_PLAYER, LAYOUT_PEACH = 3 };

namespace LoadingPictures {

enum Picture { TEXT, SMALL_PLAYER, BIG_PLAYER, PEACH, MUSHROOM };
enum Animation { PLAYER_GROWS, GOOMBA_WALKS };

// x and y are the upper left corner's.
#define SPRITE(x, y, shape, size, flip) { ((y) & 0xFF) | (shape) << 14 | (((x) & 0x1FF) | (size) << 14 | (flip)) << 16 }
#define SPRITE_16X16(x, y, flip) SPRITE(x, y, 0, 1u, flip)
#define SPRITE_16X8(x, y) SPRITE(x, y, 1, 0u, 0)
#define SPRITE_32X16(x, y) SPRITE(x, y, 1, 2u, 0)
#define LAST_SPRITE 0xFFFF0000

GXOamAttr mushroom[] = { { SPRITE_16X16(-8, -16, 0), { 42 | LAST_SPRITE } } };
GXOamAttr goomba[] = { { SPRITE_16X16(-8, -16, 0), { 46 | LAST_SPRITE } } };
GXOamAttr goombaFlipped[] = { { SPRITE_16X16(-8, -16, GX_OAM_ATTR1_FLIP_H), { 46 | LAST_SPRITE } } };
GXOamAttr smallPlayer[] = { { SPRITE_16X16(-8, -16, 0), { 24 | LAST_SPRITE } } };
GXOamAttr bigPlayer[] = {
    { SPRITE_16X16(-8, -16, 0), { 28 } },
    { SPRITE_16X16(-8, -32, 0), { 32 | LAST_SPRITE } }
};
GXOamAttr peach[] = {
    { SPRITE_16X8(-8, -8), { 36 } },
    { SPRITE_16X16(-8, -24, 0), { 38 | LAST_SPRITE } }
};
GXOamAttr text[] = {
    { SPRITE_32X16(-48, -8), { 0 } },
    { SPRITE_32X16(-16, -8), { 8 } },
    { SPRITE_32X16(16, -8), { 16 | LAST_SPRITE } }
};

GXOamAttr* pictures[] = { text, smallPlayer, bigPlayer, peach, mushroom };      // by Picture

OAM::Anim::Frame playerFrames[] = {
    { smallPlayer, 6, 0 },
    { bigPlayer, 6, 0 },
    { smallPlayer, 6, 0 },
    { bigPlayer, 6, 0 },
    { smallPlayer, 6, 0 },
    { bigPlayer, 6, 0 },
    { smallPlayer, 6, 0 },
    { bigPlayer, 6, 0 }
};
OAM::Anim::Frame goombaFrames[] = { { goomba, 12, 0 }, { goombaFlipped, 12, 0 } };
OAM::Anim::FrameEntry animations[] = { { playerFrames, 8 }, { goombaFrames, 2 } };      // by Animation

static inline void draw(Picture picture, s16 x, s16 y)
{
    OAM::drawSub(pictures[picture], x, y, OAM::PRIORITY_1, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

}

using namespace LoadingPictures;

u16 LoadingAnimation::backdropColor;

void LoadingAnimation::drawPlayer()
{
    Math::step(invincibleTimer, 0L, 1L);
    if (invincibleTimer & 1)
        return;
    Vec2 scale(playerScale, playerScale);
    playerAnim.drawSub(playerX, playerY, OAM::FLAGS_NONE, palette, 0, &scale, 0, NULL, OAM::SETTINGS_NONE);
}

void LoadingAnimation::drawGoomba()
{
    goombaAnim.drawSub(goombaX, goombaY, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

// Most of the time what comes next is random, but not after the first two games.
void LoadingAnimation::updateGoombaLeaving()
{
    if (!Math::step(goombaX, (s16)GOOMBA_GONE_X, (s16)SPEED))
        return;
    if (size == SMALL) {
        Math::step(lostGames, 2L, 1L);
        startMushroom();
    } else if (lostGames == 2) {
        if ((s32)(Game::getRandom() >> 20) > 0x800)
            startMushroom();
        else
            startGoomba();
    } else
        startGoomba();
}

void LoadingAnimation::startGoombaLeaving()
{
    mushroomVisible = true;
    updateFunction = &LoadingAnimation::updateGoombaLeaving;
}

inline void LoadingAnimation::blinkSize(fx32 evenScale, fx32 oddScale)
{
    if (!Math::step(blinkTimer, (s32)BLINK_FRAMES, 1L))
        return;
    blinkTimer = 0;
    if (!Math::step(blinkCount, (s32)BLINK_COUNT, 1L))
        playerScale = blinkCount & 1 ? oddScale : evenScale;
}

void LoadingAnimation::updateShrinking()
{
    if (size == SMALL)
        playerAnim.update();
    else
        blinkSize(FX32(2), FX32(1));
    if (Math::step(sizeTimer, 0L, 1L))
        startGoombaLeaving();
}

void LoadingAnimation::startShrinking()
{
    mushroomVisible = true;
    if (Math::step(size, (s32)SMALL, 1L))
        playerAnim.init(animations, PLAYER_GROWS, OAM::Anim::BACKWARDS, FX32(1), 0);
    else
        nextScale = FX32(1);
    updateFunction = &LoadingAnimation::updateShrinking;
    sizeTimer = SHRINK_FRAMES;
    invincibleTimer = sizeTimer + INVINCIBLE_FRAMES;
    blinkCount = 0;
    blinkTimer = 0;
}

void LoadingAnimation::updateGoomba()
{
    if (Math::step(goombaX, (s16)(playerX + GOOMBA_TOUCH_X), (s16)SPEED))
        startShrinking();
    goombaAnim.update();
}

void LoadingAnimation::startGoomba()
{
    mushroomVisible = true;
    goombaX = startX;
    goombaY = startY;
    updateFunction = &LoadingAnimation::updateGoomba;
    drawFunction = &LoadingAnimation::drawGoomba;
}

void LoadingAnimation::drawMushroom()
{
    if (mushroomVisible)
        LoadingPictures::draw(MUSHROOM, mushroomX, mushroomY);
}

void LoadingAnimation::updateGrowing()
{
    if (size == BIG)
        playerAnim.update();
    else
        blinkSize(FX32(1), FX32(2));
    if (!Math::step(sizeTimer, 0L, 1L))
        return;
    s32 random = Game::getRandom() >> 20;
    if (size == BIG && lostGames != 0 && (lostGames == 1 || random > 0x800))
        startMushroom();
    else
        startGoomba();
}

void LoadingAnimation::startGrowing()
{
    mushroomVisible = false;
    sizeTimer = GROW_FRAMES;
    blinkCount = 0;
    blinkTimer = 0;
    Math::step(size, (s32)GIANT, 1L);
    if (size == GIANT)
        nextScale = FX32(2);
    updateFunction = &LoadingAnimation::updateGrowing;
    drawFunction = NULL;
}

void LoadingAnimation::updateMushroom()
{
    if (Math::step(mushroomX, (s16)(playerX + MUSHROOM_TOUCH_X), (s16)SPEED))
        startGrowing();
}

void LoadingAnimation::startMushroom()
{
    mushroomVisible = true;
    mushroomX = startX;
    mushroomY = startY;
    goombaAnim.init(animations, GOOMBA_WALKS, OAM::Anim::LOOP, FX32(1), 0);
    if (size == SMALL)
        playerAnim.init(animations, PLAYER_GROWS, OAM::Anim::ONCE, FX32(1), 0);
    updateFunction = &LoadingAnimation::updateMushroom;
    drawFunction = &LoadingAnimation::drawMushroom;
}

void LoadingAnimation::draw()
{
    if (isSet(drawFunction))
        (this->*drawFunction)();
    drawPlayer();
    LoadingPictures::draw(PEACH, peachX, peachY);
    LoadingPictures::draw(TEXT, textX, textY);
}

void LoadingAnimation::update()
{
    (this->*updateFunction)();
    if (Wifi::isMultiBootChild())
        SND::playSFXContinuous(SFX_LOADING_MULTIBOOT);
    else
        SND::playSFXContinuous(SFX_LOADING);
}

static inline void getLayoutPosition(LayoutObject object, s16& x, s16& y)
{
    s16 position[2];
    UI::getObjectPosition(position, object);
    x = position[0];
    y = position[1];
}

void LoadingAnimation::create()
{
    GXS_SetGraphicsMode(0);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 1, 0, 0));

    void* layout = FS::loadExtFile(FILE_LAYOUT);
    UI::bncl = (BNCL*)layout;
    getLayoutPosition(LAYOUT_TEXT, textX, textY);
    getLayoutPosition(LAYOUT_PLAYER, playerX, playerY);
    getLayoutPosition(LAYOUT_PEACH, peachX, peachY);
    UI::bncl = NULL;
    FS::unloadFile(layout);
    playerY += 8;
    peachY += 12;
    startX = peachX;
    startY = peachY;
    startX -= 16;

    invincibleTimer = 0;
    playerScale = FX32(1);
    nextScale = FX32(1);
    size = SMALL;
    palette = vsCharacters[Wifi::isMultiBootChild() ? 1 : Net::localAid] == LUIGI ? LUIGI : MARIO;
    lostGames = 0;
    startMushroom();

    FS::loadFileLZ77(FILE_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
    FS::loadFileLZ77(FILE_SCREEN_TILES, G2S_GetBG3CharPtr());
    FS::loadFileLZ77(FILE_SCREEN, G2S_GetBG3ScrPtr());
    void* screenPalette = FS::loadFileLZ77(FILE_SCREEN_PALETTE);
    void* spritePalette = FS::loadFileLZ77(FILE_SPRITE_PALETTE);
    GXS_LoadBGPltt(screenPalette, 0, 0x200);
    GXS_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));
    GXS_LoadOBJPltt(spritePalette, 0, 0x40);
    FS::unloadFile(screenPalette);
    FS::unloadFile(spritePalette);
    G2S_SetBG3Priority(1);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    GXS_SetVisiblePlane(GX_PLANE_BG3 | GX_PLANE_OBJ);
}
