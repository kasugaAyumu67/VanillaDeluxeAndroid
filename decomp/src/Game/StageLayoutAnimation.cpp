// ov000
#include "Game/AnimatedTiles.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

#define NO_FILE 0x7A5
#define NO_THEME 0xFFFF

#define THEME_ANIMATION_SIZE 0x3400

#define EVENT_OF_GHOST_TILES 13         // and the next two
#define EVENT_OF_CONVEYORS 62

#define FOREGROUND_VOLCANO 15
#define FOREGROUND_VOLCANO_RESTING 56   // never erupts

#define CONVEYOR_FRAMES 8

#define PALETTE_SIZE 16                 // colors that change, in bytes

class VolcanoEruption {
public:
    static VolcanoEruption* erupt(const Vec3& position, u8 viewID);     // ov054
};

const u32 StageLayout::themeAnimationFileIDs[TILESET_COUNT] = {
    0x7A5, 0xC30E00D9, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xD4, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xDD, 0xDF, 0x7A5, 0x7A5, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0xDB, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5,
    0x7A5, 0x7A5, 0xD7, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xD7,
    0x7A5, 0xD1, 0x7A5, 0x7A5, 0x7A5, 0xD1, 0x7A5, 0xD6, 0x7A5, 0xD8,
    0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xD0, 0xDD, 0x7A5, 0xDA, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0xD5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5
};

