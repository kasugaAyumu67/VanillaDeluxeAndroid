// ov008
#include "Graphics/Font.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Nitro/Pad.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldmapActor.hpp"

// The states in which the player can only watch, and those of the signs. The others are in WorldmapActorMoves.cpp.

enum {
    PARTICLE_SIGN_BREAKS = 0,
    PARTICLE_SIGN_BREAKS_2,
    PARTICLE_SIGN_JUMPS,
    PARTICLE_SIGN_JUMPS_2
};

enum {
    SFX_HAMMER_BRO_WALKS = 0x19,
    SFX_FLYING_BLOCK = 0x1C,
    SFX_TOWER_OPENS = 0x1D,
    SFX_SIGN_JUMPS = 0x1E,
    SFX_HOUSE_COMES = 0x1F,
    SFX_HOUSE_GOES = 0x20,
    SFX_NEW_PATH = 0x21,
    SFX_BRIDGE = 0x22,
    SFX_LAVA = 0x24,
    SFX_SIGN_OPENS = 0x25,
    SFX_SIGN_GONE = 0x26,
    SFX_EARTHQUAKE = 0x28,
    SFX_NODE_SPARKLES = 0x31,
    SFX_CURSOR = 0xE5,
    SFX_DIALOG = 0xE6,
    SFX_LEAVE_DIALOG = 0xE7,
    SFX_ACCEPT = 0xE9,
    SFX_BACK = 0xEA
};

enum { BGM_ALL_COINS_SPENT = 0x1D };
enum { TEXT_OPEN_SIGN = 6, TEXT_TOO_FEW_STAR_COINS = 10 };
enum { CHOICE_YES, CHOICE_NO };         // WorldMap::dialogSelection

#define ZOOM_USUAL FX32(1)
#define BOX_SPEED FX32(0.125)

#define COUNTER_BLINK_FRAMES 90
#define COUNTER_SIZE FX32(1.296875)     // at its largest
#define COUNTER_ANGLE_SPEED 0x19A

#define SPARKLE_FRAMES 60
#define PATH_WAIT_FRAMES 20
#define PATH_SHOW_FRAMES 30

#define BRIDGE_CAMERA_X FX32(400)
#define BRIDGE_SHAKE_START FX32(3)
#define BRIDGE_SHAKE FX32(2)
#define BRIDGE_VOLUME 0x7F

// Every key but L, R and SELECT.
#define LOOK_AROUND_ENDS \
    (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_START | PAD_PLUS_KEY_MASK)

#define JUMP_SPEED FX32(1.0 / 256)
#define ACTOR_SPEED FX32(0.75)
#define ACTOR_NEAR 192                  // pixels from the player: what is further away walks faster
#define ACTOR_FAR_STEP 64

const u32 WorldmapActor::bridgeParticles[8] = { 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24 };

const u32 WorldmapActor::houseParticles[3][3] = {
    { 0x1B, 0x1C, 0 },
    { 0x17, 0x18, 0 },
    { 0xA, 0xB, 0 }
};

const fx32 WorldmapActor::houseShrink[11] = {
    4096, 4608, 4505, 2560, 0, 0, 0, 0, 0, 0, -1
};

const fx32 WorldmapActor::houseGrowth[36] = {
    0, 194, 404, 625, 854, 1093, 1337, 1585, 1835, 2085, 2333, 2578,
    2816, 3045, 3266, 3476, 3670, 3851, 4012, 4154, 4275, 4373, 4445, 4489,
    4506, 4420, 4216, 3975, 3771, 3685, 3716, 3790, 3892, 4001, 4096, -1
};

const fx32 WorldmapActor::houseHeights[36] = {
    0, 271, 566, 879, 1207, 1543, 1888, 2232, 2574, 2908, 3232, 3539,
    3826, 4089, 4323, 4524, 4688, 4812, 4889, 4914, 4786, 4482, 4118, 3813,
    3685, 3771, 3975, 4216, 4420, 4506, 4475, 4401, 4299, 4190, 4096, -1
};

const u8 WorldmapActor::pathAlphaSteps[13] = { 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 0 };

static inline bool countDown(s32& timer)
{
    return timer != 0 && --timer == 0;
}

inline bool WorldmapActor::moveCamera(fx32 x, fx32 zoom, fx32 z)
{
    Vec3 place(WorldMap::cameraTargetX, WorldMap::cameraZoom, cameraZ);
    Vec3 target(x, zoom, z);
    fx32 left = Math::lerp(place, target, cameraMove.x, cameraMove.y, cameraMove.z);
    WorldMap::cameraTargetX = place.x;
    WorldMap::cameraZoom = place.y;
    cameraZ = place.z;
    return left == 0;
}

inline bool WorldmapActor::moveCameraToTarget()
{
    return moveCamera(cameraTargetX, cameraTargetZoom, cameraTargetZ);
}

inline bool WorldmapActor::moveCameraBack()
{
    return moveCamera(playerPosition.x, ZOOM_USUAL, 0);
}

