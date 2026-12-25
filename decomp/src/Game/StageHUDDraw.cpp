// ov000
#include "Game/StageHUD.hpp"
#include "Entity/Scene.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/OptionsMenu.hpp"
#include "Game/Stage.hpp"
#include "Game/StageProgress.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"
#include "System/Save.hpp"

#ifdef NSMB_PC
#include "PC/Link.hpp"
#include "PC/View.hpp"
#define HUD_PIECE(piece) PCHud hudPiece(piece)
#define HUD_FLAG() PCHud hudFlag(PC_HUD_FLAG)
#else
#define HUD_PIECE(piece) (void)0
#define HUD_FLAG() (void)0
#endif

#define SFX_STAR_COIN_SHOWN 0x124
#define SFX_THEME_CHANGED 0x18F

#define STRIP_WIDTH 212                 // pixels from the stage's start to its end
#define BATTLE_STRIP_WIDTH 209

#define BIG_STAR_SPEED 0x666            // of the beat's angle
#define BIG_STAR_BEATS 7
#define BIG_STAR_DIP 0x19A              // how much smaller it gets at most: 0.1

#define FLAG_START_Y -82                // pixels
#define FLAG_GRAVITY 14
#define FLAG_GROUND FX32(4)
#define FLAG_BOUNCES 3

#define PLAYER_LOST_BLINK 0x18          // bits of the frame's number: where the player was last, it isn't on the way now
#define PLAYER_DEAD_BLINK 4

#define WINDOW_FRAMES 5                 // of the ghost house: all its windows change together
#define WINDOW_FRAME_LENGTH 6
#define WINDOW_PAIRS 2
#define WINDOW_PAIR_DISTANCE 14         // tiles
#define WINDOW_TWIN_DISTANCE 8
#define SCREEN_TILE_FLIP_X 0x400
#define SCREEN_TILE_WIDTH 32
#define LIGHT_PALETTE 8
#define LIGHT_STEPS 28                  // the first half brighter, the second half darker
#define LIGHT_STEP_LENGTH 4
#define LIGHT_ON_LENGTH 50
#define LIGHT_OFF_LENGTH 120

#define THEME_MOSAIC 15

#define PALETTE_SIZE 32
#define ITEM_PALETTES_1 5               // the lower screen's palettes that change when the screens are swapped
#define ITEM_PALETTES_1_COUNT 1
#define ITEM_PALETTES_2 9
#define ITEM_PALETTES_2_COUNT 5

#define NO_ITEM_SWAPPED_PALETTE 6
#define CHALLENGE_DISABLED_PALETTE 2
#define STAR_COIN_BRIGHT_PALETTE 10
#define STAR_COIN_BRIGHT_FRAMES 11      // of the first beat
#define ITEM_GONE_Y -GX_LCD_HEIGHT


enum LayoutObject {                     // of UI_O_1P_game_in_d
    OBJECT_WORLD,                       // the letter, its number and that of the stage
    OBJECT_WORLD_NUMBER,
    OBJECT_STAGE_NUMBER,
    OBJECT_WIDE_WORLD,                  // the same for a picture that is wider
    OBJECT_WIDE_WORLD_NUMBER,
    OBJECT_WIDE_STAGE_NUMBER,
    OBJECT_LIVES,
    OBJECT_HEAD,
    OBJECT_FLAG,
    OBJECT_SCORE = 10,
    OBJECT_STAR_COINS,
    OBJECT_TOUCH = 16,
    OBJECT_CHALLENGE
};

enum BattleLayoutObject {               // of UI_O_2P_game_in_d
    BATTLE_OBJECT_HEADS,
    BATTLE_OBJECT_STAR = 2,
    BATTLE_OBJECT_TOUCH = 10,
    BATTLE_OBJECT_BUTTON
};

u8 StageHUD::theme;
u8 StageHUD::newStarCoins;
s32 StageHUD::flagArrives;

const u16 StageHUD::windowTiles[4] = {
    LIGHT_PALETTE << 12 | 0xE0, LIGHT_PALETTE << 12 | 0xE1,
    LIGHT_PALETTE << 12 | 0x100, LIGHT_PALETTE << 12 | 0x101
};
const s32 StageHUD::flagBounceSpeeds[FLAG_BOUNCES] = { 0, 131, 66 };
const u32 StageHUD::themeFiles[5] = { 0x755, 0x757, 0x756, 0x758, 0x759 };
const u8 StageHUD::lightColors[LIGHT_STEPS] = {
    0, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28,
    30, 28, 26, 24, 22, 20, 18, 16, 14, 12, 10, 8, 6, 4
};

