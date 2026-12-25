// ov035
#include "Actors/Skeeter.hpp"
#include "Actors/SkeeterBomb.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x4CE,
    FILE_MODEL = 0x4CF
};

enum { SFX_SKEETER_STOMP = 0x6F };

enum {
    ANIMATION_SKATE = 0,
    ANIMATION_TURN = 2,
    ANIMATION_ATTACK = 4
};

enum { NODE_BODY = 1 };

enum {
    BOMB_DELAY = 48,
    BOMB_FRAME = 69                         // of ANIMATION_ATTACK: it lets the bomb go
};

#define SIZE 0xA3C
#define STOMP_VELOCITY FX32(0.28125)
#define SPEED_LIMIT FX32(6)

const fx32 Skeeter::velocitiesX[2] = { FX32(4), FX32(-4) };
const fx32 Skeeter::fastVelocitiesX[2] = { FX32(6), FX32(-6) };
const CollisionMgr::PointSensor Skeeter::sideSensor(CollisionMgr::SENSOR_POINT, FX32(20), FX32(8));
const AcConfig Skeeter::acConfig = {
    { 0, FX32(6), FX32(10), FX32(6) }, GROUP_CHASER, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile Skeeter::profile = { construct, SKEETER, 0x66, loadResources };

inline void Skeeter::burst(const Vec3& center)
{
    Particle::Handler::createSmokePuff(center);
    Base::destroy();
}

inline bool Skeeter::isOffScreen(s8 playerID) const
{
    fx32 left = Stage::cameraX[playerID];
    return position.x < left || position.x > left + Stage::cameraWidth[playerID];
}

void Skeeter::onBlockHit()
{
}

bool Skeeter::skipRender()
{
    FxRect box = getBoxAround(activeSize);
    invisible = Stage::isOutsideCamera(position, box, Game::localPlayerID);
    return false;
}

void Skeeter::onBlueShellHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    Vec3 center = getCenter();
    activeCollider.unlink();
    getScorePointsRegular(player->cycleBlueShellScoreCombo(), centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_HIT, &center);
    spawnCoin();
    burst(center);
}

void Skeeter::onMegaHit()
{
    Game::getPlayer(linkedPlayerID);
    Vec3 center = getCenter();
    activeCollider.unlink();
    getScorePointsRegular(1, centerOffset.x, centerOffset.y, linkedPlayerID);
    Game::addMegaDestructionScore(linkedPlayerID, 10);
    SND::playSFX(SFX_MEGA_HIT, &center);
    burst(center);
}

void Skeeter::onMegaKicked()
{
    onMegaHit();
}

void Skeeter::onStarmanHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    Vec3 center = getCenter();
    activeCollider.unlink();
    getScorePointsRegular(player->cycleStarmanScoreCombo(), centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_HIT, &center);
    spawnCoin();
    burst(center);
}

void Skeeter::onEntityHit()
{
    Vec3 center(position);
    activeCollider.unlink();
    center.x += centerOffset.x;
    center.y += centerOffset.y;
    burst(center);
}

void Skeeter::onFireballHit()
{
    Vec3 center = getCenter();
    activeCollider.unlink();
    spawnCoin();
    getScorePointsRegular(1, centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_HIT, &center);
    burst(center);
}

void Skeeter::onStomped()
{
    Vec3 center = getCenter();
    activeCollider.unlink();
    burst(center);
}

void Skeeter::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.getShellState() == SHELL_IDLE)
        return;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL) {
            linkPlayer(player.linkedPlayerID);
            collisionType |= COLLISION_STOMP;
        }
        return;
    }
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

bool Skeeter::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    SkeeterBomb::loadResources();
    return true;
}

Player* Skeeter::findPlayer(fx32* distanceX, fx32* distanceY)
{
    Player* player = getClosestPlayer(NULL, NULL);
    fx32 aheadX = player->getCenterX() + (player->velocity.x << 6);
    if (distanceX != NULL)
        *distanceX = aheadX - position.x;
    if (distanceY != NULL)
        *distanceY = player->getCenterY() - getCenterY();
    return player;
}

bool Skeeter::attackState()
{
    if (updateStep == 0) {
        Stage::exclusiveFlag = true;
        model.init(ANIMATION_ATTACK, FrameCtrl::ONCE, FX32(1), 0);
        model.setFrame(0);
        bombDelay = BOMB_DELAY;
        updateStep++;
        return true;
    }
    if (updateStep == -1) {
        Stage::exclusiveFlag = false;
        return true;
    }

    model.update();
    if (!model.finished()) {
        if (model.frameController.currentFrame == FX32(BOMB_FRAME)) {
            Vec3 below(position.x, position.y - FX32(8), position.z);
            Actor::spawnActor(SkeeterBomb::SKEETER_BOMB, 0, &below, NULL, NULL, NULL);
            bombCount++;
        }
    } else if (settings & SETTING_STILL) {
        if (bombDelay != 0) {
            bombDelay--;
        } else {
            bombDelay = BOMB_DELAY;
            model.setFrame(0);
        }
    } else {
        fx32 distanceX, distanceY;
        bool offScreen = isOffScreen(findPlayer(&distanceX, &distanceY)->linkedPlayerID);
        if (hitWall) {
            switchState(&Skeeter::skateState);
        } else {
            u8 way;
            if (offScreen || distanceY <= 0)
                way = getDirectionOf(distanceX);
            else
                way = Net::getRandomBelow(2);
            if (direction == way)
                switchState(&Skeeter::skateState);
            else
                switchState(&Skeeter::turnState);
        }
    }
    return true;
}

