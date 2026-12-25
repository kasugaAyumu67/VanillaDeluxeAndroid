// ov008
#include "Game/Game.hpp"
#include "Game/OptionsMenu.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"
#include "WorldMap/WorldMapScene.hpp"

#define SFX_LEAVE_WORLD 0x30
#define SFX_CHALLENGE_MODE 0x33
#define SFX_ACCEPT 0xE9
#define SFX_CHALLENGE_MODE_ENDS 0xEE

#define SWING FX32(0.2)                         // of a chosen world's scale
#define SWING_SPEED 0x1000
#define LEAVE_FRAMES 30
#define ARRIVE_FRAMES 50
#define SETTLE_FRAMES 20

#define ARROW_CYCLE 126                         // frames: they jump three times, then they rest
#define ARROW_JUMP 22

// Objects of the lower screen's layout. The digits 0 to 9 come first.
#define OBJECT_WORLD_DIGITS 10
#define OBJECT_WORLD_LABEL 18
#define OBJECT_WORLD_NUMBER 19
#define OBJECT_HEADS 20                         // Mario's and Luigi's, next to the lives
#define OBJECT_STAR_COINS 24                    // all of the world's were found
#define OBJECT_WAYS 28
#define OBJECT_WORLDS 37
#define OBJECT_WORLD_NAMES 45
#define OBJECT_TOUCH 53
#define OBJECT_LEFT_ARROW 54
#define OBJECT_RIGHT_ARROW 55
#define OBJECT_WORLD_HEADS 56                   // at the player's world

const u32 WorldMapScene::livesObjects[2] = { 22, 23 };

const s32 WorldMapScene::headOffsets[7] = { 0, -1, -1, -1, -1, 0, 1 };

const u32 WorldMapScene::wayFlags[9] = {
    MainSave::WORLD_PATH_12,
    MainSave::WORLD_PATH_23,
    MainSave::WORLD_PATH_24,
    MainSave::WORLD_PATH_35,
    MainSave::WORLD_PATH_45,
    MainSave::WORLD_PATH_56,
    MainSave::WORLD_PATH_57,
    MainSave::WORLD_PATH_68,
    MainSave::WORLD_PATH_78
};

const s16 WorldMapScene::arrowOffsets[ARROW_JUMP] = {
    0, -1, -2, -2, -3, -3, -4, -4, -5, -5, -6, -6, -5, -5, -4, -4, -3, -3, -2, -2, -1, -1
};

const WorldMapScene::ChallengeCode::Key WorldMapScene::ChallengeCode::keys[LENGTH] = {
    { isLPressed, "L" },
    { isRPressed, "R" },
    { isLPressed, "L" },
    { isRPressed, "R" },
    { isXPressed, "X" },
    { isXPressed, "X" },
    { isYPressed, "Y" },
    { isYPressed, "Y" }
};

WorldMapScene::ChallengeCode WorldMapScene::challengeCode;
WorldMapScene::ChosenWorld WorldMapScene::chosenWorld;

static inline u16 getKeys()
{
    return Input::getPressedKeys(Input::localConsoleID);
}

bool WorldMapScene::updateChallengeCode()
{
    if (!(Save::mainSave.completion & MainSave::STORY_COMPLETED))
        return false;
    return challengeCode.update();
}

void WorldMapScene::resetChallengeCode()
{
    challengeCode.reset();
}

bool WorldMapScene::ChallengeCode::update()
{
    if (entered < LENGTH) {
        if (keys[entered].isPressed()) {
            entered++;
        }
        else if (getKeys() != 0) {
            reset();
            return false;
        }
    }
    if (entered < LENGTH)
        return false;
    if (!Stage::challengeModeEnabled) {
        Stage::challengeModeEnabled = true;
        SND::playSFX(SFX_CHALLENGE_MODE, NULL);
    }
    else {
        Stage::challengeModeEnabled = false;
        SND::playSFX(SFX_CHALLENGE_MODE_ENDS, NULL);
    }
    reset();
    return true;
}

void WorldMapScene::ChallengeCode::reset()
{
    entered = 0;
}

u32 WorldMapScene::ChallengeCode::isLPressed()
{
    return getKeys() & PAD_BUTTON_L;
}

u32 WorldMapScene::ChallengeCode::isRPressed()
{
    return getKeys() & PAD_BUTTON_R;
}

u32 WorldMapScene::ChallengeCode::isXPressed()
{
    return getKeys() & PAD_BUTTON_X;
}

