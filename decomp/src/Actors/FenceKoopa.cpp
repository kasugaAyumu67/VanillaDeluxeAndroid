// ov034
#include "Actors/FenceKoopa.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x598,
    FILE_MODEL = 0x599
};

enum { SFX_KOOPA_STOMP = 0x6F };

#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-4)
#define STOMP_JUMP_VELOCITY FX32(0.28125)

const u16 FenceKoopa::paletteOffsets[2] = { 0, 2 };
const fx16 FenceKoopa::climbVelocities[2] = { FX32(0.5), FX32(-0.5) };
const fx16 FenceKoopa::climbFastVelocities[2] = { FX32(0.75), FX32(-0.75) };
const s16 FenceKoopa::layerRotationY[2] = { -0x8000, 0 };
const CollisionMgr::PointSensor FenceKoopa::sideSensor(CollisionMgr::SENSOR_POINT, FX32(3), FX32(6));
const CollisionMgr::PointSensor FenceKoopa::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(12));
const CollisionMgr::PointSensor FenceKoopa::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const AcConfig FenceKoopa::acConfig = {
    { 0, FX32(11), FX32(8), FX32(11) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, activeCallback
};

const ActorProfile FenceKoopa::profile = { construct, 0x60, 0xF4, loadResources };

u16 FenceKoopa::paletteBase;

inline s32 FenceKoopa::getTurnStep() const
{
    s32 step = unitDirection[backLayer] * directionalRotationYVelocity[direction];
    return isFast() ? step << 1 : step;
}

inline void FenceKoopa::changeSides()
{
    direction ^= 1;
    backLayer ^= 1;
    activeCollider.layerID = layerFlag[backLayer];
}

inline void FenceKoopa::showLayer()
{
    activeCollider.layerID = layerFlag[backLayer];
    position.z = layerPosition[backLayer];
}

FenceKoopa::~FenceKoopa()
{
}

// As damagePlayerCallback(), but only a player that climbs on the same side of the fence touches it, or one that slams the
// part of the fence it is on.
void FenceKoopa::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageEntity& entity = static_cast<StageEntity&>(*self.owner);
    StageActor& actor = *other.owner;
    entity.collisionSelfPos = self.intersectionCenter;
    entity.collisionActorPos = other.intersectionCenter;

    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (self.collidedAttacks & AC_ALL_ATTACKS)
            self.collisionState |= ActiveCollider::DONE;
        else
            entity.entityCollision(self, actor);
        return;
    }
    if (actor.actorType != ACTOR_PLAYER)
        return;
    Player& player = static_cast<Player&>(actor);
    if (isBelowCamera(entity.position.y, self, player.linkedPlayerID))
        return;
    if (entity.playerCollisionCooldown[player.linkedPlayerID] != 0)
        return;
    entity.playerCollisionCooldown[player.linkedPlayerID] = 5;
    if (other.config.attack != ATTACK_FENCE_SLAM) {
        bool sameSide = (self.layerID == LAYER_FRONT && player.fenceRotation == 0x8000)
            || (self.layerID == LAYER_BACK && player.fenceRotation == 0);
        if (!sameSide)
            return;
    }
    if (entity.playerCollision(self, other)) {
        self.collisionState |= ActiveCollider::DONE;
        return;
    }
    if (other.collidedGroups & AC_BIT(GROUP_PLAYER_SPECIAL))
        return;
    entity.damagePlayer(self, player);
}

void FenceKoopa::setMaterialPalette(ModelAnm& model, u32 materialID, u32 paletteID)
{
    model.getMaterialData(materialID)->texPlttBase = paletteOffsets[paletteID] + paletteBase;
}

TileType FenceKoopa::checkAdjacentTile(const CollisionMgr::PointSensor& sensor) const
{
    fx32 x = position.x + sensor.x * unitDirection[direction ^ 1];
    fx32 y = position.y + sensor.y;
    if (direction != RIGHT)
        x -= FX32(1);
    TileType tile = CollisionMgr::getTileType(x, y + FX32(1));
    if (tile & TILE_CLIMBABLE && (u32)tile >= (TILE_CLIMBABLE | 2))
        return tile;
    return TILE_EMPTY;
}

void FenceKoopa::onBlockHit()
{
    SND::playSFX(SFX_HIT, &position);
    activeCollider.unlink();
    direction = blockHitDirection;
    targetVelocity.y = FALL_SPEED;
    knockOff(FX32(3), GRAVITY);
}

s32 FenceKoopa::onDestroy()
{
    return true;
}

void FenceKoopa::onCleanupResources()
{
}

s32 FenceKoopa::onRender()
{
    setMaterialPalette(model, 0, settings & SETTING_PALETTE);
    setMaterialPalette(model, 1, settings & SETTING_PALETTE);
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    applyFireballWiggle();
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::translate(Game::modelMatrix, 0, FX32(8), 0);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::translate(Game::modelMatrix, 0, FX32(-8), 0);
    MTX::rotateZ(Game::modelMatrix, angle.z);
#ifdef NSMB_PC
    PC_modelVariant = settings & SETTING_PALETTE;
#endif
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

void FenceKoopa::damagePlayer(ActiveCollider& self, Player& player)
{
    fx32 distance = self.intersectionDistX[GROUP_PLAYER];
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp != STOMP_NORMAL)
            return;
        linkPlayer(player.linkedPlayerID);
        collisionDirection = getDirectionOf(distance);
        collisionType |= COLLISION_STOMP;
        return;
    }
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void FenceKoopa::onStomped()
{
    activeCollider.unlink();
    direction = collisionDirection;
    defeat(0, 0, GRAVITY, 0);
}

void FenceKoopa::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    targetVelocity.y = FALL_SPEED;
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    rotation.y = 0;
    position.z = backLayer ? FX32(-256) : FX32(384);
}