StageLayout::ThemeAnimation StageLayout::foregroundAnimations[TILESET_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateGrasslandForeground, 0, 0, 0, 0, 0, 0,
    &StageLayout::animateVolcanoForeground, &StageLayout::animateVolcanoForeground, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateBowserCastleForeground, 0, 0, 0,
    &StageLayout::animateBowserCastleForeground, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateVolcanoForeground, 0, 0,
    0, 0, 0, 0, &StageLayout::animateDesertBossForeground, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

StageLayout::ThemeAnimation StageLayout::backgroundAnimations[TILESET_COUNT] = {
    0, &StageLayout::animateCastleBackground, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    &StageLayout::animateCliffBackground, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateTowerBackground,
    0, 0, 0, 0, 0, 0, &StageLayout::animateTowerBackground, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateTowerBossBackground,
    0, &StageLayout::animateCastleBossBackground, 0, 0, 0, 0, 0, &StageLayout::animateBowserBossBackground, 0, 0,
    &StageLayout::animateCastleBackground, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

StageLayout::ThemeAnimation StageLayout::tilesetAnimations[TILESET_COUNT] = {
    0, &StageLayout::animateCastle, &StageLayout::animateQuicksand, 0, 0, 0, &StageLayout::animateQuicksand, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateQuicksand, 0, 0, &StageLayout::animateGhostHouse, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, &StageLayout::animateConveyors, 0, 0, 0, 0, 0, 0, 0, &StageLayout::animateQuicksand, 0, 0, 0, 0,
    &StageLayout::animateQuicksand, &StageLayout::animateQuicksand, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0
};

// ---------------------------------------------------------------- palettes

StageLayout::PaletteAnimation StageLayout::tilesetPaletteAnimations[3] = {
    &StageLayout::animateLavaPalettes, &StageLayout::animateSnowPalettes, &StageLayout::animateSnowPalettes
};

static const u16 glitterFrames[6] = { 0, 1, 2, 3, 2, 1 };

// Four palettes glitter one by one, after random times.
void StageLayout::animateSnowPalettes()
{
    for (u8 i = 0; i < 4; i++) {
        u16 timer;
        if (glitter[i].timer != 0) {
            timer = glitter[i].timer - 1;
        } else {
            timer = 4;
            u16 frame = ++glitter[i].frame;
            if (frame >= 6) {
                frame = 0;
                timer = Net::getRandom() >> 8 & 0x7F;
            }
            glitter[i].frame = frame;
            const u16* colors = tilesetPalettes + ((glitterFrames[frame] + i * 4) << 4);
            DC_FlushRange(colors, PALETTE_SIZE);
            GX_BeginLoadBGExtPltt();
            GX_LoadBGExtPltt(colors, 0x4600 + i * 0x20, PALETTE_SIZE);
            GX_EndLoadBGExtPltt();
        }
        glitter[i].timer = timer;
    }
}

void StageLayout::animateLavaPalettes()
{
    if (backgroundGlow.advance(16, 8)) {
        DC_FlushRange(backgroundPalettes + (backgroundGlow.frame << 4), PALETTE_SIZE);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(backgroundPalettes + (backgroundGlow.frame << 4), 0x74A0, PALETTE_SIZE);
        GX_EndLoadBGExtPltt();
    }
    if (foregroundGlow.advance(8, 8)) {
        DC_FlushRange(foregroundPalettes + (foregroundGlow.frame << 4), PALETTE_SIZE);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(foregroundPalettes + (foregroundGlow.frame << 4), 0x70A0, PALETTE_SIZE);
        GX_EndLoadBGExtPltt();
    }
}

// ---------------------------------------------------------------- the area's own pictures

void StageLayout::animateTiles()
{
    u32 playerID = Game::localPlayerID;
    if (Stage::paused)
        return;

    animateSwitchedCoins();
    animateBrickBlocks();
    animateQuestionBlocks();
    animateCommonTile();

    u16 theme = backgrounds[playerID].screenID;
    if (theme != NO_THEME && isSet(backgroundAnimations[theme]))
        (this->*backgroundAnimations[theme])();
    if (isSet(tilesetAnimations[tileset]))
        (this->*tilesetAnimations[tileset])();
    theme = foregrounds[playerID].screenID;
    if (theme != NO_THEME && isSet(foregroundAnimations[theme]))
        (this->*foregroundAnimations[theme])();

    animateSwitchTile();
    animateSwitchCoin();
    if (coinFrame != AnimatedTiles::coinFrame) {
        coinFrame = AnimatedTiles::coinFrame;
        animateCoins(coinFrame);
    }
}

static const u16 grasslandFrames[4] = { 0, 6, 0x20, 0x26 };         // the first cell of each

void StageLayout::animateGrasslandForeground()
{
    if (!screenAnimation.advance(7, 4))
        return;
    u16 first = grasslandFrames[screenAnimation.frame];
    void* chars = G2_GetBG3CharPtr();
    copyCells(chars, 0x200, themeAnimationTiles, first, 6);
    copyCells(chars, 0x220, themeAnimationTiles, first + 0x10, 6);
}

// Only while the switch is on a coin turns there.
void StageLayout::animateSwitchCoin()
{
    void* chars = G2_GetBG2CharPtr();
    if (switches & SWITCH_2) {
        if (!switchCoinShown) {
            coinPlaces |= COIN_FOR_SWITCH_2;
            switchCoinShown = true;
        }
    } else if (switchCoinShown) {
        coinPlaces ^= COIN_FOR_SWITCH_2;
        copyCells(chars, 0x52, animatedTiles, 0x4C, 2);
        copyCells(chars, 0x72, animatedTiles, 0x4E, 2);
        switchCoinShown = false;
    }
}

void StageLayout::animateSwitchTile()
{
    void* chars = G2_GetBG2CharPtr();
    if (switches & SWITCH_2 || switches & SWITCH_4) {
        if (!switchTileShown) {
            copyCells(chars, 0x54, animatedTiles, 0x50, 2);
            copyCells(chars, 0x74, animatedTiles, 0x52, 2);
            switchTileShown = true;
        }
    } else if (switchTileShown) {
        copyCells(chars, 0x54, animatedTiles, 0x48, 2);
        copyCells(chars, 0x74, animatedTiles, 0x4A, 2);
        switchTileShown = false;
    }
}

// Of each VolcanoPhase; the fourth one is never used.
static const u16 eruptingDurations[2] = { 20, 48 };
static const u16 rumblingDurations[2] = { 10, 10 };
static const u16 restingDurations[2] = { 10, 10 };
static const u16 restingFrames[2] = { 0, 1 };
static const u16 rumblingFrames[2] = { 2, 3 };
static const u16 eruptingFrames[2] = { 4, 5 };
static const u16* const volcanoDurations[4] = { restingDurations, rumblingDurations, eruptingDurations, restingDurations };
static const u16* const volcanoFrames[4] = { restingFrames, rumblingFrames, eruptingFrames, restingFrames };
static const u16 volcanoPhaseLengths[4] = { 22, 16, 2, 0 };

#define VOLCANO_FRAME_ERUPTS 5

void StageLayout::animateVolcanoForeground()
{
    u32 playerID = Game::localPlayerID;
    volcanoTimer++;
    u16 step = volcanoStep;
    const u16* durations = step & VOLCANO_STAYS ? volcanoDurations[VOLCANO_RESTS] : volcanoDurations[step >> 8 & 3];
    if (volcanoTimer < durations[step & 1])
        return;
    volcanoTimer = 0;
    step++;
    if (!(step & VOLCANO_STAYS) && (u8)step >= volcanoPhaseLengths[step >> 8 & 3]) {
        step = (step & 0xFF00) + 0x100;
        if (step >= VOLCANO_PHASE_COUNT << 8)
            step = VOLCANO_RESTS << 8;
    }
    volcanoStep = step;

    const u16* frames = step & VOLCANO_STAYS ? volcanoFrames[VOLCANO_RESTS] : volcanoFrames[step >> 8 & 3];
    u16 frame = frames[step & 1];
    if (!(Stage::endFlags & Stage::END_ANY_PLAYER) && foregrounds[playerID].screenID != FOREGROUND_VOLCANO_RESTING
        && frame == VOLCANO_FRAME_ERUPTS) {
        // The picture has two volcanoes, a screen apart.
        Vec3 crater;
        crater.x = Stage::scrollX[playerID][Stage::BG_FOREGROUND] & 0xFF000;
        crater.y = Stage::scrollY[playerID][Stage::BG_FOREGROUND] & 0x1FF000;
        if (foregrounds[playerID].screenID == FOREGROUND_VOLCANO) {
            crater.x = FX32(42) - crater.x;
            crater.y = FX32(336) - crater.y;
        } else {
            crater.x = FX32(56) - crater.x;
            crater.y = FX32(328) - crater.y;
        }
        crater.x += Stage::scrollX[playerID][Stage::BG_TILES];
        crater.y = -(crater.y + Stage::scrollY[playerID][Stage::BG_TILES]);
        crater.z = 0;
        VolcanoEruption::erupt(crater, viewIDs[playerID]);
        crater.x += FX32(256);
        VolcanoEruption::erupt(crater, viewIDs[playerID]);
        if (Stage::cameraZoom[playerID] == FX32(1) && shake.strength == 0)
            startShake();
    }

    u16 screenID = foregrounds[playerID].screenID;
    void* chars = G2_GetBG3CharPtr();
    u32 cell = screenID == FOREGROUND_VOLCANO || screenID == FOREGROUND_VOLCANO_RESTING ? 0x230 : 0x1E7;
    copyCells(chars, cell, themeAnimationTiles, frame * 16, 16);
}

void StageLayout::animateCliffBackground()
{
    cliffAnimation.timer++;
    if (cliffAnimation.timer < 15)
        return;
    cliffAnimation.timer = 0;
    u16 first = cliffAnimation.frame * 6;
    copyCells(G2_GetBG1CharPtr(), 0x24E, themeAnimationTiles, first + 0x60, 6);
    cliffAnimation.frame++;
    if (cliffAnimation.frame >= 4)
        cliffAnimation.frame = 0;
}

static const u8 ghostTileBits[4] = { 1, 2, 4, 0 };
static const u16 ghostTileDurations[4] = { 16, 4, 4, 16 };
static const u16 ghostTilePlaces[3] = { 0x9680, 0x8680, 0x7680 };
static const u16 ghostForegroundFrames[8] = { 0x30, 0x34, 0x38, 0x3C, 0x70, 0x74, 0x78, 0x7C };

#define GHOST_TILE_LAST_FRAME 3

// Three events make tiles appear and vanish.
void StageLayout::animateGhostHouse()
{
    u8 shown = ghostTilesShown;
    u8 changing = ghostTilesChanging;
    u8 switched = (Stage::events >> EVENT_OF_GHOST_TILES & 7) ^ shown;
    u8* chars = (u8*)G2_GetBG2CharPtr();
    for (u16 i = 0; i < 3; i++) {
        u8 bit = ghostTileBits[i];
        if (changing & bit) {
            TileAnimation& animation = ghostTiles[i];
            animation.timer++;
            u16 frame = animation.frame;
            if (animation.timer < ghostTileDurations[frame])
                continue;
            animation.timer = 0;
            if (shown & bit) {
                frame--;
                if ((s16)frame <= 0) {
                    frame = 0;
                    changing &= ~bit;
                }
            } else {
                frame++;
                if (frame >= GHOST_TILE_LAST_FRAME) {
                    frame = GHOST_TILE_LAST_FRAME;
                    changing &= ~bit;
                }
            }
            animation.frame = frame;
            copyCells(chars + ghostTilePlaces[i], 0, themeAnimationTiles, frame * 3, 3);
            copyCells(chars + ghostTilePlaces[i], 0x20, themeAnimationTiles, frame * 3 + 12, 3);
        } else if (switched & bit) {
            if (shown & bit)
                shown &= ~bit;
            else
                shown |= bit;
            changing |= bit;
            ghostTiles[i].timer = 0;
        }
    }
    ghostTilesShown = shown;
    ghostTilesChanging = changing;

    if (!ghostForeground.advance(6, 8))
        return;
    u16 first = ghostForegroundFrames[ghostForeground.frame];
    void* foreground = G2_GetBG3CharPtr();
    copyCells(foreground, 0x100, themeAnimationTiles, first, 4);
    copyCells(foreground, 0x104, themeAnimationTiles, first + 0x10, 4);
    copyCells(foreground, 0x108, themeAnimationTiles, first + 0x20, 4);
    copyCells(foreground, 0x10C, themeAnimationTiles, first + 0x30, 4);
}

static const u16 twoRowFrames[8] = { 0x28, 0x2C, 0x30, 0x34, 0xA0, 0xA4, 0xA8, 0xAC };

void StageLayout::animateDesertBossForeground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = twoRowFrames[screenAnimation.frame];
    void* chars = G2_GetBG3CharPtr();
    copyCells(chars, 0x220, themeAnimationTiles, first, 4);
    copyCells(chars, 0x224, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x228, themeAnimationTiles, first + 0x20, 4);
}

void StageLayout::animateQuicksand()
{
    quicksand.advance(8, 4);
}

static const u16 towerBossFrames[8] = { 0, 4, 8, 0xC, 0x60, 0x64, 0x68, 0x6C };

void StageLayout::animateTowerBossBackground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = towerBossFrames[screenAnimation.frame];
    void* chars = G2_GetBG1CharPtr();
    copyCells(chars, 0x354, themeAnimationTiles, first, 4);
    copyCells(chars, 0x374, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x358, themeAnimationTiles, first + 0x20, 4);
    copyCells(chars, 0x378, themeAnimationTiles, first + 0x30, 4);
    copyCells(chars, 0x35C, themeAnimationTiles, first + 0x40, 4);
    copyCells(chars, 0x37C, themeAnimationTiles, first + 0x50, 4);
}

