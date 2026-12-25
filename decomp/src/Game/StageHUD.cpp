// ov000
#include "Game/StageHUD.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Scene.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageProgress.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SubScroll.hpp"
#include "Graphics/UI.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Nitro/Cp.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"
#include "VS/VSMenuScene.hpp"

#define SFX_ACCEPT 0xE9
#define SFX_ITEM_REFUSED 0xEE
#define SFX_ITEM_STORED 0x17D
#define SFX_ITEM_DROPPED 0x17E

#define SCENE_VS_RESULTS 10             // after the last game of a match

#define OBJECT_ITEM 0x1F
#define DROPPED_ITEM(item) (ITEM_IN_FRONT | 0x80 | (item))     // for the player that is added

#define CHANCES_TOTAL 16
#define REWARD_COUNT 6
#define REWARD_STAR 4
#define REWARD_MEGA_MUSHROOM 5
#define VS_LEVEL_FORT 4                 // the one from ARCHIVE_FORT: no mega mushrooms
#define REWARD_HEIGHT FX32(2)           // above the screen
#define ITEM_HEIGHT FX32(32)

#define STAR_COIN_BEAT_FRAMES 20
#define STAR_COIN_BEATS 4

#define ITEM_REST_FRAMES 90             // and some more
#define ITEM_REST_FRAMES_MORE 41
#define ITEM_WOBBLE_FRAMES 2            // these and one more
#define ITEM_PRESS_FRAMES 5
#define ITEM_FLY_FRAMES 21
#define ITEM_APPEAR_FRAMES 15
#define ITEM_SPIN 0x600
#define ITEM_SPIN_MAX 16
#define ITEM_FLY_SPEED 16               // pixels
#define TOUCH_HINT_FRAMES 60

#define SCORE_DIGITS 8
#define LIVES_DIGITS 2

#define BUTTON_PRESS_FRAMES 3
#define BUTTON_LUIGI_PALETTE 0xFB       // added to the picture's
#define BUTTON_MARIO_PRESSED_PALETTE 3
#define BUTTON_START_X FX32(256)
#define SLIDE_DELAY 180                 // frames after a game
#define SLIDE_DISTANCE FX32(256)
#define NEXT_GAME_DELAY 30
#define MATCH_OVER_FRAMES 300

enum TouchBox { BOX_ITEM, BOX_BUTTON };

enum {
    FILE_STRIP_SCREEN_TOWER = 0x74F,    // with a castle at its end
    FILE_STRIP_SCREEN = 0x750,
    FILE_STRIP_SCREEN_GHOST_HOUSE = 0x751,
    FILE_TILES = 0x752,
    FILE_PALETTES = 0x753,
    FILE_SCREEN = 0x754,

    FILE_BATTLE_BNBL = 0xC00B,          // of the archive for Mario vs. Luigi
    FILE_BATTLE_BNCL = 0xC00C,
    FILE_BATTLE_PICTURE_TILES = 0xC00D,
    FILE_BATTLE_STRIP_SCREEN = 0xC016,
    FILE_BATTLE_TILES = 0xC017,
    FILE_BATTLE_PALETTES = 0xC018,
    FILE_BATTLE_SCREEN = 0xC019,
    FILE_BATTLE_THEME = 0xC01A,
    FILE_BATTLE_PICTURE_PALETTES = 0xC01B
};

u16 StageHUD::itemAngles[2];
s32 StageHUD::itemOffsetY[2];
s32 StageHUD::itemStates[2];
s32 StageHUD::itemTimers[2];
fx32 StageHUD::lastProgress[2];

Vec2 StageHUD::itemScales[2];
Vec2 StageHUD::restingItemScales[4] = {
    Vec2(FX32(1), FX32(1)),
    Vec2(FX32(1.05), 0xEFE),
    Vec2(FX32(1.1), FX32(0.9)),
    Vec2(FX32(1.05), 0xEFE)
};

