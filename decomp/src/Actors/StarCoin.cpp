// ov054
#include "Actors/StarCoin.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/Stage.hpp"
#include "Game/StageHUD.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"

enum { FILE_COIN_MODEL = 0x4E9, FILE_SHADOW_COIN_MODEL = 0x4C2 };
enum { SFX_STAR_COIN = 0x123 };
enum { PARTICLES_FIRST = 0xF8 };            // three, one after another
enum { POINTS_1000 = 4 };                   // of StageEntity::regularPoints
enum { FENCE_LAYER_FRONT = 2 };             // of fenceLayer
enum { EVENT_TIME = 54 };                   // in units of 10 frames

#define COIN_Z FX32(384)
#define COIN_Z_FRONT FX32(256)
#define COIN_Z_BEHIND FX32(-256)
#define SPIN_SPEED 0x1800
#define JUMP_SPEED FX32(3.5)
#define JUMP_GRAVITY FX32(0.1875)
#define JUMP_FALL_SPEED FX32(6)
#define STAY_TIME 56
#define FLY_SPEED FX32(8)
#define FLY_ACCEL FX32(0.4375)

const StarCoin::StateFunction StarCoin::waitFunction = &StarCoin::waitState;
const StarCoin::StateFunction StarCoin::collectedFunction = &StarCoin::collectedState;

const u8 StarCoin::coinBits[3] = { 1, 2, 4 };
const AcConfig StarCoin::acConfig = {
    { 0, FX32(-3), FX32(12), FX32(15) }, GROUP_ITEM, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_ENTITY), AC_NO_BOUNCE, NULL
};
const AcConfig StarCoin::otherAcConfig = {
    { 0, FX32(-1), FX32(12), FX32(13) }, GROUP_ITEM, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_ENTITY), AC_NO_BOUNCE, NULL
};
const ActorProfile StarCoin::profile = { StarCoin::construct, 0x43, 0x9F, StarCoin::loadResources };

s32 StarCoin::onDestroy()
{
    if (isNew)
        StageHUD::newStarCoins = coinBits[coinID];
    return 1;
}

bool StarCoin::updateMain()
{
    updateState();
    if (updateFunction != &collectedFunction)
        destroyInactive(0);
    return true;
}

s32 StarCoin::onCreate()
{
    filePosition = position;
    if (ObjectMemory::load(position.x, position.y) != 0) {
        *Stage::spawningFlags |= Stage::OBJECT_SPAWNED;
        return 0;
    }
    u32 bits = settings;
    coinID = bits >> SETTING_COIN_SHIFT & 0xF;
    wasCollected = false;
    if (Save::isStarCoinCollected(coinID))
        wasCollected = true;
    else if (Stage::starCoins & 1 << coinID)
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (StageLayout::loopRepeats[0] != 0)
        return 0;

    eventStays = bits >> SETTING_EVENT_STAYS_SHIFT & 0xF;
    position.x += FX32(16);
    position.y -= FX32(16);
    position.z = COIN_Z;
    fenceLayer = bits >> SETTING_FENCE_LAYER_SHIFT & 0xF;
    rotation.y = AnimatedTiles::coinRotation.y;
    isNew = false;
    scoreType = SCORE_NONE;
    if (bits & SETTING_HALF_TILE_DOWN)
        position.y -= FX32(8);
    if (bits & SETTING_HALF_TILE_RIGHT)
        position.x += FX32(8);
    startPosition = position;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    if (bits & SETTING_OTHER_BOX)
        activeCollider.init(this, otherAcConfig, 0);
    else
        activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    if (fenceLayer != 0) {
        if (fenceLayer == FENCE_LAYER_FRONT) {
            position.z = COIN_Z_FRONT;
        } else {
            position.z = COIN_Z_BEHIND;
            activeCollider.layerID = layerFlag[fenceLayer];
        }
    }
    eventID = Stage::eventData[1];
    if (eventID != 0 && !eventStays)
        eventTime = EVENT_TIME;
    else
        eventTime = 0;
    collisionType = COLLISION_UNK1;
    alpha = 0xFF;
    fogFlag = false;
    switchState(waitFunction);
    return 1;
}

bool StarCoin::onPrepareResources()
{
    if (!wasCollected)
        return model.create(FS::Cache::getFile(FILE_COIN_MODEL), 0, 0);
    return model.create(FS::Cache::getFile(FILE_SHADOW_COIN_MODEL), 0, 0);
}