inline bool WorldmapActor::scrollCamera(fx32 x)
{
    return Math::lerpFx32(WorldMap::cameraTargetX, x, cameraMove.x, cameraMove.y, cameraMove.z) == 0;
}

// ---------------------------------------------------------------- the last star coin is spent

// It grows beyond its size and comes back to it.
static inline fx32 getCounterScale(s32 angle)
{
    return FX_Mul(FX_SinCosTable_[(angle >> 4) * 2], COUNTER_SIZE);
}

enum {
    SPENT_COUNTER_BLINKS,
    SPENT_CAMERA_GOES,
    SPENT_CHEERS,
    SPENT_COUNTER_BLINKS_2,             // unused
    SPENT_COUNTER_GROWS,
    SPENT_COUNTER_SHRINKS,
    SPENT_WAIT,
    SPENT_CAMERA_COMES
};

void WorldmapActor::updateAllCoinsSpent()
{
    if (!WorldMap::playerCanAct)
        return;
    switch (phase) {
    case SPENT_COUNTER_BLINKS:
    case SPENT_COUNTER_BLINKS_2:
        phaseTimer--;
        WorldMap::starCoinCounter = phaseTimer % 18 < 9 ? WorldMap::COUNTER_SHOWN : WorldMap::COUNTER_HIDDEN;
        if (phaseTimer == 0) {
            WorldMap::starCoinCounter = WorldMap::COUNTER_HIDDEN;
            phase = SPENT_CAMERA_GOES;
        }
        break;
    case SPENT_CAMERA_GOES:
        if (moveCameraToTarget()) {
            phaseTimer = 1;
            phase = SPENT_CHEERS;
        }
        break;
    case SPENT_CHEERS:
        if (--phaseTimer == 0) {
            Save::mainSave.completion |= MainSave::ALL_STAR_COINS_SPENT;
            WorldMap::starCoinCounter = WorldMap::COUNTER_SCALED;
            WorldMap::starCoinCounterScale = 0;
            playerModel().setAnimation(WorldmapPlayerModel::ANIM_ALL_SPENT, false);
            SND::playBGM(BGM_ALL_COINS_SPENT, false);
            phase = SPENT_COUNTER_GROWS;
        }
        break;
    case SPENT_COUNTER_GROWS:
        WorldMap::starCoinCounterScale = getCounterScale(phaseTimer);
        phaseTimer += COUNTER_ANGLE_SPEED;
        if (phaseTimer >= 0x4000)
            phase = SPENT_COUNTER_SHRINKS;
        break;
    case SPENT_COUNTER_SHRINKS:
        WorldMap::starCoinCounterScale = getCounterScale(phaseTimer);
        phaseTimer += COUNTER_ANGLE_SPEED;
        if (WorldMap::starCoinCounterScale <= FX32(1)) {
            WorldMap::starCoinCounterScale = FX32(1);
            phaseTimer = 60;
            phase = SPENT_WAIT;
        }
        break;
    case SPENT_WAIT:
        if (--phaseTimer == 0)
            phase = SPENT_CAMERA_COMES;
        break;
    case SPENT_CAMERA_COMES:
        if (moveCameraBack()) {
            playerModel().setAnimation(WorldmapPlayerModel::ANIM_IDLE, false);
            if (!tryActorsWalk()) {
                if (!trySaveDialog())
                    treesDance = true;
                setState(STATE_STAND);
            }
        }
        break;
    }
}

void WorldmapActor::beginAllCoinsSpent()
{
    cameraTargetX = WorldMap::getNodeX(Save::mainSave.currentWorldmapNode);
    cameraZ = 0;
    cameraTargetZoom = FX32(0.5);
    cameraTargetZ = FX32(WorldMap::points[Save::mainSave.currentWorldmapNode].z);
    playerDirection = DIRECTION_DOWN;
    phaseTimer = COUNTER_BLINK_FRAMES;
    phase = SPENT_COUNTER_BLINKS;
}

// ---------------------------------------------------------------- the bridge to the last castle

enum {
    BRIDGE_WAIT,
    BRIDGE_QUAKE,
    BRIDGE_CAMERA_GOES,
    BRIDGE_COMES_UP,
    BRIDGE_QUAKE_ENDS,
    BRIDGE_CAMERA_COMES,
    BRIDGE_WAIT_2
};

