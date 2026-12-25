// ov129
#include "Minigame/Games/VersusWhichWiggler.hpp"
#include "Math/Math.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

#define FILE_UPPER_TILES 0xD000
#define FILE_UPPER_PALETTE 0xD001
#define FILE_UPPER_SCREEN 0xD002
#define FILE_LOWER_TILES 0xD003
#define FILE_LOWER_PALETTE 0xD004
#define FILE_LOWER_SCREEN 0xD005
#define FILE_WIGGLER_TILES 0xD006
#define FILE_WIGGLER_PALETTE 0xD007
#define WIGGLER_PALETTE_SIZE 0xC0

#define FOUND_FRAMES 180                // how long the result lasts
#define NOT_FOUND_FRAMES 228
#define LAUGH_FRAMES 90                 // how much of it is left when only the wanted one stays
#define SCREAM_FRAMES 138

const u32 VersusWhichWiggler::archives[] = { FS::Archive::ARCHIVE_HANASAGASE, FS::Archive::ARCHIVE_END };

GameProfile versusWhichWigglerProfile = {
    VersusWhichWiggler::create, SCENE_VS_WHICH_WIGGLER, SCENE_VS_WHICH_WIGGLER, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIPUKKUN, VersusWhichWiggler::archives
};

const s16 VersusWhichWiggler::arrangements[LEVEL_COUNT] = {
    VersusWiggler::ASLEEP_IN_ROWS, VersusWiggler::ASLEEP_IN_ROWS, VersusWiggler::CROSSING, VersusWiggler::CROSSING,
    VersusWiggler::WANDERING, VersusWiggler::WANDERING, VersusWiggler::IN_ROWS, VersusWiggler::IN_ROWS
};
const s32 VersusWhichWiggler::wigglerCounts[LEVEL_COUNT] = { 3, 4, 3, 4, 3, 4, 15, 15 };

u16 VersusWhichWiggler::unusedAngle;

VersusWhichWiggler::~VersusWhichWiggler() {}

void VersusWhichWiggler::MinusPoint::draw()
{
    s32 x = position.x >> 12;
    s32 y = position.y >> 12;
    VersusGame::drawPlayerName(player, x, y, ON_BOTH, OWN_PRIORITY);
    y += 16;
    drawSpriteOnBoth(VersusGame::pictures[VersusGame::RED_MINUS + player], x - 8, y, NULL);
    VersusGame::drawNumber(x + 8, y, 1, ON_LOWER, OWN_PRIORITY, VersusGame::CENTERED, getPlayerDigits(player));
    if (player != Net::localAid)
        drawSpriteOnBoth(VersusGame::pictures[VersusGame::HAND], target.x >> 12, (target.y - FX32(40)) >> 12, NULL);
}

void VersusWhichWiggler::MinusPoint::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void VersusWhichWiggler::MinusPoint::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    target = position;
    target.y += FX32(16);
    player = player_;
    used = true;
    timer = 64;
    VersusScoreboard::subtractPlayerScore(player, 1);
}

void VersusWhichWiggler::PlusPoint::draw()
{
    s32 x = position.x >> 12;
    s32 y = position.y >> 12;
    VersusGame::drawPlayerName(player, x, y, ON_BOTH, OWN_PRIORITY);
    y += 16;
    drawSpriteOnBoth(VersusGame::pictures[VersusGame::RED_PLUS + player], x - 8, y, NULL);
    VersusGame::drawNumber(x + 8, y, 1, ON_LOWER, OWN_PRIORITY, VersusGame::CENTERED, getPlayerDigits(player));
    if (player != Net::localAid)
        drawSpriteOnBoth(VersusGame::pictures[VersusGame::HAND], target.x >> 12, (target.y - FX32(8)) >> 12, NULL);
}

void VersusWhichWiggler::PlusPoint::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        VersusScoreboard::addPlayerScore(player, 1);
        VersusScoreboard::blinkPlayer(player, 4);
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void VersusWhichWiggler::PlusPoint::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    target = position;
    target.y -= FX32(16);
    player = player_;
    used = true;
    timer = 64;
}

s32 VersusWhichWiggler::onDestroy()
{
    return 1;
}

inline void VersusWhichWiggler::drawWigglers()
{
    for (s32 i = 0; i < VersusWiggler::count; i++)
        wigglers[i].drawOnLower();
}