const u16 StageHUD::itemObjectIDs[5] = { OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM };
const u16 StageHUD::rewardObjectIDs[REWARD_COUNT] = {
    OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM, OBJECT_ITEM
};
const u32 StageHUD::itemSpawnSettings[5] = {
    DROPPED_ITEM(ITEM_MULTI_COIN_MUSHROOM),
    DROPPED_ITEM(ITEM_FLOWER),
    DROPPED_ITEM(ITEM_BLUE_SHELL),
    DROPPED_ITEM(ITEM_MINI_MUSHROOM),
    DROPPED_ITEM(ITEM_MEGA_MUSHROOM)
};
const u32 StageHUD::rewardSettings[REWARD_COUNT] = {
    DROPPED_ITEM(ITEM_MINI_MUSHROOM),
    DROPPED_ITEM(ITEM_MULTI_COIN_MUSHROOM),
    DROPPED_ITEM(ITEM_FLOWER),
    DROPPED_ITEM(ITEM_BLUE_SHELL),
    DROPPED_ITEM(ITEM_STAR),
    DROPPED_ITEM(ITEM_MEGA_MUSHROOM)
};
const StageHUD::RewardChances StageHUD::evenChances = { 2, 9, 12, 13, 16, 16 };
const StageHUD::RewardChances StageHUD::aheadChances3[2] = { { 3, 10, 14, 15, 16, 16 }, { 8, 14, 15, 16, 16, 16 } };
const StageHUD::RewardChances StageHUD::behindChances3[2] = { { 1, 3, 8, 10, 13, 16 }, { 0, 0, 2, 4, 8, 16 } };
const StageHUD::RewardChances StageHUD::aheadChances5[3] = {
    { 3, 10, 14, 15, 16, 16 }, { 3, 8, 12, 14, 16, 16 }, { 8, 14, 15, 16, 16, 16 }
};
const StageHUD::RewardChances StageHUD::aheadChances10[3] = {
    { 3, 10, 14, 15, 16, 16 }, { 3, 8, 12, 14, 16, 16 }, { 8, 14, 15, 16, 16, 16 }
};
const StageHUD::RewardChances StageHUD::behindChances5[3] = {
    { 2, 6, 11, 13, 16, 16 }, { 1, 3, 6, 9, 13, 16 }, { 0, 0, 2, 4, 8, 16 }
};
const StageHUD::RewardChances StageHUD::behindChances10[3] = {
    { 2, 6, 11, 13, 16, 16 }, { 1, 3, 6, 9, 13, 16 }, { 0, 0, 2, 4, 8, 16 }
};
const fx32 StageHUD::starCoinBeat[STAR_COIN_BEAT_FRAMES] = {
    FX32(1.05), 0x1198, 0x1264, 0x1330, 0x13FC, 0x14C8, 0x1594, 0x1660, 0x172C, 0x17F8,
    0x17F8, 0x172C, 0x1660, 0x1594, 0x14C8, 0x13FC, 0x1330, 0x1264, 0x1198, FX32(1.05)
};

u32 StageHUD::powersOfTen[7] = { 10000000, 1000000, 100000, 10000, 1000, 100, 10 };

static inline bool isLocalPlayer(s32 playerID) { return playerID == (s32)Game::localPlayerID; }

static inline void setScale(Vec2& scale, fx32 factor)
{
    scale.x = factor;
    scale.y = factor;
}

static inline void copyScale(Vec2& scale, const Vec2& from)
{
    fx32 y = from.y;
    scale.x = from.x;
    scale.y = y;
}

// Which of the chances apply, by how many stars the players are apart.
static inline s32 getChancesOf3(s32 difference) { return difference < 2 ? 0 : 1; }
static inline s32 getChancesOf5(s32 difference) { return difference < 2 ? 0 : difference == 2 ? 1 : 2; }
static inline s32 getChancesOf10(s32 difference) { return difference < 3 ? 0 : difference <= 4 ? 1 : 2; }

