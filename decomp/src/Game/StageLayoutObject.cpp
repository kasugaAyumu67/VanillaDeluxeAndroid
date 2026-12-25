// ov000
#include "Actors/ScreenEffect.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageData.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/GFX.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define TILESET_GHOST_HOUSE 0x17
#define TILESET_TOWER_BOSS 0x2F

#define TILE_PIXELS 16
#define TO_TILE(value) ((value) & (0x10000 - TILE_PIXELS))

// BG2 has more of the level than the screen shows.
#define TILES_AHEAD 128                 // to the left and above
#define LOADED_SIZE (512 - TILE_PIXELS)

#define SWITCH_BGM 0x12
#define NO_SWITCH_BLINK 0xFFFF
#define SWITCH_BLINK_TIME 60

#define NO_FILE 0x7A5
#define NO_ID 0xFFFF
#define TILESET_CELLS_FIRST 0x400       // in tileCells
#define TILESET_CELLS_SIZE 0x1800

#define NO_SCROLL_HEIGHT 0xF            // of StageCameraInfo
#define NO_LOCK_START FX32(0x10000)     // the edge follows the camera right from the start

const ObjectProfile StageLayoutObject::profile = { StageLayoutObject::construct, 0x12F, 0x123 };

const u8 StageLayout::objectPalettes[TILESET_COUNT] = {
    0, 1, 0, 1, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 0,
    0, 0, 0, 3, 0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0, 1, 1, 2, 2, 1,
    0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0
};

StageLayoutObject::~StageLayoutObject() {}

u8 StageLayout::getObjectPalette(u8 viewID)
{
    u16 id = Stage::getBackground(StageView::getBackgroundID(viewID))->screenID;
    if (id >= TILESET_COUNT)
        id = 0;
    return objectPalettes[id];
}

s32 StageLayoutObject::onUpdate()
{
    s32 localPlayerID = Game::localPlayerID;
    if (doLayoutReset)
        resetTiles();
    if (Stage::paused) {
        lastZoom[localPlayerID] = Stage::cameraZoom[localPlayerID];
        return 1;
    }
    if (turnedCells != NULL) {
        delete[] turnedCells;
        turnedCells = NULL;
    }

    Vec3 focus;
    for (u8 i = 0; i < Wifi::getCommunicatingConsoleCount(); i++) {
        if (Game::getPlayer(i) == NULL)
            continue;
        fx32 oldX = Stage::scrollX[i][Stage::BG_TILES];
        fx32 oldY = Stage::scrollY[i][Stage::BG_TILES];
        Game::updatePlayerCameraFocus(i);
        focus = Stage::cameraFocus[i];
        updateScrollLimits(focus.x >> 12, -(focus.y >> 12), i, false);
        updateAffineCenters(focus, i);
        updateAffineMatrices(i);
        updateCameraSize(i);
        updateScroll(focus, Stage::cameraSpeed[i], i);
        Stage::cameraSpeed[i].x = Stage::scrollX[i][Stage::BG_TILES] - oldX;
        Stage::cameraSpeed[i].y = Stage::scrollY[i][Stage::BG_TILES] - oldY;
        Stage::cameraSpeed[i].z = 0;
        updateTurn(i);
        enterLoop(focus, i);
        updateLoop(focus, i);
    }

    if (!(Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY) && !(Stage::endFlags & Stage::END_ANY_PLAYER)) {
        updateSwitches();
        animateTiles();
        updateOutlinedTiles();
    } else if (Stage::endFlags & Stage::END_ANY_PLAYER) {
        animateTiles();
    }
    scrollTiles(localPlayerID);
    updateBackgrounds(localPlayerID);
    lastZoom[localPlayerID] = Stage::cameraZoom[localPlayerID];
    return 1;
}

// ---------------------------------------------------------------- the part of the level that BG2 has

void StageLayout::scrollTiles(s32 playerID)
{
    u16 x = Stage::scrollX[playerID][Stage::BG_TILES] >> 12;
    u16 y = Stage::scrollY[playerID][Stage::BG_TILES] >> 12;
    if (turn == TURN_READY)
        return;
    if (turns(playerID))
        x += turnOffset;
    if (Stage::hasSetting(STAGE_WRAP_AROUND)) {
        loadRightColumnWrapped(playerID, x);
        loadLeftColumnWrapped(playerID, x);
    } else {
        loadRightColumn(playerID, x);
        loadLeftColumn(playerID, x);
    }
    loadTopRow(y);
    loadBottomRow(y);
    if (rasterPage != RASTER_OFF)
        buildRaster(playerID);
}

