// ov116
#include "Actors/SnowyBranch.hpp"
#include "Game/Game.hpp"
#include "Game/StageView.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BRANCH_RIGHT = 0x549,
    FILE_BRANCH_LEFT = 0x54A,
    FILE_SNOW = 0x54B,
    FILE_PILE = 0x54C
};

enum {
    SFX_SNOW_FALL = 0xB5,
    SFX_SNOW_BURST = 0xB6
};

enum {
    PARTICLE_SNOW_BURST_1 = 0x96,
    PARTICLE_SNOW_BURST_2 = 0x97,
    PARTICLE_SNOW_LANDS = 0xE1
};

#define FRONT_Z FX32(512)
#define BRANCH_Z FX32(-1)

#define NEAR_X 80                           // pixels
#define SHAKE_FRAMES 46
#define LOOSEN_FRAMES 16
#define SWING_FRAMES 20
#define SPRING_DELAY 14
#define PILE_FRAMES 160
#define PILE_MELTS_AT 70

#define SNOW_BRANCH_ANGLE 0xC00             // with the snow on it
#define FREE_BRANCH_ANGLE 0x1800
#define SWING_ANGLE 0x200                   // around these
#define SHAKE_SPEED 0xC0
#define SWING_SPEED 0x120
#define SPRING_STEPS 13                     // 0x100 each

#define BRANCH_X FX32(5)
#define SNOW_X FX32(23)                     // from the tree
#define SNOW_Y FX32(5)

const CollisionMgr::PointSensor SnowyBranch::bottomSensor(0, FX32(8), 0);
const AcConfig SnowyBranch::acConfig = {
    { 0, 0, FX32(12), FX32(6) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, StageEntity::damagePlayerCallback
};

const ActorProfile SnowyBranch::profile = { SnowyBranch::construct, 0xD4, 0x102, SnowyBranch::loadResources };

// It swings on for a while in its place without the snow.
inline void SnowyBranch::swingBranch()
{
    if (frames == 0) {
        branchRotation.z = isLeft ? -FREE_BRANCH_ANGLE : FREE_BRANCH_ANGLE;
        return;
    }
    if (!swingsBack) {
        swingAngle += SWING_SPEED;
        if (swingAngle >= SWING_ANGLE)
            swingsBack = true;
        branchRotation.z = isLeft ? swingAngle - FREE_BRANCH_ANGLE : swingAngle + FREE_BRANCH_ANGLE;
    } else {
        swingAngle -= SWING_SPEED;
        if (swingAngle <= -SWING_ANGLE)
            swingsBack = false;
        branchRotation.z = isLeft ? -FREE_BRANCH_ANGLE - swingAngle : FREE_BRANCH_ANGLE - swingAngle;
    }
    frames--;
}

inline void SnowyBranch::springBranch()
{
    if (timer != 0) {
        timer--;
    } else if (springStep < SPRING_STEPS) {
        springStep += 3;
        s32 angle = springStep << 8;
        branchRotation.z = isLeft ? -SNOW_BRANCH_ANGLE - angle : angle + SNOW_BRANCH_ANGLE;
    } else {
        swingBranch();
    }
}

inline void SnowyBranch::burst()
{
    Vec3 place(snowPosition.x, snowPosition.y, FRONT_Z);
    Particle::Handler::createParticle(PARTICLE_SNOW_BURST_1, place);
    Particle::Handler::createParticle(PARTICLE_SNOW_BURST_2, place);
}

s32 SnowyBranch::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    for (s32 i = 0; i < MODEL_COUNT; i++) {
        NNSi_G3dModifyMatFlag(models[i].data, true, NNS_G3D_MATFLAG_AMBIENT);
        NNSi_G3dModifyMatFlag(models[i].data, true, NNS_G3D_MATFLAG_EMISSION);
    }
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    collisionMgr.linkedPlatformMgr = NULL;

    isLeft = (settings & SETTING_LEFT) ? true : false;
    branchRotation = rotation;
    spawnPosition = position;
    snowPosition = position;
    branchPosition = position;
    if (!isLeft) {
        branchPosition.x += BRANCH_X;
        snowPosition.x += SNOW_X;
        snowPosition.y += SNOW_Y;
        branchRotation.z = SNOW_BRANCH_ANGLE;
        snowBox.x = SNOW_X;
        snowBox.y = SNOW_Y;
    } else {
        branchPosition.x -= BRANCH_X;
        snowPosition.x -= SNOW_X;
        snowPosition.y += SNOW_Y;
        branchRotation.z = -SNOW_BRANCH_ANGLE;
        snowBox.x = -SNOW_X;
        snowBox.y = SNOW_Y;
    }
    snowBox.halfWidth = FX32(12);
    snowBox.halfHeight = FX32(6);
    activeCollider.config.rect = snowBox;
    rotation.z = branchRotation.z;
    snowRestPosition = snowPosition;
    springStep = 0;
    player = NULL;
    pileScale = scale;
    snowShape = SNOW_ON_BRANCH;
    switchState(&SnowyBranch::waitState, NULL);
    return 1;
}

