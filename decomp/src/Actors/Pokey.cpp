// ov023
#include "Actors/Pokey.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_BODY = 0x5CB, FILE_HEAD = 0x5CC };

enum { OBJECT_COIN = 0x42 };
enum { COIN_SETTINGS = 5 };                 // for the coin

enum { WIGGLE_TIME = 24 };

#define PART_HEIGHT FX32(16)
#define PART_CENTER_Y FX32(8)
#define SWAY_SPEED FX32(0.25)
#define SWAY_ROTATION 0x2A0
#define DEFEATED_ROTATION 0x300
#define DEFEATED_Z FX32(384)                // in front of everything

const s16 Pokey::rotationsY[2] = { 0x1000, -0x1000 };
const CollisionMgr::PointSensor Pokey::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Pokey::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), FX32(8));
const AcConfig Pokey::acConfig = {
    { 0, 0, FX32(8), FX32(6) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_SLIDING), 0, activeCallback
};
const fx16 Pokey::heightVelocitiesX[PART_COUNT][2] = {
    { 0, 0 },
    { FX32(0.4375), FX32(-0.4375) },
    { FX32(0.375), FX32(-0.375) },
    { FX32(0.3125), FX32(-0.3125) },
    { FX32(0.25), FX32(-0.25) },
    { FX32(0.1875), FX32(-0.1875) },
    { FX32(0.125), FX32(-0.125) },
    { FX32(0.0625), FX32(-0.0625) },
    { FX32(0.03125), FX32(-0.03125) }
};
const fx32 Pokey::hitVelocities[PART_COUNT][2] = {
    { FX32(0.25), FX32(1.5) },
    { FX32(-0.5), FX32(1.875) },
    { FX32(1.125), FX32(2.625) },
    { FX32(-0.75), FX32(2.25) },
    { FX32(1.25), FX32(3) },
    { FX32(-1.125), FX32(3.375) },
    { FX32(0.5), FX32(4.125) },
    { FX32(-0.25), FX32(3.75) },
    { FX32(0.125), FX32(4.5) }
};

const ActorProfile Pokey::profile = { Pokey::construct, 0x62, 0xE8, Pokey::loadResources };

bool Pokey::isBodyPartInactive(u32 slot) const
{
    Vec3 middle = Vec3::add(position, bodyPartPositions[slot]);
    middle.y += PART_CENTER_Y;
    FxRect box = { 0, 0, FX32(8), FX32(8) };
    return Stage::isOutsidePlayerRange(middle, box, viewID) || isOutOfView(middle, box, viewID);
}

void Pokey::destroyBodyPart(ActiveCollider& collider)
{
    s32 slot = getBodyPartSlot(collider);
    if (slot == -1)
        return;
    bodyPartHitSlot = slot;
    bodyPartsDestroyed[slot] = true;
}

inline void Pokey::turnAwayFrom(fx32 overlap)
{
    if ((direction == LEFT && overlap > 0) || (direction == RIGHT && overlap < 0)) {
        direction = overlap < 0;
        if (direction != (velocity.x < 0))
            velocity.x = -velocity.x;
    }
}

void Pokey::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    Pokey& pokey = static_cast<Pokey&>(*self.owner);
    StageActor& actor = *other.owner;
    self.collisionState |= ActiveCollider::DONE;

    if (actor.actorType == ACTOR_NORMAL) {
        if (other.config.attack == ATTACK_FIREBALL)
            pokey.destroyBodyPart(self);
        return;
    }

    if (actor.actorType == ACTOR_PLAYER) {
        Player& player = static_cast<Player&>(actor);
        if (isBelowCamera(pokey.position.y, self, player.linkedPlayerID))
            return;
        if (player.isMega() && pokey.setMegaCollision(player))
            return;
        if (player.isStarman() && pokey.setStarmanCollision(player))
            return;
        if (player.getShellState() == SHELL_SLIDING) {
            if (pokey.setBlueShellCollision(player)) {
                pokey.destroyBodyPart(self);
                return;
            }
        } else if (player.getShellState() == SHELL_IDLE) {
            fx32 overlap = self.intersectionDistX[GROUP_PLAYER];
            if ((overlap > 0 && player.velH > 0) || (overlap < 0 && player.velH < 0))
                player.velH = 0;
            pokey.turnAwayFrom(overlap);
            return;
        }
        if (player.isDrillSpinning() && pokey.setSpinDrillCollision(player)) {
            pokey.destroyBodyPart(self);
            return;
        }
        if (other.config.group == GROUP_PLAYER_SPECIAL) {
            pokey.destroyBodyPart(self);
            return;
        }
        player.dealDamage(pokey, 0, FX32(4), DAMAGE_HIT);
        return;
    }

    if (actor.actorType != ACTOR_STAGE_ENTITY)
        return;
    if (other.config.attack == ATTACK_ENTITY) {
        pokey.destroyBodyPart(self);
        return;
    }
    pokey.turnAwayFrom(self.intersectionDistX[GROUP_ENTITY]);
}

