// ov042
#include "Actors/BulletBill.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

enum {
    FILE_MODEL = FS_EXT_FILE_ID(0x56F, 0xC70A),
    FILE_BANZAI_MODEL = 0x58B
};

enum { OBJECT_ITEM = 0x1F };

#define STOMP_VELOCITY FX32(0.28125)
#define FLIGHT_Z FX32(192)                  // once it is out of its blaster

const s16 BulletBill::rotationsY[2] = { 0x4000, -0x4000 };
const s16 BulletBill::bulletRollSteps[2] = { 0x100, 0x200 };
const s16 BulletBill::bulletRollTargets[2] = { 0x1400, 0x1400 };
const fx32 BulletBill::targetVelocitiesX[2] = { FX32(1), FX32(-1) };
const fx32 BulletBill::velocitiesX[2] = { FX32(1), FX32(-1) };
const fx32 BulletBill::bulletSmokeOffsets[2] = { FX32(-8), FX32(8) };
const fx32 BulletBill::banzaiSmokeOffsets[2] = { FX32(-33), FX32(33) };
const u8 BulletBill::bulletRollSequence[ROLL_COUNT] = { 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0 };
const s16 BulletBill::rotationsX[8] = { -0x8000, 0, 0x4000, -0x4000, 0x2000, 0x6000, -0x6000, -0x2000 };
const fx32 BulletBill::banzaiPlatformPoints[2][4] = {
    { FX32(32), FX32(12), FX32(12), FX32(28) }, { FX32(-12), FX32(28), FX32(-32), FX32(12) }
};
const AcConfig BanzaiBill::acConfig = {
    { 0, 0, FX32(21), FX32(28) }, GROUP_BULLET, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL), 0,
    damagePlayerCallback
};
const AcConfig BulletBill::acConfig = {
    { 0, 0, FX32(8), FX32(7) }, GROUP_BULLET, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL), 0,
    damagePlayerCallback
};
// Slantwise two thirds as fast.
const fx32 BulletBill::rotatedVelocitiesX[8] = { FX32(1), FX32(-1), 0, 0, -0xAAA, 0xAAA, 0xAAA, -0xAAA };
const fx32 BulletBill::rotatedVelocitiesY[8] = { 0, 0, FX32(-1), FX32(1), -0xAAA, -0xAAA, 0xAAA, 0xAAA };

const BulletBill::StateFunction BulletBill::sMain = &BulletBill::mainState;

const ActorProfile BulletBill::profile = { construct, 0x1B, 0x26, loadResources };
const ActorProfile BanzaiBill::profile = { BanzaiBill::construct, 0xEE, 0x27, BanzaiBill::loadResources };

// To the next value of the sequence.
inline void BulletBill::rollOn()
{
    position.z = FLIGHT_Z;
    rollIndex = (rollIndex + 1) & (ROLL_COUNT - 1);
}

inline void BulletBill::turnBanzaiPhysicsOff()
{
    if (hasBanzaiPhysics) {
        banzaiPlatform.unlink();
        banzaiCollider.unlink();
    }
}

inline void BulletBill::resetBulletScale()
{
    if (isBulletBill) {
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
    }
}

BanzaiBill* BulletBill::spawnBanzaiBill(const Vec3& position, u32 settings)
{
    SND::playSFX(SFX_SHOT, &position);
    return static_cast<BanzaiBill*>(spawnActor(BANZAI_BILL, settings, &position, NULL, NULL, NULL));
}

BulletBill* BulletBill::spawnBulletBill(const Vec3& position, u32 settings, u32 max)
{
    if (max != 0 && Stage::bulletBillCount >= max)
        return NULL;
    if (settings & SETTING_FOLLOWS_CAMERA) {
        if (settings & SETTING_PLAYS_SFX)
            SND::playSFX(SFX_SHOT, &position);
    } else {
        SND::playSFX(SFX_SHOT, &position);
    }
    return static_cast<BulletBill*>(spawnActor(BULLET_BILL, settings, &position, NULL, NULL, NULL));
}

s32 BulletBill::onDestroy()
{
    if (isBulletBill)
        Stage::bulletBillCount--;
    turnBanzaiPhysicsOff();
    return true;
}

void BulletBill::onCleanupResources()
{
}

s32 BulletBill::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    applyFireballWiggle();
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