void StageLayout::animateTowerBackground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = twoRowFrames[screenAnimation.frame];
    void* chars = G2_GetBG1CharPtr();
    copyCells(chars, 0x220, themeAnimationTiles, first, 4);
    copyCells(chars, 0x224, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x228, themeAnimationTiles, first + 0x20, 4);
}

static const u16 bowserFrames[8] = { 0, 4, 8, 0xC, 0x50, 0x54, 0x58, 0x5C };

void StageLayout::animateBowserCastleForeground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = bowserFrames[screenAnimation.frame];
    void* chars = G2_GetBG3CharPtr();
    copyCells(chars, 0x200, themeAnimationTiles, first, 4);
    copyCells(chars, 0x220, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x204, themeAnimationTiles, first + 0x20, 4);
    copyCells(chars, 0x224, themeAnimationTiles, first + 0x30, 4);
    copyCells(chars, 0x208, themeAnimationTiles, first + 0x40, 4);
}

void StageLayout::animateBowserBossBackground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = bowserFrames[screenAnimation.frame];
    void* chars = G2_GetBG1CharPtr();
    copyCells(chars, 0x240, themeAnimationTiles, first, 4);
    copyCells(chars, 0x260, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x280, themeAnimationTiles, first + 0x20, 4);
    copyCells(chars, 0x2A0, themeAnimationTiles, first + 0x30, 4);
    copyCells(chars, 0x2C0, themeAnimationTiles, first + 0x40, 4);
}