u32 WorldMapScene::ChallengeCode::isYPressed()
{
    return getKeys() & PAD_BUTTON_Y;
}

void WorldMapScene::restoreLowerScreen()
{
    OptionsMenu::restoreMap();
}

void WorldMapScene::updateOptions()
{
    OptionsMenu::update();
}

void WorldMapScene::slideOptionsIn()
{
    if (OptionsMenu::step == OptionsMenu::MENU_COMES)
        OptionsMenu::slideIn();
    else
        OptionsMenu::slideHUDIn();
}

void WorldMapScene::loadOptions()
{
    OptionsMenu::load();
}

void WorldMapScene::moveOptions()
{
    switch (OptionsMenu::step) {
    case OptionsMenu::HUD_LEAVES:
        OptionsMenu::slideHUDOut();
        break;
    case OptionsMenu::OK_GOES_DOWN:
        OptionsMenu::pressOK();
        break;
    case OptionsMenu::OK_COMES_UP:
        OptionsMenu::releaseOK();
        break;
    case OptionsMenu::WAITING:
        OptionsMenu::wait();
        break;
    case OptionsMenu::MENU_LEAVES:
        OptionsMenu::slideOut();
        break;
    }
}

void WorldMapScene::chooseWorld()
{
    if (WorldMap::nextWorld != -1 || !WorldMap::playerIdle)
        return;
    if (!Touch::isPlayerPressed(0))
        return;
    s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
    switch (box) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        if (!(Save::mainSave.worldFlags[box] & MainSave::WORLD_UNLOCKED))
            break;
        s32 current = Save::mainSave.currentWorld;
        WorldMap::nextWorld = box & 7;
        if (box != current) {
            chosenWorld.start(ChosenWorld::OTHER_WORLD);
            SND::playSFX(SFX_ACCEPT, NULL);
        }
        else {
            chosenWorld.start(ChosenWorld::SAME_WORLD);
            SND::playSFX(SFX_ACCEPT, NULL);
        }
        break;
    }
}

void WorldMapScene::updateLowerScreen()
{
    static Function functions[OptionsMenu::STEP_COUNT] = {
        &WorldMapScene::chooseWorld,
        &WorldMapScene::moveOptions,
        &WorldMapScene::loadOptions,
        &WorldMapScene::slideOptionsIn,
        &WorldMapScene::updateOptions,
        &WorldMapScene::moveOptions,
        &WorldMapScene::moveOptions,
        &WorldMapScene::moveOptions,
        &WorldMapScene::moveOptions,
        &WorldMapScene::restoreLowerScreen,
        &WorldMapScene::slideOptionsIn
    };
    (this->*functions[OptionsMenu::step])();
}

void WorldMapScene::renderOptions()
{
    OptionsMenu::render();
}

static inline void drawObject(BNCL::Object* object, BNCL::Object* tilesOf, const Vec2* scale, s32 x, s32 y, u8 palette)
{
    UI::drawObject(object, tilesOf, true, scale, 0, x - OptionsMenu::hudX, y, palette, OAM::PRIORITY_1);
}

static inline void drawObject(BNCL::Object* object)
{
    drawObject(object, NULL, NULL, 0, 0, 0);
}

static inline bool isUnlocked(s32 world)
{
    return (Save::mainSave.worldFlags[world] & MainSave::WORLD_UNLOCKED) != 0;
}

static inline bool isAnyOtherUnlocked()
{
    for (s32 i = 1; i <= 7; i++) {
        if (isUnlocked(i))
            return true;
    }
    return false;
}