bool BulletBill::updateMain()
{
    if (!isBulletBill) {
        countDown(playerDamageCooldown);
        if (playerDamageCooldown == 1)
            banzaiPlatform.link();
    }
    updateState();
    if (hasBanzaiPhysics) {
        banzaiPlatform.follow();
        banzaiCollider.clearCollision();
    }
    destroyInactive(0);
    return true;
}

s32 BulletBill::onCreate()
{
    if (id == BULLET_BILL) {
        isBulletBill = true;
        Stage::bulletBillCount++;
    } else {
        isBulletBill = false;
    }
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;

    followsCamera = settings >> SETTING_FOLLOWS_CAMERA_SHIFT & 0xF;
    rollsBack = false;
    hasBanzaiPhysics = false;
    smokeEmitterID = 0;
    playerDamageCooldown = 0;
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    if (!isBulletBill) {
        scale.x = FX32(5);
        scale.y = FX32(5);
        scale.z = FX32(5);
        activeCollider.init(this, BanzaiBill::acConfig, 0);
        centerOffset.x = 0;
        centerOffset.y = 0;
        centerOffset.z = 0;
        activeSize.x = 64;
        activeSize.y = 48;
        renderSize.x = 64;
        renderSize.y = 48;
    } else {
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        activeCollider.init(this, acConfig, 0);
        centerOffset.x = 0;
        centerOffset.y = 0;
        centerOffset.z = 0;
        activeSize.x = 32;
        activeSize.y = 16;
        renderSize.x = 32;
        renderSize.y = 16;
    }
    activeCollider.link();

    u32 type = settings & SETTING_DIRECTION_TYPE;
    if (type < ROTATED) {
        if (type == FIXED)
            direction = settings >> SETTING_DIRECTION_SHIFT & 0xF;
        else
            direction = getHorizontalDirectionToPlayer(position);
        velocity.x = velocitiesX[direction];
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = targetVelocitiesX[direction];
        targetVelocity.y = FX32(-8);
        targetVelocity.z = 0;
        rotation.y = rotationsY[direction];
        if (!isBulletBill) {
            stretchCooldown = 64;
            smokeSpawnCooldown = 64;
            smokePriorityTimer = 64;
        } else {
            stretchCooldown = 8;
            smokeSpawnCooldown = 8;
            smokePriorityTimer = 16;
        }
        switchState(sMain);
    } else if (type < ROTATED_END) {
        u32 index = type - ROTATED;
        if (index <= LEFT)
            direction = index;
        velocity.x = rotatedVelocitiesX[index];
        velocity.y = rotatedVelocitiesY[index];
        velocity.z = 0;
        targetVelocity.x = velocity.x;
        targetVelocity.y = velocity.y;
        targetVelocity.z = 0;
        rotation.y = -0x4000;
        rotation.x = rotationsX[index];
        stretchCooldown = 0;
        scale.z = scale.y;
        switchState(sMain);
    }

    if (!isBulletBill) {
        setupBanzaiPlatform();
        banzaiCollider.init(this, BanzaiBill::acConfig, 0);
        banzaiCollider.shape = ActiveCollider::TRAPEZOID_H;
        hitboxRect.y = 0;
        hitboxRect.halfWidth = FX32(21);
        hitboxRect.halfHeight = FX32(28);
        hasBanzaiPhysics = true;
        fx32 leftTop, leftBottom, rightTop, rightBottom;
        if (direction != RIGHT) {
            hitboxRect.x = FX32(10);
            banzaiCollider.config.rect.x = FX32(-22);
            leftTop = FX32(3);
            leftBottom = FX32(-10);
            rightTop = FX32(20);
            rightBottom = FX32(-24);
        } else {
            hitboxRect.x = FX32(-10);
            banzaiCollider.config.rect.x = FX32(22);
            leftTop = FX32(20);
            leftBottom = FX32(-24);
            rightTop = FX32(3);
            rightBottom = FX32(-10);
        }
        banzaiCollider.config.rect.y = 0;
        banzaiCollider.config.rect.halfWidth = FX32(11);
        banzaiCollider.config.rect.halfHeight = 0;
        activeCollider.config.rect = hitboxRect;
        banzaiCollider.trapH.leftTop = leftTop;
        banzaiCollider.trapH.leftBottom = leftBottom;
        banzaiCollider.trapH.rightTop = rightTop;
        banzaiCollider.trapH.rightBottom = rightBottom;
        banzaiCollider.link();
    } else {
        activeCollider.config.rect.x = direction != RIGHT ? FX32(-2) : FX32(2);
        activeCollider.config.rect.halfWidth = FX32(12);
    }
    return true;
}