void StageLayout::animateCastle()
{
    void* chars = G2_GetBG2CharPtr();
    if (castleAnimation.advance(7, 6)) {
        u32 first = castleAnimation.frame * 2;
        copyCells(chars, 0x188, themeAnimationTiles, first, 2);
        copyCells(chars, 0x1A8, themeAnimationTiles, first + 12, 2);
    }
    animateConveyors();
}

void StageLayout::animateCastleBackground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = twoRowFrames[screenAnimation.frame];
    void* chars = G2_GetBG1CharPtr();
    copyCells(chars, 0x10E, themeAnimationTiles, first, 4);
    copyCells(chars, 0x12E, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x14E, themeAnimationTiles, first + 0x20, 4);
}

static const u16 castleBossFrames[8] = { 0, 4, 8, 0xC, 0x40, 0x44, 0x48, 0x4C };

void StageLayout::animateCastleBossBackground()
{
    if (!screenAnimation.advance(5, 8))
        return;
    u16 first = castleBossFrames[screenAnimation.frame];
    void* chars = G2_GetBG1CharPtr();
    copyCells(chars, 0x200, themeAnimationTiles, first, 4);
    copyCells(chars, 0x220, themeAnimationTiles, first + 0x10, 4);
    copyCells(chars, 0x204, themeAnimationTiles, first + 0x20, 4);
    copyCells(chars, 0x224, themeAnimationTiles, first + 0x30, 4);
}