void WorldmapActor::updateBridgeRises()
{
    switch (phase) {
    case BRIDGE_WAIT:
        if (countDown(phaseTimer)) {
            phaseTimer = 180;
            phase = BRIDGE_QUAKE;
        }
        break;
    case BRIDGE_QUAKE:
        shake += FX32(1.0 / 32);
        if (shake > BRIDGE_SHAKE_START)
            shake = BRIDGE_SHAKE_START;
        if (countDown(phaseTimer)) {
            bridgeFlags |= BRIDGE_SHOWN | BRIDGE_RISES;
            phase = BRIDGE_CAMERA_GOES;
            for (s32 i = 0; i < 8; i++)
                Particle::Handler::createParticle(bridgeParticles[i], bridgePosition);
        }
        break;
    case BRIDGE_CAMERA_GOES:
        shake -= FX32(1.0 / 32);
        if (shake < BRIDGE_SHAKE)
            shake = BRIDGE_SHAKE;
        WorldMap::cameraTargetX += FX32(1);
        if (WorldMap::cameraTargetX >= BRIDGE_CAMERA_X) {
            WorldMap::cameraTargetX = BRIDGE_CAMERA_X;
            phaseTimer = 60;
            phase = BRIDGE_COMES_UP;
        }
        break;
    case BRIDGE_COMES_UP:
        if (bridgeFlags & BRIDGE_READY) {
            phase = BRIDGE_QUAKE_ENDS;
            phaseTimer = 60;
        }
        break;
    case BRIDGE_QUAKE_ENDS:
        shake -= FX32(1.0 / 8);
        if (shake < 0)
            shake = 0;
        if (countDown(phaseTimer)) {
            shake = 0;
            phase = BRIDGE_CAMERA_COMES;
        }
        break;
    case BRIDGE_CAMERA_COMES:
        WorldMap::cameraTargetX -= FX32(2);
        if (WorldMap::cameraTargetX <= playerPosition.x) {
            WorldMap::cameraTargetX = playerPosition.x;
            phaseTimer = 10;
            phase = BRIDGE_WAIT_2;
        }
        break;
    case BRIDGE_WAIT_2:
        if (countDown(phaseTimer)) {
            WorldMap::events |= WorldMap::EVENT_BOWSER_JR;
            setState(STATE_BOWSER_JR);
        }
        break;
    }

    if (bridgeFlags & BRIDGE_RISES) {
        bridge.update();
        if (bridge.finished())
            bridgeFlags |= BRIDGE_READY;
        switch (bridge.getFrame()) {
        case 2:
        case 18:
        case 34:
        case 50:
            SND::playSFX(SFX_LAVA, NULL);
            break;
        case 183:
        case 199:
        case 215:
        case 231:
            SND::playSFX(SFX_BRIDGE, NULL);
            break;
        }
    }

    WorldMap::cameraShake = shake;
    if (phase < BRIDGE_QUAKE_ENDS) {
        if (stateValue < BRIDGE_VOLUME) {
            stateValue += 2;
            if (stateValue > BRIDGE_VOLUME)
                stateValue = BRIDGE_VOLUME;
        }
    } else if (shake == 0 && stateValue != 0) {
        stateValue -= 2;
        if ((s8)stateValue < 0)
            stateValue = 0;
    }
    if (stateValue != 0)
        SND::playSFXContinuous(SFX_EARTHQUAKE, NULL, stateValue);
}

void WorldmapActor::beginBridgeRises()
{
    phase = BRIDGE_WAIT;
    phaseTimer = 60;
    shake = 0;
    unk22F7 = 1;
    stateValue = 0;
}

// ---------------------------------------------------------------- the signs that cost star coins

enum { DIALOG_WAITS, DIALOG_OPENS, DIALOG_ASKS, DIALOG_CLOSES };
enum { ANSWER_NONE, ANSWER_YES, ANSWER_NO };

static inline void moveChoice()
{
    u16 keys = Input::getRepeatedKeys(0);
    if ((keys & PAD_KEY_RIGHT && WorldMap::dialogSelection == CHOICE_YES)
        || (keys & PAD_KEY_LEFT && WorldMap::dialogSelection == CHOICE_NO)) {
        SND::playSFX(SFX_CURSOR, NULL);
        WorldMap::dialogSelection ^= 1;
    }
}

static inline s32 getAnswer()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_BUTTON_A) {
        SND::playSFX(SFX_ACCEPT, NULL);
        return WorldMap::dialogSelection != CHOICE_YES ? ANSWER_NO : ANSWER_YES;
    }
    if (keys & PAD_BUTTON_B) {
        SND::playSFX(SFX_ACCEPT, NULL);
        return ANSWER_NO;
    }
    return ANSWER_NONE;
}

