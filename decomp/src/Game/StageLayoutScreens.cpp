// ov000
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Game/StageData.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/Mi.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define PIXEL(value) ((u16)((value) >> 12))
#define TO_TILE(pixels) ((pixels) & 0xFFF0)
#define TILE_SIZE FX32(16)

// BG2 holds more of the level than the screen shows: from so far before its corner to so far behind it, in pixels.
#define TILES_BEFORE 128
#define TILES_BEHIND 368
#define TILE_COLUMNS 32

#define EMPTY_CELL 0x1FF

enum ScreenID {
    BACKGROUND_NO_LIQUID_1 = 5,
    BACKGROUND_NO_LIQUID_2 = 0x39,
    FOREGROUND_NO_LOOK = 0x3E
};

enum TileTexture {
    TEXTURE_QUICKSAND = 0x5A,           // four pictures
    TEXTURE_QUICKSAND_LAST = 0x5D,
    TEXTURE_QUICKSAND_TOP = 0x5E,
    TEXTURE_QUICKSAND_TOP_LAST = 0x61,
    TEXTURE_WATER_TOP = 0x78,
    TEXTURE_WATER
};

#define IN_FRONT FX32(320)
#define OPAQUE 31
#define WATER_ALPHA 24

void StageLayout::commitTiles()
{
    u16 playerID = Game::localPlayerID;
    if (turn == TURN_READY) {
        moveObjectsToTurned(playerID);
        u16 x = TO_TILE((u16)(turnOffset + PIXEL(turnedCameraX)));
        loadedLeft = x - TILES_BEFORE;
        loadedRight = x + TILES_BEHIND;
        u16 y = TO_TILE(PIXEL(turnedCameraY));
        loadedTop = y - TILES_BEFORE;
        loadedBottom = y + TILES_BEHIND;
        Stage::scrollX[playerID][Stage::BG_TILES] = turnedCameraX;
        Stage::scrollY[playerID][Stage::BG_TILES] = turnedCameraY;
        MIi_CpuCopy16(turnedCells, G2_GetBG2ScrPtr(), 0x2000);
        turnAngle = 0;
        turningCameraX = 0;
        turningCameraY = 0;
        turn = TURN_NONE;
        updateAffineCenters(Stage::cameraFocus[playerID], playerID);
        updateAffineMatrices(playerID);
        updateBackgrounds(playerID);
        updateCamera(playerID);
        GFX::updateBackgrounds();
        Stage::requests |= Stage::REQUEST_UNLOCK_ALL;
    }
    if (loopExits[playerID] != 0)
        leaveLoop(playerID);
    if (tilesetPaletteAnimation != 0 && !(Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
        && !(Stage::endFlags & Stage::END_ANY_PLAYER) && !Stage::paused)
        (this->*tilesetPaletteAnimations[tilesetPaletteAnimation - 1])();

    if (changedTileCount == 0)
        return;
    const u16* cells = tileCells;
    for (u16 i = 0; i < changedTileCount; i++) {
        const ChangedTile& tile = changedTiles[i];
        MIi_CpuCopy16(cells + tile.cells, tile.upperCells, 2 * sizeof(u16));
        MIi_CpuCopy16(cells + tile.cells + 2, tile.lowerCells, 2 * sizeof(u16));
    }
    changedTileCount = 0;
}

void StageLayout::setupForeground(s32 playerID)
{
    s32 id = StageView::getForegroundID(Entrance::spawnEntrance[playerID]->viewID);
    u16 screenID = Stage::getForeground(id)->screenID;
    fx32 offset = (s16)Stage::getForeground(id)->verticalOffset * FX32(8);
    if (Stage::getForeground(id)->scrollSpeedY & StageScreen::IS_LOWER)
        offset += FX32(32);
    else
        offset -= FX32(32);
    foregrounds[playerID].verticalOffset = offset;
    foregrounds[playerID].screenID = screenID;
    if (screenID == FOREGROUND_NO_LOOK)
        Stage::lookDisabled[playerID] = true;

    switch (id & 3) {
    default:
        foregroundMapBase[playerID] = 0x14;
        break;
    case 1:
        foregroundMapBase[playerID] = 0x1C;
        break;
    case 2:
        foregroundMapBase[playerID] = 0x1C;
        break;
    }
    G2_SetBG3Control(GX_BGCNT(2, 0, foregroundMapBase[playerID], 2, 1));
}

void StageLayout::setupTileset(s32 playerID)
{
    u16 screenID = Stage::getTileset(StageView::getTilesetID(Entrance::spawnEntrance[playerID]->viewID))->screenID;
    tilesets[playerID].screenID = screenID;
    u16 x = (Stage::scrollX[playerID][Stage::BG_TILES] >> 12) - TILES_BEFORE;
    if (screenID == SCREEN_TURNS)
        x += turnOffset;
    x = TO_TILE(x);
    u16 y = TO_TILE((Stage::scrollY[playerID][Stage::BG_TILES] >> 12) - TILES_BEFORE);
    for (u16 i = 0; i < TILE_COLUMNS; i++) {
        drawTileColumn(x, y, 0);
        x += 16;
    }

    u16 left = PIXEL(Stage::scrollX[playerID][Stage::BG_TILES]);
    u16 top = PIXEL(Stage::scrollY[playerID][Stage::BG_TILES]);
    loadedLeft = TO_TILE(left - TILES_BEFORE + 16);
    loadedRight = TO_TILE(left + TILES_BEHIND);
    loadedTop = TO_TILE(top - TILES_BEFORE + 16);
    loadedBottom = TO_TILE(top + TILES_BEHIND);

    rasterPage = RASTER_OFF;
    if (Game::isVS()) {
        backgroundRasters[playerID] = 0;
        foregroundRasters[playerID] = 0;
    } else {
        if (MI_IsDmaBusy(DMA_FOREGROUND) == 1)
            MI_StopDma(DMA_FOREGROUND);
        if (MI_IsDmaBusy(DMA_BACKGROUND) == 1)
            MI_StopDma(DMA_BACKGROUND);
        setupBackgroundRaster(playerID, backgrounds[playerID].screenID);
        setupForegroundRaster(playerID, foregrounds[playerID].screenID);
    }
    if (backgroundRasters[playerID] != 0 || foregroundRasters[playerID] != 0)
        rasterPage = RASTER_WRITES_A;
}

void StageLayout::setupBackground(s32 playerID)
{
    s32 id = StageView::getBackgroundID(Entrance::spawnEntrance[playerID]->viewID);
    u16 screenID = Stage::getBackground(id)->screenID;
    fx32 offset = (s16)Stage::getBackground(id)->verticalOffset * FX32(8);
    if (Stage::getBackground(id)->scrollSpeedY & StageScreen::IS_LOWER)
        offset += FX32(32);
    else
        offset -= FX32(32);
    backgrounds[playerID].verticalOffset = offset;
    backgrounds[playerID].screenID = screenID;
    backgroundScreenIDs[playerID] = screenID;

    switch (id & 3) {
    default:
        backgroundMapBase[playerID] = 0x18;
        break;
    case 1:
        backgroundMapBase[playerID] = 0x1C;
        break;
    case 2:
        backgroundMapBase[playerID] = 0x1C;
        break;
    }
    G2_SetBG1Control(GX_BGCNT(3, GX_BGCNT_256_COLORS, backgroundMapBase[playerID], 2, 1));
    if (screenID == BACKGROUND_NO_LIQUID_1 || screenID == BACKGROUND_NO_LIQUID_2) {
        Stage::liquidPosition[playerID] = 0;
        Stage::lastLiquidPosition[playerID] = 0;
    }
}

void StageLayout::clearScreens()
{
    MIi_CpuClear16(EMPTY_CELL, G2_GetBG3ScrPtr(), 0x6000);
    MIi_CpuClear16(tileCells[replacements[REPLACE_WITH_NOTHING] * 4], G2_GetBG2ScrPtr(), 0x2000);
}

void StageLayout::renderModelTiles(s32 playerID)
{
    const AffineLayer& layer = affineLayers[playerID][0];
    fx32 left = Stage::cameraX[playerID];
    fx32 top = Stage::cameraY[playerID];
    fx32 height = Stage::cameraHeight[playerID];

    Vec3 position;
    position.x = left & ~(TILE_SIZE - 1);
    position.y = (-top - height - TILE_SIZE) & ~(TILE_SIZE - 1);
    position.z = 0;
    if (Stage::cameraZoom[playerID] != FX32(1)) {
        position.x += FX32(1);
        position.y -= FX32(1);
    }
    u32 alpha = OPAQUE;
    if (modelTileKinds[playerID] != 0) {
        position.z = IN_FRONT;
        if (!(modelTileKinds[playerID] & MODEL_TILE_QUICKSAND))
            alpha = WATER_ALPHA;
    }

    Vec3 pivot;                         // from the lower left corner of the picture, upward
    pivot.x = (layer.centerX << 12) - left;
    pivot.x += left & (TILE_SIZE - 1);
    pivot.y = height - ((layer.centerY << 12) - top) + TILE_SIZE;
    pivot.z = 0;
    StageActor::wrapPosition(position, NULL, true);
    tileRenderer.render(position, pivot, alpha, turnAngle);
}

// The tiles of BG2 that are shown as models instead: which one is where on the screen.
void StageLayout::updateModelTiles(s32 playerID)
{
    modelTileKinds[playerID] = 0;
    fx32 left = Stage::cameraX[playerID];
    fx32 top = Stage::cameraY[playerID];
    s32 firstX = (u32)left >> 12 & ~0xF;
    s32 y = (u32)top >> 12 & ~0xF;
    if (Stage::hasSetting(STAGE_WRAP_AROUND) && Game::scrollingWrapX != 0)
        firstX &= wrapMask;
    u32 columns = (u32)(Stage::cameraWidth[playerID] + (left & (TILE_SIZE - 1)) + TILE_SIZE - 1) / TILE_SIZE;
    u32 rows = (u32)(Stage::cameraHeight[playerID] + (top & (TILE_SIZE - 1)) + TILE_SIZE - 1) / TILE_SIZE;
    tileRenderer.grid.fill(NULL);

#ifdef NSMB_PC
    const bool holdsPlaces = turn == TURN_NONE && currentLoops[playerID] == 0;
#endif
    const u8* map = modelTileMap;
    for (u32 row = 0; row < rows; row++) {
        const TextureInfo** tile = tileRenderer.grid.tiles[rows - row];
        s32 x = firstX;
        for (u32 column = 0; column < columns; column++) {
#ifdef NSMB_PC
            u32 tileX = Stage::hasSetting(STAGE_WRAP_AROUND) ? x & wrapMask : x;
            if (holdsPlaces && y >= 0 && y < HEIGHT && PC_modelTilePlaces[getModelTileIndex(x, y)] != PC_tilePlace(tileX, y)
                && getModelTileIndex(tileX, y) == getModelTileIndex(x, y))
                showModelTile(getTile(tileX, y), tileX, y);
#endif
            u32 texture = map[getModelTileIndex(x, y)];
            if (texture >= TEXTURE_QUICKSAND_TOP && texture <= TEXTURE_QUICKSAND_TOP_LAST) {
                texture = (u8)(TEXTURE_QUICKSAND_TOP + quicksand.frame);
                modelTileKinds[playerID] |= MODEL_TILE_QUICKSAND;
            }
            if (texture >= TEXTURE_QUICKSAND && texture <= TEXTURE_QUICKSAND_LAST) {
                texture = (u8)(TEXTURE_QUICKSAND + quicksand.frame);
                modelTileKinds[playerID] |= MODEL_TILE_QUICKSAND;
            }
            if (texture == TEXTURE_WATER_TOP || texture == TEXTURE_WATER)
                modelTileKinds[playerID] |= MODEL_TILE_WATER;
            *tile++ = texture != 0 ? &tileRenderer.textures[texture] : NULL;
            x += 16;
        }
        y += 16;
    }
}

void StageLayout::setupTileRenderer()
{
    StageTileRenderer::loadTextures();
    tileRenderer.prepare();
    StageTileRenderer::loadPipeTextures();
    tileRenderer.setup();
}