bool BulletBill::onPrepareResources()
{
    if (isBulletBill) {
        if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
            return false;
    } else {
        if (!model.create(FS::Cache::getFile(FILE_BANZAI_MODEL), 0, 0))
            return false;
    }
    return true;
}

bool BulletBill::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        unk5E0 = 0;
        rollIndex = 0;
    } else if (updateStep != -1) {
        applyVelocity();
        if (followsCamera)
            position.x += Stage::cameraSpeed[0].x;
        countDown(smokeSpawnCooldown);
        countDown(stretchCooldown);
        if (!isBulletBill) {
            if (stretchCooldown < 40)
                updateBanzaiStretch();
            if (stretchCooldown == 0)
                position.z = FLIGHT_Z;
            if (direction != RIGHT)
                rotation.z -= 0x200;
            else
                rotation.z += 0x200;
        } else if (stretchCooldown == 0) {
            updateBulletRoll();
        }

        if (smokeSpawnCooldown == 0) {
            countDown(smokePriorityTimer);
            Vec3 place(position);
            place.z = smokePriorityTimer != 0 ? FX32(64) : FX32(128);
            if (!isBulletBill) {
                place.x += banzaiSmokeOffsets[direction];
                smokeEmitterID = Particle::Handler::runEmitter(smokeEmitterID, 0xDD, place, NULL, NULL, NULL, NULL);
            } else {
                place.x += bulletSmokeOffsets[direction];
                smokeEmitterID = Particle::Handler::createLittleWhiteSmoke(place.x, place.y, place.z);
                // Less of it when there is much to draw.
                u8 count = Stage::bulletBillCount;
                if (Game::getPlayerCount() == 2 || count >= 8) {
                    Particle::Handler::setEmitterGenerationRate(smokeEmitterID, 238);
                    Particle::Handler::setEmitterParticleLife(smokeEmitterID, 17);
                } else {
                    Particle::Handler::setEmitterGenerationRate(smokeEmitterID, 315);
                    Particle::Handler::setEmitterParticleLife(smokeEmitterID, 22);
                }
            }
        }
        if (!isBulletBill)
            updateBanzaiPlatform();
    }
    return true;
}

void BulletBill::updateBulletRoll()
{
    if (!isBulletBill)
        return;
    u8 roll = bulletRollSequence[rollIndex];
    if (!rollsBack) {
        rotation.z += bulletRollSteps[roll];
        s16 target = bulletRollTargets[roll];
        if (rotation.z >= target) {
            rotation.z = target;
            rollsBack = true;
            rollOn();
        }
    } else {
        rotation.z -= bulletRollSteps[roll];
        s16 target = -bulletRollTargets[roll];
        if (rotation.z <= target) {
            rotation.z = target;
            rollsBack = false;
            rollOn();
        }
    }
}

void BulletBill::updateBanzaiStretch()
{
    scale.z += 0x20;
    if (scale.z >= scale.y)
        scale.z = scale.y;
}

void BulletBill::setupBanzaiPlatform()
{
    const fx32* points = banzaiPlatformPoints[direction];
    banzaiPlatform.init(this, points[0], points[1], points[2], points[3]);
    banzaiPlatform.flags = Platform::ONLY_PLAYERS;
    banzaiPlatform.link();
    hasBanzaiPhysics = true;
}

// Off its back, or with the smaller one off its head.
static inline fx32 getStompJump(const Player& player, fx32 velocity)
{
    fx32 force = velocity + player.constants->jumpVelocity;
    if (player.isMini())
        force = FX_Mul(force, FX32(0.8125));
    else if (player.getHigherJump())
        force = FX_Mul(force, FX32(0.84375));
    if (player.actionFlag & Player::ACTION_SPINNING) {
        Vec3 place = player.position;
        place.z = FX32(512);
        Particle::Handler::createParticle(0xF5, place);
        Particle::Handler::createParticle(0xF6, place);
        Particle::Handler::createParticle(0xF7, place);
    }
    return force;
}