void WorldmapActor::updateSignDialog()
{
    switch (phase) {
    case DIALOG_WAITS:
        if (--timer != 0)
            break;
        Font::getFontRenderer()->numberCache.stringifyNumber(signCost);
        if (signAffordable) {
            WorldMap::dialog = WorldMap::DIALOG_YES_NO;
            WorldMap::currentText = -1;
            WorldMap::loadText(TEXT_OPEN_SIGN, true, WorldMap::textFile);
            WorldMap::starCoinCounterShakes = true;
        } else {
            WorldMap::dialog = WorldMap::DIALOG_A_BUTTON;
            WorldMap::loadText(TEXT_TOO_FEW_STAR_COINS, false, WorldMap::textFile);
        }
        SND::playSFX(SFX_DIALOG, NULL);
        phase = DIALOG_OPENS;
        break;
    case DIALOG_OPENS:
        WorldMap::textScale += BOX_SPEED;
        if (WorldMap::textScale >= FX32(1)) {
            WorldMap::textScale = FX32(1);
            phase = DIALOG_ASKS;
        }
        break;
    case DIALOG_ASKS:
        if (signAffordable) {
            moveChoice();
            switch (getAnswer()) {
            case ANSWER_YES:
                SND::playSFX(SFX_LEAVE_DIALOG, NULL);
                phase = DIALOG_CLOSES;
                counter = true;
                break;
            case ANSWER_NO:
                SND::playSFX(SFX_LEAVE_DIALOG, NULL);
                phase = DIALOG_CLOSES;
                counter = false;
                break;
            }
        } else if (Input::getPressedKeys(Input::localConsoleID) & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            SND::playSFX(SFX_ACCEPT, NULL);
            phase = DIALOG_CLOSES;
            counter = false;
        }
        break;
    case DIALOG_CLOSES:
        WorldMap::textScale -= BOX_SPEED;
        if (WorldMap::textScale > 0)
            break;
        WorldMap::textScale = 0;
        WorldMap::dialog = WorldMap::DIALOG_NONE;
        WorldMap::starCoinCounterShakes = false;
        if (counter) {
            WorldMap::cameraTargetX = WorldMap::getNodeX(Save::mainSave.currentWorldmapNode);
            setState(STATE_OPEN_SIGN);
        } else {
            WorldMap::playerCanAct = true;
            setState(STATE_STAND);
        }
        break;
    }
}

void WorldmapActor::beginSignDialog()
{
    timer = 30;
    WorldMap::textScale = 0;
    phase = DIALOG_WAITS;
}

inline void WorldmapActor::beginSparkles()
{
    for (s32 i = 0; i < 2; i++) {
        sparkleEmitters[i][0] = 0;
        sparkleEmitters[i][1] = 0;
    }
    phaseTimer = SPARKLE_FRAMES;
}

inline bool WorldmapActor::updateSparkles()
{
    emitSparkles();
    if (--phaseTimer != 0)
        return false;
    updateDiscs(true);
    phaseTimer = PATH_WAIT_FRAMES;
    return true;
}

inline bool WorldmapActor::waitForPaths()
{
    if (--phaseTimer != 0)
        return false;
    SND::playSFX(SFX_NEW_PATH, NULL);
    fadeStep = 0;
    timer = 1;
    return true;
}

enum {
    SIGN_JUMPS,
    SIGN_WAITS,
    SIGN_CAMERA_GOES,
    SIGN_OPENS,
    SIGN_SPARKLES,
    SIGN_PATHS_WAIT,
    SIGN_PATHS_APPEAR,
    SIGN_WAITS_2,
    SIGN_CAMERA_COMES
};

void WorldmapActor::updateOpenSign()
{
    switch (phase) {
    case SIGN_JUMPS:
        if (--timer == 0) {
            timer = 40;
            Save::mainSave.pathFlags[Save::mainSave.currentWorld][(u8)signPath] |=
                MainSave::PATH_ACTIVATED | MainSave::PATH_UNLOCKING;
            Save::mainSave.starCoinsSpent = WorldMap::countStarCoinsSpent();
            WorldMap::countUnlockedPaths();
            phase = SIGN_WAITS;
        }
        break;
    case SIGN_WAITS:
        if (--timer == 0)
            phase = SIGN_CAMERA_GOES;
        break;
    case SIGN_CAMERA_GOES:
        if (moveCameraToTarget()) {
            SND::playSFX(SFX_SIGN_OPENS, NULL);
            phase = SIGN_OPENS;
        }
        break;
    case SIGN_OPENS:
        signAnimations[sign].update();
        if (signAnimations[sign].finished()) {
            Particle::Handler::createParticle(PARTICLE_SIGN_BREAKS, signPositions[sign]);
            Particle::Handler::createParticle(PARTICLE_SIGN_BREAKS_2, signPositions[sign]);
            WorldMap::countUnlockedPaths();
            signShown[sign] = false;
            beginSparkles();
            phase = SIGN_SPARKLES;
            SND::playSFX(SFX_SIGN_GONE, NULL);
            SND::playSFX(SFX_NODE_SPARKLES, NULL);
        }
        break;
    case SIGN_SPARKLES:
        if (updateSparkles())
            phase = SIGN_PATHS_WAIT;
        break;
    case SIGN_PATHS_WAIT:
        if (waitForPaths())
            phase = SIGN_PATHS_APPEAR;
        break;
    case SIGN_PATHS_APPEAR:
        if (fadePathsIn()) {
            phaseTimer = PATH_SHOW_FRAMES;
            phase = SIGN_WAITS_2;
        }
        break;
    case SIGN_WAITS_2:
        if (--phaseTimer == 0)
            phase = SIGN_CAMERA_COMES;
        break;
    case SIGN_CAMERA_COMES:
        if (moveCameraBack()) {
            WorldMap::playerCanAct = true;
            trySaveDialog();
            setState(STATE_STAND);
        }
        break;
    }
}