void StageLayout::loadBottomRow(u16 y)
{
    u16 loaded = loadedBottom;
    u16 bottom = TO_TILE(y - TILES_AHEAD + LOADED_SIZE);
    if (loaded == bottom)
        return;
    if ((s16)loaded < (s16)bottom) {
        drawTileRow(loadedLeft, loaded);
        loaded += TILE_PIXELS;
    } else {
        loaded = bottom;
    }
    loadedBottom = loaded;
}

void StageLayout::loadTopRow(u16 y)
{
    u16 loaded = loadedTop;
    u16 top = TO_TILE(y - TILES_AHEAD);
    if (loaded == top)
        return;
    if ((s16)loaded > (s16)top) {
        drawTileRow(loadedLeft, loaded);
        loaded -= TILE_PIXELS;
    } else {
        loaded = top;
    }
    loadedTop = loaded;
}

// Where the part ends that the player repeats.
static inline u16 getLoopEnd(const StageLayout& layout, s32 playerID)
{
    u8 part = StageLayout::currentLoops[playerID] - 1;
    return TO_TILE(layout.loops[layout.viewIDs[playerID]].parts[part].box.right >> 12);
}

void StageLayout::loadLeftColumn(s32 playerID, u16 x)
{
    u16 loaded = loadedLeft;
    u16 left = TO_TILE(x - TILES_AHEAD + lookShifts[playerID]);
    if (loaded == left)
        return;
    if ((s16)loaded > (s16)left) {
        u16 fromX = loopColumnLeft;
        if (fromX != 0) {
            u16 end = getLoopEnd(*this, playerID);
            if ((s16)loaded < (s16)end)
                fromX -= end - loaded;
            else
                fromX = 0;
        }
        drawTileColumn(loaded, loadedTop, fromX);
        loaded -= TILE_PIXELS;
    } else {
        loaded = left;
    }
    loadedLeft = loaded;
}

void StageLayout::loadRightColumn(s32 playerID, u16 x)
{
    u16 loaded = loadedRight;
    u16 right = TO_TILE(x - TILES_AHEAD + LOADED_SIZE + lookShifts[playerID]);
    if (loaded == right)
        return;
    if ((s16)loaded < (s16)right) {
        u16 fromX = loopColumnRight;
        if (fromX != 0) {
            u16 end = getLoopEnd(*this, playerID);
            if ((s16)loaded > (s16)end)
                fromX += loaded - end;
            else
                fromX = 0;
        }
        drawTileColumn(loaded, loadedTop, fromX);
        loaded += TILE_PIXELS;
    } else {
        loaded = right;
    }
    loadedRight = loaded;
}

// The level's end is drawn as what comes before its start, and the other way around.
void StageLayout::loadLeftColumnWrapped(s32 playerID, u16 x)
{
    u16 mask = wrapMask;
    u16 left = TO_TILE(x - TILES_AHEAD + lookShifts[playerID]) & mask;
    u16 loaded = loadedLeft & mask;
    if (left == 0) {
        if (loadedLeft & 0xFF00) {
            left = mask + 1;
            if (loaded == 0) {
                loaded = mask + 1 + TILE_PIXELS;
                loadedLeft = loaded;
            }
        }
    } else if (left & 0xFF00) {
        if (loaded == 0) {
            loaded = mask + 1;
            loadedLeft = loaded;
        } else if (left >= mask + 1 - TILE_PIXELS) {
            loaded = mask + 1 + TILE_PIXELS;
            loadedLeft = loaded;
        }
    } else if (loaded >= (mask & 0xFF00)) {
        loaded = 0;
    }
    if (loaded == left)
        return;
    if ((s16)loaded > (s16)left) {
        drawTileColumn(loaded, loadedTop, 0);
        loaded -= TILE_PIXELS;
    } else {
        loaded = TO_TILE(left);
    }
    loadedLeft = loaded;
}