GXOamAttr* StageHUD::framePictures[2] = { StagePictures::frame, BattlePictures::frame };
GXOamAttr* StageHUD::livesPictures[2] = { StagePictures::marioLives, StagePictures::luigiLives };
s32 StageHUD::frameObjects[2] = { 14, 3 };
GXOamAttr* StageHUD::battleHeadPictures[2] = { BattlePictures::marioHead, BattlePictures::luigiHead };
GXOamAttr* StageHUD::headPictures[2] = { StagePictures::marioHead, StagePictures::luigiHead };
GXOamAttr* StageHUD::itemPictures[12] = {
    StagePictures::noItem, StagePictures::superMushroom, StagePictures::fireFlower,
    StagePictures::blueShell, StagePictures::miniMushroom, StagePictures::megaMushroom,
    BattlePictures::noItem, BattlePictures::superMushroom, BattlePictures::fireFlower,
    BattlePictures::blueShell, BattlePictures::miniMushroom, BattlePictures::megaMushroom
};
s32 StageHUD::itemObjects[12] = { 15, 15, 15, 15, 15, 15, 9, 4, 5, 6, 8, 7 };
GXOamAttr* StageHUD::nodePictures[24] = {
    StagePictures::unknownNode, StagePictures::one, StagePictures::two, StagePictures::three,
    StagePictures::four, StagePictures::five, StagePictures::six, StagePictures::seven,
    StagePictures::eight, StagePictures::letterA, StagePictures::letterB, StagePictures::letterC,
    StagePictures::ghostHouse, StagePictures::tower, StagePictures::fortress, StagePictures::pipe,
    StagePictures::warpCannon, StagePictures::unknownNode, StagePictures::unknownNode, StagePictures::unknownNode,
    StagePictures::unknownNode, StagePictures::tower2, StagePictures::castle, StagePictures::unknownNode
};

static inline s32 toStrip(fx32 progress, s32 width)
{
    return progress * width / FX32(1);
}

void StageHUD::updateBigStar()
{
    if (!Game::isVS())
        return;
    u8 shown = ProgressBarObject::hasStar;
    if (shown) {
        if (!bigStar.shown) {
            resetBigStar();
        } else if (bigStar.beats != 0) {
            u16 oldAngle = bigStar.angle;
            bigStar.angle += BIG_STAR_SPEED;
            if (oldAngle > 0x8000 && bigStar.angle < 0x8000) {
                bigStar.beats--;
                if (bigStar.beats == 0) {
                    bigStar.scale.x = FX32(1);
                    bigStar.scale.y = FX32(1);
                    bigStar.angle = 0;
                }
            }
            if (bigStar.beats != 0) {
                fx32 strength = bigStar.angle < 0x8000 ? FX32(1) : BIG_STAR_DIP;
                fx32 scale = FX_Mul(strength, FX_Sin(bigStar.angle)) + FX32(1);
                bigStar.scale.x = scale;
                bigStar.scale.y = scale;
            }
        }
    } else if (bigStar.shown) {
        resetBigStar();
    }
    bigStar.shown = shown;
}

void StageHUD::resetBigStar()
{
    bigStar.scale.x = FX32(1);
    bigStar.scale.y = FX32(1);
    bigStar.angle = 0;
    bigStar.shown = false;
    bigStar.beats = BIG_STAR_BEATS;
}

bool StageHUD::updateFlagFall()
{
    fx32 distance = flagTime * flagBounceSpeeds[flagBounces] - flagTime * flagTime * FLAG_GRAVITY;
    fx32 y = FX32(flagPixelY) - distance * (flagBounces == 0 ? 1 : 5);
    flagPixelY = y >> 12;
    if (flagBounces >= FLAG_BOUNCES)
        return true;
    if (y > FLAG_GROUND && y > flagY) {
        flagTime = 0;
        flagBounces++;
    }
    flagY = y;
    flagTime++;
    return false;
}