void WorldmapActor::beginOpenSign()
{
    shake = signPositions[sign].y;
    velocity.y = FX32(2);
    targetVelocity.y = -FX32(4);
    accelV = -FX32(1.0 / 16);
    Particle::Handler::createParticle(PARTICLE_SIGN_JUMPS, signPositions[sign]);
    Particle::Handler::createParticle(PARTICLE_SIGN_JUMPS_2, signPositions[sign]);
    SND::playSFX(SFX_SIGN_JUMPS, NULL);
    timer = 20;
    stateValue = 3;
    aimCamera(unlockedNode);
    phase = SIGN_JUMPS;
    saveReasons = SAVE_SIGN;
}

// ---------------------------------------------------------------- the next world, Bowser Jr.

void WorldmapActor::updateNextWorld()
{
    if (--timer == 0)
        setState(STATE_LEAVE_BUILDING);
}

void WorldmapActor::beginNextWorld()
{
    timer = 64;
}

void WorldmapActor::updateBowserJr()
{
    if (WorldMap::events & WorldMap::EVENT_BOWSER_JR_INSIDE) {
        u8 tower = WorldMap::bowserJrTower;
        WorldMap::events &= ~WorldMap::EVENT_BOWSER_JR_INSIDE;
        towers[tower].init(TOWER_ANIM_OPENS, FrameCtrl::ONCE, FX32(1), 0);
        towerFlags[tower] |= TOWER_OPENED_BY_JR;
        createTowerParticle(tower);
        SND::playSFX(SFX_TOWER_OPENS, NULL);
    }
    if (!(WorldMap::events & WorldMap::EVENT_BOWSER_JR_OVER))
        return;

    if (route != ROUTE_START || Save::mainSave.currentWorld != 0)
        saveReasons = SAVE_BOWSER_JR;
    WorldMap::cameraHeld = false;
    if (tryUnlockPaths(WorldMap::cameraTargetX))
        return;
    if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_NEXT_WORLD) {
        setState(STATE_LEAVE_BUILDING);
        return;
    }
    if (tryActorsWalk() || tryHouseComes())
        return;
    trySaveDialog();
    if (!tryLeaveBuilding())
        setState(STATE_STAND);
}

void WorldmapActor::beginBowserJr()
{
    WorldMap::playerVisible = false;
    if (pathsUnlock)
        WorldMap::events |= WorldMap::EVENT_UNLOCK_PATHS;
}

// ---------------------------------------------------------------- looking around

void WorldmapActor::updateLookBack()
{
    WorldMap::playerIdle = true;
    if (Math::lerpFx32(WorldMap::cameraTargetX, playerPosition.x, scroll.y, scroll.z, scroll.x) != 0)
        return;
    keyDelay = 0;
    WorldMap::playerCanAct = true;
    setState(STATE_STAND);
}

void WorldmapActor::beginLookBack()
{
}

void WorldmapActor::updateLookAround()
{
    WorldMap::playerIdle = true;
    WorldMap::cameraScrolls = false;
    arrows = ARROW_LEFT | ARROW_RIGHT;

    bool ends = false;
    u32 world = Save::mainSave.currentWorld;
    if (Input::getPressedKeys(Input::localConsoleID) & LOOK_AROUND_ENDS)
        ends = true;
    else {
        u16 keys = Input::getHeldKeys(Input::localConsoleID);
        if (keys & PAD_BUTTON_L) {
            arrows = ARROW_LEFT;
            WorldMap::cameraTargetX -= scroll.x;
            if (WorldMap::cameraTargetX < WorldMap::getLeftLimit(world))
                WorldMap::cameraTargetX = WorldMap::getLeftLimit(world);
            WorldMap::cameraScrolls = true;
        } else if (keys & PAD_BUTTON_R) {
            arrows = ARROW_RIGHT;
            WorldMap::cameraTargetX += scroll.x;
            if (WorldMap::cameraTargetX > WorldMap::getRightLimit(world))
                WorldMap::cameraTargetX = WorldMap::getRightLimit(world);
            WorldMap::cameraScrolls = true;
        }
    }
    if (ends) {
        SND::playSFX(SFX_BACK, NULL);
        arrows = 0;
        setState(STATE_LOOK_BACK);
    }

    arrowAngle += 0xCCC;
    s32 offset = FX_Mul(FX_Sin(arrowAngle), 4);
    arrowOffset.x = offset;
    arrowOffset.y = offset;
}

void WorldmapActor::beginLookAround()
{
}

// ---------------------------------------------------------------- Toad houses

enum {
    COMES_WAIT,
    COMES_CAMERA_GOES,
    COMES_WAIT_2,
    COMES_HOUSE_GROWS,
    COMES_NODE_OPENS,
    COMES_CAMERA_COMES,
    COMES_WAIT_3
};