s32 Pokey::getBodyPartSlot(ActiveCollider& collider) const
{
    s32 slot;
    for (slot = initialHeight - 1; slot >= 0; slot--) {
        if (&collider == &bodyPartColliders[slot])
            break;
    }
    return (s8)slot;
}

s32 Pokey::onDestroy()
{
    for (s32 i = 0; i < initialHeight; i++)
        bodyPartColliders[i].unlink();
    return 1;
}

void Pokey::onCleanupResources()
{
}

s32 Pokey::onRender()
{
    Vec3 drawn;
    Vec3s turned;
    applyFireballWiggle();
    for (s32 i = 0; i < initialHeight; i++) {
        if (hiddenBodyParts & 1 << i)
            continue;
        drawn = Vec3::add(position, bodyPartPositions[i]);
        drawn.y += PART_CENTER_Y;
        turned = rotation;
        if (i != 0)
            turned.y = bodyPartRotations[i];
        else
            turned.y += bodyPartRotations[i] >> 1;
        wrapPosition(drawn, &turned, true);
        MTX::setTranslation(Game::modelMatrix, drawn.x, drawn.y, drawn.z);
        MTX::rotate(Game::modelMatrix, turned.x, turned.y, turned.z);
        bodyPartModels[i].drawAt(Game::modelMatrix, &wiggleScale);
    }
    return 1;
}

inline void Pokey::loseBodyPart()
{
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    damaged();
}

void Pokey::onBlueShellHit()
{
    loseBodyPart();
}

void Pokey::onMegaHit()
{
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    Game::addMegaDestructionScore(linkedPlayerID, 10);
    direction = collisionDirection;
    explodeMega();
}

void Pokey::onStarmanHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    direction = collisionDirection;
    getScorePointsRegular(player->cycleStarmanScoreCombo(), 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    explode();
}

void Pokey::onSpinDrillHit()
{
    loseBodyPart();
}

// A fireball that hits the head leaves a coin.
void Pokey::onFireballHit()
{
    if (bodyPartHitSlot == 0) {
        Vec3 place = Vec3::add(position, bodyPartPositions[bodyPartHitSlot]);
        place.x &= Game::wrapX;
        Actor* coin = Actor::spawnActor(OBJECT_COIN, COIN_SETTINGS, &place, NULL, NULL, NULL);
        if (coin != NULL)
            coin->position.x -= FX32(8);
    }
    loseBodyPart();
}

void Pokey::onEntityHit()
{
    damaged();
}

void Pokey::damaged()
{
    if (bodyPartHitSlot == 0) {
        direction = collisionDirection;
        explode();
        return;
    }

    s32 remaining = 0;
    s32 above = 0;                          // of those
    for (s32 i = 0; i < initialHeight; i++) {
        if (i == bodyPartHitSlot) {
            bodyPartColliders[i].unlink();
            removedBodyParts |= 1 << i;
            bodyPartVelocities[i].x = directionalDefeatedHVelocity[collisionDirection];
            bodyPartVelocities[i].y = FX32(3);
            fallingBodyParts |= 1 << i;
        } else if (!isRemoved(i)) {
            remaining++;
            if (i < bodyPartHitSlot)
                above++;
        }
    }
    velocity.x = heightVelocitiesX[remaining - 1][direction];

    // Those above jump up, the highest one the most.
    s32 height = 0;
    for (s32 i = 0; i < initialHeight; i++) {
        if (isRemoved(i))
            continue;
        height++;
        if (i < bodyPartHitSlot) {
            if (!(fallingBodyParts & 1 << i)) {
                bodyPartVelocities[i].x = 0;
                bodyPartVelocities[i].y = (above - 1 - i) * FX32(0.25) + FX32(3.25);
            }
        } else {
            bodyPartVelocities[i].x = 0;
            bodyPartVelocities[i].y = 0;
        }
        fallingBodyParts |= 1 << i;
    }

    s32 count = 0;
    for (s32 i = 0; i < initialHeight; i++) {
        if (isRemoved(i))
            continue;
        count++;
        bodyPartPositionsY[i] = position.y + (height - count) * PART_HEIGHT;
    }
}