void StageHUD::updateGhostHouse()
{
    u16* screen = (u16*)G2S_GetBG1ScrPtr() + 8 * SCREEN_TILE_WIDTH + 4;
    if (Game::currentWorldNode != NODE_GHOST_HOUSE)
        return;

    windowTimer--;
    if (windowTimer == 0) {
        windowFrame++;
        if (windowFrame == WINDOW_FRAMES)
            windowFrame = 0;
        windowTimer = WINDOW_FRAME_LENGTH;
        u16 topLeft = windowTiles[0];
        u16 topRight = windowTiles[1];
        u16 bottomLeft = windowTiles[2];
        u16 bottomRight = windowTiles[3];
        for (s32 i = 0; i < WINDOW_PAIRS; i++) {
            u16* top = screen + i * WINDOW_PAIR_DISTANCE;
            top[0] = topLeft + windowFrame * 2;
            top[1] = topRight + windowFrame * 2;
            top[SCREEN_TILE_WIDTH] = bottomLeft + windowFrame * 2;
            top[SCREEN_TILE_WIDTH + 1] = bottomRight + windowFrame * 2;
            top += WINDOW_TWIN_DISTANCE;
            top[0] = (topRight | SCREEN_TILE_FLIP_X) + windowFrame * 2;
            top[1] = (topLeft | SCREEN_TILE_FLIP_X) + windowFrame * 2;
            top[SCREEN_TILE_WIDTH] = (bottomRight | SCREEN_TILE_FLIP_X) + windowFrame * 2;
            top[SCREEN_TILE_WIDTH + 1] = (bottomLeft | SCREEN_TILE_FLIP_X) + windowFrame * 2;
        }
    }

    lightTimer--;
    if (lightTimer != 0)
        return;
    lightStep++;
    if (lightStep == LIGHT_STEPS / 2) {
        lightTimer = LIGHT_ON_LENGTH;
    } else if (lightStep == LIGHT_STEPS) {
        lightTimer = LIGHT_OFF_LENGTH;
        lightStep = 0;
    } else {
        lightTimer = LIGHT_STEP_LENGTH;
    }
    u16* palette = (u16*)(GXS_PLTT + LIGHT_PALETTE * PALETTE_SIZE);
    MI_CpuCopy8((u8*)palette + lightColors[lightStep], palette + 1, sizeof(u16));
}

void StageHUD::loadItemPalettes()
{
    if (Game::isVS())
        return;
    const u8* palettes = (const u8*)BottomScreen::swappedPalettes;          // the file begins with the first one
    if (GX_GetDispSelect() != 0)
        palettes = (const u8*)BottomScreen::palettes + ITEM_PALETTES_1 * PALETTE_SIZE;
    MIi_CpuCopyFast(palettes, (void*)(GXS_OBJ_PLTT + ITEM_PALETTES_1 * PALETTE_SIZE), ITEM_PALETTES_1_COUNT * PALETTE_SIZE);
    MIi_CpuCopyFast(palettes + (ITEM_PALETTES_2 - ITEM_PALETTES_1) * PALETTE_SIZE,
                    (void*)(GXS_OBJ_PLTT + ITEM_PALETTES_2 * PALETTE_SIZE), ITEM_PALETTES_2_COUNT * PALETTE_SIZE);
}

bool StageHUD::canUseItem(s32 playerID)
{
    if (Scene::currentSceneID == SCENE_STAGE && (Entrance::transitionFlags[playerID] & TRANSITION_SUB_SCREEN) != 0)
        return false;
    return GX_GetDispSelect() != 0 && (Game::isVS() || Stage::busyFlags == 0) && !(Stage::endFlags & Stage::END_PLAYER_0) &&
        !(Game::mapFlags & Game::MAP_TOAD_HOUSE) && !Stage::inventoryLocked &&
        Game::getPlayerInventoryPowerup(playerID) != 0;
}

void StageHUD::loadTheme()
{
    FS::loadFileLZ77(themeFiles[theme], G2S_GetBG3ScrPtr());
}

void StageHUD::sharpenTheme()
{
    themeTimer--;
    if (themeTimer != 0)
        return;
    themeMosaic--;
    if (themeMosaic != 0) {
        themeTimer = 1;
    } else {
        themeStep = THEME_STAYS;
        G2S_BG3Mosaic(false);
    }
    G2S_SetBGMosaicSize(themeMosaic, themeMosaic);
}

void StageHUD::changeTheme()
{
    themeTimer--;
    if (themeTimer != 0)
        return;
    loadTheme();
    themeStep = THEME_SHARPENS;
    themeTimer = 1;
    SND::playSFX(SFX_THEME_CHANGED, NULL);
}

void StageHUD::blurTheme()
{
    themeTimer--;
    if (themeTimer != 0)
        return;
    themeMosaic++;
    if (themeMosaic == THEME_MOSAIC) {
        themeStep = THEME_CHANGES;
        themeTimer = 1;
    } else {
        themeTimer = 1;
    }
    G2S_SetBGMosaicSize(themeMosaic, themeMosaic);
}