bool FenceKoopa::updateMain()
{
    if (Stage::fenceFreezeFlag)
        model.update();
    else
        updateState();
    destroyInactive(0);
    return true;
}

s32 FenceKoopa::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    stompSFX = SFX_KOOPA_STOMP;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    stompTriggerHeight = 4;
    climbDistance = FX32(16);
    verticalFlag = settings >> SETTING_VERTICAL_SHIFT & 1;
    backLayer = settings >> SETTING_BACK_LAYER_SHIFT & 1;
    rotation.y = layerRotationY[backLayer];
    if (!verticalFlag) {
        direction = getHorizontalDirectionToPlayer(position);
        switchState(&FenceKoopa::horizontalClimbState);
    } else {
        direction = getVerticalDirectionToPlayer(position);
        switchState(&FenceKoopa::verticalClimbState);
    }
    return true;
}

bool FenceKoopa::verticalClimbOverJumpState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_JUMP_OVER, FrameCtrl::ONCE, isFast() ? FX32(1.5) : FX32(1.125), 0);
        model.setFrame(0);
        velocity.y = FX32(2);
        updateStep++;
    } else if (updateStep != -1) {
        if (rotation.y != layerRotationY[backLayer]) {
            rotation.y += getTurnStep();
            if (rotation.y == 0x4000 || rotation.y == -0x4000)
                position.z = layerPosition[backLayer];
        }
        updateVerticalVelocity();
        applyVelocity();
        if (position.y < climbOverPosY) {
            position.y = climbOverPosY;
            model.update();
            if (model.frameController.currentFrame >= FX32(13))
                switchState(&FenceKoopa::verticalClimbState);
        }
    }
    return true;
}

bool FenceKoopa::verticalClimbOverGrabState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_GRAB_TOP, FrameCtrl::ONCE, isFast() ? FX32(1.5) : FX32(1.125), 0);
        model.setFrame(0);
        velocity.x = 0;
        changeSides();
        climbOverPosY = position.y;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        if (model.frameController.currentFrame >= FX32(15))
            switchState(&FenceKoopa::verticalClimbOverJumpState);
    }
    return true;
}

bool FenceKoopa::horizontalFlipSideState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_CLIMB_HORIZONTAL, FrameCtrl::LOOPING, isFast() ? FX32(1.5) : FX32(1.125), 0);
        velocity.x = 0;
        changeSides();
        updateStep++;
    } else if (updateStep != -1) {
        rotation.y += getTurnStep();
        if (rotation.y == layerRotationY[backLayer]) {
            if (!verticalFlag)
                switchState(&FenceKoopa::horizontalClimbState);
            else
                switchState(&FenceKoopa::verticalClimbState);
            return true;
        }
        if (rotation.y == 0x4000 || rotation.y == -0x4000)
            position.z = layerPosition[backLayer];
        model.update();
    }
    return true;
}

bool FenceKoopa::verticalClimbState()
{
    if (updateStep == 0) {
        verticalFlag = true;
        if (isFast()) {
            model.init(ANIMATION_CLIMB_VERTICAL, FrameCtrl::LOOPING, FX32(1.5), 0);
            velocity.y = climbFastVelocities[direction];
        } else {
            model.init(ANIMATION_CLIMB_VERTICAL, FrameCtrl::LOOPING, FX32(1.125), 0);
            velocity.y = climbVelocities[direction];
        }
        showLayer();
        updateStep++;
    } else if (updateStep != -1) {
        applyVelocity();
        if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING) != CollisionMgr::NOTHING) {
            direction ^= 1;
            position.y = lastPosition.y;
            velocity.y = -velocity.y;
        } else if (checkAdjacentTile(bottomSensor) == TILE_EMPTY) {
            position.y = lastPosition.y;
            if (direction != RIGHT) {               // it was going down
                direction ^= 1;
                velocity.y = -velocity.y;
            }
        } else if (checkAdjacentTile(topSensor) == TILE_EMPTY) {
            switchState(&FenceKoopa::verticalClimbOverGrabState);
            return true;
        }
        model.update();
    }
    return true;
}

bool FenceKoopa::horizontalClimbState()
{
    if (updateStep == 0) {
        verticalFlag = false;
        if (isFast()) {
            model.init(ANIMATION_CLIMB_HORIZONTAL, FrameCtrl::LOOPING, FX32(1.125), 0);
            velocity.x = climbFastVelocities[direction];
        } else {
            model.init(ANIMATION_CLIMB_HORIZONTAL, FrameCtrl::LOOPING, FX32(0.75), 0);
            velocity.x = climbVelocities[direction];
        }
        showLayer();
        climbDistance = 0;
        updateStep++;
    } else if (updateStep != -1) {
        applyVelocity();
        if (MATH_ABS(climbDistance) < HALF_TILE)
            climbDistance += position.x - lastPosition.x;
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            climbDistance = 0;
            direction ^= 1;
            velocity.x = -velocity.x;
        } else if (MATH_ABS(climbDistance) >= HALF_TILE && checkAdjacentTile(sideSensor) == TILE_EMPTY) {
            position.x = lastPosition.x;
            switchState(&FenceKoopa::horizontalFlipSideState);
            return true;
        }
        model.update();
    }
    return true;
}

void FenceKoopa::updateState()
{
    (this->*updateFunction)();
}

bool FenceKoopa::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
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

bool FenceKoopa::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool FenceKoopa::loadResources()
{
    loadModel();
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

void FenceKoopa::loadModel()
{
    void* file = FS::Cache::loadFile(FILE_MODEL, false);
    if (file == NULL)
        return;
    NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0);
    paletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
}

Object* FenceKoopa::construct()
{
    return new FenceKoopa;
}