void StageHUD::giveCoinReward(s32 playerID)
{
    Vec3 playerPosition = Game::getPlayer(playerID)->position;
    Vec3 position(0, 0, 0);
    position.x = playerPosition.x & Game::wrapX;
    position.y = -REWARD_HEIGHT - Stage::cameraY[playerID];

    s32 otherID = playerID ^ 1;
    s32 difference = Game::getPlayerBattleStars(playerID) - Game::getPlayerBattleStars(otherID);
    if (difference < 0)
        difference = -difference;
    const s32* chances;
    if (Game::getPlayerBattleStars(playerID) == Game::getPlayerBattleStars(otherID)) {
        chances = evenChances;
    } else if (Game::getPlayerBattleStars(playerID) > Game::getPlayerBattleStars(otherID)) {
        switch (VSMenuScene::getStarsNeeded()) {
        case 3:
            chances = aheadChances3[getChancesOf3(difference)];
            break;
        case 5:
            chances = aheadChances5[getChancesOf5(difference)];
            break;
        case 10:
            chances = aheadChances10[getChancesOf10(difference)];
            break;
        }
    } else {
        switch (VSMenuScene::getStarsNeeded()) {
        case 3:
            chances = behindChances3[getChancesOf3(difference)];
            break;
        case 5:
            chances = behindChances5[getChancesOf5(difference)];
            break;
        case 10:
            chances = behindChances10[getChancesOf10(difference)];
            break;
        }
    }

    s32 number = Net::getRandomBelow(CHANCES_TOTAL);
    s32 reward;
    for (reward = 0; reward < REWARD_COUNT; reward++) {
        if (number < chances[reward])
            break;
    }
    if (reward == REWARD_MEGA_MUSHROOM && (Game::megaMushroomExists || VSMenuScene::getCourse() == VS_LEVEL_FORT))
        reward = REWARD_STAR;
    u32 settings = rewardSettings[reward] | (playerID & 1) << ITEM_PLAYER_SHIFT;
    Actor::spawnActor(rewardObjectIDs[reward], settings, &position, NULL, NULL, NULL);
    SND::playSFX(SFX_ITEM_DROPPED, NULL);
}

void StageHUD::updateNumbers(s32 playerID)
{
    u32 number = Game::getPlayerLives(playerID);
    livesDigits[playerID] = toDigits(number);
    livesDigitCount[playerID] = countDigits(number);
    number = Game::getPlayerScore(playerID);
    scoreDigits[playerID] = toDigits(number);
    scoreDigitCount[playerID] = countDigits(number);

    for (s32 i = 0; i < STAR_COIN_COUNT; i++) {
        if (!hasStarCoin(i) || starCoinFrames[i] == STAR_COIN_ABSENT || starCoinFrames[i] == STAR_COIN_RESTS)
            continue;
        setScale(starCoinScale[i], starCoinBeat[starCoinFrames[i]]);
        starCoinFrames[i]++;
        if (starCoinFrames[i] == STAR_COIN_BEAT_FRAMES) {
            starCoinBeats[i]++;
            if (starCoinBeats[i] == STAR_COIN_BEATS) {
                starCoinBeats[i] = 0;
                starCoinFrames[i] = STAR_COIN_RESTS;
                setScale(starCoinScale[i], FX32(1));
            } else {
                starCoinFrames[i] = 1;
            }
        }
    }
}

void StageHUD::settleItem(s32 playerID)
{
    itemTimers[playerID] = ITEM_PRESS_FRAMES;
    itemStates[playerID] = ITEM_SETTLES;
}