void StageHUD::updateTheme()
{
    static Function functions[] = {
        &StageHUD::blurTheme,
        &StageHUD::changeTheme,
        &StageHUD::sharpenTheme
    };
    if (theme & THEME_CHANGED) {
        theme &= ~THEME_CHANGED;
        Save::mainSave.bottomScreenTheme = theme;
        themeStep = THEME_BLURS;
        themeTimer = 1;
        themeMosaic = 0;
        G2S_SetBGMosaicSize(0, 0);
        G2S_BG3Mosaic(true);
    }
    if (themeStep != THEME_STAYS)
        (this->*functions[themeStep - 1])();
}

s32 StageHUD::getFlagX()
{
    return UI::bnclSub->getObject(OBJECT_FLAG)->x.position + toStrip(Game::progressBarPosition, STRIP_WIDTH);
}

void StageHUD::renderButton(s32 playerID)
{
    HUD_PIECE(PC_HUD_CONTINUE);
    UI::drawSub(BATTLE_OBJECT_BUTTON, BattlePictures::button, buttonPalette[playerID], buttonOffset[playerID].x >> 12,
                buttonOffset[playerID].y >> 12);
}

void StageHUD::renderBigStar(s32 x, s32 y)
{
    if (!ProgressBarObject::hasStar)
        return;
    UI::drawSub(BATTLE_OBJECT_STAR, BattlePictures::star, OAM::FLAGS_NONE, 0, 0, &bigStar.scale, 0, NULL, OAM::SETTINGS_NONE,
                x + toStrip(ProgressBarObject::starProgress, BATTLE_STRIP_WIDTH), y);
}

void StageHUD::renderPlayer(s32 playerID, s32 x, s32 y)
{
    if (Game::getPlayer(playerID) == NULL)
        return;
    fx32 progress = ProgressBarObject::playerProgress[playerID];
    if (progress < 0)
        return;
    s32 stripX = toStrip(progress, BATTLE_STRIP_WIDTH);
    s32 lift = Game::getPlayerCharacter(playerID) == MARIO ? 3 : -3;
    u8 character = Game::getPlayerCharacter(playerID);
    UI::drawSub(BATTLE_OBJECT_HEADS + character, battleHeadPictures[Game::getPlayerCharacter(playerID)], 0, x + stripX,
                y + lift);
}

static inline bool isPlayerShown(s32 playerID)
{
    return Stage::paused || !Game::getPlayerDead(playerID) || !(Game::sceneTimer & PLAYER_DEAD_BLINK);
}

void StageHUD::renderBattleProgress(s32 x, s32 y)
{
    HUD_PIECE(PC_HUD_PROGRESS);
#ifdef NSMB_PC
    PCMatchHud& hud = PC_matchHud;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++)
        hud.players[Game::getPlayerCharacter(i)] = Game::getPlayer(i) != NULL && isPlayerShown(i) ? ProgressBarObject::playerProgress[i] : -1;
    hud.bigStars[0] = ProgressBarObject::hasStar ? ProgressBarObject::starProgress : -1;
    for (s32 i = 0; i < ProgressBarObject::LOST_STAR_COUNT; i++)
        hud.bigStars[1 + i] = i < ProgressBarObject::lostStarCount ? ProgressBarObject::lostStarProgress[i] : -1;
    hud.bigStarSize = bigStar.scale.x;
    hud.away = PC_clamp(FX_Div(-slide[Game::localPlayerID].y, FX32(256)), 0, FX32(1));
#endif
    if (Game::localPlayerID == 0) {
        for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
            if (isPlayerShown(i))
                renderPlayer(i, x, y);
        }
    } else {
        for (s32 i = Game::PLAYER_MAX - 1; i >= 0; i--) {
            if (isPlayerShown(i))
                renderPlayer(i, x, y);
        }
    }
    for (s32 i = 0; i < ProgressBarObject::lostStarCount; i++)
        UI::drawSub(BATTLE_OBJECT_STAR, BattlePictures::star, 0, x + toStrip(ProgressBarObject::lostStarProgress[i], BATTLE_STRIP_WIDTH), y);
    renderBigStar(x, y);
}

void StageHUD::renderBattle(s32 playerID)
{
    renderItem(playerID);
    renderBattleProgress(slide[playerID].x >> 12, -(slide[playerID].y >> 12));
}

