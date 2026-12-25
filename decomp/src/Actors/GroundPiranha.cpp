// ov081
#include "Actors/GroundPiranha.hpp"
#include "Actors/Coin.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BUBBLE_MODEL = 0x4E1,
    FILE_ANIMATION = 0x5B1,
    FILE_MODEL = 0x5B2
};

enum {
    SFX_PIRANHA_BITE = 0x78,
    SFX_BIG_PIRANHA_BITE = 0x79,
    SFX_BIG_PIRANHA_HIT = 0x7A,
    SFX_PIRANHA_HIT = 0x7B
};

enum { OBJECT_COIN = 0x42 };

enum { NODE_NECK = 6 };

enum { HIT_TIME = 16 };                     // frames in which it is shown in the fog's color
enum { DEFEATED_LAST_FRAME = 59 };
enum { MEGA_SCORE = 10 };

#define ANIMATION_SPEED FX32(0.5)
#define SMALL_SCALE FX32(1.125)
#define BIG_SCALE FX32(2.25)
#define SHRINK_SPEED FX32(0.03125)
#define LEAST_SCALE 1
#define TURN_DIVISOR 16
#define MAX_TURN 0x200
#define SCORE_HEIGHT FX32(24)

const CollisionMgr::PointSensor GroundPiranha::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const VecFx32 GroundPiranha::headOffset = { 0, FX32(7), 0 };
const AcConfig GroundPiranha::acConfig = {
    { 0, FX32(8), FX32(4), FX32(8) }, GROUP_CHASER, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile GroundPiranha::bigProfile = {
    GroundPiranha::constructBig, BIG_GROUND_PIRANHA, 0xE4, GroundPiranha::loadResources
};
const ActorProfile GroundPiranha::profile = {
    GroundPiranha::construct, GROUND_PIRANHA, 0xE3, GroundPiranha::loadResources
};

void GroundPiranha::onBlockHit()
{
}

// Where its head is, is needed in any case.
bool GroundPiranha::skipRender()
{
    FxRect box = getBoxAround(renderSize);
    modelHidden = false;
    if (Stage::isOutsideCamera(position, box, Game::localPlayerID))
        modelHidden = true;
    return false;
}

void GroundPiranha::dropCoin(const StageEntity& piranha)
{
    Vec3 place = piranha.position;
    place.x -= FX32(8);
    u32 type = piranha.id == GROUND_PIRANHA || piranha.id == FIRE_PIRANHA ? Coin::TYPE_JUMPING_UP : Coin::TYPE_JUMPING;
    spawnActor(OBJECT_COIN, type, &place, NULL, NULL, NULL);
}

void GroundPiranha::onBlueShellHit()
{
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&GroundPiranha::defeatedState, NULL);
}

void GroundPiranha::onMegaHit()
{
    Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
    SND::playSFX(SFX_MEGA_HIT, &position);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&GroundPiranha::defeatedState, NULL);
}

void GroundPiranha::onMegaKicked()
{
    onMegaHit();
}

void GroundPiranha::onStarmanHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(player->cycleStarmanScoreCombo(), 0, SCORE_HEIGHT, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&GroundPiranha::defeatedState, NULL);
}

void GroundPiranha::onEntityHit()
{
    switchState(&GroundPiranha::defeatedState, NULL);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
}

void GroundPiranha::onSpinDrillHit()
{
    Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&GroundPiranha::defeatedState, NULL);
}

void GroundPiranha::onFireballHit()
{
    dropsCoins = true;
    getScorePointsRegular(1, 0, SCORE_HEIGHT, linkedPlayerID);
    if (id != GROUND_PIRANHA) {
        fireballHits++;
        cooldownA = HIT_TIME;
        if (fireballHits < BIG_HEALTH) {
            SND::playSFX(SFX_FIREBALL_HIT, &position);
            SND::playSFX(SFX_BIG_PIRANHA_HIT, &position);
            return;
        }
    }
    SND::playSFX(SFX_PIRANHA_HIT, &position);
    switchState(&GroundPiranha::defeatedState, NULL);
}

s32 GroundPiranha::onDestroy()
{
    stemCollider.unlink();
    return 1;
}

