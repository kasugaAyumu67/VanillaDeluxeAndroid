// ov080
#include "Actors/Moneybag.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Game.hpp"
#include "Game/StageItems.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_ANIMATION = 0x507, FILE_MODEL = 0x508 };
enum { OBJECT_COIN = 0x42 };
enum { COIN_PICTURE = 15, COIN_LAYER = 3 };
enum { COIN_FALLS = 3, ITEM_INDEX = 3, ITEM_SETTINGS = 0x30000000 };    // for the objects that come out of it

enum {
    SFX_PURSE_FIREBALL = 0x7A,
    SFX_PURSE_STOMPED = 0x9D,
    SFX_PURSE_LAST = 0x9E,
    SFX_PURSE_JUMP = 0x9F,
    SFX_FIREBALL_FAILS = 0x125
};

enum {
    PARTICLE_CHANGE = 0x6B,                 // from the coin to the purse
    PARTICLE_BURST = 0x6C,
    PARTICLE_BURST_2 = 0x6D,
    PARTICLE_DUST = 0x6E
};

enum { FLEE_TIME = 90, FIREBALL_BLINK_TIME = 40, STOMP_BLINK_TIME = 17, SHAKE_TIME = 32, NOTICE_TIME = 4 };

#define SIZE FX32(1.5)
#define GRAVITY FX32(-0.1875)
#define HOP_VELOCITY FX32(4)
#define LOW_HOP_VELOCITY FX32(3)            // in place
#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define JUMP_FRAME FX32(8)                  // of the animation: it leaves the ground, and stops there until it lands
#define NOTICE_X FX32(80)
#define NOTICE_Y FX32(64)
#define SAFE_DISTANCE FX32(128)

const fx32 Moneybag::dustOffsetsX[2] = { FX32(-3.3), FX32(3.3) };
const fx32 Moneybag::hopVelocitiesX[2] = { FX32(1.875), FX32(-1.875) };
const CollisionMgr::PointSensor Moneybag::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(16));
const CollisionMgr::PointSensor Moneybag::sideSensor(CollisionMgr::SENSOR_POINT, FX32(12), FX32(8));
const CollisionMgr::PointSensor Moneybag::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const fx32 Moneybag::shakeSteps[SHAKE_STEP_COUNT] = { FX32(0.15625), FX32(0.15625), FX32(0.125), FX32(0.09375) };
const AcConfig Moneybag::acConfig = {
    { 0, FX32(12), FX32(12), FX32(12) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const ActorProfile Moneybag::profile = { construct, 0x76, 0x88, loadResources };

const Moneybag::StateFunction Moneybag::standFunction = &Moneybag::standState;
const Moneybag::StateFunction Moneybag::noticeFunction = &Moneybag::noticeState;
const Moneybag::StateFunction Moneybag::coinFunction = &Moneybag::coinState;
const Moneybag::StateFunction Moneybag::scatterFunction = &Moneybag::scatterState;
const Moneybag::StateFunction Moneybag::burstFunction = &Moneybag::burstState;
const Moneybag::StateFunction Moneybag::shakeFunction = &Moneybag::shakeState;
const Moneybag::StateFunction Moneybag::hopFunction = &Moneybag::hopState;

s32 Moneybag::onRender()
{
    if (isInState(coinFunction)) {
        const GXOamAttr* picture = Stage::anmTilesOamTable[COIN_PICTURE + AnimatedTiles::coinFrame];
        OAM::drawSprite(picture, position.x, position.y + FX32(8), (OAM::Flags)getSpriteFlags(0), 0, COIN_LAYER, NULL, 0, NULL,
                        (OAM::Settings)0);
    } else {
        StageEntity3DAnm::onRender();
    }
    return 1;
}

bool Moneybag::updateMain()
{
    if (blinkTimer != 0) {
        blinkTimer--;
        if (blinkTimer == 1)
            fogFlag = false;
    }
    updateState();
    destroyInactive(0);
    if (manualTimerA != 0)
        manualTimerA--;
    return true;
}

s32 Moneybag::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(16);
    renderOffset.x = 0;
    renderOffset.y = 0;
    centerOffset.x = 0;
    centerOffset.y = FX32(16);
    centerOffset.z = 0;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    activeSize.x = 256;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 64;
    renderSize.x = 0;
    renderSize.y = 0;
    targetVelocity.x = FX32(4);
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    accelV = GRAVITY;
    stompCount = 0;
    blinkTimer = 0;
    fleeTimer = 0;
    fireballHits = 0;
    switchState(&coinFunction);
    return 1;
}

bool Moneybag::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

inline void Moneybag::createBurstParticles()
{
    Vec3 place(position.x, position.y + FX32(12), position.z);
    Particle::Handler::createParticle(PARTICLE_BURST, place);
    Vec3 place2(position.x, position.y + FX32(12), position.z);
    Particle::Handler::createParticle(PARTICLE_BURST_2, place2);
}

inline void Moneybag::updateCollision()
{
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
        velocity.y = 0;
    collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
    collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
}

bool Moneybag::scatterState()
{
    if (updateStep == 0) {
        updateStep++;
        visible = false;
        coinCount = 0;
    } else if (updateStep != -1) {
        coinCount++;
        if (coinCount >= SCATTERED_COINS)
            destroy(true);
        else
            spawnCoin();
    }
    return true;
}

bool Moneybag::burstState()
{
    if (updateStep == 0) {
        updateStep++;
        visible = false;
        coinCount = 0;
    } else if (updateStep != -1) {
        destroy(true);
        createBurstParticles();
        Vec3 place(position.x, position.y + FX32(16), 0);
        dropItem(place, ITEM_INDEX, Game::getLocalPlayer()->linkedPlayerID, ITEM_SETTINGS, true, false);
    }
    return true;
}

bool Moneybag::shakeState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        cooldownA = SHAKE_TIME;
        shakeTimer = 4;
        shakeStep = 0;
        shakesBack = 0;
        shakeCount = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollision();
        if (shakeTimer != 0)
            shakeTimer--;
        if (shakeTimer == 0) {
            shakeTimer = 4;
            if (!shakesBack)
                scale.y += shakeSteps[shakeStep];
            else
                scale.y -= shakeSteps[shakeStep];
            shakeCount++;
            if (shakeCount >= 4) {
                shakeCount = 0;
                shakesBack ^= 1;
                if (!shakesBack) {
                    shakeStep++;
                    if (shakeStep >= SHAKE_STEP_COUNT - 1)
                        shakeStep = SHAKE_STEP_COUNT - 1;
                }
            }
        }
        if (cooldownA == 0) {
            fleeTimer = 0;
            scale.y = SIZE;
            switchState(&hopFunction);
        }
        model.update();
    }
    return true;
}

