// ov071
#include "Actors/Splunkin.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x564,
    FILE_MODEL = 0x565,
    FILE_CRACK_PATTERN = 0x566
};

enum {
    SFX_CRACK = 0xA3,
    SFX_BREAK = 0xA4
};

enum {
    PARTICLE_BREAK_1 = 0x4C,
    PARTICLE_BREAK_2,
    PARTICLE_BREAK_3,
    PARTICLE_CRACK_1,
    PARTICLE_CRACK_2
};

enum { FULL_HEALTH = 2 };                   // stomps

#define SPLUNKIN_SCALE FX32(1.125)
#define WALK_VELOCITY FX32(0.5)
#define CRACKING_FACTOR 0x120
#define PARTICLE_Z FX32(512)

const u16 Splunkin::paletteOffsets[2] = { 0, 0x20 };
const s16 Splunkin::turnRotationSteps[2] = { 0x200, -0x200 };
const s16 Splunkin::turnRotations[2] = { 0x2000, -0x2000 };
const CollisionMgr::PointSensor Splunkin::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Splunkin::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(16));
const CollisionMgr::PointSensor Splunkin::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), FX32(8));
const AcConfig Splunkin::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile Splunkin::profile = { Splunkin::construct, 0x7F, 0xB8, Splunkin::loadResources };

u16 Splunkin::paletteBase;

inline void Splunkin::resetScale()
{
    scale.x = SPLUNKIN_SCALE;
    scale.y = SPLUNKIN_SCALE;
    scale.z = SPLUNKIN_SCALE;
}

s32 Splunkin::onDestroy()
{
    return 1;
}

void Splunkin::onCleanupResources()
{
}

s32 Splunkin::onRender()
{
    setMaterialPalette(bodyModel, 0, FULL_HEALTH - health);
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    bodyModel.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool Splunkin::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    animateCracking();
    return true;
}

void Splunkin::updateCrackingFactor()
{
    if ((crackingTimer & 7) == 0)
        crackingFactor -= 0x30;
}

void Splunkin::updateCracking()
{
    crackingTimer--;
    if (crackingTimer & 4) {
        updateCrackingFactor();
        crackingScale += crackingFactor;
    } else {
        updateCrackingFactor();
        crackingScale -= crackingFactor;
    }
}

void Splunkin::setCrackingScale()
{
    fx32 factor = crackingScale;
    resetScale();
    if (factor == FX32(1))
        return;
    scale.x = FX_Mul(factor, scale.x);
    scale.y = FX_Mul(factor, scale.y);
    scale.z = FX_Mul(factor, scale.z);
}

void Splunkin::animateCracking()
{
    if (crackingTimer != 0) {
        updateCracking();
        setCrackingScale();
    } else {
        resetScale();
        crackingFactor = CRACKING_FACTOR;
    }
}

void Splunkin::setMaterialPalette(Model& model, u32 material, u32 palette)
{
    model.getMaterialData(material)->texPlttBase = paletteBase + paletteOffsets[palette];
}

s32 Splunkin::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    crackPattern.setFrame(0);
    resetScale();
    accelV = FX32(-0.1875);
    health = FULL_HEALTH;
    direction = getHorizontalDirectionToPlayer(position);
    if (direction == RIGHT) {
        rotation.y = 0x2000;
        velocity.x = WALK_VELOCITY;
        velocity.y = 0;
        velocity.z = 0;
    } else {
        rotation.y = -0x2000;
        velocity.x = -WALK_VELOCITY;
        velocity.y = 0;
        velocity.z = 0;
    }
    targetVelocity.x = FX32(1);
    targetVelocity.y = FX32(-8);
    targetVelocity.z = 0;
    walkSpeed = FX32(1);
    crackingTimer = 0;
    crackingScale = FX32(1);
    crackingFactor = CRACKING_FACTOR;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    switchState(&Splunkin::walkState, NULL);
    return 1;
}

bool Splunkin::turnState(void*)
{
    if (updateStep == 0) {
        direction ^= 1;
        velocity.x = -velocity.x;
        updateStep++;
    } else if (updateStep != -1) {
        rotation.y += turnRotationSteps[direction];
        if (rotation.y == turnRotations[direction])
            switchState(&Splunkin::walkState, NULL);
        updateVerticalVelocity();
        applyVelocityToPosition(Vec3(0, velocity.y, 0));
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        bodyModel.update();
    }
    return true;
}