s32 SnowyBranch::onRender()
{
    Vec3 place(snowPosition);
    if (updateFunction != &SnowyBranch::goneState) {
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
        if (snowShape == SNOW_PILE) {
            if (pileScale.y > 0)
                models[MODEL_PILE].drawAt(Game::modelMatrix, &pileScale);
        } else {
            if (scale.y > 0)
                models[MODEL_SNOW].drawAt(Game::modelMatrix, &scale);
        }
    }
    place = branchPosition;
    place.z = BRANCH_Z;
    VecFx32 branchScale = { FX32(1), FX32(1), FX32(1) };
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, branchRotation.x, branchRotation.y, branchRotation.z);
    models[isLeft + MODEL_BRANCH_RIGHT].drawAt(Game::modelMatrix, &branchScale);
    return 1;
}

bool SnowyBranch::updateMain()
{
    (this->*updateFunction)(NULL);
    destroyInactive(0);
    return true;
}

bool SnowyBranch::goneState(void* silent)
{
    if (updateStep == 0) {
        activeCollider.unlink();
        if (!silent)
            SND::playSFX(SFX_SNOW_BURST, &position);
        updateStep++;
    }
    return true;
}

// The timer: how long the pile still lies there. With a player in it: 0 until a key is pressed, then the pile bulges
// for a few frames.
bool SnowyBranch::pileState(void*)
{
    enum { BULGE_FRAMES = 6 };

    if (updateStep == 0) {
        timer = player != NULL ? 0 : PILE_FRAMES;
        updateStep++;
    } else if (updateStep != -1) {
        swingBranch();
        if (player == NULL && timer < PILE_MELTS_AT && pileScale.y > 0) {
            pileScale.y -= FX32(0.015625);
            if (pileScale.y < 0)
                pileScale.y = 0;
        }
        if (player != NULL) {
            if (!(player->physicsFlag & PlayerBase::PHYSICS_BURIED)) {
                burst();
                switchState(&SnowyBranch::goneState, NULL);
            } else if (timer == 0) {
                if (player->getKeysPressed())
                    timer = 1;
            } else {
                if (timer < BULGE_FRAMES / 2)
                    pileScale.y += timer * FX32(0.046875);
                else
                    pileScale.y -= (timer - BULGE_FRAMES / 2) * FX32(0.046875);
                timer++;
                if (timer >= BULGE_FRAMES)
                    timer = 0;
            }
        } else if (timer != 0) {
            timer--;
        } else {
            switchState(&SnowyBranch::goneState, NULL);
        }
    }
    return true;
}

bool SnowyBranch::landState(void*)
{
    if (updateStep == 0) {
        activeCollider.unlink();
        snowPosition.z = FRONT_Z;
        SND::playSFX(SFX_SNOW_BURST, &snowPosition);
        snowShape = SNOW_PILE;
        if (player != NULL)
            snowPosition.y -= FX32(4);
        Vec3 place(snowPosition.x, snowPosition.y + FX32(8), snowPosition.z + FX32(64));
        Particle::Handler::createParticle(PARTICLE_SNOW_LANDS, place);
        updateStep++;
    } else if (updateStep != -1) {
        springBranch();
        if (scale.y > 0) {
            scale.y -= FX32(0.5);
            if (scale.y < 0) {
                scale.y = 0;
                switchState(&SnowyBranch::pileState, NULL);
            }
        } else {
            scale.y = 0;
            switchState(&SnowyBranch::pileState, NULL);
        }
    }
    return true;
}

bool SnowyBranch::fallState(void*)
{
    if (updateStep == 0) {
        swingAngle = 0;
        swingsBack = false;
        frames = SWING_FRAMES;
        rotation.z = 0;
        velocity.y = 0;
        gravity = FX32(0.1875);
        timer = SPRING_DELAY;
        springStep = 0;
        updateStep++;
    } else if (updateStep != -1) {
        springBranch();
        if (rotation.z != 0) {
            if (isLeft)
                rotation.z += 0x200;
            else
                rotation.z -= 0x200;
        }
        scale.y += FX32(0.046875);

        Vec3 ownPosition(position);             // what moves here is the snow
        position = snowPosition;
        if (player != NULL) {
            position.y = player->position.y;
        } else {
            velocity.y -= gravity;
            applyMovement();
        }
        snowPosition = position;
        if (collisionMgr.updateGroundCollision()) {
            if (player == NULL)
                snowPosition.y = position.y - FX32(4);
            switchState(&SnowyBranch::landState, NULL);
        } else if (player != NULL) {
            if (player->collisionFlag & PlayerBase::TOUCHES_GROUND) {
                switchState(&SnowyBranch::landState, NULL);
            } else if (!(player->physicsFlag & PlayerBase::PHYSICS_BURIED)) {
                burst();
                switchState(&SnowyBranch::goneState, NULL);
            }
        }
        position = ownPosition;

        snowBox.y = snowPosition.y - snowRestPosition.y + SNOW_Y;
        activeCollider.config.rect = snowBox;
        fx32 boxY = viewOffset.y << 12;
        fx32 halfHeight = (activeSize.y << 11) + FX32(48);
        Rectangle<fx32> view;
        if (StageView::get(viewID, &view) == NULL)
            return true;
        fx32 y = -(snowPosition.y + boxY + halfHeight) + view.y;
        if ((u32)(y + halfHeight) >= (u32)view.height) {        // it fell out of the view
            position = spawnPosition;
            snowPosition = spawnPosition;
            switchState(&SnowyBranch::goneState, (void*)true);
        }
    }
    return true;
}