void StageLayout::loadRightColumnWrapped(s32 playerID, u16 x)
{
    u16 mask = wrapMask;
    u16 right = TO_TILE(x - TILES_AHEAD + LOADED_SIZE + lookShifts[playerID]) & mask;
    u16 loaded = loadedRight & mask;
    if (right == 0) {
        if (loadedRight & 0xFF00) {
            right = mask + 1;
            if (loaded == 0) {
                loaded = mask + 1 - TILE_PIXELS;
                loadedRight = loaded;
            }
        }
    } else if (right & 0xFF00) {
        if (loaded == 0) {
            loaded = mask + 1;
            loadedRight = loaded;
        } else if (right == TO_TILE(mask) && !(loaded & 0xFF00)) {
            loaded = right - TILE_PIXELS;
        }
    } else if (loaded >= (mask & 0xFF00)) {
        right += mask + 1;
    }
    if (loaded == right)
        return;
    if ((s16)loaded < (s16)right) {
        drawTileColumn(loaded, loadedTop, 0);
        loaded += TILE_PIXELS;
    } else {
        loaded = TO_TILE(right);
    }
    loadedRight = loaded;
}

void StageLayout::updateSwitches()
{
    u16 timer = switchTimer;
    if (timer == 0 && switches == 0)
        return;
    if (switches != 0) {
        timer--;
        if (timer == 0) {
            switches = 0;
            SND::stopRequestedBGM(SWITCH_BGM);
        } else if (switchBlinkTimer != NO_SWITCH_BLINK) {
            switchBlinkTimer++;
            if (switchBlinkTimer >= SWITCH_BLINK_TIME)
                switchBlinkTimer = 0;
        }
    }
    switchTimer = timer;
}

#ifdef NSMB_PC
// The grid has 28 columns. A wider view is drawn in strips of that, each as if the camera were there; the one where it is
// comes last.
s32 StageLayoutObject::onRender()
{
    u8 player = Net::localAid;
    fx32 left = Stage::cameraX[player];
    fx32 width = Stage::cameraWidth[player];
    fx32 inTile = left & (FX32(16) - 1);
    s32 columns = (u32)(width + inTile + FX32(16) - 1) / FX32(16);
    s32 most = PC_value(PC_TILE_COLUMNS);
    for (s32 first = (columns - 1) / most * most; first >= 0; first -= most) {
        s32 count = columns - first < most ? columns - first : most;
        Stage::cameraX[player] = left + first * FX32(16);
        Stage::cameraWidth[player] = count * FX32(16) - inTile;
        updateModelTiles(player);
        Stage::cameraWidth[player] = width;
        renderModelTiles(player);
    }
    return 1;
}
#else
s32 StageLayoutObject::onRender()
{
    updateModelTiles(Net::localAid);
    renderModelTiles(Net::localAid);
    return 1;
}
#endif

void StageLayoutObject::onCleanupResources() {}

template <class T> static inline void deleteArray(T*& array)
{
    if (array != NULL) {
        delete[] array;
        array = NULL;
    }
}

s32 StageLayoutObject::onDestroy()
{
    changedTileCount = 0;
    if (rasterPage != RASTER_OFF) {
        if (MI_IsDmaBusy(DMA_FOREGROUND) == 1)
            MI_StopDma(DMA_FOREGROUND);
        if (MI_IsDmaBusy(DMA_BACKGROUND) == 1)
            MI_StopDma(DMA_BACKGROUND);
        rasterPage = RASTER_OFF;
    }
    GFX::bgModes = 0;
    deleteArray(backgroundRasterA);
    deleteArray(backgroundRasterB);
    deleteArray(foregroundRasterA);
    deleteArray(foregroundRasterB);
    deleteArray(tallScreens[0]);
    deleteArray(tallScreens[1]);
    for (u16 i = 0; i < CHUNK_COUNT; i++) {
        delete[] chunks[i];
        chunks[i] = NULL;
        if (i >= SCROLL_CHUNK_COMMON_COUNT) {
            delete[] scrollChunks[i];
            scrollChunks[i] = NULL;
        }
    }
    deleteArray(tilesetBehaviors);
    deleteArray(themeAnimationTiles);
    deleteArray(unk020CAD48);
    deleteArray(backgroundPalettes);
    deleteArray(tilesetPalettes);
    deleteArray(foregroundPalettes);
    return 1;
}