s32 VersusWhichWiggler::onRender()
{
    scoreboard.draw();
    plusPool.draw();
    minusPool.draw();

    if (updateFunction == &VersusWhichWiggler::updateSearch) {
        drawWigglers();
    } else if (updateFunction == &VersusWhichWiggler::updateResult) {
        if (timer < (found ? LAUGH_FRAMES : SCREAM_FRAMES))
            wanted->drawOnLower();
        else
            drawWigglers();
    } else if (updateFunction == &VersusWhichWiggler::updateLevelEnd
               || updateFunction == &VersusWhichWiggler::updateGameEnd) {
        wanted->drawOnLower();
    }
    wanted->drawOnUpper();

    if (updateFunction != &VersusWhichWiggler::updateStart) {
        drawSpriteOnUpper(pictures[TIME], 128, 16, NULL);
        drawLargeNumber(128, 40, secondsLeft, ON_UPPER, 0, FX32(0.5), 0, 0);
    }
    return 1;
}

s32 VersusWhichWiggler::onUpdate()
{
    unusedAngle += 0x800;
    (this->*updateFunction)();
    for (s32 i = 0; i < VersusWiggler::count; i++)
        wigglers[i].update();
    for (s32 i = 0; i < VersusWiggler::count; i++)
        wigglers[i].updateSway();
    scoreboard.update();
    plusPool.update();
    minusPool.update();
    return 1;
}

void VersusWhichWiggler::updateGameEnd()
{
}

void VersusWhichWiggler::endGame()
{
    updateFunction = &VersusWhichWiggler::updateGameEnd;
}

void VersusWhichWiggler::updateLevelEnd()
{
}

void VersusWhichWiggler::endLevel()
{
    updateFunction = &VersusWhichWiggler::updateLevelEnd;
}

void VersusWhichWiggler::updateResult()
{
    timer--;
    if (timer == 0) {
        if (found) {
            startEndSequence(VersusEndSequence::FADE_TO_NEXT_ROUND);
            endLevel();
            return;
        }
        wanted->silent = true;
        if (scoreboard.isDraw())
            startEndSequence(VersusEndSequence::DRAW);
        else
            startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(Net::localAid));
        endGame();
        return;
    }
    if (found) {
        if (timer == LAUGH_FRAMES)
            wanted->laugh();
    } else if (timer == SCREAM_FRAMES) {
        scoreboard.startFall(FX32(40));
        wanted->scream();
    }
}

void VersusWhichWiggler::startResult()
{
    for (s32 i = 0; i < VersusWiggler::count; i++)
        wigglers[i].moving = false;
    timer = found ? FOUND_FRAMES : NOT_FOUND_FRAMES;
    updateFunction = &VersusWhichWiggler::updateResult;
}

void VersusWhichWiggler::updateSearch()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        s32 player = getPlayerInOrder(i);
        if (Net::consoleStates[player] & Net::CONSOLE_PAIRED && checkTouch(player))
            break;
    }

    if (!Math::stepFx<s32>(frames, 0, 1))
        return;
    frames = 60;
    if (Math::stepFx<s32>(secondsLeft, 0, 1)) {
        Sound::playGameSFX(Sound::SFX_VS_HANA_TIMEUP);
        Sound::lowerMusic();
        startResult();
    } else if (secondsLeft <= 3) {
        Sound::playGameSFX(Sound::SFX_VS_COUNT_B0);
    } else if (secondsLeft <= 6) {
        Sound::playGameSFX(Sound::SFX_VS_COUNT_B1);
    } else if (secondsLeft <= 10) {
        Sound::playGameSFX(Sound::SFX_VS_COUNT_B2);
    }
}

bool VersusWhichWiggler::checkTouch(s32 player)
{
    if (!Math::stepFx<s32>(waitTimers[player], 0, 1) || !Touch::isPressed(Touch::consoles[player]))
        return false;

    Vec2 point(Touch::consoles[player].x << 12, Touch::consoles[player].y << 12);
    Vec2 place = wanted->segments[0];
    if (wanted->canBeTouched() && wanted->isTouched(point)) {
        found = true;
        if (player == Net::localAid)
            Sound::playSFX(Sound::SFX_SYS_CORRECT_CHIME);
        else
            Sound::playGameSFX(Sound::SFX_VS_RIVAL_POINT);
        if (wanted->updateFunction == &VersusWiggler::updateAsleep)
            Sound::playGameSFX(Sound::SFX_MGS_HNIKO);
        else
            Sound::playGameSFX(Sound::SFX_MGS_HNIKORI);
        if (VersusWiggler::arrangement == VersusWiggler::ASLEEP_IN_ROWS)
            place.x -= FX32(40);
        plusPool.spawn(place, player);
        startResult();
        return true;
    }

    s32 touched = -1;
    for (s32 i = 0; i < VersusWiggler::count; i++) {
        if (wigglers[i].canBeTouched() && wigglers[i].isTouched(point)) {
            touched = i;
            break;
        }
    }
    if (touched != -1) {
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
        waitTimers[player] = 60;
        minusPool.spawn(point, player);
    }
    return false;
}