void GroundPiranha::onCleanupResources()
{
}

s32 GroundPiranha::onRender()
{
    Vec3 place = position;
    Vec3s angles = rotation;
    wrapPosition(place, &angles, true);
    applyFireballWiggle();
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model.matrix = Game::modelMatrix;
    model.setSkipped(modelHidden);
    if (cooldownA != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.draw(&wiggleScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.draw(&wiggleScale);
    }
    updateHeadPosition();
    return 1;
}

bool GroundPiranha::updateMain()
{
    updateState(NULL);
    activeCollider.config.rect.x = headPosition.x - position.x;
    activeCollider.config.rect.y = headPosition.y - position.y;
    destroyInactive(0);
    stemCollider.clearCollision();
    return true;
}

s32 GroundPiranha::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    stemCollider.init(this, acConfig, LAYER_FRONT);
    if (id == GROUND_PIRANHA) {
        scale.x = SMALL_SCALE;
        scale.y = SMALL_SCALE;
        scale.z = SMALL_SCALE;
        activeCollider.config.rect.halfWidth = FX32(8);
        activeCollider.config.rect.halfHeight = FX32(8);
    } else {
        scale.x = BIG_SCALE;
        scale.y = BIG_SCALE;
        scale.z = BIG_SCALE;
        activeCollider.config.rect.halfWidth = FX32(13);
        activeCollider.config.rect.halfHeight = FX32(13);
        stemCollider.config.rect.x = 0;
        stemCollider.config.rect.y = FX32(16);
        stemCollider.config.rect.halfWidth = FX32(6);
        stemCollider.config.rect.halfHeight = FX32(16);
    }
    activeCollider.link();
    stemCollider.link();
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    headPosition.x = position.x;
    headPosition.y = position.y;
    headPosition.z = position.z;
    fireballHits = 0;
    dropsCoins = false;
    switchState(&GroundPiranha::biteState, NULL);
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    return 1;
}

// It falls over and shrinks; the coins come once it is as small as it gets, one in a frame.
bool GroundPiranha::defeatedState(void*)
{
    if (updateStep == 0) {
        activeCollider.unlink();
        stemCollider.unlink();
        model.init(ANIMATION_DEFEATED, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        if (dropsCoins)
            coins = id == GROUND_PIRANHA ? 1 : BIG_COINS;
        else
            coins = 0;
        permanentDestroy = true;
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
                    dropCoin(*this);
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

bool GroundPiranha::biteState(void*)
{
    if (updateStep == 0) {
        model.init(ANIMATION_BITES, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        Vec2 distance;
        getClosestPlayer(&distance.x, &distance.y);
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        distance.y = MATH_ABS(distance.y);
        Math::lerp(rotation.y, Math::atan2(distance.x, distance.y), TURN_DIVISOR, MAX_TURN);
        if (model.finished())
            model.frameController.currentFrame = 0;
        model.update();
        switch (model.frameController.currentFrame) {
        case FX32(15):
        case FX32(29):
        case FX32(51):
        case FX32(74):
            if (id == GROUND_PIRANHA)
                SND::playSFX(SFX_PIRANHA_BITE, &position);
            else
                SND::playSFX(SFX_BIG_PIRANHA_BITE, &position);
            break;
        }
    }
    return true;
}

void GroundPiranha::updateHeadPosition()
{
    MtxFx43 neck;
    model.getNodeMatrix(NODE_NECK, &neck);
    VecFx32 offset = headOffset;
    MTX_MultVec43(&offset, &neck, &headPosition);
}

bool GroundPiranha::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&GroundPiranha::biteState, NULL);
    return (this->*updateFunction)(arg);
}

bool GroundPiranha::switchState(StateFunction function, void* arg)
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

bool GroundPiranha::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return bubbleModel.create(FS::Cache::getFile(FILE_BUBBLE_MODEL), 0, 0);
}

bool GroundPiranha::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_BUBBLE_MODEL, false);
    return true;
}

Object* GroundPiranha::constructBig()
{
    return new GroundPiranha;
}

Object* GroundPiranha::construct()
{
    return new GroundPiranha;
}