void StageHUD::renderItem(s32 playerID)
{
    HUD_PIECE(PC_HUD_ITEM);
    s32 x = (slide[playerID].x >> 12) - OptionsMenu::hudX;
    s32 y = -(slide[playerID].y >> 12);
#ifndef NSMB_PC          // (a button of the player's uses it)
    if (canUseItem(playerID) && touchHintTimer[playerID] != 0 && itemStates[playerID] < ITEM_GOES_DOWN) {
        if (!Game::isVS())
            UI::drawSub(OBJECT_TOUCH, StagePictures::touch, 0, x, y);
        else
            UI::drawSub(BATTLE_OBJECT_TOUCH, BattlePictures::touch, 0, x, y);
    }
#endif

    u8 palette = 0;
    s32 item;
    if (!Game::isVS()) {
        item = Game::getPlayerInventoryPowerup(playerID);
        if (item == 0 && GX_GetDispSelect() == 0)
            palette = NO_ITEM_SWAPPED_PALETTE;
    } else {
        item = Game::getPlayerInventoryPowerup(playerID) + 6;
    }
#ifdef NSMB_PC
    if (Game::isVS() && item == 6 && PC_value(PC_HUD_PIECES))       // (the words that there is none)
        return;
#endif
    if (itemShown[playerID] && itemOffsetY[playerID] > ITEM_GONE_Y)
        UI::drawSub(itemObjects[item], itemPictures[item], OAM::FLAGS_NONE, palette, 0, &itemScales[playerID],
                    itemAngles[playerID], NULL, OAM::SETTINGS_NONE, x, y + itemOffsetY[playerID]);

    s32 mode = Game::isVS() ? 1 : 0;
#ifdef NSMB_PC
    if (!PC_value(PC_HUD_PIECES))       // (the program draws the circle)
#endif
    UI::drawSub(frameObjects[mode], framePictures[mode], 0, x, y);
    if (Stage::challengeMode != CHALLENGE_NONE)
        UI::drawSub(OBJECT_CHALLENGE, StagePictures::challenge,
                    Stage::challengeMode & CHALLENGE_DISABLED ? CHALLENGE_DISABLED_PALETTE : 0, x, y);
}

void StageHUD::renderStarCoins()
{
    if (Game::mapFlags & Game::MAP_TOAD_HOUSE)
        return;
    HUD_PIECE(PC_HUD_STAR_COINS);
#ifdef NSMB_PC
    u32 shown = 0;
#endif
    for (s32 i = 0; i < STAR_COIN_COUNT; i++) {
        if (hasStarCoin(i) && starCoinFrames[i] != STAR_COIN_ABSENT) {
            u8 palette = 0;
            if (starCoinFrames[i] > 0 && starCoinFrames[i] < STAR_COIN_BRIGHT_FRAMES && starCoinBeats[i] == 0)
                palette = STAR_COIN_BRIGHT_PALETTE;
            UI::drawSub(OBJECT_STAR_COINS + i, StagePictures::starCoin, OAM::FLAGS_NONE, palette, 0, &starCoinScale[i], 0,
                        NULL, OAM::SETTINGS_NONE, -OptionsMenu::hudX, 0);
#ifdef NSMB_PC
            shown |= (0x100 | (palette != 0 ? 0x200 : 0) | PC_clamp(starCoinScale[i].x >> 5, 0, 0xFF)) << 10 * i;
#endif
        }
    }
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_HUD_STAR_COINS] = shown;
#endif
    for (s32 i = 0; i < STAR_COIN_COUNT; i++) {
        if (newStarCoins & 1 << i) {
            starCoinFrames[i] = 1;
            newStarCoins &= ~(1 << i);
            SND::playSFX(SFX_STAR_COIN_SHOWN, NULL);
        }
    }
}

void StageHUD::renderScore()
{
    HUD_PIECE(PC_HUD_SCORE);
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_HUD_SCORE] = Game::getPlayerScore(Game::localPlayerID);
#endif
    UI::drawSub(OBJECT_SCORE, StagePictures::score, 0, -OptionsMenu::hudX, 0);
}

void StageHUD::renderLives()
{
    HUD_PIECE(PC_HUD_LIVES);
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_HUD_LIVES] = Game::getPlayerLives(Game::localPlayerID) | (Game::luigiMode ? 0x10000 : 0);
#endif
    UI::drawSub(OBJECT_LIVES, livesPictures[Game::luigiMode], 0, -OptionsMenu::hudX, 0);
}

