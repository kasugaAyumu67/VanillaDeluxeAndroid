// ov009
#include "Title/TitleDemo.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

#define FILE_WATER 0xCF                 // d_2d_TEN_I_demo_castle_ncg.bin

#define DMA_CHANNEL 1
#define CLOUD_FACTOR 0x333              // how much of the way the background goes with the actors
#define NEAR_END 63                     // the first line of the farther clouds
#define FAR_END 95                      // and of what stands still
#define NEAR_SPEED FX32(0.25)
#define FAR_SPEED FX32(0.125)
#define BACKGROUND_Y FX32(288)

#define WATER_TILES 0x4000              // in the video memory of BG3
#define WATER_FRAME_TIME 6

extern const s32 waterOffsets[TitleSky::FRAME_COUNT];
const s32 waterOffsets[TitleSky::FRAME_COUNT] = { 0, 0x800, 0x1000, 0x1800 };

void TitleSky::onVBlank()
{
    if (current == 0) {
        if (MI_IsDmaBusy(DMA_CHANNEL) == true)
            MI_StopDma(DMA_CHANNEL);
    } else {
        MI_StopDma(DMA_CHANNEL);
        MI_HBlankDmaCopy16(DMA_CHANNEL, current == 1 ? lines[1] : lines[0], (void*)&REG_BG1OFS, sizeof(u16));
    }
    u8* dest = (u8*)G2_GetBG3CharPtr() + WATER_TILES;
    const u8* tiles = waterTiles + waterOffsets[frame];
    MIi_CpuCopy16(tiles, dest, FRAME_SIZE);
    MIi_CpuCopy16(tiles + FRAME_SIZE / 2, dest + FRAME_SIZE, FRAME_SIZE);
}

void TitleSky::updateLines()
{
    fx32 scroll = TitleDemo::current->scrollX * CLOUD_FACTOR;
    fx32 x = nearX + (scroll >> 12);
    u8 middle = (farX + (scroll >> 12)) >> 12;
    u8 bottom = scroll >> 24;
    u16* line = current == 1 ? lines[0] : lines[1];
    GFX::bgX[1] = x;
    GFX::bgY[1] = BACKGROUND_Y;

    s32 y = 0;
    for (; y < NEAR_END; y++)
        *line++ = (u8)(x >> 12);
    for (; y < FAR_END; y++)
        *line++ = middle;
    for (; y < GX_LCD_HEIGHT; y++)
        *line++ = bottom;

    current++;
    if (current > 2)
        current = 1;
}

void TitleSky::destroy()
{
    if (current != 0) {
        if (MI_IsDmaBusy(DMA_CHANNEL) == true)
            MI_StopDma(DMA_CHANNEL);
        Game::setDefaultVBlank();
        current = 0;
    }
    if (lines[0] != NULL) {
        delete[] lines[0];
        lines[0] = NULL;
    }
    if (lines[1] != NULL) {
        delete[] lines[1];
        lines[1] = NULL;
    }
    if (waterTiles != NULL) {
        delete[] waterTiles;
        waterTiles = NULL;
    }
}

void TitleSky::reset()
{
    current = 0;
    nearX = 0;
    farX = 0;
    frameTimer = 0;
    frame = 0;
    updateLines();
    updateLines();
}

void TitleSky::update()
{
    nearX += NEAR_SPEED;
    farX += FAR_SPEED;
    updateLines();
    frameTimer++;
    if (frameTimer >= WATER_FRAME_TIME) {
        frame++;
        if (frame >= FRAME_COUNT)
            frame = 0;
        frameTimer = 0;
    }
}

void TitleSky::create()
{
    if (lines[0] == NULL)
        lines[0] = new u16[GX_LCD_HEIGHT];
    if (lines[1] == NULL)
        lines[1] = new u16[GX_LCD_HEIGHT];
    if (waterTiles == NULL) {
        waterTiles = new u8[FRAME_COUNT * FRAME_SIZE];
        FS::loadFileLZ77(FILE_WATER, waterTiles);
    }
    Game::setTitleVBlank();
}
