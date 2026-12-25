// ov038
#include "Actors/Crowber.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x4EC,
    FILE_MODEL = 0x4ED
};

enum { SFX_CROWBER_STOMP = 0x6F };
enum { FEATHERS_1 = 0x9D, FEATHERS_2 = 0x9E };      // particles

#define ANGLE(angle) ((u32)(angle) << 12)           // of turnAngle and diveAngle

#define STOMP_VELOCITY FX32(0.28125)
#define GRAVITY FX32(-0.1875)
#define PASS_DISTANCE FX32(32)              // past the middle of the picture
#define DIVE_PASS_DISTANCE FX32(16)         // past the player
#define DIVE_HEIGHT FX32(40)                // above the player, at least
#define CIRCLE_VELOCITY_Y FX32(0.375)
#define TURN_ROLL (-0x4000)
#define DIVE_ROLL 0x1C000                   // more than once around

const s16 Crowber::rotationsY[2] = { 0x3000, -0x3000 };
const fx32 Crowber::riseVelocitiesX[2] = { FX32(2), FX32(-2) };
const fx32 Crowber::approachVelocitiesX[2] = { FX32(2), FX32(-2) };
const fx32 Crowber::turnVelocities[2] = { FX32(3), FX32(-3) };
const s16 Crowber::diveVelocitiesY[HEIGHT_COUNT] = { 0x1800, 0x1B6D, 0x1EDA, 0x2247, 0x25B4, 0x2921, 0x2C8E, 0x2FFB };
const s16 Crowber::diveTurnSpeeds[HEIGHT_COUNT] = { 256, 192, 160, 128, 96, 80, 72, 64 };
const s16 Crowber::diveSpeeds[HEIGHT_COUNT] = { 640, 544, 496, 456, 432, 416, 400, 386 };
const AcConfig Crowber::acConfig = {
    { 0, 0, FX32(8), FX32(4) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile Crowber::profile = { Crowber::construct, 0x94, 0xAC, Crowber::loadResources };

inline void Crowber::loseFeathers()
{
    Vec3 place(Vec3::add(position, centerOffset));
    Particle::Handler::createParticle(FEATHERS_1, place);
    Particle::Handler::createParticle(FEATHERS_2, place);
}

inline void Crowber::setCircleVelocity(u16 angle)
{
    velocity.x = FX_Mul(velH, FX_CosIdx(angle));
    velocity.y = FX_Mul(FX_SinIdx(angle), CIRCLE_VELOCITY_Y);
}

s32 Crowber::onDestroy()
{
    return 1;
}

void Crowber::onCleanupResources()
{
}

s32 Crowber::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    applyFireballWiggle();
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return 1;
}

void Crowber::onGroundPound()
{
    StageEntity::onGroundPound();
    loseFeathers();
}

void Crowber::onStomped()
{
    direction = collisionDirection;
    defeat(unitDirection[direction] * FX32(0.5), 0, GRAVITY, 0);
}

void Crowber::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    loseFeathers();
}

void Crowber::damagePlayer(ActiveCollider& self, Player& player)
{
    u8 hitDirection = getDirectionOf(activeCollider.intersectionDistX[GROUP_PLAYER]);
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL) {
            linkedPlayerID = player.linkedPlayerID;
            collisionDirection = hitDirection;
            collisionType |= COLLISION_STOMP;
        }
        return;
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

bool Crowber::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 Crowber::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(0.75);
    scale.y = FX32(0.75);
    scale.z = FX32(0.75);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = rotationsY[direction];
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    stompSFX = SFX_CROWBER_STOMP;
    colliderConfig = acConfig;
    activeCollider.init(this, colliderConfig, 0);
    activeCollider.link();
    switchState(&Crowber::approachState);
    return 1;
}

bool Crowber::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Crowber::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

bool Crowber::leaveState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(1.5), 0);
        velH = turnVelocities[direction];
        updateStep++;
    } else if (updateStep != -1) {
        turnAngle += ANGLE(0x100);
        if (turnAngle > ANGLE(0x10000))
            turnAngle = ANGLE(0x10000);
        setCircleVelocity(turnAngle >> 12);
        applyVelocity();
        position.x += Stage::cameraSpeed[targetPlayerID].x;
        rotation.y = rotationsY[direction] + (turnAngle >> 12);
        if (rotation.z != 0)
            Math::lerp(rotation.z, 0, 16, 0x400);
        model.update();
    }
    return true;
}