bool BulletBill::updateBanzaiPlatform()
{
    enum { NOTHING, HIT_BY_PLAYER, HIT_BY_ENTITY, HIT_BY_FIREBALL };

    s32 hit = NOTHING;
    Player* player;
    StageActor* entity;         // the game doesn't set it for a player either, but looks at its id below
    for (PlatformMgr* manager = banzaiPlatform.managers; manager != NULL; manager = manager->next) {
        StageActor* actor = manager->owner;
        if (actor->actorType == ACTOR_PLAYER) {
            hit = HIT_BY_PLAYER;
            player = static_cast<Player*>(actor);
        } else if (actor->actorType == ACTOR_STAGE_ENTITY) {
            hit = HIT_BY_ENTITY;
            entity = actor;
        } else if (actor->actorType == ACTOR_NORMAL) {
            hit = HIT_BY_FIREBALL;
        }
    }

    if (hit == HIT_BY_PLAYER || hit == HIT_BY_ENTITY) {
        if (hit == HIT_BY_PLAYER) {
            if (player->actionFlag & Player::ACTION_GROUND_POUNDING) {
                if (player->isMini()) {
                    onPlayerStomp(*player, STOMP_VELOCITY, false);
                    BulletBill::onStomped();
                } else {
                    linkedPlayerID = player->linkedPlayerID;
                    BulletBill::onGroundPound();
                }
                return true;
            }
            if (player->isMini()) {
                fx32 force = getStompJump(*player, STOMP_VELOCITY);
                player->doJump(force, 0, false, true, player->scoreJumpVariation);
                SND::playSFX(stompSFX, &position);
                stompGraceTimer = 4;
                return true;
            }
            onPlayerStomp(*player, STOMP_VELOCITY, false);
        }
        if (entity->id == OBJECT_ITEM)
            return false;
        BulletBill::onStomped();
        return true;
    }
    if (hit == HIT_BY_FIREBALL) {
        wiggleTimer = 24;
        wiggleFactor = FX32(1);
    }
    return false;
}

void BulletBill::onGroundPound()
{
    if (isBulletBill) {
        StageEntity::onGroundPound();
        return;
    }
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 center = Vec3::add(position, centerOffset);
    permanentDestroy = true;
    activeCollider.unlink();
    banzaiPlatform.unlink();
    banzaiCollider.unlink();
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* other = Game::getPlayer(i);
        if (other != NULL && other->linkedActor == this)
            other->removeLinkedActor(*this);
    }
    scoreHits(player.cycleStandardScoreCombo());
    Vec3 place(position.x, position.y, FX32(512));
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_1, place);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_2, place);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_3, place);
    SND::playSFX(SFX_HIT, &center);
    destroy(true);
}

void BulletBill::onEntityHit()
{
    BulletBill::onStomped();
}

void BulletBill::onMegaHit()
{
    StageEntity::onMegaHit();
    turnBanzaiPhysicsOff();
    resetBulletScale();
}

void BulletBill::onStomped()
{
    targetVelocity.y = FX32(-4);
    defeat(0, 0, FX32(-0.1875), 0);
    activeCollider.unlink();
    turnBanzaiPhysicsOff();
    resetBulletScale();
}

void BulletBill::damagePlayer(ActiveCollider& self, Player& player)
{
    if (!isInState(sMain))
        return;
    if (&self == &activeCollider) {
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
        if (stomp != STOMP_NONE) {
            if (stomp != STOMP_MINI)
                setStompCollision(player);
            return;
        }
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    if (!isBulletBill) {
        playerDamageCooldown = 24;
        banzaiPlatform.unlink();
    }
}

void BulletBill::onStageBeaten(Player& player)
{
    Vec3 place = position;
    if (properties & SURVIVES_GOAL)
        return;
    getScorePointsStageBeaten(player.cycleStandardScoreCombo(), 0, FX32(24), player.linkedPlayerID);
    VEC_Add(&place, &centerOffset, &place);
    place.y += FX32(4);
    if (isBulletBill)
        Particle::Handler::createSmokePuff(place);
    else
        Particle::Handler::createBigSmokePuff(place);
    SND::playSFX(SFX_HIT, &place);
    destroy(true);
}

void BulletBill::doPlayerJump(Player& player, fx32 velocity)
{
    fx32 force = getStompJump(player, velocity);
    if (followsCamera)
        player.doWaterTallJump(force, 0, false, true, player.scoreJumpVariation);
    else
        player.doJump(force, 0, false, true, player.scoreJumpVariation);
    stompGraceTimer = 4;
}

void BulletBill::updateState()
{
    if (updateFunction == NULL)
        switchState(sMain);
    (this->**updateFunction)();
}

bool BulletBill::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool BanzaiBill::loadResources()
{
    FS::Cache::loadFile(FILE_BANZAI_MODEL, false);
    return true;
}

bool BulletBill::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* BanzaiBill::construct()
{
    return new BanzaiBill;
}

Object* BulletBill::construct()
{
    return new BulletBill;
}