bool Skeeter::turnState()
{
    fx32 distanceX, distanceY;
    findPlayer(&distanceX, &distanceY);
    if (updateStep == 0) {
        model.init(ANIMATION_TURN, FrameCtrl::LOOPING, FX32(0.5), 0);
        direction ^= 1;
        velocity.x = 0;
        updateStep++;
    } else if (updateStep != -1) {
        rotation.y += directionalRotationYVelocity[direction];
        if (rotation.y != directionalRotationY[direction]) {
            model.update();
        } else if (hitWall) {
            if (Stage::exclusiveFlag)
                switchState(&Skeeter::skateState);
            else
                switchState(&Skeeter::attackState);
        } else if (distanceY <= 0 && direction != getDirectionOf(distanceX)) {
            switchState(&Skeeter::turnState);
        } else {
            switchState(&Skeeter::skateState);
        }
    }
    return true;
}

bool Skeeter::skateState()
{
    fx32 distanceX, distanceY;
    Player* player = findPlayer(&distanceX, &distanceY);
    bool offScreen = isOffScreen(player->linkedPlayerID);
    if (updateStep == 0) {
        model.init(ANIMATION_SKATE, FrameCtrl::ONCE, FX32(1), 0);
        model.setFrame(0);
        if (distanceY > 0) {
            velocity.x = unitDirection[direction] * FX32(2);
            accelH = FX32(0.03125);
        } else if (offScreen) {
            velocity.x = fastVelocitiesX[direction] + player->velocity.x;
            accelH = 0x110;
        } else {
            velocity.x = velocitiesX[direction] + player->velocity.x;
            accelH = (Net::getRandomBelow(17) << 4) + 0x100;
        }
        if (MATH_ABS(velocity.x) > SPEED_LIMIT)
            velocity.x = fastVelocitiesX[direction];
        targetVelocity.x = 0;
        bombCount = 0;
        hitWall = false;
        updateStep++;
    } else if (updateStep != -1) {
        if (position.y == lastPosition.y) {         // not while the water rises or falls
            updateHorizontalVelocity();
            position.x += velocity.x;
            if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0) != CollisionMgr::NOTHING) {
                hitWall = true;
                velocity.x = 0;
            }
        }
        model.update();
        if (model.finished() && velocity.x == 0) {
            if (hitWall) {
                switchState(&Skeeter::turnState);
            } else if (offScreen) {
                if (direction != getDirectionOf(distanceX))
                    switchState(&Skeeter::turnState);
                else
                    switchState(&Skeeter::skateState);
            } else {
                if (Stage::exclusiveFlag)
                    switchState(&Skeeter::skateState);
                else
                    switchState(&Skeeter::attackState);
            }
        }
    }
    return true;
}

bool Skeeter::updateMain()
{
    position.y = Stage::liquidPosition[Game::localPlayerID];
    updateState();
    activeCollider.config.rect.x = bodyOffset.x;
    activeCollider.config.rect.y = bodyOffset.y + FX32(4);
    if (settings & SETTING_FOLLOWS_VIEW)
        destroyInactive(INACTIVE_IN_VIEW);
    else
        destroyInactive(0);
    return true;
}

s32 Skeeter::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    model.setSkipped(invisible);
    model.drawAt(Game::modelMatrix, &scale);
    model.getNodePosition(NODE_BODY, bodyOffset);
    bodyOffset -= position;
    return true;
}

void Skeeter::onCleanupResources()
{
    if (model.animID == ANIMATION_ATTACK)
        Stage::exclusiveFlag = false;
}

s32 Skeeter::onDestroy()
{
    return true;
}

bool Skeeter::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return true;
}

s32 Skeeter::onCreate()
{
    if (settings & SETTING_ONLY_ONE && (s32)getActorCount(SKEETER) >= 2)
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 768;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 24;
    renderSize.x = 48;
    renderSize.y = 48;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    position.y = Stage::liquidPosition[Game::localPlayerID];
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    collisionMgr.init(this, NULL, NULL, &sideSensor, NULL);
    stompSFX = SFX_SKEETER_STOMP;
    bombCount = 0;
    if (settings & SETTING_STILL)
        switchState(&Skeeter::attackState);
    else
        switchState(&Skeeter::skateState);
    return true;
}

bool Skeeter::updateState()
{
    return (this->*updateFunction)();
}

bool Skeeter::switchState(StateFunction function)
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

Object* Skeeter::construct()
{
    return new Skeeter;
}