void StageHUD::spawnItem(s32 playerID)
{
    Vec3 position(0, 0, 0);
    position.x = itemX[playerID] & Game::wrapX;
    position.y = itemY[playerID];
    Actor::spawnActor(itemObjectID[playerID], itemSettings[playerID], &position, NULL, NULL, NULL);
    Game::setPlayerInventoryPowerup(playerID, 0);
    copyScale(itemScales[playerID], restingItemScales[0]);
    restItem(playerID);
}

void StageHUD::letItemFly(s32 playerID)
{
    itemTimers[playerID] = ITEM_FLY_FRAMES;
    itemSpin[playerID] = -1;
    itemStates[playerID] = ITEM_FLIES;
}

void StageHUD::readyItem(s32 playerID)
{
    itemTimers[playerID] = 0;
    itemStates[playerID] = ITEM_TURNS_READY;
}

void StageHUD::releaseItem(s32 playerID)
{
    itemTimers[playerID] = ITEM_PRESS_FRAMES;
    itemStates[playerID] = ITEM_COMES_UP;
}

void StageHUD::restItem(s32 playerID)
{
    itemStates[playerID] = ITEM_RESTS;
    itemTimers[playerID] = Net::getRandomBelow(ITEM_REST_FRAMES_MORE) + ITEM_REST_FRAMES;
    itemAngles[playerID] = 0;
    itemOffsetY[playerID] = 0;
    itemSpin[playerID] = 0;
}

void StageHUD::showTouchHint(s32 playerID)
{
    if (isLocalPlayer(playerID))
        touchHintTimer[playerID] = TOUCH_HINT_FRAMES;
    advanceItem(playerID);
}

void StageHUD::advanceItem(s32 playerID)
{
    itemTimers[playerID] = ITEM_WOBBLE_FRAMES;
    itemStates[playerID]++;
}

void StageHUD::scaleSettlingItem(s32 playerID)
{
    setScale(itemScales[playerID], FX32(1) + itemTimers[playerID] * FX32(0.04));
}

void StageHUD::scaleAppearingItem(s32 playerID)
{
    setScale(itemScales[playerID], FX32(1.2) - itemTimers[playerID] * FX32(0.075));
}

void StageHUD::moveFlyingItem(s32 playerID)
{
    s32 spin = itemSpin[playerID];
    if (spin < 0)
        spin = -spin;
    itemAngles[playerID] -= spin * ITEM_SPIN;
    if (itemSpin[playerID] > -ITEM_SPIN_MAX)
        itemSpin[playerID]--;
    itemOffsetY[playerID] -= ITEM_FLY_SPEED;
}

void StageHUD::scaleReadyItem(s32 playerID)
{
    setScale(itemScales[playerID], FX32(1));
}

void StageHUD::scaleReleasedItem(s32 playerID)
{
    setScale(itemScales[playerID], FX32(1) - itemTimers[playerID] * 0xA4);
}

void StageHUD::scalePressedItem(s32 playerID)
{
    setScale(itemScales[playerID], FX32(0.8) + itemTimers[playerID] * 0xA4);
}

void StageHUD::scaleRestingItem(s32 playerID)
{
    if (!canUseItem(playerID)) {
        copyScale(itemScales[playerID], restingItemScales[0]);
        return;
    }
    const Vec2& scale = restingItemScales[itemStates[playerID]];
    itemScales[playerID].x = scale.x;
    itemScales[playerID].y = scale.y;
}