// The belt's upper and lower side, and the two wheels, of which the second one turns the other way.
static inline void drawConveyor(void* chars, u16 frame, u32 belt, u32 wheels)
{
    const u8* from = StageLayout::themeAnimationTiles;
    StageLayout::copyCells(chars, 0x115 + belt, from, frame + 0x18, 1);
    StageLayout::copyCells(chars, 0x116 + belt, from, frame + 0x18, 1);
    StageLayout::copyCells(chars, 0x1EC + belt, from, frame + 0x18, 1);
    StageLayout::copyCells(chars, 0x1ED + belt, from, frame + 0x18, 1);
    StageLayout::copyCells(chars, 0x135 + belt, from, frame + 0x20, 1);
    StageLayout::copyCells(chars, 0x136 + belt, from, frame + 0x20, 1);
    StageLayout::copyCells(chars, 0x1CC + belt, from, frame + 0x20, 1);
    StageLayout::copyCells(chars, 0x1CD + belt, from, frame + 0x20, 1);

    u16 first = frame * 2;
    StageLayout::copyCells(chars, 0x244 + wheels, from, first + 0x60, 2);
    StageLayout::copyCells(chars, 0x264 + wheels, from, first + 0x70, 2);
    StageLayout::copyCells(chars, 0x246 + wheels, from, first + 0x80, 2);
    StageLayout::copyCells(chars, 0x266 + wheels, from, first + 0x90, 2);
    first = (CONVEYOR_FRAMES - 1) * 2 - first & 0xF;
    StageLayout::copyCells(chars, 0x248 + wheels, from, first + 0x60, 2);
    StageLayout::copyCells(chars, 0x268 + wheels, from, first + 0x70, 2);
    StageLayout::copyCells(chars, 0x24A + wheels, from, first + 0x80, 2);
    StageLayout::copyCells(chars, 0x26A + wheels, from, first + 0x90, 2);
}