void WorldMapScene::renderWorlds()
{
    if ((u8)(WorldMap::starCoinWorlds & 1 << Save::mainSave.currentWorld))
        drawObject(&layout[OBJECT_STAR_COINS], &layout[OBJECT_STAR_COINS], NULL, 0, 0, 0);
    drawObject(&layout[OBJECT_WORLD_NUMBER], &layout[OBJECT_WORLD_DIGITS + Save::mainSave.currentWorld], NULL, 0, 0, 0);
    drawObject(&layout[OBJECT_WORLD_LABEL]);

    for (s32 i = 0; i < 2; i++) {
        s32 lives = Game::getPlayerLives(0);
        s32 digit = i == 0 ? lives % 10 : lives / 10;
        if (i != 0 && digit == 0)
            continue;
        drawObject(&layout[livesObjects[i]], &layout[digit], NULL, 0, 0, 0);
    }
    drawObject(&layout[OBJECT_HEADS + Game::luigiMode]);
    for (s32 i = 0; i < 8; i++)
        drawObject(&layout[OBJECT_WORLD_NAMES + i]);

    u32 frame = lowerScreenTimer / 3;
    lowerScreenTimer++;
    drawObject(&layout[OBJECT_WORLD_HEADS + Save::mainSave.currentWorld], NULL, NULL, 0, headOffsets[frame % 7], 0);

    for (s32 i = 0; i < 8; i++) {
        const Vec2* place;
        if (i != WorldMap::nextWorld) {
            static Vec2 normalScale(FX32(1), FX32(1));
            place = &normalScale;
        }
        else {
            static Vec2 chosenScale;
            chosenScale.x = chosenWorld.scale;
            chosenScale.y = chosenWorld.scale;
            place = &chosenScale;
        }
        Vec2 scale(*place);
        s32 shift = i == WorldMap::nextWorld ? chosenWorld.getShift() >> 12 : 0;
        s8 palette = 0;
        if (isUnlocked(i)) {
            switch (i) {
            case 0:
            case 7:
                palette = -3;
                break;
            case 1:
            case 5:
                palette = -4;
                break;
            case 2:
            case 3:
                palette = -2;
                break;
            case 4:
            case 6:
                palette = -1;
                break;
            }
        }
        drawObject(&layout[OBJECT_WORLDS + i], NULL, &scale, shift, shift, palette);
    }
    for (s32 i = 0; i < 9; i++)
        drawObject(&layout[OBJECT_WAYS + i], NULL, NULL, 0, 0, Save::mainSave.completion & wayFlags[i] ? -1 : 0);

    if (!isAnyOtherUnlocked())
        return;
    drawObject(&layout[OBJECT_TOUCH]);
    u32 step = lowerScreenTimer % (u32)ARROW_CYCLE;
    s32 y = 0;
    if (step < 3 * ARROW_JUMP)
        y = arrowOffsets[step % ARROW_JUMP];
    drawObject(&layout[OBJECT_LEFT_ARROW], NULL, NULL, 0, y, 0);
    drawObject(&layout[OBJECT_RIGHT_ARROW], NULL, NULL, 0, y, 0);
}

void WorldMapScene::renderLowerScreen()
{
    static Function functions[OptionsMenu::STEP_COUNT] = {
        &WorldMapScene::renderWorlds,
        &WorldMapScene::renderWorlds,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderOptions,
        &WorldMapScene::renderWorlds,
        &WorldMapScene::renderWorlds
    };
    (this->*functions[OptionsMenu::step])();
}

void WorldMapScene::ChosenWorld::update()
{
    if (WorldMap::nextWorld == -1)
        return;
    scale = (FX_Mul(amplitude, FX_Sin(angle)) & ~0xFF) + FX32(1);
    angle += SWING_SPEED;
    switch (type) {
    case OTHER_WORLD:
        if (timer >= 0)
            timer--;
        if (timer != 0)
            return;
        WorldMap::world = WorldMap::nextWorld;
        SND::playSFX(SFX_LEAVE_WORLD, NULL);
        WorldMap::playerIdle = false;
        break;
    case ARRIVED:
        if (timer > 0) {
            timer--;
            settling = 0;
        }
        if (timer == 0) {
            amplitude = FX_Mul(amplitude, FX32(0.96));
            settling++;
        }
        if (WorldMap::playerIdle && settling > SETTLE_FRAMES && timer == 0 && getShift() == 0) {
            scale = FX32(1);
            angle = 0;
            WorldMap::nextWorld = -1;
        }
        break;
    default:
        if (angle >= 0x10000)
            WorldMap::nextWorld = -1;
        break;
    }
}

void WorldMapScene::ChosenWorld::start(s32 newType)
{
    amplitude = SWING;
    scale = FX32(1);
    angle = 0;
    timer = LEAVE_FRAMES;
    type = newType;
    switch (type) {
    case OTHER_WORLD:
        WorldMap::playerIdle = false;
        break;
    case ARRIVED:
        timer = ARRIVE_FRAMES;
        WorldMap::nextWorld = Save::mainSave.currentWorld;
        break;
    default:
        amplitude = SWING;
        angle = 0x8000;
        break;
    }
}

WorldMapScene::ChallengeCode::~ChallengeCode()
{
}

WorldMapScene::ChosenWorld::~ChosenWorld()
{
}