void VersusWhichWiggler::startSearch()
{
    timer = 1200;
    updateFunction = &VersusWhichWiggler::updateSearch;
}

void VersusWhichWiggler::updateStart()
{
    if (Math::stepFx<s32>(startTimer, 0, 1))
        startSearch();
}

static inline s32 getExtraWigglers()
{
    return gameLevel == 1 ? 1 : gameLevel == 2 ? 2 : 0;
}

void VersusWhichWiggler::setupLevel()
{
    if ((s32)score < LEVEL_COUNT) {
        VersusWiggler::arrangement = arrangements[score];
        s32 count = wigglerCounts[score];
        if (VersusWiggler::arrangement != VersusWiggler::IN_ROWS)
            count += getExtraWigglers();
        VersusWiggler::count = count;
    } else {
        s32 arrangement = VersusWiggler::getRandomArrangement();
        VersusWiggler::arrangement = arrangement;
        if (arrangement == VersusWiggler::IN_ROWS)
            VersusWiggler::count = MAX_PUZZLE_WIGGLERS;
        else
            VersusWiggler::count = getRandomNumber(2) + 3 + getExtraWigglers();
    }
    VersusWiggler::chooseTwins(score < 10 ? 2 : 3);
    for (s32 i = 0; i < VersusWiggler::count; i++)
        wigglers[i].setup(i, score);
    wanted = &wigglers[getRandomNumber(VersusWiggler::count)];
    wanted->silent = false;
    startTimer = 60;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
        waitTimers[i] = 0;
    found = false;
    updateFunction = &VersusWhichWiggler::updateStart;
}

void VersusWhichWiggler::restart(s32 step)
{
    if (step == VersusEndSequence::FADE_TO_NEXT_ROUND) {
        setScore(score + 1);
    } else {
        secondsLeft = GAME_SECONDS;
        frames = 60;
    }
    setupLevel();
}

s32 VersusWhichWiggler::onCreate()
{
    loadBackgrounds();
    void* tiles = FS::loadExtFile(FILE_WIGGLER_TILES);
    void* palette = FS::loadExtFile(FILE_WIGGLER_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, WIGGLER_PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 0, WIGGLER_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    setScreenGap(32);
    scoreboard.setup();
    scoreboard.moveToBottom();
    scoreboard.negativeScores = true;
    plusPool.setup(plusPoints, sizeof(PlusPoint), 4);
    minusPool.setup(minusPoints, sizeof(MinusPoint), 8);
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
    restart(VersusEndSequence::NONE);

    for (s32 i = 0; i < 12; i++) {
        wigglerBodyPictures[i]->effect = GX_OAM_EFFECT_AFFINE;
        wigglerBodyPictures[i]->matrix = 0;
    }
    return 1;
}

void VersusWhichWiggler::loadBackgrounds()
{
    void* tiles = FS::loadExtFile(FILE_UPPER_TILES);
    void* screen = FS::loadExtFile(FILE_UPPER_SCREEN);
    void* palette = FS::loadExtFile(FILE_UPPER_PALETTE);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 6, 5, 0));
    MI_UncompressLZ16(tiles, G2_GetBG3CharPtr());
    GX_LoadBG3Scr(screen, 0, 0x800);
    GX_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanes |= GX_PLANE_BG3;
    FS::unloadFile(tiles);
    FS::unloadFile(screen);
    FS::unloadFile(palette);

    tiles = FS::loadExtFile(FILE_LOWER_TILES);
    screen = FS::loadExtFile(FILE_LOWER_SCREEN);
    palette = FS::loadExtFile(FILE_LOWER_PALETTE);
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 6, 5, 0));
    MI_UncompressLZ16(tiles, G2S_GetBG3CharPtr());
    GXS_LoadBG3Scr(screen, 0, 0x800);
    GXS_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanesSub |= GX_PLANE_BG3;
    FS::unloadFile(tiles);
    FS::unloadFile(screen);
    FS::unloadFile(palette);
}

Object* VersusWhichWiggler::create()
{
    return new VersusWhichWiggler;
}

}
