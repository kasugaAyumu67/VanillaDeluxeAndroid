// ov098
#include "Actors/Manhole.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x58A };
enum { SFX_LID_STEP = 0xAD, SFX_LID_ROLL = 0xAE };

#define LEVEL_ANGLE 0xC000                  // rotation.x when it is closed
#define TURN 0x10000
#define FORWARD_ROLL (7 * TURN)
#define BACKWARD_ROLL (2 * TURN)
#define SWAY_AMPLITUDE 0x3000

enum { ROLL_TIME = 16 };                    // for rollTimer

const AcConfig Manhole::acConfig = {
    { 0, FX32(-3), FX32(16), FX32(6) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, activeCallback
};
const ActorProfile Manhole::profile = { construct, 0xBB, 0xE9, loadResources };

void Manhole::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    Manhole& manhole = *static_cast<Manhole*>(self.owner);
    if (other.owner->actorType != ACTOR_PLAYER)
        return;
    const Player& player = *static_cast<const Player*>(other.owner);
    if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
        manhole.playerGroundPounding = true;
    else if (player.velocity.y > 0)
        manhole.playerJumping = true;
}

s32 Manhole::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 Manhole::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool Manhole::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    playerJumping = false;
    playerGroundPounding = false;
    return true;
}

s32 Manhole::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    activeSize.x = 32;
    activeSize.y = 48;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 32;
    renderSize.y = 48;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.x = LEVEL_ANGLE;
    platform.init(this, 0, 0, FX32(3), FX32(16), FX32(-16), 0, 0, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    roll = 0;
    rollAngle = 0;
    rollAmplitude = 0;
    playerJumping = false;
    playerGroundPounding = false;
    rollTimer = 0;
    playerStanding = false;
    accelV = 0;
    updateFunction = NULL;
    switchState(&Manhole::solidState, NULL);
    return 1;
}

bool Manhole::rollBackwardState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        roll = (roll & (TURN - 1)) + BACKWARD_ROLL;
        lastRotationX = rotation.x;
        rollTimer = ROLL_TIME;
    } else if (updateStep != -1) {
        fx32 speed = (roll >> 6) + 0x400;
        if (speed > 0xA00)
            speed = 0xA00;
        s32 angle = roll - speed;
        if (angle < 0)
            angle = 0;
        roll = angle;
        rotation.x = angle + LEVEL_ANGLE;
        updateRollingSound();
        lastRotationX = rotation.x;
        if (angle != 0) {
            bool jumping = false;
            bool groundPounding = false;
            if (rollTimer != 0) {
                rollTimer--;
            } else {
                groundPounding = playerGroundPounding;
                jumping = playerJumping;
            }
            if (groundPounding) {
                switchState(&Manhole::rollForwardState, NULL);
            } else if (jumping) {
                rollTimer = ROLL_TIME;
                roll = (angle & (TURN - 1)) + BACKWARD_ROLL;
            }
        } else {
            rollAmplitude = SWAY_AMPLITUDE;
            rollTimer = ROLL_TIME;
            switchState(&Manhole::solidState, NULL);
        }
    }
    return true;
}

bool Manhole::rollForwardState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        roll = (roll & (TURN - 1)) - FORWARD_ROLL;
        lastRotationX = rotation.x;
        rollTimer = ROLL_TIME;
    } else if (updateStep != -1) {
        fx32 speed = (roll >> 6) - 0x400;
        if (speed < -0x1000)
            speed = -0x1000;
        s32 angle = roll - speed;
        if (angle > 0)
            angle = 0;
        roll = angle;
        rotation.x = angle + LEVEL_ANGLE;
        updateRollingSound();
        lastRotationX = rotation.x;
        if (angle != 0) {
            bool jumping = false;
            bool groundPounding = false;
            if (rollTimer != 0) {
                rollTimer--;
            } else {
                jumping = playerJumping;
                groundPounding = playerGroundPounding;
            }
            if (jumping) {
                switchState(&Manhole::rollBackwardState, NULL);
            } else if (groundPounding) {
                rollTimer = ROLL_TIME;
                roll = (angle & (TURN - 1)) - FORWARD_ROLL;
            }
        } else {
            rollAmplitude = SWAY_AMPLITUDE;
            rollTimer = ROLL_TIME;
            switchState(&Manhole::solidState, NULL);
        }
    }
    return true;
}

inline void Manhole::startSwaying()
{
    rollTimer = ROLL_TIME;
    rollAngle = 0;
    rollAmplitude = SWAY_AMPLITUDE;
    roll = 0;
}

bool Manhole::solidState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        platform.link();
        roll = 0;
        rollAngle = 0;
        playerStanding = false;
    } else if (updateStep == -1) {
        platform.unlink();
    } else {
        if (rollTimer != 0) {
            rollTimer--;
            if (rollTimer == 0) {
                roll = 0;
            } else {
                s32 amplitude = rollAmplitude - ((rollAmplitude >> 3) + 0x10);
                if (amplitude < 0)
                    amplitude = 0;
                rollAmplitude = amplitude;
                rollAngle += 0x1000;
                roll = FX_Mul(amplitude, FX_Sin(rollAngle));
            }
        }
        rotation.x = roll + LEVEL_ANGLE;
        if (playerJumping) {
            switchState(&Manhole::rollBackwardState, NULL);
        } else {
            CollisionType contact = getPlatformCollision();
            if (contact == COLLISION_PLAYER) {
                if (!playerStanding && rollTimer == 0) {
                    startSwaying();
                    SND::playSFX(SFX_LID_STEP, &position);
                }
                playerStanding = true;
            } else if (contact == COLLISION_GROUND_POUND) {
                switchState(&Manhole::rollForwardState, NULL);
            } else {
                playerStanding = false;
            }
        }
        platform.follow();
    }
    return true;
}

void Manhole::updateRollingSound()
{
    s32 from = (s16)(lastRotationX - LEVEL_ANGLE);
    s32 to = (s16)(rotation.x - LEVEL_ANGLE);
    if (from > to) {
        s32 higher = from;
        from = to;
        to = higher;
    }
    if ((from < 0 && to >= 0) || (from <= 0 && to > 0))
        SND::playSFX(SFX_LID_ROLL, &position);
}

Manhole::CollisionType Manhole::getPlatformCollision()
{
    CollisionType contact = COLLISION_NONE;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType != ACTOR_PLAYER)
            continue;
        const Player& player = *static_cast<const Player*>(manager->owner);
        if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
            return COLLISION_GROUND_POUND;
        contact = COLLISION_PLAYER;
    }
    return contact;
}

void Manhole::updateState(void* arg)
{
    (this->*updateFunction)(arg);
}

bool Manhole::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool Manhole::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool Manhole::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* Manhole::construct()
{
    return new Manhole;
}