s32 StageLayoutObject::onCreate()
{
    for (u16 i = 0; i < 2; i++) {
        Stage::scrollX[i][Stage::BG_TILES] = 0;
        Stage::scrollY[i][Stage::BG_TILES] = 0;
        lookOffset[i] = 0;
        Stage::playerLimitLeft[i] = 0;
        Stage::playerLimitRight[i] = 0;
        unk574[i] = 0;
        Stage::cameraFrozen[i] = false;
        autoScrollNodes[i] = AUTO_SCROLL_OFF;
        Stage::cameraActorsFrozen[i] = 0;
        unk534[i] = 0;
        unk53C[i] = 0;
        unk544[i][0] = 0;
        unk544[i][1] = 0;
        unk554[i][0] = 0;
        unk554[i][1] = 0;
        Stage::cameraZoom[i] = FX32(1);
        lastZoom[i] = FX32(1);
        Stage::maxCameraZoom[i] = FX32(1);
        lookAheadPixels[i] = 0;
        lookAhead[i] = 0;
        Stage::liquidType[i] = 0;
        Stage::cameraSpeed[i].x = 0;
        Stage::cameraSpeed[i].y = 0;
        Stage::cameraSpeed[i].z = 0;
        tallHalfSwapped[i] = false;
    }
    switches = 0;
    SND::stopRequestedBGM(SWITCH_BGM);
    switchTimer = 0;
    switchBlinkTimer = 0;
    unk020CAC9C = 0;
    coinFrame = 0;
    unk4CC = 0;
    brickFrame = 0;
    questionBlockFrame = 0;
    changedTileCount = 0;
    unk020CAD58 = FX32(1);
    conveyorSwitch = CONVEYORS_RUN;
    conveyorsReversed = false;
    conveyorSpeed = FX32(1);
    unk528 = 0;
    cameraSlopeCount = 0;
    tilesetBehaviors = NULL;
    themeAnimationTiles = NULL;
    goalX = 0;
    goalY = 0;
    for (u16 i = 0; i < 64; i++) {
        outlinedTiles[i].x = 0;
        outlinedTiles[i].y = 0;
        outlinedTiles[i].timer = 0;
    }
    lastOutlinedTile = 0;
    for (u16 i = 0; i < 16; i++) {
        loops[i].partCount = 0;
        for (u8 j = 0; j < LoopView::PART_COUNT; j++) {
            LoopPart& part = loops[i].parts[j];
            part.trapCount = 0;
            part.box.top = 0;
            part.box.bottom = 0;
            part.box.left = 0;
            part.box.right = 0;
            for (u8 k = 0; k < LoopPart::TRAP_COUNT; k++) {
                part.traps[k].box.top = 0;
                part.traps[k].box.bottom = 0;
                part.traps[k].box.left = 0;
                part.traps[k].box.right = 0;
            }
        }
        Stage::foregroundScreenIDs[i] = NO_ID;
    }
    turn = TURN_NONE;
    turnedCells = NULL;
    turnAngle = 0;
    turnEvents = 0;
    turnOffset = 0;

    setTileset(Stage::stageBlocks.header->tilesetTheme[0]);
    unk476 = Stage::stageBlocks.header->tilesetTheme[1];
    loadTiles();
    loadTilesetBehaviors();
    if (tileset != NO_ID && tilesetCellFileIDs[tileset] != NO_FILE)
        FS::loadExtFile(tilesetCellFileIDs[tileset], tileCells + TILESET_CELLS_FIRST, TILESET_CELLS_SIZE);
    loadGraphics();

    // The tiles' first pictures.
    coinPlaces |= COIN_FOR_COINS | NO_COIN_FOR_HIDDEN;
    switchTileShown = true;
    animateSwitchTile();
    switchCoinShown = true;
    animateSwitchCoin();
    unk4CC = 0xFFFF;
    brickFrame = (AnimatedTiles::brickFrame - 1) & 3;
    animateBrickBlocks();
    animateCoins(AnimatedTiles::coinFrame);
    void* chars = G2_GetBG2CharPtr();
    copyCells(chars, 0x52, animatedTiles, 0x4C, 2);
    copyCells(chars, 0x72, animatedTiles, 0x4E, 2);
    clearCells(chars, 0x4E, 2);
    clearCells(chars, 0x6E, 2);
    coinPlaces = 0;

    loadPalettes();
    clearScreens();
    setupTileRenderer();
    loadScreens();
    clearScrollRooms();
    for (u16 i = 0; i < Wifi::getCommunicatingConsoleCount(); i++) {
        Vec3 position = Stage::spawnPositions[i];
        enterView(position, i, true);
    }
    return 1;
}