void WorldmapActor::updateHouseComes()
{
    if (!WorldMap::playerCanAct)
        return;
    switch (phase) {
    case COMES_WAIT:
        if (--timer == 0)
            phase = COMES_CAMERA_GOES;
        break;
    case COMES_CAMERA_GOES:
        if (scrollCamera(housePositions[arrowHouse].x)) {
            timer = 30;
            phase = COMES_WAIT_2;
        }
        break;
    case COMES_WAIT_2:
        if (--timer == 0) {
            const Vec3& house = housePositions[arrowHouse];
            Vec3 place(house.x, house.y, house.z);
            const u32* particles = houseParticles[Save::mainSave.nodeFlags[Save::mainSave.currentWorld][0] & 3];
            for (s32 i = 0; i < 3; i++)
                Particle::Handler::createParticle(particles[i], place);
            counter = 0;
            phase = COMES_HOUSE_GROWS;
            SND::playSFX(SFX_HOUSE_COMES, NULL);
        }
        break;
    case COMES_HOUSE_GROWS:
        if (houseGrowth[counter] != -1) {
            houseScale.x = houseGrowth[counter];
            houseScale.y = houseHeights[counter];
            houseScale.z = houseGrowth[counter];
            counter++;
        } else {
            houseScale.x = FX32(1);
            houseScale.y = FX32(1);
            houseScale.z = FX32(1);
            houseFlags[arrowHouse] |= HOUSE_AT_ARROW;
            timer = 30;
            phase = COMES_NODE_OPENS;
        }
        break;
    case COMES_NODE_OPENS:
        if (--timer == 20)
            updateDiscs(true);
        if (timer == 0)
            phase = COMES_CAMERA_COMES;
        break;
    case COMES_CAMERA_COMES:
        if (scrollCamera(playerPosition.x)) {
            timer = 1;
            phase = COMES_WAIT_3;
        }
        break;
    case COMES_WAIT_3:
        if (--timer == 0) {
            trySaveDialog();
            if (!tryLeaveBuilding())
                setState(STATE_STAND);
        }
        break;
    }
}

void WorldmapActor::beginHouseComes()
{
    timer = 10;
    phase = COMES_WAIT;
}

enum { GO_WAIT, GO_HOUSES_SHRINK, GO_WAIT_2 };

void WorldmapActor::updateHousesGo()
{
    if (!WorldMap::playerCanAct)
        return;
    switch (phase) {
    case GO_WAIT:
        if (--timer != 0)
            break;
        for (s32 i = 0; i < WORLDMAP_HOUSES; i++) {
            if (!(houseFlags[i] & HOUSE_CHANGES))
                continue;
            u8 type = WorldMap::nodes[WorldMap::houses[i].id].type;
            s32 color = -1;
            if (type == NODE_ARROW)
                color = Save::mainSave.nodeFlags[Save::mainSave.currentWorld][0] & 3;
            else if (isToadHouse(type))
                color = type - NODE_RED_TOAD_HOUSE;
            if (color < 0)
                continue;
            for (s32 k = 0; k < 3; k++)
                Particle::Handler::createParticle(houseParticles[color][k], housePositions[i]);
        }
        counter = 0;
        phase = GO_HOUSES_SHRINK;
        SND::playSFX(SFX_HOUSE_GOES, NULL);
        break;
    case GO_HOUSES_SHRINK: {
        fx32 scale = houseShrink[counter];
        if (scale != -1) {
            houseScale.x = scale;
            houseScale.y = scale;
            houseScale.z = scale;
            counter++;
            break;
        }
        houseScale.x = 0;
        houseScale.y = 0;
        houseScale.z = 0;
        for (s32 i = 0; i < WORLDMAP_HOUSES; i++) {
            if (!(houseFlags[i] & HOUSE_CHANGES))
                continue;
            if (houseFlags[i] & HOUSE_LEAVES)
                houseFlags[i] = 0;
            else
                houseFlags[i] &= ~HOUSE_SHOWN;
        }
        phase = GO_WAIT_2;
        timer = 30;
        break;
    }
    case GO_WAIT_2:
        if (--timer != 0)
            break;
        updateDiscs(true);
        if (!tryActorsWalk() && !tryLeaveBuilding())
            setState(STATE_STAND);
        break;
    }
}

void WorldmapActor::beginHousesGo()
{
    stateValue = 1;
    timer = 10;
    counter = 0;
    phase = GO_WAIT;
}

// ---------------------------------------------------------------- new paths

bool WorldmapActor::fadePathsIn()
{
    if (!countDown(timer))
        return false;
    timer = 2;
    fadeStep++;
    u8* pathFlags = Save::mainSave.pathFlags[Save::mainSave.currentWorld];
    if (pathAlphaSteps[fadeStep] != 0) {
        for (s32 i = 0; i < WorldMap::pathCount; i++) {
            if (pathFlags[(u8)i] & MainSave::PATH_UNLOCKING)
                pathAlphas[i] = pathAlphaSteps[fadeStep];
        }
        return false;
    }
    for (s32 i = 0; i < WorldMap::pathCount; i++) {
        if (pathFlags[(u8)i] & MainSave::PATH_UNLOCKING) {
            pathFlags[(u8)i] &= ~MainSave::PATH_UNLOCKING;
            pathFlags[(u8)i] |= MainSave::PATH_UNLOCKED;
        }
    }
    timer = 0;
    return true;
}