static inline u16 turnConveyor(u16 frame)
{
    if (StageLayout::conveyorsReversed) {
        frame--;
        if (frame & 0x8000)
            frame = CONVEYOR_FRAMES - 1;
    } else {
        frame++;
        if (frame >= CONVEYOR_FRAMES)
            frame = 0;
    }
    return frame;
}

void StageLayout::animateConveyors()
{
    void* chars = G2_GetBG2CharPtr();
    fx32 position = slowConveyor.position + conveyorSpeed;
    if (position >= FX32(2)) {
        position &= 0xFFF;
        slowConveyor.frame = turnConveyor(slowConveyor.frame);
        drawConveyor(chars, slowConveyor.frame, 0, 0);
    }
    slowConveyor.position = position;
    position = fastConveyor.position + conveyorSpeed;
    if (position >= FX32(1)) {
        position &= 0xFFF;
        fastConveyor.frame = turnConveyor(fastConveyor.frame);
        drawConveyor(chars, fastConveyor.frame, 2, 8);
    }
    fastConveyor.position = position;

    fx32 speed = conveyorSpeed;
    switch (conveyorSwitch) {
    case CONVEYORS_RUN:
        if (Stage::events >> EVENT_OF_CONVEYORS & 1)
            conveyorSwitch = CONVEYORS_STOP;
        break;
    case CONVEYORS_STOP:
        speed -= FX32(1);
        if (speed <= 0) {
            conveyorSwitch = CONVEYORS_TURN;
            speed = 0;
        }
        break;
    case CONVEYORS_TURN:
        conveyorSwitch = CONVEYORS_START;
        conveyorsReversed = !conveyorsReversed;
        unk528 = 0;
        break;
    case CONVEYORS_START:
        speed += FX32(1);
        if (speed >= FX32(1)) {
            conveyorSwitch = CONVEYORS_TURNED;
            speed = FX32(1);
        }
        break;
    case CONVEYORS_TURNED:
        break;
    }
    conveyorSpeed = speed;
}

// ---------------------------------------------------------------- common tiles

static const u16 commonFrames[10] = { 0, 2, 4, 6, 8, 10, 8, 6, 4, 2 };

void StageLayout::animateCommonTile()
{
    if (!commonAnimation.advance(7, 10))
        return;
    u16 first = commonFrames[commonAnimation.frame];
    void* chars = G2_GetBG2CharPtr();
    copyCells(chars, 0x26, animatedTiles, first + 0x30, 2);
    copyCells(chars, 0x28, animatedTiles, first + 0x3C, 2);
}

void StageLayout::animateQuestionBlocks()
{
    u8 frame = AnimatedTiles::questionBlockFrame;
    if (frame == questionBlockFrame)
        return;
    questionBlockFrame = frame;
    void* chars = G2_GetBG2CharPtr();
    copyCells(chars, 2, animatedTiles, frame * 2 + 0x20, 2);
    copyCells(chars, 4, animatedTiles, frame * 2 + 0x28, 2);
}

