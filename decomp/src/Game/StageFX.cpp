// ov010
#include "Game/StageFX.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Fader.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/FS.hpp"
#include "VS/VSStatus.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#define ON_SCREEN(x) (x) + PC_value(PC_TEXT_SHIFT)      // to the middle of a wide one
#define WIDER FX32(PC_value(PC_TEXT_SHIFT))             // from the DS's edge to that one's
#else
#define ON_SCREEN(x) x
#define WIDER 0
#endif

enum {
    BGM_CLEAR = 4,
    BGM_LOSE = 8,
    BGM_STARMAN = 2,
    BGM_MEGA = 3
};

enum { FILE_TIME_UP = 0x697 };

enum { PALETTE_MARIO = 1, PALETTE_LUIGI = 3 };

enum StartStep {
    START_WAITS_FOR_FADE,
    START_WAITS,
    START_SYNCS,                    // versus: until both consoles are ready
    START_PLAYS_MUSIC,
    START_RELEASES,
    START_ENDS = 6
};

enum ClearStep {
    CLEAR_COMES_IN,
    CLEAR_WAITS,
    CLEAR_FLASHES,
    CLEAR_STAYS,
    CLEAR_LEAVES,
    CLEAR_SHOWS_LIVES
};

enum LoseStep {
    LOSE_WAITS,
    LOSE_FALLS,
    LOSE_LANDS,
    LOSE_SPRINGS,
    LOSE_STAYS = 6,
    LOSE_LEAVES,
    LOSE_SHOWS_LIVES
};

enum TimesUpStep {
    TIMES_UP_GROWS,
    TIMES_UP_WAITS,
    TIMES_UP_DRAW                   // nobody has won
};

#define MIDDLE_X 128
#define BATTLE_Y 68                 // in Mario vs. Luigi, above the lives
#define TIMES_UP_Y 96
#define VS_TIMES_UP_Y 92
#define SLIDE_SPEED FX32(12)
#define FALL_ACCEL FX32(0.5625)
#define MAX_FALL_SPEED FX32(16)

#define LIVES_Y 120
#define NAME_Y 100
#define TIMES_X 16                  // from the head
#define DIGITS_X 29
#define DIGIT_WIDTH 14

GXOamAttr* StageFX::vsLoseOAMDatas[2] = { MessagePictures::battleLose, MessagePictures::battleLose };
u32 StageFX::vsLoseFileIDs[2] = { 0xC5060693, 0xC504068F };
u32 StageFX::stageClearFileIDs[2] = { 0x692, 0x68E };
u8* StageFX::stageClearPalettes[2] = { stageClearMarioPalettes, stageClearLuigiPalettes };
u32 StageFX::vsWinFileIDs[2] = { 0xC5080696, 0xC5050691 };
GXOamAttr* StageFX::vsWinOAMDatas[2] = { MessagePictures::battleWin, MessagePictures::battleWin };
GXOamAttr* StageFX::stageClearOAMDatas[2] = { MessagePictures::clear, MessagePictures::clear };
u8 StageFX::stageClearLuigiPalettes[PALETTE_COUNT] = { 14, 14, 14, 14, 15, 15, 15, 15, 3, 3 };
u8 StageFX::stageClearMarioPalettes[PALETTE_COUNT] = { 14, 14, 14, 14, 15, 15, 15, 15, 1, 1 };

const ActorProfile StageFX::profile = { StageFX::construct, OBJECT_STAGE_FX, 0x19, NULL };

// They end with 0.
fx32 StageFX::timesUpScales[SCALE_COUNT] = {
    FX32(0.5), FX32(0.59375), FX32(0.6875), FX32(0.78125), FX32(0.875), FX32(0.96875), FX32(1.0625), FX32(1.15625),
    FX32(1.0625), FX32(1), 0
};
fx32 StageFX::stageClearScales[SCALE_COUNT] = {
    FX32(1), FX32(1.0625), FX32(1.125), FX32(1.1875), FX32(1.2), FX32(1.2), FX32(1.1875), FX32(1.125),
    FX32(1.0625), FX32(1), 0
};