enum {
    UNLOCK_CAMERA_GOES,
    UNLOCK_SPARKLES,
    UNLOCK_PATHS_WAIT,
    UNLOCK_PATHS_APPEAR,
    UNLOCK_WAIT,
    UNLOCK_CAMERA_COMES
};

void WorldmapActor::updateUnlockPaths()
{
    if (!WorldMap::playerCanAct || !towerIsDown)
        return;
    switch (phase) {
    case UNLOCK_CAMERA_GOES:
        if (moveCameraToTarget()) {
            beginSparkles();
            phase = UNLOCK_SPARKLES;
            SND::playSFX(SFX_NODE_SPARKLES, NULL);
        }
        break;
    case UNLOCK_SPARKLES:
        if (updateSparkles())
            phase = UNLOCK_PATHS_WAIT;
        break;
    case UNLOCK_PATHS_WAIT:
        if (waitForPaths())
            phase = UNLOCK_PATHS_APPEAR;
        break;
    case UNLOCK_PATHS_APPEAR:
        if (fadePathsIn()) {
            phaseTimer = PATH_SHOW_FRAMES;
            phase = UNLOCK_WAIT;
        }
        break;
    case UNLOCK_WAIT:
        if (--phaseTimer == 0)
            phase = UNLOCK_CAMERA_COMES;
        break;
    case UNLOCK_CAMERA_COMES:
        if (moveCameraBack() && !tryActorsWalk() && !tryHouseComes()) {
            trySaveDialog();
            if (!tryLeaveBuilding())
                setState(STATE_STAND);
        }
        break;
    }
}

void WorldmapActor::beginUnlockPaths()
{
    aimCamera(unlockedNode);
    phase = UNLOCK_CAMERA_GOES;
}

// The further the two are apart, the further away the camera goes.
void WorldmapActor::aimCamera(s32 node)
{
    s32 from = Save::mainSave.currentWorldmapNode;
    if (WorldMap::nodes[from].cameraNode != 0)
        from = WorldMap::nodes[from].cameraNode;

    fx32 half;
    fx32 distance = WorldMap::getNodeX(node) - WorldMap::getNodeX(from);
    if (distance > 0) {
        half = distance / 2;
        cameraTargetX = WorldMap::getNodeX(from) + half;
    } else {
        half = -distance / 2;
        cameraTargetX = WorldMap::getNodeX(from) - half;
    }
    cameraZ = 0;
    fx32 z = FX32(WorldMap::points[from].z);
    cameraTargetZ = z + (FX32(WorldMap::points[node].z) - z) / 2;

    if (half <= FX32(40))
        cameraTargetZoom = FX32(0.625);
    else if (half <= FX32(72))
        cameraTargetZoom = FX32(0.75);
    else if (half <= FX32(104))
        cameraTargetZoom = FX32(0.875);
    else if (half <= FX32(136))
        cameraTargetZoom = FX32(1.0625);
    else if (half <= FX32(168))
        cameraTargetZoom = FX32(1.25);
    else if (half <= FX32(200))
        cameraTargetZoom = FX32(1.5);
    else
        cameraTargetZoom = FX32(1.75);
}

// ---------------------------------------------------------------- the Hammer Bros. and flying blocks

void WorldmapActor::updateActorBeaten()
{
    setState(STATE_STAND);
}

void WorldmapActor::beginActorBeaten()
{
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        MainSave::WorldmapActor& actor = Save::mainSave.wmActors[Save::mainSave.currentWorld][i];
        if ((u8)Save::mainSave.currentWorldmapNode == actor.node) {
            actor.node = MainSave::WorldmapActor::NONE;
            actorBackwards[i] = -1;
        }
    }
}

inline fx32 WorldmapActor::getActorSpeed(s32 actor, u8 target)
{
    if (MATH_ABS(WorldMap::cameraFocus.x - actorPositions[actor].x) >> 12 < ACTOR_NEAR)
        return ACTOR_SPEED;
    s32 distance = (MATH_ABS(WorldMap::cameraFocus.x - WorldMap::getNodeX(target)) >> 12) - ACTOR_NEAR;
    if (distance < 0)
        distance = 0;
    return (distance / ACTOR_FAR_STEP + 1) * ACTOR_SPEED;
}

inline bool WorldmapActor::moveActor(s32 actor)
{
    if (actorBackwards[actor]) {
        actorFrames[actor] -= actorSpeeds[actor];
        if (actorFrames[actor] > actorTargetFrames[actor])
            return false;
    } else {
        actorFrames[actor] += actorSpeeds[actor];
        if (actorFrames[actor] < actorTargetFrames[actor])
            return false;
    }
    actorFrames[actor] = actorTargetFrames[actor];
    return true;
}