void Pokey::updateFireballWiggle()
{
    for (s32 i = 0; i < initialHeight; i++) {
        if (bodyPartColliders[i].collidedGroups & AC_BIT(GROUP_FIREBALL)) {
            wiggleTimer = WIGGLE_TIME;
            wiggleFactor = FX32(1);
            break;
        }
    }
    if (wiggleTimer == 0)
        return;
    wiggleTimer--;
    if (wiggleTimer & 4)
        wiggleFactor += FX32(0.0625);
    else
        wiggleFactor -= FX32(0.0625);
}

bool Pokey::updateMain()
{
    updateState(NULL);
    for (s32 i = 0; i < initialHeight; i++) {
        bodyPartColliders[i].config.rect.x = bodyPartPositions[i].x;
        bodyPartColliders[i].config.rect.y = bodyPartPositions[i].y + PART_CENTER_Y;
        bodyPartColliders[i].clearCollision();
        if (!isRemoved(i)) {
            hiddenBodyParts &= ~(1 << i);
            hiddenBodyParts &= activeBodyParts;
        }
        if (isBodyPartInactive(i))
            hiddenBodyParts |= 1 << i;
    }
    if (hiddenBodyParts == activeBodyParts)
        destroy(permanentDestroy);
    return true;
}

// The parts fly away, each on its own. To move one, it lends it its position and its velocity.
inline bool Pokey::updateScattered()
{
    rotation.y += DEFEATED_ROTATION;
    applyVelocity();
    updateVerticalVelocity();
    for (s32 i = 0; i < initialHeight; i++) {
        Vec3 ownPosition = position;
        Vec3 ownVelocity = velocity;
        position = Vec3::add(position, bodyPartPositions[i]);
        velocity.x = bodyPartVelocities[i].x;
        velocity.y = bodyPartVelocities[i].y;
        velocity.z = 0;
        applyVelocity();
        updateVerticalVelocity();
        bodyPartVelocities[i].x = velocity.x;
        bodyPartVelocities[i].y = velocity.y;
        bodyPartPositions[i] = Vec3::sub(position, ownPosition);
        velocity = ownVelocity;
        position = ownPosition;
        if (isRemoved(i))
            hiddenBodyParts &= ~(1 << i);
        if (isBodyPartInactive(i))
            hiddenBodyParts |= 1 << i;
    }
    if (hiddenBodyParts == activeBodyParts)
        destroy(permanentDestroy);
    return true;
}

bool Pokey::updateDefeatedMega()
{
    return updateScattered();
}

bool Pokey::updateDefeated()
{
    return updateScattered();
}

inline void Pokey::scatterBodyParts()
{
    for (s32 i = 0; i < initialHeight; i++) {
        if (isRemoved(i))
            continue;
        removedBodyParts |= 1 << i;
        bodyPartColliders[i].unlink();
        bodyPartVelocities[i].x = velocity.x + hitVelocities[i][0];
        bodyPartVelocities[i].y = velocity.y + hitVelocities[i][1];
    }
}

void Pokey::explodeMega()
{
    permanentDestroy = true;
    rotation.y = unitDirection[direction] * 0x4000;
    velocity.x = directionalDefeatedHVelocity[direction];
    velocity.y = FX32(2);
    velocity.z = 0;
    scatterBodyParts();
    collisionMgr.collisionResult = CollisionMgr::NOTHING;
    updateStateID = UPDATE_DEFEATED_MEGA;
    SND::playSFX(SFX_MEGA_HIT, &position);
    position.z = DEFEATED_Z;
}

void Pokey::explode()
{
    permanentDestroy = true;
    position.z = DEFEATED_Z;
    updateStateID = UPDATE_DEFEATED;
    velocity.x = directionalDefeatedHVelocity[direction] / 2;
    velocity.y = FX32(3);
    velocity.z = 0;
    scatterBodyParts();
}