void StageHUD::updateItem(s32 playerID)
{
    static PlayerFunction functions[ITEM_STATE_COUNT] = {
        &StageHUD::scaleRestingItem,
        &StageHUD::scaleRestingItem,
        &StageHUD::scaleRestingItem,
        &StageHUD::scaleRestingItem,
        &StageHUD::scalePressedItem,
        &StageHUD::scaleReleasedItem,
        &StageHUD::scaleReadyItem,
        &StageHUD::moveFlyingItem,
        &StageHUD::scaleAppearingItem,
        &StageHUD::scaleSettlingItem
    };
    static PlayerFunction endFunctions[ITEM_STATE_COUNT] = {
        &StageHUD::advanceItem,
        &StageHUD::showTouchHint,
        &StageHUD::advanceItem,
        &StageHUD::restItem,
        &StageHUD::releaseItem,
        &StageHUD::readyItem,
        &StageHUD::letItemFly,
        &StageHUD::spawnItem,
        &StageHUD::settleItem,
        &StageHUD::restItem
    };
    (this->*functions[itemStates[playerID]])(playerID);
    if (Game::getPlayerInventoryPowerup(playerID) == 0)
        return;
    if (itemTimers[playerID] == 0)
        (this->*endFunctions[itemStates[playerID]])(playerID);
    else
        itemTimers[playerID]--;
    if (touchHintTimer[playerID] != 0)
        touchHintTimer[playerID]--;
}

u8 StageHUD::countDigits(u32 number)
{
    u8 count = 1;
    for (s32 i = 6; i >= 0; i--) {
        if (number < powersOfTen[i])
            break;
        count++;
    }
    return count;
}

u32 StageHUD::toDigits(u32 number)
{
    u32 digits = 0;
    for (s32 i = 0; i < 7; i++) {
        if (number >= powersOfTen[i]) {
            CP_SetDiv32_32(number, powersOfTen[i]);
            CP_WaitDiv();
            digits |= CP_GetDivResult32() << (7 - i) * 4;
            number = CP_GetDivRemainder32();
        }
    }
    return digits | number;
}

void StageHUD::renderMatchOver(s32 playerID)
{
    renderBattle(playerID);
}

void StageHUD::renderNextGame(s32 playerID)
{
    renderBattle(playerID);
    renderButton(playerID);
}

void StageHUD::renderButtonUp(s32 playerID)
{
    renderBattle(playerID);
    renderButton(playerID);
}

void StageHUD::renderButtonDown(s32 playerID)
{
    renderBattle(playerID);
    renderButton(playerID);
}

void StageHUD::renderButtonWaiting(s32 playerID)
{
    renderBattle(playerID);
    renderButton(playerID);
}

void StageHUD::renderButtonComing(s32 playerID)
{
    renderBattle(playerID);
    renderButton(playerID);
}

void StageHUD::renderSlidingAway(s32 playerID)
{
    s32 x = slide[playerID].x >> 12;
    s32 y = slide[playerID].y >> 12;
    renderBattle(playerID);
    SubScroll::set(0, x, y);
    SubScroll::set(1, x, y);
    SubScroll::set(2, x, y);
}

void StageHUD::renderPlaying(s32 playerID)
{
    if (!Game::isVS())
        renderSinglePlayer(playerID);
    else
        renderBattle(playerID);
}

void StageHUD::render(s32 playerID)
{
    static PlayerFunction functions[STATE_COUNT] = {
        &StageHUD::renderPlaying,
        &StageHUD::renderSlidingAway,
        &StageHUD::renderButtonComing,
        &StageHUD::renderButtonWaiting,
        &StageHUD::renderButtonDown,
        &StageHUD::renderButtonUp,
        &StageHUD::renderNextGame,
        &StageHUD::renderMatchOver
    };
    if (isLocalPlayer(playerID))
        (this->*functions[state[playerID]])(playerID);
}

void StageHUD::giveItem(s32 playerID, u8 powerup)
{
    Game::setPlayerInventoryPowerup(playerID, powerup);
    itemTimers[playerID] = ITEM_APPEAR_FRAMES;
    setScale(itemScales[playerID], FX32(1.2) - itemTimers[playerID] * FX32(0.075));
    itemAngles[playerID] = 0;
    itemStates[playerID] = ITEM_APPEARS;
    itemOffsetY[playerID] = 0;
    if (isLocalPlayer(playerID))
        SND::playSFX(SFX_ITEM_STORED, NULL);
}

