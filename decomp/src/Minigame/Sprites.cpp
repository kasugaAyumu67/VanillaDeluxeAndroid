#include "Game/Game.hpp"
#include "Minigame/Display.hpp"
#include "Nitro/Mi.hpp"
#include "System/Heap.hpp"

namespace Minigame {

#define OAM_SIZE (SPRITE_COUNT * sizeof(GXOamAttr))
#define OAM_ATTR0_SHAPE 0xC000
#define OAM_ATTR01_SIZE 0xC0000000

static inline GXOamAttr* nextSprite(s32 screen)
{
    return screen == TOP_SCREEN ? &topSprites[topSpriteCount] : &bottomSprites[bottomSpriteCount];
}

void drawSprite(s32 screen, s32 x, s32 y, s32 tile, s32 palette, u32 shapeSize, s32 priority)
{
    s32& count = screen == TOP_SCREEN ? topSpriteCount : bottomSpriteCount;
    if (count >= SPRITE_COUNT)
        return;
    GXOamAttr* sprite = nextSprite(screen);
    s32 shape = (shapeSize & OAM_ATTR0_SHAPE) >> 14;
    s32 size = (shapeSize & OAM_ATTR01_SIZE) >> 30;
    y -= getSpriteHeight(shape, size) >> 1;
    x -= getSpriteWidth(shape, size) >> 1;
    sprite->attr01 = (x & 0x1FF) << 16 | (shapeSize | (y & 0xFF));
    sprite->attr2 = palette << 12 | (tile | priority << 10);
    count++;
}

// The first sprite is copied over all others: a longer and longer piece at a time.
void clearSprites()
{
    topSprites->attr01 = GX_LCD_HEIGHT;
    topSprites->attr2 = 0;
    MIi_CpuCopy32(topSprites, topSprites + 1, 3 * sizeof(GXOamAttr));
    MIi_CpuCopyFast(topSprites, topSprites + 4, (SPRITE_COUNT - 4) * sizeof(GXOamAttr));
    MIi_CpuCopyFast(topSprites, bottomSprites, OAM_SIZE);
    bottomSpriteCount = 0;
    topSpriteCount = 0;
    topMatrixCount = 0;
    bottomMatrixCount = 0;
}

void flushSprites()
{
    Game::flushDataCache(topSprites, OAM_SIZE);
    Game::flushDataCache(bottomSprites, OAM_SIZE);
}

void loadSprites()
{
    if (mainSpritesOnly) {
        if (GX_GetDispSelect() == 1)
            GX_LoadOAM(topSprites, 0, OAM_SIZE);
        else
            GX_LoadOAM(bottomSprites, 0, OAM_SIZE);
        return;
    }
    if (GX_GetDispSelect() == 1) {
        GX_LoadOAM(topSprites, 0, OAM_SIZE);
        GXS_LoadOAM(bottomSprites, 0, OAM_SIZE);
    } else {
        GX_LoadOAM(bottomSprites, 0, OAM_SIZE);
        GXS_LoadOAM(topSprites, 0, OAM_SIZE);
    }
}

void initSprites()
{
    if (topSprites == NULL)
        topSprites = (GXOamAttr*)Memory::allocate(OAM_SIZE, 32);
    if (bottomSprites == NULL)
        bottomSprites = (GXOamAttr*)Memory::allocate(OAM_SIZE, 32);
    clearSprites();
}

}