static inline bool isScreenLeaving()
{
    return (Game::fader.fadingState[Game::localPlayerID] & Fader::FADING_OUT) != 0;
}

static inline void draw(const GXOamAttr* picture, s32 x, s32 y)
{
    OAM::draw(picture, ON_SCREEN(x), y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

StageFX::~StageFX()
{
}

u32 StageFX::getSettings(Type type, u8 character, u8 unk)
{
    return (type & 0xF) | (character & 1) << 4 | (unk & 1) << 15;
}

void StageFX::renderLostLives()
{
    if (!renderLives)
        return;
    s32 mario = 0;
    if (Game::getPlayerCharacter(0) == LUIGI)
        mario = 1;
    s32 marioCount = Game::getPlayerDeaths(mario);
    s32 luigiCount = Game::getPlayerDeaths(mario ^ 1);

    s32 marioTens = marioCount / 10 % 10;
    s32 x = marioTens != 0 ? 50 : 56;
    draw(MessagePictures::marioHead, x, LIVES_Y);
    draw(MessagePictures::times, x + TIMES_X, LIVES_Y);
    x += DIGITS_X;
    if (marioTens != 0) {
        draw(MessagePictures::digits[marioTens], x, LIVES_Y);
        x += DIGIT_WIDTH;
    }
    draw(MessagePictures::digits[marioCount % 10], x, LIVES_Y);
    draw(MessagePictures::marioName, 44, NAME_Y);

    x = marioTens != 0 ? 144 : 152;                 // Mario's digits, not Luigi's
    draw(MessagePictures::luigiHead, x, LIVES_Y);
    draw(MessagePictures::times, x + TIMES_X, LIVES_Y);
    x += DIGITS_X;
    s32 luigiTens = luigiCount / 10 % 10;
    if (luigiTens != 0) {
        draw(MessagePictures::digits[luigiTens], x, LIVES_Y);
        x += DIGIT_WIDTH;
    }
    draw(MessagePictures::digits[luigiCount % 10], x, LIVES_Y);
    draw(MessagePictures::luigiName, 144, NAME_Y);
}

bool StageFX::updateScalePalette(fx32* scales, u8* palettes)
{
    fx32 newScale = scales[scalePaletteCounter];
    if (newScale == 0)
        return true;
    scale.x = newScale;
    scale.y = newScale;
    scale.z = newScale;
    if (palettes != NULL)
        palette = palettes[scalePaletteCounter];
    scalePaletteCounter++;
    return false;
}

void StageFX::updateVsLose()
{
    if (waitTimer != 0) {
        waitTimer--;
        return;
    }
    waitTimer = 20;
    type = LOSE;
    SND::playBGM(BGM_LOSE, false);
    SND::Internal::setTempoRatio(0x100);
    VSStatus::showWins();
}

void StageFX::updateVsClear()
{
    if (waitTimer != 0) {
        waitTimer--;
        return;
    }
    type = CLEAR;
    SND::playBGM(BGM_CLEAR, false);
    SND::Internal::setTempoRatio(0x100);
    VSStatus::showWins();
}

void StageFX::initVsLose()
{
    initLose();
    targetY = FX32(BATTLE_Y);
    waitTimer = 60;
}

void StageFX::initVsClear()
{
    waitTimer = 60;
    initClear();
    position.y = BATTLE_Y;
}

void StageFX::updateVsTimesUp()
{
    switch (step) {
    case TIMES_UP_GROWS:
        if (updateScalePalette(timesUpScales, NULL)) {
            step = TIMES_UP_WAITS;
            waitTimer = 60;
        }
        break;
    case TIMES_UP_WAITS:
        waitTimer--;
        if (waitTimer == 0) {
            step = TIMES_UP_DRAW;
            u32 localID = Game::localPlayerID;
            u32 otherID = localID ^ 1;
            if (Game::getPlayerDeaths(localID) == Game::getPlayerDeaths(otherID)) {
                scalePaletteCounter = 0;
                fx32 newScale = timesUpScales[scalePaletteCounter];
                scale.x = newScale;
                scale.y = newScale;
                scale.z = newScale;
                targetY = BATTLE_Y;
                SND::playBGM(BGM_LOSE, false);
            } else if (Game::getPlayerDeaths(localID) < Game::getPlayerDeaths(otherID)) {
                type = CLEAR;
                initClear();
                position.y = BATTLE_Y;
                SND::playBGM(BGM_CLEAR, false);
            } else {
                type = LOSE;
                initLose();
                targetY = FX32(BATTLE_Y);
                SND::playBGM(BGM_LOSE, false);
            }
            SND::Internal::setTempoRatio(0x100);
        }
        break;
    case TIMES_UP_DRAW:
        if (isScreenLeaving())
            Base::destroy();
        else if (!renderLives && updateScalePalette(timesUpScales, NULL))
            renderLives = true;
        break;
    }
}

void StageFX::renderVsTimesUp()
{
    OAM::draw(oamData, ON_SCREEN(MIDDLE_X), targetY, OAM::FLAGS_NONE, 0, 0, (const Vec2*)&scale, 0, NULL, OAM::SETTINGS_NONE);
    renderLostLives();
}

void StageFX::initVsTimesUp()
{
    oamData = MessagePictures::timeUp;
    targetY = VS_TIMES_UP_Y;
    renderLives = false;
    FS::loadFileToOBJVram(FILE_TIME_UP, 0);
}

void StageFX::updateTimesUp()
{
    if (isScreenLeaving())
        Base::destroy();
    else
        updateScalePalette(timesUpScales, NULL);
}

void StageFX::renderTimesUp()
{
    OAM::draw(MessagePictures::timeUp, ON_SCREEN(MIDDLE_X), TIMES_UP_Y, OAM::FLAGS_NONE, 0, 0, (const Vec2*)&scale, 0, NULL,
              OAM::SETTINGS_NONE);
}

void StageFX::initTimesUp()
{
    scalePaletteCounter = 0;
    fx32 newScale = timesUpScales[scalePaletteCounter];
    scale.x = newScale;
    scale.y = newScale;
    scale.z = newScale;
    FS::loadFileToOBJVram(FILE_TIME_UP, 0);
}

void StageFX::updateLose()
{
    switch (step) {
    case LOSE_WAITS:
        waitTimer--;
        if (waitTimer == 0) {
            step = LOSE_FALLS;
            Game::playTransitionMusic(BGM_LOSE);
        }
        break;
    case LOSE_FALLS:
        velH += FALL_ACCEL;
        if (velH > MAX_FALL_SPEED)
            velH = MAX_FALL_SPEED;
        position.y += velH;
        if (position.y >= targetY) {
            position.y = targetY;
            waitTimer = 20;
            step = LOSE_LANDS;
        }
        break;
    case LOSE_LANDS:
        if (Math::lerpFx32(scale.y, FX32(0.5), FX32(0.25), FX32(0.5), FX32(0.015625)) == 0) {
            loseSpring.create(0x400, 0x180, 0x8000, 0x7FFFFFFF);
            step = LOSE_SPRINGS;
        }
        break;
    case LOSE_SPRINGS:
        scale.y = loseSpring.processSpring(0x10000, false) >> 4;
        if (loseSpring.stopped) {
            if (initialType == VS_TIMES_UP) {
                renderLives = true;
                step = LOSE_SHOWS_LIVES;
            } else {
                step = LOSE_STAYS;
            }
        }
        break;
    case LOSE_STAYS:
        if (Stage::endFlags & Stage::END_MESSAGE_LEAVES) {
            velH = 0;
            step = LOSE_LEAVES;
        }
        break;
    case LOSE_LEAVES:
        velH += FALL_ACCEL;
        if (velH > MAX_FALL_SPEED)
            velH = MAX_FALL_SPEED;
        position.y += velH;
        if (position.y >= FX32(256))
            step++;
        break;
    case LOSE_SHOWS_LIVES:
        if (isScreenLeaving())
            Base::destroy();
        break;
    }
}

void StageFX::renderLose()
{
    s16 bottom[2] = { 0, 16 };
    s32 x = position.x >> 12;
    s32 y = position.y >> 12;
    scale.x = ((FX32(1) - scale.y) >> 2) + FX32(1);
    OAM::draw(oamData, ON_SCREEN(x), y, OAM::FLAGS_NONE, palette, 0, (const Vec2*)&scale, 0, bottom, OAM::SETTINGS_NONE);
    renderLostLives();
}

void StageFX::initLose()
{
    targetY = (position.y + 16) << 12;
    position.x = FX32(MIDDLE_X);
    position.y = -FX32(20);
    velH = 0;
    step = LOSE_WAITS;
    scalePaletteCounter = 0;
    waitTimer = 20;
    oamData = vsLoseOAMDatas[character];
    FS::loadFileToOBJVram(vsLoseFileIDs[character], 0);
}

void StageFX::updateClear()
{
    switch (step) {
    case CLEAR_COMES_IN:
        position.x -= SLIDE_SPEED;
        if (position.x <= FX32(MIDDLE_X)) {
            position.x = FX32(MIDDLE_X);
            waitTimer = 20;
            step = CLEAR_WAITS;
        }
        break;
    case CLEAR_WAITS:
        waitTimer--;
        if (waitTimer == 0)
            step = CLEAR_FLASHES;
        break;
    case CLEAR_FLASHES:
        if (updateScalePalette(stageClearScales, stageClearPalettes[character])) {
#ifdef NSMB_PC
            palette = stageClearPalettes[character][PALETTE_COUNT - 1];     // (the program puts a character's own there)
#else
            palette = character != MARIO ? PALETTE_LUIGI : PALETTE_MARIO;
#endif
            if (initialType == VS_TIMES_UP) {
                renderLives = true;
                step = CLEAR_SHOWS_LIVES;
            } else {
                step = CLEAR_STAYS;
            }
        }
        break;
    case CLEAR_STAYS:
        if (Stage::endFlags & Stage::END_MESSAGE_LEAVES)
            step = CLEAR_LEAVES;
        break;
    case CLEAR_LEAVES:
        position.x -= SLIDE_SPEED;
        if (position.x <= -FX32(128) - WIDER)
            step++;
        break;
    case CLEAR_SHOWS_LIVES:
        if (isScreenLeaving())
            Base::destroy();
        break;
    }
}

void StageFX::renderClear()
{
    OAM::draw(oamData, ON_SCREEN(position.x >> 12), position.y, OAM::FLAGS_NONE, palette, 0, (const Vec2*)&scale, 0, NULL,
              OAM::SETTINGS_NONE);
    renderLostLives();
}

void StageFX::initClear()
{
    position.x = FX32(384) + WIDER;
    step = CLEAR_COMES_IN;
    scalePaletteCounter = 0;
    if (Game::isVS()) {
        oamData = vsWinOAMDatas[character];
        FS::loadFileToOBJVram(vsWinFileIDs[character], 0);
    } else {
        oamData = stageClearOAMDatas[character];
        FS::loadFileToOBJVram(stageClearFileIDs[character], 0);
    }
}

void StageFX::updateStart()
{
    switch (step) {
    case START_WAITS_FOR_FADE:
        if (Game::fader.fadedIn()) {
            waitTimer--;
            if (waitTimer == 0) {
                if (!Game::isVS()) {
                    step = START_WAITS;
                    waitTimer = 10;
                } else {
                    step = START_SYNCS;
                }
            }
        }
        break;
    case START_WAITS:
        waitTimer--;
        if (waitTimer == 0)
            step = START_PLAYS_MUSIC;
        break;
    case START_SYNCS:
        if (StageLayout::syncStart())
            step = START_PLAYS_MUSIC;
        break;
    case START_PLAYS_MUSIC:
        if (!Game::isVS()) {
            u32 localID = Game::localPlayerID;
            SND::bgmResumeFlag = true;
            SND::playStageBGM(Entrance::getSpawnMusic(localID));
            Player* player = Game::getPlayer(Game::localPlayerID);
            if (Game::getStarmanTimer(Game::localPlayerID) > 60)
                player->enableInvincibility(BGM_STARMAN);
            else if (Game::getMegaTimer(Game::localPlayerID) != 0)
                player->enableInvincibility(BGM_MEGA);
        }
        step = START_RELEASES;
        break;
    case START_RELEASES:
        if (!(Stage::requests & Stage::STAGE_PLAYER_CAME_IN) && !Game::isVS()) {
            Stage::actorFreezeFlag &= ~2;
            Stage::requests |= Stage::REQUEST_UNLOCK_AFTER_ENTRANCE;
        } else {
            Stage::actorFreezeFlag = 0;
        }
        Stage::clockStops &= ~Stage::CLOCK_OPENING;
        step = START_ENDS;
        waitTimer = 1;
        break;
    case START_ENDS:
        Stage::stageLayout->releaseCamera(Game::localPlayerID);
        waitTimer--;
        if (waitTimer == 0) {
            Stage::busyFlags &= ~Stage::BUSY_OPENING;
            Base::destroy();
        }
        break;
    }
}

void StageFX::renderStart()
{
}

void StageFX::initStart()
{
    step = START_WAITS_FOR_FADE;
    scalePaletteCounter = 0;
    unk138 = 3;
    waitTimer = 30;
    scale.x = 0;
    scale.y = 0;
    scale.z = 0;
}

s32 StageFX::onUpdate()
{
    static const StateFunction functions[TYPE_COUNT] = {
        &StageFX::updateStart,
        &StageFX::updateClear,
        &StageFX::updateLose,
        &StageFX::updateTimesUp,
        &StageFX::updateVsTimesUp,
        &StageFX::updateVsClear,
        &StageFX::updateVsLose
    };
    (this->*functions[type])();
    return 1;
}

s32 StageFX::onRender()
{
    static const StateFunction functions[TYPE_COUNT] = {
        &StageFX::renderStart,
        &StageFX::renderClear,
        &StageFX::renderLose,
        &StageFX::renderTimesUp,
        &StageFX::renderVsTimesUp,
        &StageFX::renderClear,
        &StageFX::renderLose
    };
    (this->*functions[type])();
    return 1;
}

void StageFX::onCleanupResources()
{
}

s32 StageFX::onDestroy()
{
    if (Game::isVS())
        VSStatus::hideWins();
    return 1;
}

s32 StageFX::onCreate()
{
    static const StateFunction functions[TYPE_COUNT] = {
        &StageFX::initStart,
        &StageFX::initClear,
        &StageFX::initLose,
        &StageFX::initTimesUp,
        &StageFX::initVsTimesUp,
        &StageFX::initVsClear,
        &StageFX::initVsLose
    };
    u32 bits = settings;
    type = bits & 0xF;
    character = bits >> 4 & 1;
    initialType = type;
    palette = character != MARIO ? PALETTE_LUIGI : PALETTE_MARIO;
    actorCategory = ACTOR_CATEGORY_ANY;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    if (bits == START && !Game::isVS())
        SND::bgmResumeFlag = false;
    (this->*functions[type])();
    return 1;
}

Object* StageFX::construct()
{
    return new StageFX;
}
