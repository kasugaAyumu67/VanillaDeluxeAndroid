// ov035
#include "Actors/SkeeterBomb.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x4AF,
    FILE_MODEL = 0x4B0,
    FILE_PATTERN = 0x4B1
};

enum { SFX_BOMB_DROPPED = 0x96 };

enum {
    PARTICLE_BUBBLES_1 = 0xDB,
    PARTICLE_BUBBLES_2 = 0xDC
};

#define DROP_VELOCITY FX32(-3.25)
#define SINK_VELOCITY FX32(-0.625)
#define BUBBLE_DEPTH FX32(22.625)

const CollisionMgr::LineSensorH SkeeterBomb::bottomSensor(
    CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_STOMP_BLOCKS | CollisionMgr::SENSOR_BREAK_SOUND
        | CollisionMgr::SENSOR_ONLY_LOOK, FX32(-8), FX32(7), 0);
const AcConfig SkeeterBomb::acConfig = {
    { 0, 0, FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_ENTITY, AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile SkeeterBomb::profile = { construct, SKEETER_BOMB, 0x8D, loadResources };

s32 SkeeterBomb::onDestroy()
{
    return true;
}

void SkeeterBomb::onCleanupResources()
{
    activeCollider.unlink();
}

s32 SkeeterBomb::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

bool SkeeterBomb::preRender()
{
    onScreen = StageEntity::preRender();
    return onScreen;
}

bool SkeeterBomb::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    surfaceY = Stage::liquidPosition[Game::localPlayerID];
    return true;
}

s32 SkeeterBomb::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    properties = PROPERTY_1 | NO_GROUND_POUND;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    SND::playSFX(SFX_BOMB_DROPPED, &position);
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    surfaceY = Stage::liquidPosition[Game::localPlayerID];
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 16;
    renderSize.y = 16;
    switchState(&SkeeterBomb::fallState, NULL);
    return true;
}

void SkeeterBomb::burst()
{
    Particle::Handler::createSmokePuff(position);
    destroy(true);
}

void SkeeterBomb::slowDown()
{
    velocity.y += FX32(0.25);
    if (velocity.y > SINK_VELOCITY)
        velocity.y = SINK_VELOCITY;
}

bool SkeeterBomb::fallState(void* arg)
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
        velocity.x = 0;
        velocity.y = DROP_VELOCITY;
        velocity.z = 0;
        unk4CC = 0;
        sinkStage = ABOVE_WATER;
        onScreen = false;
        updateStep++;
    } else if (updateStep != -1) {
        slowDown();
        applyMovement();
        fx32 surface = Stage::liquidPosition[Game::localPlayerID];
        if (position.y > surface) {
            position.y = surface;
        } else if (sinkStage == ABOVE_WATER) {
            Particle::Handler::createWaterParticles(Vec3(position.x, surface, position.z));
            SND::playSFX(SFX_SPLASH, &position);
            Liquid::addRipple(position.x, 1);
            sinkStage = IN_WATER;
        } else if (sinkStage == IN_WATER && position.y <= surface - BUBBLE_DEPTH) {
            if (onScreen) {
                Vec3 top(position.x, position.y + FX32(8), position.z);
                Particle::Handler::createParticle(PARTICLE_BUBBLES_1, top);
                Particle::Handler::createParticle(PARTICLE_BUBBLES_2, top);
            }
            sinkStage = MADE_BUBBLES;
        }
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        if (ground != CollisionMgr::NOTHING && !(ground & CollisionMgr::BRICK_HIT)) {
            onStomped();
            return true;
        }
        model.update();
    }
    return true;
}

bool SkeeterBomb::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool SkeeterBomb::switchState(StateFunction function, void* arg)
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

bool SkeeterBomb::updateDefeated()
{
    if (direction != RIGHT)
        rotation.z += 0x300;
    else
        rotation.z -= 0x300;
    updateVerticalVelocity();
    applyVelocity();
    updateAnimation();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

void SkeeterBomb::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    burst();
}

void SkeeterBomb::onBlockHit()
{
    direction = blockHitDirection;
    SND::playSFX(SFX_HIT, &position);
    burst();
}

void SkeeterBomb::onStomped()
{
    SND::playSFX(SFX_HIT, &position);
    burst();
}

void SkeeterBomb::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable())
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    collisionType |= COLLISION_STOMP;
}

void SkeeterBomb::entityCollision(ActiveCollider& self, StageActor& actor)
{
}

bool SkeeterBomb::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!pattern.create(&model.renderObj, FS::Cache::getFile(FILE_PATTERN), 0, model.texture))
        return false;
    pattern.setFrame(0);
    return true;
}

bool SkeeterBomb::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_PATTERN, false);
    return true;
}

Object* SkeeterBomb::construct()
{
    return new SkeeterBomb;
}