bool StarCoin::collectedState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = JUMP_SPEED;
        velocity.z = 0;
        accelV = -JUMP_GRAVITY;
        targetVelocity.x = 0;
        targetVelocity.y = -JUMP_FALL_SPEED;
        targetVelocity.z = 0;
        collectedStep = JUMPS_UP;
        timer = 0;
        fliesUp = false;
        if (Entrance::transitionFlags[0] & TRANSITION_SUB_SCREEN)
            fliesUp = true;
    } else if (updateStep != -1) {
        rotation.y += SPIN_SPEED;
        if (collectedStep == JUMPS_UP) {
            updateVerticalVelocity();
            applyMovement();
            if (velocity.y < 0 && position.y <= startPosition.y) {
                position.y = startPosition.y;
                collectedStep = STAYS;
                timer = STAY_TIME;
            }
        } else if (collectedStep == STAYS) {
            countDown(timer);
            if (timer == 0) {
                collectedStep = FLIES_AWAY;
                velocity.y = 0;
                accelV = -FLY_ACCEL;
                targetVelocity.x = 0;
                targetVelocity.y = fliesUp ? FLY_SPEED : -FLY_SPEED;
                targetVelocity.z = 0;
            }
        } else {
            if (!fliesUp) {
                updateVerticalVelocity();
            } else {
                fx32 speed = velocity.y + FLY_ACCEL;
                if (speed > targetVelocity.y)
                    speed = targetVelocity.y;
                velocity.y = speed;
            }
            applyMovement();
            FxRect box;
            box.x = viewOffset.x << 12;
            box.y = viewOffset.y << 12;
            box.halfWidth = activeSize.x << 11;
            box.halfHeight = FX32(128);
            if (isOutOfViewY(position, box, Game::localPlayerID)) {
                StageHUD::newStarCoins = coinBits[coinID];
                isNew = false;
                Base::destroy();
            }
        }
    }
    return true;
}

bool StarCoin::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateCollected();
        rotation.y = AnimatedTiles::coinRotation.y;
    }
    return true;
}

bool StarCoin::isOutOfViewY(const Vec3& position, const FxRect& boundingBox, s8 playerID) const
{
    fx32 height = boundingBox.halfHeight * 2;
    fx32 top = position.y + boundingBox.y + boundingBox.halfHeight;
    return (u32)(height - (top + Stage::cameraY[playerID])) > (u32)(Stage::cameraHeight[playerID] + height);
}

void StarCoin::onBlockHit()
{
}

void StarCoin::onEntityHit()
{
    if (activeCollider.collidedPlayerID == -1)
        return;
    collect();
}

bool StarCoin::updateCollected()
{
    u16 players = activeCollider.collidedGroups & AC_PLAYERS;
    if (players == 0)
        return false;
    collect();
    return true;
}

void StarCoin::collect()
{
    Game::addPlayerStarCoin(activeCollider.collidedPlayerID);
    if (!wasCollected)
        isNew = true;
    Game::collectStarCoin(coinID);
    getScorePointsRegular(POINTS_1000, 0, FX32(24), 0);
    ObjectMemory::store(filePosition.x, filePosition.y, 1);
    SND::playSFX(SFX_STAR_COIN, &position);
    if (eventID != 0)
        setTimedEvent(eventID - 1, eventTime, true, false, !eventStays);
    Vec3 place = position;
    Particle::Handler::createParticle(PARTICLES_FIRST, place);
    Particle::Handler::createParticle(PARTICLES_FIRST + 1, place);
    Particle::Handler::createParticle(PARTICLES_FIRST + 2, place);
    if (wasCollected) {
        activeCollider.unlink();
        Base::destroy();
    } else {
        activeCollider.unlink();
        switchState(collectedFunction);
    }
}

bool StarCoin::updateState()
{
    if (updateFunction == NULL)
        switchState(waitFunction);
    return (this->**updateFunction)();
}

bool StarCoin::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool StarCoin::loadResources()
{
    FS::Cache::loadFile(FILE_COIN_MODEL, false);
    FS::Cache::loadFile(FILE_SHADOW_COIN_MODEL, false);
    return true;
}

Object* StarCoin::construct()
{
    return new StarCoin;
}