inline void Moneybag::hopAway()
{
    velocity.x = hopVelocitiesX[direction];
    velocity.y = HOP_VELOCITY;
    velocity.z = 0;
}

inline void Moneybag::hopWithDust()
{
    SND::playSFX(SFX_PURSE_JUMP, &position);
    Vec3 place(position.x + dustOffsetsX[direction], position.y, position.z);
    Particle::Handler::createParticle(PARTICLE_DUST, place);
}

inline void Moneybag::prepareHop(bool inPlace)
{
    direction = getHorizontalDirectionToPlayer(position);
    model.frameController.speed = FX32(1);
    hopsInPlace = inPlace;
}

bool Moneybag::hopState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_JUMP, FrameCtrl::ONCE, FX32(1), 0);
        direction = getHorizontalDirectionToPlayer(position) ^ 1;
        rotation.y = directionalRotationY[direction];
        hopAway();
        hopStep = HOP_IN_AIR;
        hopsInPlace = false;
        hopWithDust();
        return true;
    }
    if (updateStep == -1)
        return true;

    bool hops = false;
    if (fleeTimer != 0)
        fleeTimer--;
    updateVerticalVelocity();
    applyMovement();
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
        velocity.y = 0;
        if (hopStep == HOP_IN_AIR) {
            hopStep = HOP_LANDED;
            velocity.x = 0;
        }
        if (hopStep == HOP_LANDED && model.finished()) {
            model.frameController.currentFrame = 0;
            hopStep = HOP_WAITS;
            if (fleeTimer != 0) {
                prepareHop(false);
            } else if (!hopsInPlace) {
                if (!checkPlayersInRange(SAFE_DISTANCE))
                    prepareHop(true);
            } else if (checkPlayersInRange(NOTICE_X)) {
                prepareHop(false);
            }
        }
        if (hopStep == HOP_WAITS && getFrameNumber() == JUMP_FRAME) {
            if (hopsInPlace) {
                velocity.x = 0;
                velocity.y = LOW_HOP_VELOCITY;
                velocity.z = 0;
            } else {
                direction = getHorizontalDirectionToPlayer(position) ^ 1;
                hopAway();
            }
            hops = true;
            hopStep = HOP_IN_AIR;
        }
    }
    if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING) != CollisionMgr::NOTHING)
        velocity.y = -velocity.y;
    if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0) != CollisionMgr::NOTHING) {
        velocity.x = 0;
        direction = getHorizontalDirectionToPlayer(position);
    }
    if (hops)
        hopWithDust();
    rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity);
    if (getFrameNumber() == JUMP_FRAME && hopStep == HOP_IN_AIR)
        return true;
    if (!isInState(standFunction))
        model.update();
    return true;
}

