// ov081
#include "Actors/FirePiranha.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x5B1,
    FILE_MODEL = 0x5B2
};

enum {
    SFX_BIG_PIRANHA_HIT = 0x7A,
    SFX_PIRANHA_HIT = 0x7B
};

enum { NODE_NECK = 6 };

enum { HIT_TIME = 16 };                     // frames in which it is shown in the fog's color
enum { DEFEATED_LAST_FRAME = 59 };
enum { MEGA_SCORE = 10 };

#define ANIMATION_SPEED FX32(0.5)
#define SPIT_FRAME FX32(58)
#define SMALL_SCALE FX32(1.125)
#define BIG_SCALE FX32(2.25)
#define SHRINK_SPEED FX32(0.03125)
#define LEAST_SCALE 1
#define SCORE_HEIGHT FX32(24)
#define FIREBALL_SIZE 0x1E99                // nothing uses it

const s16 FirePiranha::rotationYSteps[2] = { 0x200, -0x200 };
const s16 FirePiranha::rotationsY[2] = { 0x2000, -0x2000 };
const VecFx32 FirePiranha::mouthOffset = { 0, FX32(12), FX32(-4) };
const VecFx32 FirePiranha::headOffset = { 0, FX32(7), 0 };
const CollisionMgr::PointSensor FirePiranha::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const AcConfig FirePiranha::acConfig = {
    { 0, FX32(8), FX32(4), FX32(8) }, GROUP_CHASER, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile FirePiranha::profile = {
    FirePiranha::construct, GroundPiranha::FIRE_PIRANHA, 0xE5, FirePiranha::loadResources
};
const ActorProfile FirePiranha::bigProfile = {
    FirePiranha::constructBig, GroundPiranha::BIG_FIRE_PIRANHA, 0xE6, FirePiranha::loadResources
};

void FirePiranha::onBlockHit()
{
}

// Where its head is, is needed in any case.
bool FirePiranha::skipRender()
{
    FxRect box = getBoxAround(renderSize);
    modelHidden = false;
    if (Stage::isOutsideCamera(position, box, Game::localPlayerID))
        modelHidden = true;
    return false;
}

void FirePiranha::onBlueShellHit()
{
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&FirePiranha::defeatedState, NULL);
}

void FirePiranha::onMegaHit()
{
    Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
    SND::playSFX(SFX_MEGA_HIT, &position);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&FirePiranha::defeatedState, NULL);
}

void FirePiranha::onMegaKicked()
{
    onMegaHit();
}

void FirePiranha::onStarmanHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(player->cycleStarmanScoreCombo(), 0, SCORE_HEIGHT, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&FirePiranha::defeatedState, NULL);
}

void FirePiranha::onEntityHit()
{
    switchState(&FirePiranha::defeatedState, NULL);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
}

void FirePiranha::onSpinDrillHit()
{
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&FirePiranha::defeatedState, NULL);
}

void FirePiranha::onFireballHit()
{
    dropsCoins = true;
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    if (id != GroundPiranha::FIRE_PIRANHA) {
        fireballHits++;
        cooldownA = HIT_TIME;
        if (fireballHits < GroundPiranha::BIG_HEALTH) {
            SND::playSFX(SFX_FIREBALL_HIT, &position);
            SND::playSFX(SFX_BIG_PIRANHA_HIT, &position);
            return;
        }
    }
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&FirePiranha::defeatedState, NULL);
}

s32 FirePiranha::onDestroy()
{
    stemCollider.unlink();
    return 1;
}

void FirePiranha::onCleanupResources()
{
}

s32 FirePiranha::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.matrix = Game::modelMatrix;
    model.setSkipped(modelHidden);
    if (cooldownA != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.draw(&wiggleScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.draw(&wiggleScale);
    }
    updateMouthPosition();
    updateHeadPosition();
    return 1;
}

void FirePiranha::updateHeadPosition()
{
    MtxFx43 neck;
    model.getNodeMatrix(NODE_NECK, &neck);
    VecFx32 offset = headOffset;
    MTX_MultVec43(&offset, &neck, &headPosition);
}

void FirePiranha::updateMouthPosition()
{
    MtxFx43 neck;
    model.getNodeMatrix(NODE_NECK, &neck);
    VecFx32 offset = mouthOffset;
    MTX_MultVec43(&offset, &neck, &mouthPosition);
}