void StageHUD::updateMatchOver(s32 playerID)
{
    if (!isLocalPlayer(playerID))
        return;
    if (timer[playerID] > 0)
        timer[playerID]--;
    if (timer[playerID] == 0)
        Stage::switchScene(SCENE_VS_RESULTS, 0);
}

void StageHUD::updateNextGame(s32 playerID)
{
    if (timer[playerID] > 0)
        timer[playerID]--;
    if (timer[playerID] == 0)
        Stage::switchScene(SCENE_VS_MENU, 0);
}

void StageHUD::updateButtonUp(s32 playerID)
{
    setScale(buttonOffset[playerID], FX32(timer[playerID]));
    timer[playerID]--;
    if (timer[playerID] == 0) {
        state[playerID] = NEXT_GAME;
        timer[playerID] = NEXT_GAME_DELAY;
    }
}

void StageHUD::updateButtonDown(s32 playerID)
{
    setScale(buttonOffset[playerID], FX32(BUTTON_PRESS_FRAMES - timer[playerID]));
    timer[playerID]--;
    if (timer[playerID] == 0) {
        state[playerID] = BUTTON_COMES_UP;
        timer[playerID] = BUTTON_PRESS_FRAMES;
    }
}

void StageHUD::updateButtonWaiting(s32 playerID)
{
    if (!isLocalPlayer(playerID))
        return;
    bool pressed = false;
    if (Touch::isPlayerPressed(0)) {
        if (UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]) == BOX_BUTTON)
            pressed = true;
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        pressed = true;
    }
    if (!pressed)
        return;
    state[playerID] = BUTTON_GOES_DOWN;
    timer[playerID] = BUTTON_PRESS_FRAMES;
    if (playerID == 0)
        buttonPalette[playerID] = BUTTON_MARIO_PRESSED_PALETTE;
    SND::playSFX(SFX_ACCEPT, NULL);
}

void StageHUD::updateButtonComing(s32 playerID)
{
    if (Math::lerpFx32(buttonOffset[playerID].x, 0, FX32(0.25), FX32(40), FX32(5)) == 0)
        state[playerID] = BUTTON_WAITS;
}

void StageHUD::updateSlidingAway(s32 playerID)
{
    if (!Game::fader.isFading(playerID) && !Game::fader.isFading(playerID ^ 1)) {
        if (timer[playerID] > 0)
            timer[playerID]--;
        if (timer[playerID] == 0 &&
            Math::lerpFx32(slide[playerID].y, -SLIDE_DISTANCE, FX32(0.125), FX32(20), FX32(3)) == 0)
            state[playerID] = BUTTON_COMES;
    }
    updateBigStar();
}