void StageLayout::animateBrickBlocks()
{
    u8 frame = AnimatedTiles::brickFrame;
    void* chars = G2_GetBG2CharPtr();
    if (switches & SWITCH_COINS) {
        if (!(coinPlaces & COIN_FOR_BRICKS))
            coinPlaces |= COIN_FOR_BRICKS;
        return;
    }
    if (coinPlaces & COIN_FOR_BRICKS) {
        coinPlaces ^= COIN_FOR_BRICKS;
        brickFrame = 0xFFFF;
    }
    if (frame == brickFrame)
        return;
    brickFrame = frame;
    copyCells(chars, 6, animatedTiles, frame * 2 + 0x10, 2);
    copyCells(chars, 0x22, animatedTiles, frame * 2 + 0x10, 2);
    copyCells(chars, 8, animatedTiles, frame * 2 + 0x18, 2);
    copyCells(chars, 0x24, animatedTiles, frame * 2 + 0x18, 2);
}

// While the switch is on, coins look like bricks.
void StageLayout::animateSwitchedCoins()
{
    void* chars = G2_GetBG2CharPtr();
    if (switches & SWITCH_COINS) {
        if (coinPlaces & (COIN_FOR_COINS | NO_COIN_FOR_HIDDEN))
            coinPlaces ^= COIN_FOR_COINS | NO_COIN_FOR_HIDDEN;
        copyCells(chars, 0xE, animatedTiles, 0x10, 2);
        copyCells(chars, 0x10, animatedTiles, 0x18, 2);
        copyCells(chars, 0x8E, animatedTiles, 0x10, 2);
        copyCells(chars, 0x90, animatedTiles, 0x18, 2);
        copyCells(chars, 0x92, animatedTiles, 0x10, 2);
        copyCells(chars, 0x94, animatedTiles, 0x18, 2);
        copyCells(chars, 0x96, animatedTiles, 0x10, 2);
        copyCells(chars, 0x98, animatedTiles, 0x18, 2);
        u8 frame = AnimatedTiles::brickFrame;
        if (frame != brickFrame) {
            brickFrame = frame;
            copyCells(chars, 0x22, animatedTiles, frame * 2 + 0x10, 2);
            copyCells(chars, 0x24, animatedTiles, frame * 2 + 0x18, 2);
        }
        return;
    }
    if (!(coinPlaces & NO_COIN_FOR_HIDDEN)) {
        clearCells(chars, 0x4E, 2);
        clearCells(chars, 0x6E, 2);
    }
    if (!(coinPlaces & (COIN_FOR_COINS | NO_COIN_FOR_HIDDEN)))
        coinFrame = AnimatedTiles::coinFrame + 1;           // so that they are drawn
    coinPlaces |= COIN_FOR_COINS | NO_COIN_FOR_HIDDEN;
}

void StageLayout::animateCoins(u8 frame)
{
    void* chars = G2_GetBG2CharPtr();
    if (coinPlaces & COIN_FOR_COINS) {
        copyCells(chars, 0xE, animatedTiles, frame * 2, 2);
        copyCells(chars, 0x10, animatedTiles, frame * 2 + 8, 2);
    }
    if (coinPlaces & COIN_FOR_BRICKS) {
        copyCells(chars, 6, animatedTiles, frame * 2, 2);
        copyCells(chars, 8, animatedTiles, frame * 2 + 8, 2);
    }
    if (!(coinPlaces & NO_COIN_FOR_HIDDEN)) {
        copyCells(chars, 0x4E, animatedTiles, frame * 2, 2);
        copyCells(chars, 0x6E, animatedTiles, frame * 2 + 8, 2);
    }
    if (coinPlaces & COIN_FOR_SWITCH_2) {
        copyCells(chars, 0x52, animatedTiles, frame * 2, 2);
        copyCells(chars, 0x72, animatedTiles, frame * 2 + 8, 2);
    }
}

void StageLayout::loadThemeAnimation(u16 theme)
{
    if (themeAnimationTiles != NULL || themeAnimationFileIDs[theme] == NO_FILE)
        return;
    themeAnimationTiles = new u8[THEME_ANIMATION_SIZE];
    FS::loadFileLZ77(themeAnimationFileIDs[theme], themeAnimationTiles);
}