s32 Pokey::onCreate()
{
    initialHeight = (settings & SETTING_HEIGHT) + 2;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    centerOffset.x = 0;
    centerOffset.y = initialHeight << 3;    // as the game has it: pixels, not fx32
    centerOffset.z = 0;
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    accelV = FX32(-0.1875);
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    direction = getHorizontalDirectionToPlayer(position);
    velocity.x = heightVelocitiesX[initialHeight - 1][direction];
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    for (s32 i = 0; i < initialHeight; i++) {
        fx32 y = (initialHeight - 1 - i) * PART_HEIGHT;
        bodyPartPositions[i].x = 0;
        bodyPartPositions[i].y = y;
        bodyPartPositions[i].z = 0;
        currentAcConfig = acConfig;
        currentAcConfig.rect.y = y;
        bodyPartColliders[i].init(this, currentAcConfig, LAYER_FRONT);
        if (i == 0) {
            bodyPartColliders[0].config.rect.halfWidth = FX32(4);
            bodyPartColliders[0].config.rect.halfHeight = FX32(4);
        }
        bodyPartColliders[i].link();
        removedBodyParts = 0;
        hiddenBodyParts = 0;
        activeBodyParts |= 1 << i;
        bodyPartWiggleTimers[i] = 8 + i * 4;
    }
    switchState(&Pokey::mainState, NULL);
    return 1;
}

inline void Pokey::turnAround()
{
    direction ^= 1;
    velocity.x = -velocity.x;
}

bool Pokey::mainState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (fallingBodyParts == removedBodyParts) {
            applyMovement();
            updateVerticalVelocity();
        }

        s32 above = 0;                      // the part that lies on this one
        for (s32 i = 0; i < initialHeight; i++) {
            bodyPartWiggleTimers[i]++;
            bool back = bodyPartWiggleTimers[i] & 0x10;
            bodyPartPositions[i].x += back ? -SWAY_SPEED : SWAY_SPEED;
            if (!isRemoved(i))
                bodyPartRotations[i] += back ? -SWAY_ROTATION : SWAY_ROTATION;
            if (!(fallingBodyParts & 1 << i))
                continue;

            bodyPartPositionsY[i] += lastStep.y;
            Vec3 ownPosition = position;
            Vec3 ownVelocity = velocity;
            position = Vec3::add(position, bodyPartPositions[i]);
            velocity.x = bodyPartVelocities[i].x;
            velocity.y = bodyPartVelocities[i].y;
            velocity.z = 0;
            applyVelocity();
            updateVerticalVelocity();
            if (!isRemoved(i)) {
                if (position.y <= bodyPartPositionsY[i]) {
                    position.y = bodyPartPositionsY[i];
                    fallingBodyParts &= ~(1 << i);
                } else if (i != 0) {
                    fx32 aboveY = ownPosition.y + bodyPartPositions[above].y;
                    if (position.y + PART_HEIGHT > aboveY) {
                        position.y = aboveY - PART_HEIGHT;
                        bodyPartVelocities[i].y = 0;
                        bodyPartVelocities[above].y = FX32(1);
                        fallingBodyParts |= 1 << above;
                    }
                }
                above = i;
            }
            bodyPartVelocities[i].x = velocity.x;
            bodyPartVelocities[i].y = velocity.y;
            bodyPartPositions[i] = Vec3::sub(position, ownPosition);
            velocity = ownVelocity;
            position = ownPosition;
        }

        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            for (s32 i = initialHeight - 1; i > 0; i--) {
                if (!isRemoved(i) && !(fallingBodyParts & 1 << i)) {
                    Vec3 place = Vec3::add(position, bodyPartPositions[i]);
                    Particle::Handler::createSandSmoke(place.x, place.y, place.z);
                    break;
                }
            }
            groundHit = true;
            velocity.y = 0;
        } else if (groundHit) {             // it doesn't walk over edges
            groundHit = false;
            position = lastPosition;
            turnAround();
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING)
            turnAround();
        Math::stepFx(rotation.y, rotationsY[getHorizontalDirectionToPlayer(position)], (s16)0x100);
    }
    return true;
}

bool Pokey::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&Pokey::mainState, NULL);
    return (this->*updateFunction)(arg);
}

bool Pokey::switchState(StateFunction function, void* arg)
{
    if (updateFunction != function) {
        if (isSet(updateFunction)) {
            updateStep = -1;
            (this->*updateFunction)(arg);
        }
        lastUpdateFunction = updateFunction;
        updateFunction = function;
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

bool Pokey::onPrepareResources()
{
    if (!bodyPartModels[0].create(FS::Cache::getFile(FILE_HEAD), 0, 0))
        return false;
    for (s32 i = 1; i < initialHeight; i++) {
        if (!bodyPartModels[i].create(FS::Cache::getFile(FILE_BODY), 0, 0))
            return false;
    }
    return true;
}

bool Pokey::loadResources()
{
    FS::Cache::loadFile(FILE_HEAD, false);
    FS::Cache::loadFile(FILE_BODY, false);
    return true;
}

Object* Pokey::construct()
{
    return new Pokey;
}