void StageHUD::updatePlaying(s32 playerID)
{
    if (!Game::isVS()) {
        OAM::updateCounter(StagePictures::score, StagePictures::digits, Game::getPlayerScore(playerID), SCORE_DIGITS,
                           OAM::UPDATE_SHADOW);
        OAM::updateCounter(livesPictures[Game::luigiMode], StagePictures::digits, Game::getPlayerLives(playerID),
                           LIVES_DIGITS, OAM::CounterFlags(OAM::UPDATE_SHADOW | OAM::NO_LEADING_ZEROS));
    } else {
        s32 otherID = playerID ^ 1;
        u8 wins = VSMenuScene::wins[playerID];
        u8 otherWins = VSMenuScene::wins[otherID];
        if (wins != shownWins[playerID] || otherWins != shownWins[otherID]) {
            s32 winsNeeded = VSMenuScene::getWinsNeeded();
            if (wins == winsNeeded || otherWins == winsNeeded) {
                state[playerID] = MATCH_OVER;
                timer[playerID] = MATCH_OVER_FRAMES;
            } else {
                state[playerID] = SLIDES_AWAY;
                timer[playerID] = SLIDE_DELAY;
                if (itemStates[playerID] != ITEM_RESTS)
                    itemShown[playerID] = false;
            }
            return;
        }
    }

    if (ProgressBarObject::playerProgress[playerID] >= 0)
        lastProgress[playerID] = ProgressBarObject::playerProgress[playerID];
    updateBigStar();
    updateItem(playerID);
    updateNumbers(playerID);
    if (playerID == 0)
        updateTheme();
    loadItemPalettes();
    updateGhostHouse();

    if (!Touch::isPlayerPressed(playerID))
        return;
    if (UI::bnbl->getBox(Touch::playerX[playerID], Touch::playerY[playerID]) != BOX_ITEM)
        return;
    Player* player = Game::getPlayer(playerID);
    if (!canUseItem(playerID) || !player->isControllable()) {
        if (Touch::isPlayerPressed(playerID) && GX_GetDispSelect() == 1 && !(Stage::endFlags & Stage::END_PLAYER_0) &&
            (!Game::isVS() || playerID == Net::localAid))
            SND::playSFX(SFX_ITEM_REFUSED, NULL);
        return;
    }
    if (itemStates[playerID] >= ITEM_GOES_DOWN)
        return;
    s32 item = Game::getPlayerInventoryPowerup(playerID) - 1;
    if (player == NULL)
        return;
    Vec3 position = player->position;
    itemObjectID[playerID] = itemObjectIDs[item];
    itemSettings[playerID] = itemSpawnSettings[item] | (playerID & 1) << ITEM_PLAYER_SHIFT;
    itemX[playerID] = position.x;
    itemY[playerID] = -ITEM_HEIGHT - Stage::cameraY[playerID];
    itemStates[playerID] = ITEM_GOES_DOWN;
    itemTimers[playerID] = ITEM_PRESS_FRAMES;
    if (isLocalPlayer(playerID))
        SND::playSFX(SFX_ITEM_DROPPED, NULL);
}

void StageHUD::update(s32 playerID)
{
    static PlayerFunction functions[STATE_COUNT] = {
        &StageHUD::updatePlaying,
        &StageHUD::updateSlidingAway,
        &StageHUD::updateButtonComing,
        &StageHUD::updateButtonWaiting,
        &StageHUD::updateButtonDown,
        &StageHUD::updateButtonUp,
        &StageHUD::updateNextGame,
        &StageHUD::updateMatchOver
    };
    (this->*functions[state[playerID]])(playerID);
}