void StageLayout::enterView(Vec3& focus, u8 playerID, bool areaStarts)
{
    CameraRange& range = cameraRanges[playerID];
    switches = 0;
    SND::stopRequestedBGM(SWITCH_BGM);
    Stage::zoomCenter = Stage::ZOOM_AROUND_FOCUS;
    lookLocked = 0;
    unk5A4[playerID] = FX32(1) - 1;
    range.waitingTop = 0;
    range.highestTop = 0;
    lookShifts[playerID] = 0;
    unk76D4[playerID] = 0;
    unk76D6[playerID] = 0;
    Stage::lockedLeft[playerID] = 0;
    Stage::lockedRight[playerID] = 0;
    Stage::lockedBottom[playerID] = 0;
    Stage::scrollLocks[playerID] = 0;
    Stage::scrollLockStartX[playerID] = 0;
    Stage::scrollLockStartY[playerID] = 0;
    challengeLeft[playerID] = 0;
    challengeBottom[playerID] = 0;
    challengeTime[playerID] = Stage::getSecondsLeft();
    if (tileset != TILESET_TOWER_BOSS) {
        if (Stage::challengeMode == CHALLENGE_NO_LEFT_SCROLL) {
            Stage::scrollLocks[playerID] = Stage::SCROLL_LOCK_LEFT;
        } else if (Stage::challengeMode == CHALLENGE_NO_DOWN_SCROLL) {
            Stage::scrollLocks[playerID] = Stage::SCROLL_LOCK_DOWN;
            Stage::scrollLockStartY[playerID] = NO_LOCK_START;
        }
    }
    modelTileKinds[playerID] = 0;
    currentLoops[playerID] = 0;
    loopColumnLeft = 0;
    loopColumnRight = 0;
    ScreenEffect::count = 0;
    lookOffset[playerID] = 0;
    lookSpeed[playerID] = 0;
    Stage::playerLimitLeft[playerID] = 0;
    Stage::playerLimitRight[playerID] = 0;
    unk574[playerID] = 0;
    Stage::cameraOffsetSpecial[playerID] = false;
    slopeLift[playerID] = 0;
    Stage::lookDisabled[playerID] = false;
    lookSoundPlays[playerID] = false;
    for (u16 i = 0; i < CAMERA_SLOPE_COUNT; i++)
        cameraSlopes[i].lift = 0;
    backgroundRasters[playerID] = 0;
    rasterPage = RASTER_OFF;
    startByte.write(0);
    autoScrolls[playerID].speedX = 0;
    autoScrolls[playerID].speedY = 0;
    autoScrolls[playerID].targetSpeedX = 0;
    autoScrolls[playerID].targetSpeedY = 0;
    autoScrolls[playerID].unk28[0] = 0;
    Stage::cameraSpeed[playerID].x = 0;
    Stage::cameraSpeed[playerID].y = 0;
    Stage::cameraSpeed[playerID].z = 0;
    autoScrollStops[playerID] = false;
    autoScrollNodes[playerID] = AUTO_SCROLL_OFF;
    cameraReturns[playerID].distanceX = 0;
    cameraReturns[playerID].distanceY = 0;
    cameraReturns[playerID].stateX = CameraReturn::DONE;
    cameraReturns[playerID].stateY = CameraReturn::DONE;
    if (areaStarts && Stage::levelStarting) {
        lookAhead[playerID] = FX32(32);
        lookAheadPixels[playerID] = 32;
    } else {
        lookAhead[playerID] = 0;
        lookAheadPixels[playerID] = 0;
    }
    Stage::liquidType[playerID] = 0;
    loopRepeats[playerID] = 0;
    loopExits[playerID] = 0;
    turningCameraX = 0;
    turningCameraY = 0;
    goalSet = false;
    cameraGoalX = 0;
    cameraPushX = 0;
    backgroundStreams[playerID] = false;
    backgroundStreamSpeed[playerID] = 0;
    unkA924[playerID] = 0;
    backgroundStream[playerID] = 0;
    unkA934[playerID] = 0;
    cameraStops[playerID].top = 0;
    cameraStops[playerID].bottom = 0;
    cameraStops[playerID].left = 0;
    cameraStops[playerID].right = 0;
    cameraStops[playerID].goalSpeed = 0;
    shake.strength = 0;

    // The ghost house's tiles are there, then they go.
    ghostTilesShown = 0;
    ghostTilesChanging = 7;
    for (u16 i = 0; i < 3; i++) {
        ghostTiles[i].timer = 0x100;
        ghostTiles[i].frame = 3;
    }
    if (tileset == TILESET_GHOST_HOUSE)
        animateGhostHouse();

    if (Entrance::getViewTopBoundary(playerID) != Entrance::NO_BOUNDARY)
        Stage::viewEnds[playerID].top = -(Entrance::getViewTopBoundary(playerID) << 12);
    if (Entrance::getViewBottomBoundary(playerID) != Entrance::NO_BOUNDARY)
        Stage::viewEnds[playerID].bottom = -(Entrance::getViewBottomBoundary(playerID) << 12);
    if (Entrance::getViewLeftBoundary(playerID) != Entrance::NO_BOUNDARY)
        Stage::viewSides[playerID].left = Entrance::getViewLeftBoundary(playerID) << 12;
    if (Entrance::getViewRightBoundary(playerID) != Entrance::NO_BOUNDARY)
        Stage::viewSides[playerID].right = Entrance::getViewRightBoundary(playerID) << 12;
    if (Stage::hasSetting(STAGE_WRAP_AROUND))
        wrapMask = ((Stage::viewSides[playerID].right - Stage::viewSides[playerID].left) >> 12) - 1;
    else
        wrapMask = TO_TILE(0xFFFF);

    for (u16 i = 0; i < 2; i++) {
        AffineLayer& layer = affineLayers[playerID][i];
        layer.unk0 = 0;
        layer.unk2 = 0;
        layer.centerX = 0;
        layer.centerY = 0;
        layer.matrix.m[0][0] = FX32(1);
        layer.matrix.m[0][1] = 0;
        layer.matrix.m[1][0] = 0;
        layer.matrix.m[1][1] = FX32(1);
    }
    Stage::zoomMatrices[playerID].m[0][0] = FX32(1);
    Stage::zoomMatrices[playerID].m[0][1] = 0;
    Stage::zoomMatrices[playerID].m[1][0] = 0;
    Stage::zoomMatrices[playerID].m[1][1] = FX32(1);
    openingLift[playerID] = 0;

    bool isShown = playerID == Net::localAid || areaStarts;
    if (isShown) {
        visiblePlanes = GX_PLANE_ALL & ~GX_PLANE_BG3;
        G2_SetBG0Priority(0);
        G2_SetBG1Priority(3);
        G2_SetBG2Priority(1);
        G2_SetBG3Priority(2);
        Fader::alphaBlendingPlane1 = GX_PLANE_NONE;
        Fader::alphaBlendingPlane2 = GX_PLANE_ALL | GX_PLANE_BACKDROP;
        Fader::alphaBlendingEVA = 11;
        Fader::alphaBlendingEVB = 5;
    }

    u8 viewID = Entrance::spawnEntrance[playerID]->viewID;
    viewIDs[playerID] = viewID;
    u16 scrollHeight = Stage::getCameraInfo(StageView::get(viewID, NULL)->cameraSettingsID)->scrollHeight;
    if (scrollHeight != NO_SCROLL_HEIGHT)
        range.highestTop = -FX32(GX_LCD_HEIGHT) - Stage::viewEnds[playerID].bottom - scrollHeight * FX32(TILE_PIXELS);
    s32 backgroundID = StageView::getBackgroundID(viewID);
    backgrounds[playerID].scrollSpeedX = Stage::getBackground(backgroundID)->scrollSpeedX;
    backgrounds[playerID].scrollSpeedY = Stage::getBackground(backgroundID)->scrollSpeedY;
    s32 foregroundID = StageView::getForegroundID(viewID);
    foregrounds[playerID].scrollSpeedX = Stage::getForeground(foregroundID)->scrollSpeedX;
    Stage::liquidPosition[playerID] = -FX32(HEIGHT);
    Stage::lastLiquidPosition[playerID] = -FX32(HEIGHT);
    u16 screenID = Stage::getForeground(foregroundID)->screenID;
    if (isShown && screenID != NO_ID && isSet(foregroundSetups[(u8)screenID]))
        (this->*foregroundSetups[(u8)screenID])(foregroundID);

    s32 cameraID = StageView::getCameraSettingsID(viewID);
    range.topOffset = Stage::getCameraInfo(cameraID)->topOffset << 12;
    range.bottomOffset = Stage::getCameraInfo(cameraID)->bottomOffset << 12;
    range.topOffsetSpecial = Stage::getCameraInfo(cameraID)->topOffsetSpecial << 12;
    range.bottomOffsetSpecial = Stage::getCameraInfo(cameraID)->bottomOffsetSpecial << 12;
    range.currentTopOffset = range.topOffset;
    range.currentBottomOffset = range.bottomOffset;

    const Stage::ViewSides& sides = Stage::viewSides[playerID];
    const Stage::ViewEnds& ends = Stage::viewEnds[playerID];
    fx32 width = sides.right - sides.left;
    backgroundScrollWidth[playerID]
        = FX_Mul(width, screenScrollSpeeds[backgrounds[playerID].scrollSpeedX & SCREEN_SCROLL_SPEED_MASK]);
    foregroundScrollWidth[playerID]
        = FX_Mul(width, screenScrollSpeeds[foregrounds[playerID].scrollSpeedX & SCREEN_SCROLL_SPEED_MASK]);
    if (playerID == Game::localPlayerID) {
        setupBackground(playerID);
        setupForeground(playerID);
    }
    Game::visiblePlaneMain = visiblePlanes;

    Vec3 speed(0, 0, 0);
    updateAffineMatrices(playerID);
    updateCameraSize(playerID);
    Stage::scrollLimitTop[playerID] = -ends.top;
    scrollLimitBottom[playerID] = -ends.bottom;
    Stage::scrollLimitLeft[playerID] = sides.left;
    Stage::scrollLimitRight[playerID] = sides.right;
    scrollTargetTop[playerID] = -ends.top;
    scrollTargetBottom[playerID] = -ends.bottom;
    scrollTargetLeft[playerID] = sides.left;
    scrollTargetRight[playerID] = sides.right;
    lastFocusX[playerID] = 0;
    updateScrollLimits(focus.x >> 12, -(focus.y >> 12), playerID, true);
    applyEntranceCamera(playerID);
    updateScroll(focus, speed, playerID);
    updateAffineCenters(focus, playerID);
    unk534[playerID] = 0;
    unk53C[playerID] = 0;
    if (playerID == Game::localPlayerID) {
        setupTileset(playerID);
        if (rasterPage != RASTER_OFF) {
            buildRaster(playerID);      // both pages
            buildRaster(playerID);
        }
        updateBackgrounds(playerID);
    }
}