bool Crowber::riseState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(2), 0);
        targetVelocity.x = riseVelocitiesX[direction];
        targetVelV = FX32(4);
        accelV = FX32(-0.1875);             // towards targetVelV: up
        updateStep++;
    } else if (updateStep != -1) {
        position.x += Stage::cameraSpeed[targetPlayerID].x;
        applyVelocity();
        updateHorizontalVelocity();
        updateVerticalVelocityClamped();
        Math::lerp(rotation.x, Math::atan2(-(velocity.y - FX32(1)), velocity.x * unitDirection[direction]), 8, 0x400);
        s16 targetRotation = rotationsY[direction];
        if (rotation.y != targetRotation)
            Math::lerp(rotation.y, targetRotation, 16, 0x400);
        if (rotation.z != 0)
            Math::lerp(rotation.z, 0, 16, 0x400);
        model.update();
    }
    return true;
}

bool Crowber::diveState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_DIVE, FrameCtrl::ONCE, FX32(0.5), 0);
        height = (position.y - target.y - FX32(48)) >> 16;
        if ((s16)height < 0)
            height = 0;
        else if (height > HEIGHT_COUNT - 1)
            height = HEIGHT_COUNT - 1;
        diveAngle = 0;
        rollLeft = DIVE_ROLL;
        updateStep++;
    } else if (updateStep != -1) {
        const Vec3& playerPosition = Game::getPlayer(targetPlayerID)->position;
        if (turnAngle < ANGLE(0x10000))
            turnAngle += ANGLE(diveTurnSpeeds[height]);
        diveAngle += ANGLE(diveSpeeds[height]);
        if (diveAngle > ANGLE(0x8000))
            diveAngle = ANGLE(0x8000);
        if (rollLeft != 0) {
            rollLeft -= 0x800;
            rotation.z -= 0x800;
        }
        velocity.x = FX_Mul(velH, FX_Cos(turnAngle >> 12));
        velocity.y = FX_Mul(-diveVelocitiesY[height], FX_Sin(diveAngle >> 12));
        position.x += Stage::cameraSpeed[targetPlayerID].x;
        applyVelocity();
        Math::stepFx<s16>(rotation.y, Math::atan2(velocity.x, -velocity.y), 0x200);
        Math::stepFx<s16>(rotation.x, Math::atan2(-velocity.y, velocity.x * unitDirection[direction]), 0x200);
        if ((direction == RIGHT && position.x > playerPosition.x + DIVE_PASS_DISTANCE)
                || (direction != RIGHT && position.x < playerPosition.x - DIVE_PASS_DISTANCE)) {
            switchState(&Crowber::riseState);
            return true;
        }
        model.update();
    }
    return true;
}

bool Crowber::turnState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_TURN, FrameCtrl::LOOPING, FX32(0.5), 0);
        velH = approachVelocitiesX[direction];
        turnAngle = 0;
        updateStep++;
    } else if (updateStep != -1) {
        turnAngle += ANGLE(0x100);
        Math::stepFx<fx32>(velH, turnVelocities[direction], FX32(0.0078125));
        velocity.x = FX_Mul(velH, FX_CosIdx(turnAngle >> 12));
        velocity.y = FX_Mul(FX_SinIdx(turnAngle >> 12), CIRCLE_VELOCITY_Y);
        applyVelocity();
        position.x += Stage::cameraSpeed[targetPlayerID].x;
        if (turnAngle >= ANGLE(0xC000)) {
            target = Game::getPlayer(targetPlayerID)->position;
            if (target.y + DIVE_HEIGHT <= position.y)
                switchState(&Crowber::diveState);
            else
                switchState(&Crowber::leaveState);
            return true;
        }
        rotation.y = rotationsY[direction] + (turnAngle >> 12);
        if (rotation.z != TURN_ROLL && Math::lerp(rotation.z, TURN_ROLL, 64, 0x200, 0x40) == 0)
            rotation.z = TURN_ROLL;
        model.update();
    }
    return true;
}

bool Crowber::approachState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(1.5), 0);
        velocity.x = approachVelocitiesX[direction];
        velocity.y = 0;
        velocity.z = 0;
        updateStep++;
    } else if (updateStep != -1) {
        s8 playerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
        applyVelocity();
        position.x += Stage::cameraSpeed[playerID].x;
        fx32 middle = Stage::getCameraCenterX(playerID);
        if ((direction == RIGHT && position.x > middle + PASS_DISTANCE)
                || (direction != RIGHT && position.x < middle - PASS_DISTANCE)) {
            targetPlayerID = playerID;
            switchState(&Crowber::turnState);
            return true;
        }
        model.update();
    }
    return true;
}

bool Crowber::updateState()
{
    return (this->*updateFunction)();
}

bool Crowber::switchState(StateFunction function)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    prevUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

Object* Crowber::construct()
{
    return new Crowber;
}