void StageHUD::create(s32 playerID)
{
    if (isLocalPlayer(playerID)) {
        G2S_SetBG0Control(GX_BGCNT(0, 0, 10, 0, 0));
        G2S_SetBG3Control(GX_BGCNT(0, 0, 11, 0, 0));
        if (!Game::isVS()) {
            G2S_SetBG1Control(GX_BGCNT(1, 0, 14, 0, 0));
            G2S_SetBG2Control(GX_BGCNT(1, 0, 12, 0, 0));
            FS::loadFileLZ77(FILE_TILES, G2S_GetBG0CharPtr());
            switch (Game::currentWorldNode) {
            case NODE_TOWER:
            case NODE_FORTRESS:
            case NODE_TOWER2:
            case NODE_CASTLE:
                FS::loadFileLZ77(FILE_STRIP_SCREEN_TOWER, G2S_GetBG1ScrPtr());
                break;
            case NODE_GHOST_HOUSE:
                FS::loadFileLZ77(FILE_STRIP_SCREEN_GHOST_HOUSE, G2S_GetBG1ScrPtr());
                windowFrame = 0;
                windowTimer = 6;
                lightStep = 0;
                lightTimer = 4;
                break;
            default:
                FS::loadFileLZ77(FILE_STRIP_SCREEN, G2S_GetBG1ScrPtr());
                break;
            }
            FS::loadFileLZ77(FILE_SCREEN, G2S_GetBG2ScrPtr());
            theme = Save::mainSave.bottomScreenTheme;
            loadTheme();
            void* palettes = FS::loadFileLZ77(FILE_PALETTES);
            GXS_LoadBGPltt(palettes, 0, 9 * 32);
            FS::unloadFile(palettes);
            // The ghost house's light changes: its first color goes where the tiles don't show it.
            u16* palette = (u16*)(GXS_PLTT + 8 * 32);
            MI_CpuCopy8(palette + 1, palette, sizeof(u16));
            BottomScreen::showStageGraphics();
        } else {
            G2S_SetBG1Control(GX_BGCNT(2, 0, 14, 0, 0));
            G2S_SetBG2Control(GX_BGCNT(2, 0, 12, 0, 0));
            FS::loadFileLZ77(FILE_BATTLE_TILES, G2S_GetBG0CharPtr());
            FS::loadFileLZ77(FILE_BATTLE_STRIP_SCREEN, G2S_GetBG1ScrPtr());
            FS::loadFileLZ77(FILE_BATTLE_SCREEN, G2S_GetBG2ScrPtr());
            FS::loadFileLZ77(FILE_BATTLE_THEME, G2S_GetBG3ScrPtr());
            void* palettes = FS::loadFileLZ77(FILE_BATTLE_PALETTES);
            GXS_LoadBGPltt(palettes, 0, 2 * 32);
            FS::unloadFile(palettes);
            BNBL* bnbl = (BNBL*)FS::Cache::loadFile(FILE_BATTLE_BNBL, false);
            BNCL* bncl = (BNCL*)FS::Cache::loadFile(FILE_BATTLE_BNCL, false);
            UI::initSub(NULL, bncl, bnbl);
            FS::loadFileLZ77(FILE_BATTLE_PICTURE_TILES, (void*)GXS_VRAM_OBJ);
            FS::loadFileLZ77(FILE_BATTLE_PICTURE_PALETTES, (void*)GXS_OBJ_PLTT);
        }
        // The other halves are what is there when they slide away.
        MI_CpuFill8((u8*)G2S_GetBG1ScrPtr() + 0x800, 0, 0x800);
        MI_CpuFill8((u8*)G2S_GetBG2ScrPtr() + 0x800, 0, 0x800);
        GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
        if (Game::mapFlags & Game::MAP_TOAD_HOUSE || Game::currentWorldNode == NODE_WARP_CANNON)
            GXS_SetVisiblePlane(GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ);
        else
            GXS_SetVisiblePlane(GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ);
    }

    itemStates[playerID] = ITEM_RESTS;
    itemTimers[playerID] = Net::getRandomBelow(ITEM_REST_FRAMES);
    setScale(itemScales[playerID], FX32(1));
    itemAngles[playerID] = 0;
    touchHintTimer[playerID] = 0;
    itemOffsetY[playerID] = 0;
    itemSpin[playerID] = 0;
    for (s32 i = 0; i < STAR_COIN_COUNT; i++) {
        setScale(starCoinScale[i], FX32(1));
        starCoinBeats[i] = 0;
        starCoinFrames[i] = hasStarCoin(i) ? STAR_COIN_RESTS : STAR_COIN_ABSENT;
    }
    newStarCoins = 0;
    flagState = Game::getStageCheckpoint() ? FLAG_STANDS : FLAG_ABSENT;
    flagArrives = 0;
    state[playerID] = PLAYING;
    shownWins[playerID] = Game::isVS() ? VSMenuScene::wins[playerID] : 0;
    itemShown[playerID] = true;
    slide[playerID].x = 0;
    slide[playerID].y = 0;
    buttonOffset[playerID].x = BUTTON_START_X;
    buttonOffset[playerID].y = 0;
    MI_CpuFill8(timer, 0, sizeof(timer));
    buttonPalette[0] = 0;
    buttonPalette[1] = BUTTON_LUIGI_PALETTE;
    resetBigStar();
}

StageHUD::~StageHUD()
{
}

StageHUD::StageHUD()
{
}