bool Splunkin::walkState(void*)
{
    if (updateStep == 0) {
        bodyModel.init(0, FrameCtrl::LOOPING, walkSpeed, 0);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        CollisionMgr::Result sides = collisionMgr.updateSideSensors(&velocity.x, CollisionMgr::SENSOR_POINT);
        if (ground != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (sides != CollisionMgr::NOTHING)
            switchState(&Splunkin::turnState, NULL);
        bodyModel.update();
    }
    return true;
}

void Splunkin::onStomped()
{
    Vec3 center(position.x, position.y + FX32(8), PARTICLE_Z);
    Particle::Handler::createParticle(PARTICLE_BREAK_1, center);
    Particle::Handler::createParticle(PARTICLE_BREAK_2, center);
    Particle::Handler::createParticle(PARTICLE_BREAK_3, center);
    destroy(true);
}

inline void Splunkin::lookTo(u8 newDirection)
{
    direction = newDirection;
    if (turnRotationSteps[newDirection] > 0) {
        rotation.y = 0x2000;
        velocity.x = WALK_VELOCITY;
    } else {
        rotation.y = -0x2000;
        velocity.x = -WALK_VELOCITY;
    }
}

void Splunkin::damagePlayer(ActiveCollider& self, Player& player)
{
    PlayerStompType stomp = updatePlayerStomp(self, FX32(0.28125), true, false);
    if (stomp != STOMP_NONE) {
        if (player.currentPowerup == POWERUP_MINI && stomp != STOMP_NORMAL)
            return;
        if (health != 0)
            health--;
        crackPattern.setFrame(FX32(1));
        if (health == 0) {
            SND::playSFX(SFX_BREAK, &position);
            collisionType |= COLLISION_STOMP;
            return;
        }
        SND::playSFX(SFX_CRACK, &position);
        crackingTimer = 32;
        crackingScale = FX32(1);
        velocity.x <<= 1;
        walkSpeed <<= 1;
        bodyModel.init(0, FrameCtrl::LOOPING, walkSpeed, 0);
        Vec3 center(position.x, position.y + FX32(8), PARTICLE_Z);
        Particle::Handler::createParticle(PARTICLE_CRACK_1, center);
        Particle::Handler::createParticle(PARTICLE_CRACK_2, center);
        return;
    }

    fx32 distanceX = self.intersectionDistX[GROUP_PLAYER];
    u8 playerSide = getDirectionOf(distanceX);
    if (player.getShellState() == SHELL_IDLE) {
        // Not hurt in the shell: the player stops, and it turns around when it walked towards them.
        if (distanceX > 0 && player.velH > 0)
            player.velH = 0;
        else if (distanceX < 0 && player.velH < 0)
            player.velH = 0;
        if (direction != playerSide && !isInState(&Splunkin::turnState))
            switchState(&Splunkin::turnState, NULL);
        return;
    }

    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    u8 lastDirection = direction;
    u8 directionToPlayer = getHorizontalDirectionToPlayer(position);
    if (isInState(&Splunkin::turnState)) {
        lookTo(directionToPlayer);
    } else if (directionToPlayer != lastDirection) {
        direction = directionToPlayer;
        velocity.x = -velocity.x;
        rotation.y = turnRotations[directionToPlayer];
    }
    switchState(&Splunkin::walkState, NULL);
}

void Splunkin::entityCollision(ActiveCollider&, StageActor&)
{
    fx32 distanceX = activeCollider.intersectionDistX[GROUP_ENTITY];
    bool walksInto = (direction == LEFT && distanceX > 0) || (direction == RIGHT && distanceX < 0);
    if (walksInto && !isInState(&Splunkin::turnState))
        switchState(&Splunkin::turnState, NULL);
}

bool Splunkin::playerCollision(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType != ACTOR_PLAYER)
        return false;
    return StageEntity::playerCollision(self, other);
}

bool Splunkin::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&Splunkin::walkState, NULL);
    return (this->*updateFunction)(arg);
}

bool Splunkin::switchState(StateFunction function, void* arg)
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

bool Splunkin::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!bodyModel.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return crackPattern.create(&bodyModel.renderObj, FS::Cache::getFile(FILE_CRACK_PATTERN), 0, bodyModel.texture);
}

bool Splunkin::loadResources()
{
    void* file = FS::Cache::loadFile(FILE_MODEL, false);
    if (file != NULL) {
        NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0);
        paletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_CRACK_PATTERN, false);
    return true;
}

Object* Splunkin::construct()
{
    return new Splunkin;
}