bool FirePiranha::updateMain()
{
    updateState(NULL);
    activeCollider.config.rect.x = headPosition.x - position.x;
    activeCollider.config.rect.y = headPosition.y - position.y;
    destroyInactive(0);
    stemCollider.clearCollision();
    return true;
}

s32 FirePiranha::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    config = acConfig;
    activeCollider.init(this, config, LAYER_FRONT);
    activeCollider.link();
    stemCollider.init(this, config, LAYER_FRONT);
    stemCollider.link();
    if (id == GroundPiranha::BIG_FIRE_PIRANHA) {
        scale.x = BIG_SCALE;
        scale.y = BIG_SCALE;
        scale.z = BIG_SCALE;
        activeCollider.config.rect.halfWidth = FX32(13);
        activeCollider.config.rect.halfHeight = FX32(13);
        stemCollider.config.rect.x = 0;
        stemCollider.config.rect.y = FX32(20);
        stemCollider.config.rect.halfWidth = FX32(6);
        stemCollider.config.rect.halfHeight = FX32(20);
    } else {
        scale.x = SMALL_SCALE;
        scale.y = SMALL_SCALE;
        scale.z = SMALL_SCALE;
        activeCollider.config.rect.halfWidth = FX32(8);
        activeCollider.config.rect.halfHeight = FX32(8);
    }
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    switchState(&FirePiranha::spitState, NULL);
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    dropsCoins = false;
    fireballHits = 0;
    return 1;
}

// It falls over and shrinks; the coins come once it is as small as it gets, one in a frame.
bool FirePiranha::defeatedState(void*)
{
    if (updateStep == 0) {
        activeCollider.unlink();
        stemCollider.unlink();
        model.init(GroundPiranha::ANIMATION_DEFEATED, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        permanentDestroy = true;
        if (dropsCoins)
            coins = id == GroundPiranha::BIG_FIRE_PIRANHA ? GroundPiranha::BIG_COINS : 1;
        else
            coins = 0;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (model.getFrame() >= DEFEATED_LAST_FRAME) {
            fx32 size = scale.x - SHRINK_SPEED;
            if (size < LEAST_SCALE) {
                size = LEAST_SCALE;
                if (coins != 0) {
                    coins--;
                    GroundPiranha::dropCoin(*this);
                } else {
                    destroy(permanentDestroy);
                }
            }
            scale.x = size;
            scale.y = size;
            scale.z = size;
            return true;
        }
        model.update();
    }
    return true;
}

inline void FirePiranha::turnToPlayer()
{
    if (rotation.y != rotationsY[direction])
        rotation.y += rotationYSteps[direction];
}

bool FirePiranha::restState(void*)
{
    if (updateStep == 0) {
        model.init(GroundPiranha::ANIMATION_RESTS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        direction = getHorizontalDirectionToPlayer(position);
        turnToPlayer();
        // Takes the turn back again: it only turns while it spits.
        if (rotation.y != 0)
            rotation.y -= rotationYSteps[direction];
        if (model.finished()) {
            switchState(&FirePiranha::spitState, NULL);
            return true;
        }
        model.update();
    }
    return true;
}

bool FirePiranha::spitState(void*)
{
    if (updateStep == 0) {
        model.init(GroundPiranha::ANIMATION_SPITS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        s32 distanceX;
        s32 distanceY;
        Player* player = getClosestPlayerFunction(mouthPosition.x >> 12, mouthPosition.y >> 12, &distanceX, &distanceY);
        direction = getDirectionOf(distanceX);
        turnToPlayer();
        if (model.frameController.currentFrame == SPIT_FRAME) {
            Vec3 fireballScale(FIREBALL_SIZE, FIREBALL_SIZE, FIREBALL_SIZE);
            u8 way = direction | getDirectionOf(distanceY - (player->centerOffset.y >> 12)) << 1;
            Fireballs::spawnPiranhaPlantFireball(mouthPosition, way, &fireballScale);
        }
        if (model.finished()) {
            switchState(&FirePiranha::restState, NULL);
            return true;
        }
        model.update();
    }
    return true;
}

bool FirePiranha::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool FirePiranha::switchState(StateFunction function, void* arg)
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

bool FirePiranha::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool FirePiranha::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* FirePiranha::constructBig()
{
    return new FirePiranha;
}

Object* FirePiranha::construct()
{
    return new FirePiranha;
}
