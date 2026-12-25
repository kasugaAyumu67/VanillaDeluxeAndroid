// ov027
#include "Actors/Swoop.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_FLYING_ANIMATION = 0x4B7,
    FILE_FLYING_MODEL = 0x4B8,
    FILE_HANGING_ANIMATION = 0x4B9,
    FILE_HANGING_MODEL = 0x4BA
};

enum { SFX_FLY = 0xA5 };

#define CEILING_HEIGHT FX32(17)             // above its position
#define DEFEATED_GRAVITY FX32(-0.1875)
#define STOMP_JUMP_VELOCITY FX32(0.28125)

enum { SIGHT_WIDTH = 80 };                  // pixels to each side

const fx32 Swoop::velocitiesX[2] = { FX32(1), FX32(-1) };
const AcConfig Swoop::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const AcConfig Swoop::bigAcConfig = {
    { 0, FX32(12), FX32(12), FX32(12) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile Swoop::profile = { Swoop::construct, 0x5A, 0x7E, Swoop::loadResources };

inline bool Swoop::isUnderCeiling() const
{
    return CollisionMgr::getSolidTileType(position.x, position.y + CEILING_HEIGHT) != TILE_EMPTY;
}

inline bool Swoop::isShakenBy(s32 playerID, u32 collisionTypes) const
{
    return (Stage::globalCollisionTrigger & collisionTypes) != 0
        && (1 << viewID & Stage::megaGroundPoundViews[playerID]) != 0;
}

inline void Swoop::drop(s32 distanceX, const Player& player)
{
    direction = getDirectionOf(distanceX);
    targetPlayerID = player.linkedPlayerID;
    switchState(&Swoop::dropState);
}

bool Swoop::hurt(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return false;
    u8 side = isInFrontOfTarget(player);
    manualTimerA = 2;
    shownRotationY = rotation.y;
    if ((isInState(&Swoop::swoopState) || isInState(&Swoop::leaveState)) && direction != side)
        shownRotationY = directionalRotationY[side];
    return true;
}

s32 Swoop::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    u32 size = settings;
    if (manualTimerA != 0)
        angle.y = shownRotationY;
    applyFireballWiggle();
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    // It turns around its middle, which is twice as far away in a big one.
    fx32 centerY = FX32(8) << size;
    fx32 centerZ = FX32(-4) << size;
    MTX::translate(Game::modelMatrix, 0, 0, centerZ);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::translate(Game::modelMatrix, 0, 0, -centerZ);
    MTX::translate(Game::modelMatrix, 0, centerY, 0);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::translate(Game::modelMatrix, 0, -centerY, 0);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    getModel().drawAt(Game::modelMatrix, &wiggleScale);
    return 1;
}

bool Swoop::updateMain()
{
    updateState();
    destroyInactive(0);
    countDown(manualTimerA);
    return true;
}

s32 Swoop::onCreate()
{
    if (!isUnderCeiling())
        return 0;
    modelID = MODEL_HANGING;
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    if (settings & SETTING_BIG) {
        scale.x = FX32(2);
        scale.y = FX32(2);
        scale.z = FX32(2);
        activeCollider.init(this, bigAcConfig, 0);
        centerOffset.x = 0;
        centerOffset.y = FX32(16);
        centerOffset.z = 0;
    } else {
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        activeCollider.init(this, acConfig, 0);
        centerOffset.x = 0;
        centerOffset.y = FX32(8);
        centerOffset.z = 0;
    }
    activeCollider.link();
    rotation.x = -0x8000;
    rotation.y = -0x8000;
    rotation.z = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    switchState(&Swoop::hangState);
    return 1;
}

bool Swoop::onPrepareResources()
{
    void* hangingFile = FS::Cache::getFile(FILE_HANGING_MODEL);
    if (!models[MODEL_HANGING].create(hangingFile, FS::Cache::getFile(FILE_HANGING_ANIMATION), 0, 0, 0))
        return false;
    void* flyingFile = FS::Cache::getFile(FILE_FLYING_MODEL);
    return models[MODEL_FLYING].create(flyingFile, FS::Cache::getFile(FILE_FLYING_ANIMATION), 0, 0, 0);
}

// Past the player it flies up and away.
bool Swoop::leaveState()
{
    if (updateStep == 0) {
        getModel().init(0, FrameCtrl::LOOPING, FX32(1), 0);
        targetVelV = FX32(1);
        accelV = FX32(-0.015625);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocityClamped();
        applyVelocity();
        getModel().frameController.update();
    }
    return true;
}

bool Swoop::swoopState()
{
    s8 step = updateStep;
    Player* player = Game::getPlayer(targetPlayerID);
    if (step == 0) {
        modelID = MODEL_FLYING;
        getModel().init(0, FrameCtrl::LOOPING, FX32(0.75), 0);
        targetVelocity.x = velocitiesX[direction];
        velocity.y = FX32(-2);
        targetVelV = 0;
        accelV = FX32(-0.0625);
        accelH = FX32(0.0625);
        updateStep++;
    } else if (step != -1) {
        updateHorizontalVelocity();
        updateVerticalVelocityClamped();
        applyVelocity();
        if (rotation.y != directionalRotationY[direction]) {
            rotation.y += directionalRotationYVelocity[direction] << 2;
        } else {
            u16 tilt = rotation.x - 0x800;          // upright again, from upside down
            if (tilt > 0x8000)
                tilt = 0;
            rotation.x = tilt;
            if (rotation.x == 0 && velocity.y == 0) {
                u8 side = getDirectionOf(player->getCenterX() - getCenterX());
                if (side != direction)
                    switchState(&Swoop::leaveState);
            }
        }
        getModel().frameController.update();
    }
    return true;
}

bool Swoop::dropState()
{
    s8 step = updateStep;
    Player* player = Game::getPlayer(targetPlayerID);
    if (step == 0) {
        SND::playSFX(SFX_FLY, &position);
        targetVelV = FX32(-2);
        updateStep++;
    } else if (step != -1) {
        updateVerticalVelocityClamped();
        applyVelocity();
        if (player != NULL && player->position.y - position.y > FX32(-32))
            switchState(&Swoop::swoopState);
        rotation.y += directionalRotationYVelocity[direction] << 2;
    }
    return true;
}

bool Swoop::hangState()
{
    if (updateStep == 0) {
        getModel().init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    s32 distanceX;
    s32 distanceY;
    Player* player = getClosestPlayer(&distanceX, &distanceY);
    if (!isUnderCeiling()) {                        // the block it hung from is gone
        direction = getDirectionOf(distanceX) ^ 1;
        getScorePointsRegular(1, 0, FX32(24), player->linkedPlayerID);
        SND::playSFX(SFX_HIT, &position);
        targetVelocity.y = FX32(-4);
        knockOff(0, DEFEATED_GRAVITY);
        return true;
    }
    if (isShakenBy(0, COLLISION_GROUND_POUND_0 | COLLISION_AIR_GROUND_POUND_0)
        || isShakenBy(1, COLLISION_GROUND_POUND_1 | COLLISION_AIR_GROUND_POUND_1)) {
        drop(distanceX, *player);
        return true;
    }
    if (player != NULL && distanceY < 0 && MATH_ABS(distanceX) < SIGHT_WIDTH)
        drop(distanceX, *player);
    getModel().frameController.update();
    return true;
}

void Swoop::onStomped()
{
    activeCollider.unlink();
    defeat(0, 0, DEFEATED_GRAVITY, 0);
}

void Swoop::damagePlayer(ActiveCollider& self, Player& player)
{
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL) {
            linkedPlayerID = player.linkedPlayerID;
            collisionType |= COLLISION_STOMP;
        }
        return;
    }
    if (player.getShellState() != SHELL_IDLE)
        hurt(player);
}

bool Swoop::updateState()
{
    return (this->*updateFunction)();
}

bool Swoop::switchState(StateFunction function)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool Swoop::loadResources()
{
    FS::Cache::loadFile(FILE_FLYING_MODEL, false);
    FS::Cache::loadFile(FILE_HANGING_MODEL, false);
    FS::Cache::loadFile(FILE_FLYING_ANIMATION, false);
    FS::Cache::loadFile(FILE_HANGING_ANIMATION, false);
    return true;
}

Object* Swoop::construct()
{
    return new Swoop;
}