void WorldmapActor::updateActorsWalk()
{
    if (!WorldMap::playerCanAct)
        return;
    bool allThere = true;
    bool hammerBroSteps = false;
    bool blockFlaps = false;
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (actorBackwards[i] < 0 || actorFrames[i] == actorTargetFrames[i])
            continue;
        actorWalking[i] = true;
        if (actorTypes[i] == MainSave::WorldmapActor::HAMMER_BRO) {
            fx32 step = actorPositions[i].y - lastY[i];
            lastY[i] = actorPositions[i].y;
            if (actorJumps[i]) {
                if (MATH_ABS(step) < JUMP_SPEED) {
                    Particle::Handler::createParticle(jumpParticles[0], actorPositions[i]);
                    actorJumps[i] = false;
                }
            } else {
                if (step > JUMP_SPEED) {
                    Particle::Handler::createParticle(jumpParticles[0], actorPositions[i]);
                    actorJumps[i] = true;
                } else
                    dustEmitters[i] = Particle::Handler::runEmitter(dustEmitters[i], dustParticles[0], actorPositions[i],
                        NULL, NULL, NULL, NULL);
                fx32 frame = actorModels[i].body.frameController.currentFrame;
                if (frame == FX32(1) || frame == FX32(14))
                    hammerBroSteps = true;
            }
        } else {
            fx32 frame = actorModels[i].body.frameController.currentFrame;
            if (frame == FX32(1) || frame == FX32(15))
                blockFlaps = true;
        }

        u8 node = Save::mainSave.wmActors[Save::mainSave.currentWorld][i].node;
        actorSpeeds[i] = getActorSpeed(i, node);
        if (!moveActor(i)) {
            allThere = false;
            continue;
        }
        if (actorSteps[i] < WALK_STEPS && actorWalks[i][actorSteps[i]] != STAYS) {
            u8 link = actorWalks[i][actorSteps[i]++];
            startActor(i, &WorldMap::nodes[node].links[link]);
            allThere = false;
            continue;
        }
        if (actorTypes[i] == MainSave::WorldmapActor::HAMMER_BRO) {
            actorModels[i].setAnimation(WorldmapEntityModel::ANIM_IDLE);
            if (wanderSpeeds[i] < 0)
                actorYaws[i] = -0x4000;
            else
                actorYaws[i] = 0x4000;
            actorYawSpeeds[i] = 0;
        }
        actorWalking[i] = false;
    }
    if (hammerBroSteps)
        SND::playSFX(SFX_HAMMER_BRO_WALKS, NULL);
    if (blockFlaps)
        SND::playSFX(SFX_FLYING_BLOCK, NULL);
    if (!allThere)
        return;

    findActorAtPlayer();
    if (!tryHouseComes()) {
        trySaveDialog();
        if (!tryLeaveBuilding())
            setState(STATE_STAND);
    }
    WorldMap::events &= ~WorldMap::EVENT_ACTORS_WALK;
}

void WorldmapActor::beginActorsWalk()
{
    chooseActorWalks();
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (actorBackwards[i] < 0)
            continue;
        dustEmitters[i] = 0;
        lastY[i] = actorPositions[i].y;
        actorJumps[i] = false;
        actorSteps[i] = 1;
        u8 link = actorWalks[i][0];
        if (link != STAYS) {
            u8 node = Save::mainSave.wmActors[Save::mainSave.currentWorld][i].node;
            startActor(i, &WorldMap::nodes[node].links[link]);
        } else
            stopActor(i);
    }
}

void WorldmapActor::stopActor(s32 actor)
{
    actorModels[actor].setAnimation(WorldmapEntityModel::ANIM_IDLE);
    u8 node = Save::mainSave.wmActors[Save::mainSave.currentWorld][actor].node;
    if (WorldMap::nodes[node].links[0].flags & WorldmapLink::LINK_BACKWARDS)
        actorFrames[actor] = FX32(actorWays[actor].frameController.getFrameCount());
    else
        actorFrames[actor] = 0;
    actorTargetFrames[actor] = actorFrames[actor];
}

void WorldmapActor::startActor(s32 actor, const WorldmapLink* link)
{
    actorModels[actor].setAnimation(WorldmapEntityModel::ANIM_WALK);
    actorWays[actor].init(WorldMap::paths[link->path].animation, FrameCtrl::ONCE, ACTOR_SPEED, 0);
    Save::mainSave.wmActors[Save::mainSave.currentWorld][actor].node = link->node;
    if (link->flags & WorldmapLink::LINK_BACKWARDS) {
        actorFrames[actor] = FX32(actorWays[actor].frameController.getFrameCount());
        actorTargetFrames[actor] = 0;
        actorBackwards[actor] = true;
    } else {
        actorFrames[actor] = 0;
        actorTargetFrames[actor] = FX32(actorWays[actor].frameController.getFrameCount());
        actorBackwards[actor] = false;
    }
}