bool Moneybag::noticeState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        cooldownA = NOTICE_TIME;
        direction = getHorizontalDirectionToPlayer(position) ^ 1;
        rotation.y = directionalRotationY[direction];
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollision();
        if (cooldownA == 0) {
            fleeTimer = 0;
            switchState(&hopFunction);
        }
        model.update();
    }
    return true;
}

bool Moneybag::standState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(0.5), 0);
    } else if (updateStep != -1) {
        if (checkPlayersInRange(NOTICE_X, NOTICE_Y))
            switchState(&noticeFunction);
        rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity);
        model.update();
    }
    return true;
}

bool Moneybag::coinState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (checkPlayersInRange(NOTICE_X, NOTICE_Y)) {
            switchState(&noticeFunction);
            Vec3 place(position.x, position.y + FX32(12), position.z);
            Particle::Handler::createParticle(PARTICLE_CHANGE, place);
        }
    }
    return true;
}

void Moneybag::onFireballHit()
{
    if (isInState(coinFunction)) {
        switchState(&noticeFunction);
        SND::playSFX(SFX_FIREBALL_FAILS, &position);
        fleeTimer = FLEE_TIME;
        return;
    }
    if (blinkTimer != 0) {
        SND::playSFX(SFX_FIREBALL_FAILS, &position);
        return;
    }
    fireballHits++;
    if (fireballHits >= FIREBALL_HITS) {
        SND::playSFX(SFX_HIT, &position);
        switchState(&burstFunction);
        SND::playSFX(SFX_PURSE_LAST, &position);
        return;
    }
    fogFlag = true;
    blinkTimer = FIREBALL_BLINK_TIME;
    spawnCoin();
    if (!isInState(hopFunction) && !isInState(shakeFunction) && !isInState(burstFunction)) {
        fleeTimer = FLEE_TIME;
        switchState(&hopFunction);
    }
    if (isInState(hopFunction)) {
        if (hopStep == HOP_WAITS)
            hopsInPlace = false;
        fleeTimer = FLEE_TIME;
    }
    SND::playSFX(SFX_PURSE_FIREBALL, &position);
}

void Moneybag::onGroundPound()
{
    createBurstParticles();
    permanentDestroy = true;
    activeCollider.unlink();
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 center = Vec3::add(position, centerOffset);
    scoreHits(player.cycleStandardScoreCombo());
    SND::playSFX(SFX_HIT, &center);
    spawnCoin();
    switchState(&scatterFunction);
}

void Moneybag::onStomped()
{
    if (isInState(shakeFunction))
        return;
    SND::playSFX(SFX_PURSE_STOMPED, &position);
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    stompCount++;
    if (stompCount >= STOMPS) {
        switchState(&burstFunction);
        SND::playSFX(SFX_PURSE_LAST, &position);
        return;
    }
    switchState(&shakeFunction);
    fogFlag = true;
    blinkTimer = STOMP_BLINK_TIME;
    spawnCoin();
}

void Moneybag::damagePlayer(ActiveCollider& self, Player& player)
{
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, isInState(shakeFunction));
    if (stomp != STOMP_NONE) {
        if (stomp != STOMP_MINI)
            setStompCollision(player);
        return;
    }
    if (stopPlayerInShell(self, player) != NOT_IN_SHELL)
        return;
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    bool side = isInFrontOfTarget(player);
    manualTimerA = 2;
    initRotation = directionalRotationY[side];
}

void Moneybag::spawnCoin()
{
    Vec3 place(position.x, position.y + FX32(8), 0);
    spawnActor(OBJECT_COIN, COIN_FALLS, &place, NULL, NULL, NULL);
}

bool Moneybag::updateState()
{
    if (updateFunction == NULL)
        switchState(&coinFunction);
    return (this->**updateFunction)();
}

bool Moneybag::switchState(const StateFunction* function)
{
    if (updateFunction != function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Moneybag::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Moneybag::construct()
{
    return new Moneybag;
}