void StageHUD::renderProgress()
{
    HUD_PIECE(PC_HUD_PROGRESS);
    u32 blink = ~0;
    s32 x;
    if (ProgressBarObject::playerProgress[0] >= 0) {
        x = toStrip(ProgressBarObject::playerProgress[0], STRIP_WIDTH);
    } else {
        blink = PLAYER_LOST_BLINK;
        x = toStrip(lastProgress[0], STRIP_WIDTH);
    }
    if (Game::getPlayerDead(0))
        blink = PLAYER_DEAD_BLINK;
    if (x > STRIP_WIDTH)
        x = STRIP_WIDTH;
#ifdef NSMB_PC
    fx32 progress = ProgressBarObject::playerProgress[0] >= 0 ? ProgressBarObject::playerProgress[0] : lastProgress[0];
    u32 shown = PC_clamp(progress, 0, FX32(1));
    if (blink & Game::sceneTimer)
        shown |= 0x10000;
    if (Game::currentWorldNode == NODE_TOWER || Game::currentWorldNode == NODE_FORTRESS ||
        Game::currentWorldNode == NODE_TOWER2 || Game::currentWorldNode == NODE_CASTLE)
        shown |= 0x20000;
    PC_shared.values[PC_OUT_HUD_PROGRESS] = shown;
#endif
    if (blink & Game::sceneTimer)
        UI::drawSub(OBJECT_HEAD, headPictures[Game::luigiMode], 0, x - OptionsMenu::hudX, 6);

    if (!Game::getStageCheckpoint())
        return;
    HUD_FLAG();
#ifdef NSMB_PC
    PC_shared.values[PC_OUT_HUD_FLAG] = PC_clamp(Game::progressBarPosition, 0, FX32(1)) |
        (flagState == FLAG_FALLS ? PC_clamp((FLAG_GROUND >> 12) - flagPixelY, 0, 0xFF) << 16 : 0);
#endif
    x = toStrip(Game::progressBarPosition, STRIP_WIDTH);
    switch (flagState) {
    case FLAG_ABSENT:
        if (flagArrives) {
            flagState = FLAG_FALLS;
            flagY = FX32(FLAG_START_Y);
            flagPixelY = FLAG_START_Y;
            flagTime = 0;
            flagBounces = 0;
        }
        break;
    case FLAG_FALLS:
        UI::drawSub(OBJECT_FLAG, StagePictures::checkpointFlag, 0, x - OptionsMenu::hudX, flagPixelY);
        if (updateFlagFall()) {
            flagState = FLAG_STANDS;
            flagArrives = false;
        }
        break;
    case FLAG_STANDS:
        UI::drawSub(OBJECT_FLAG, StagePictures::checkpointFlag, 0, x - OptionsMenu::hudX, FLAG_GROUND >> 12);
        break;
    }
}

void StageHUD::renderStageNumber()
{
    if (Game::currentWorldNode == NODE_TOWER2) {
        UI::drawSub(OBJECT_WIDE_WORLD_NUMBER, nodePictures[Save::mainSave.currentWorld + 1], 0, -OptionsMenu::hudX, 0);
        UI::drawSub(OBJECT_WIDE_STAGE_NUMBER, nodePictures[Game::currentWorldNode], 0, -OptionsMenu::hudX, 0);
        UI::drawSub(OBJECT_WIDE_WORLD, StagePictures::world, 0, -OptionsMenu::hudX, 0);
        return;
    }
    UI::drawSub(OBJECT_WORLD_NUMBER, nodePictures[Save::mainSave.currentWorld + 1], 0, -OptionsMenu::hudX, 0);
    UI::drawSub(OBJECT_STAGE_NUMBER, nodePictures[Game::currentWorldNode], 0, -OptionsMenu::hudX, 0);
    UI::drawSub(OBJECT_WORLD, StagePictures::world, 0, -OptionsMenu::hudX, 0);
}

void StageHUD::renderSinglePlayer(s32 playerID)
{
    if (OptionsMenu::step >= OptionsMenu::LOADING && OptionsMenu::step <= OptionsMenu::RESTORING)
        return;
    renderItem(playerID);
#ifdef NSMB_PC
    if (!PC_value(PC_HUD_PIECES))       // (it isn't among the program's pieces)
#endif
    renderStageNumber();
    if (Game::currentWorldNode != NODE_GHOST_HOUSE && Game::currentWorldNode != NODE_WARP_CANNON &&
        !(Game::mapFlags & Game::MAP_TOAD_HOUSE))
        renderProgress();
    renderLives();
    renderScore();
    renderStarCoins();
}
