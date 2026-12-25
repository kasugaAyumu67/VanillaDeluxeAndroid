#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/Mi.hpp"

void StageLayout::startRaster()
{
    u16 playerID = Game::localPlayerID;
    if (rasterPage == RASTER_OFF) {
        if (backgroundRasters[playerID] != 0 && MI_IsDmaBusy(DMA_BACKGROUND) == 1)
            MI_StopDma(DMA_BACKGROUND);
        if (foregroundRasters[playerID] != 0 && MI_IsDmaBusy(DMA_FOREGROUND) == 1)
            MI_StopDma(DMA_FOREGROUND);
        return;
    }
    if (backgroundRasters[playerID] != 0) {
        MI_StopDma(DMA_BACKGROUND);
        MI_HBlankDmaCopy16(DMA_BACKGROUND, rasterPage == RASTER_WRITES_A ? backgroundRasterB : backgroundRasterA,
            (void*)&REG_BG1OFS, sizeof(u16));
    }
    if (foregroundRasters[playerID] != 0) {
        MI_StopDma(DMA_FOREGROUND);
        MI_HBlankDmaCopy16(DMA_FOREGROUND, rasterPage == RASTER_WRITES_A ? foregroundRasterB : foregroundRasterA,
            (void*)&REG_BG3X, sizeof(u32));
    }
}

void StageLayout::moveScrollProbe(ScrollProbe& probe, s16 outX, s16 backX, s16 outY, s16 backY)
{
    while (!checkScrollProbe(probe)) {
        probe.x += outX;
        probe.y += outY;
    }
    while (checkScrollProbe(probe)) {
        probe.x += backX;
        probe.y += backY;
    }
}

bool StageLayout::checkScrollProbe(ScrollProbe& probe)
{
    probe.tile = 0;
    probe.chunk = 0;
    if (probe.x < probe.left || probe.x >= probe.right || probe.y < probe.top || probe.y >= probe.bottom)
        return true;
    u32 chunk = getScrollChunkID((u16)probe.x, (u16)probe.y);
    probe.chunk = chunk;
    if (chunk == SCROLL_CHUNK_CLOSED)
        return true;
    if (chunk == SCROLL_CHUNK_FREE)
        return false;
    u16 tile = scrollChunks[chunk][(u16)((probe.x >> 4 & 0xF) + (probe.y & 0xF0))];
    probe.tile = tile;
    if (!(probe.edges & SCROLL_TILE_EDGES & tile))
        return false;
    if ((probe.edges & SCROLL_TILE_CONDITIONAL) && !(tile & SCROLL_TILE_CONDITIONAL))
        return false;
    if ((tile & SCROLL_TILE_CONDITIONAL)
        && !(probe.edges & (SCROLL_TILE_TOP | SCROLL_TILE_BOTTOM) & conditionalEdges[Game::localPlayerID]))
        return false;
    return (scrollTileShapes[tile & SCROLL_TILE_SHAPE_MASK][probe.y & 0xF] & scrollTileColumns[probe.x & 0xF]) != 0;
}