void StageLayout::applyEntranceCamera(s32 playerID)
{
    const StageEntrance* entrance = Entrance::spawnEntrance[playerID];
    if (entrance->cameraX == 0 && entrance->cameraY == 0) {
        Stage::cameraHeld[playerID] = false;
        return;
    }
    Stage::cameraHeld[playerID] = true;
    if (entrance->cameraX != 0) {
        fx32& x = Stage::scrollX[playerID][Stage::BG_TILES];
        x = entrance->cameraX << 12;
#ifdef NSMB_PC
        if (PC_viewSide(playerID) != 0) {
            // With the player far from its middle, the camera is at an end of the room, and a wide view stays at that end.
            s32 fromMiddle = entrance->x - entrance->cameraX - GX_LCD_WIDTH / 2;
            if (fromMiddle > -64)
                x -= PC_viewSide(playerID);
            if (fromMiddle >= 64)
                x -= PC_viewSide(playerID);
            if (!Stage::hasSetting(STAGE_WRAP_AROUND) || wrapMask < GX_LCD_WIDTH)
                x = clampScrollX(affineLayers[playerID][0], x, playerID);
        }
#endif
        if (backgrounds[playerID].scrollSpeedX != SCREEN_STANDS)
            scrollBackgroundX(playerID);
        if (foregrounds[playerID].scrollSpeedX != SCREEN_STANDS)
            scrollForegroundX(playerID);
    }
    entrance = Entrance::spawnEntrance[playerID];
    if (entrance->cameraY != 0) {
        Stage::scrollY[playerID][Stage::BG_TILES] = entrance->cameraY << 12;
        u16 scrollSpeed = backgrounds[playerID].scrollSpeedY;
        if (scrollSpeed != SCREEN_STANDS)
            (this->*backgroundScrollsY[scrollSpeed >> SCREEN_SCROLL_FUNCTION_SHIFT])(playerID);
        scrollSpeed = foregrounds[playerID].scrollSpeedY;
        if (scrollSpeed != SCREEN_STANDS)
            (this->*foregroundScrollsY[scrollSpeed >> SCREEN_SCROLL_FUNCTION_SHIFT])(playerID);
    }
}

Object* StageLayoutObject::construct()
{
    return new StageLayoutObject;
}