// The snow starts to slide off.
bool SnowyBranch::loosenState(void*)
{
    if (updateStep == 0) {
        frames = LOOSEN_FRAMES;
        gravity = FX32(0.03125);
        updateStep++;
    } else if (updateStep != -1) {
        rotation.z = branchRotation.z;
        scale.y += FX32(0.0078125);
        velocity.y -= gravity;
        Vec3 ownPosition(position);
        position = snowPosition;
        applyMovement();
        snowPosition = position;
        position = ownPosition;
        frames--;
        if (frames == 0)
            switchState(&SnowyBranch::fallState, NULL);
    }
    return true;
}

bool SnowyBranch::shakeState(void*)
{
    if (updateStep == 0) {
        frames = SHAKE_FRAMES;
        swingAngle = 0;
        swingsBack = false;
        SND::playSFX(SFX_SNOW_FALL, &snowPosition);
        updateStep++;
    } else if (updateStep != -1) {
        frames--;
        if (frames == 0) {
            branchRotation.z = isLeft ? -SNOW_BRANCH_ANGLE : SNOW_BRANCH_ANGLE;
            snowPosition = snowRestPosition;
            switchState(&SnowyBranch::loosenState, NULL);
        } else if (!swingsBack) {
            swingAngle += SHAKE_SPEED;
            if (swingAngle >= SWING_ANGLE)
                swingsBack = true;
            if (isLeft) {
                snowPosition.y = snowRestPosition.y - (swingAngle << 3);
                branchRotation.z = swingAngle - SNOW_BRANCH_ANGLE;
            } else {
                snowPosition.y = snowRestPosition.y + (swingAngle << 3);
                branchRotation.z = swingAngle + SNOW_BRANCH_ANGLE;
            }
        } else {
            swingAngle -= SHAKE_SPEED;
            if (swingAngle <= -SWING_ANGLE)
                swingsBack = false;
            if (isLeft) {
                snowPosition.y = snowRestPosition.y + (swingAngle << 3);
                branchRotation.z = -SNOW_BRANCH_ANGLE - swingAngle;
            } else {
                snowPosition.y = snowRestPosition.y - (swingAngle << 3);
                branchRotation.z = SNOW_BRANCH_ANGLE - swingAngle;
            }
        }
        rotation.z = branchRotation.z;
    }
    return true;
}

bool SnowyBranch::waitState(void*)
{
    if (updateStep == 0) {
        velocity.x = 0;
        velocity.y = 0;
        updateStep++;
    } else if (updateStep != -1) {
        Vec2 distance;
        getClosestPlayer(&distance.x, &distance.y);
        if (MATH_ABS(distance.x) < NEAR_X)
            switchState(&SnowyBranch::shakeState, NULL);
    }
    return true;
}

bool SnowyBranch::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

void SnowyBranch::onBlueShellHit()
{
    burst();
    switchState(&SnowyBranch::goneState, NULL);
}

void SnowyBranch::damagePlayer(ActiveCollider& self, Player& hitPlayer)
{
    player = &hitPlayer;
    if (!player->isStarman() && !player->isMega()) {
        player->bury();
        activeCollider.unlink();
        snowPosition.z = FRONT_Z;
        if (updateFunction != &SnowyBranch::fallState)
            switchState(&SnowyBranch::fallState, NULL);
        return;
    }
    burst();
    switchState(&SnowyBranch::goneState, NULL);
}

bool SnowyBranch::onPrepareResources()
{
    if (!models[MODEL_SNOW].create(FS::Cache::getFile(FILE_SNOW), 0, 0))
        return false;
    if (!models[MODEL_BRANCH_RIGHT].create(FS::Cache::getFile(FILE_BRANCH_RIGHT), 0, 0))
        return false;
    if (!models[MODEL_BRANCH_LEFT].create(FS::Cache::getFile(FILE_BRANCH_LEFT), 0, 0))
        return false;
    return models[MODEL_PILE].create(FS::Cache::getFile(FILE_PILE), 0, 0);
}

bool SnowyBranch::loadResources()
{
    FS::Cache::loadFile(FILE_BRANCH_RIGHT, false);
    FS::Cache::loadFile(FILE_BRANCH_LEFT, false);
    FS::Cache::loadFile(FILE_SNOW, false);
    FS::Cache::loadFile(FILE_PILE, false);
    return true;
}

Object* SnowyBranch::construct()
{
    return new SnowyBranch;
}
