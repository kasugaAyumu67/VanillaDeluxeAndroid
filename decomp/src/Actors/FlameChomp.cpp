// ov070
#include "Actors/FlameChomp.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x56B,
    FILE_MODEL = 0x56C,
    FILE_BALL = 0x56D,
    FILE_BALL_PATTERN = 0x56E
};

enum {
    SFX_EXPLOSION = 0x69,
    SFX_SPIT = 0x8C
};

enum {
    ANIMATION_FLY,
    ANIMATION_SPIT
};

enum { BALL_FRAME_COUNT = 8 };

enum {
    BALL_SPACING = 8,
    DEFEATED_BALL_SPACING = 2,
    FIRST_CHASE_TIME = 64,
    CHASE_TIME = 192,
    BLINK_TIME = 64,                        // before it explodes
    SPIT_TIME = 32,
    BLAST_TIME = 16
};

#define SPEED_LIMIT FX32(1.0625)
#define BLAST_SIZE FX32(18)
#define STOMP_VELOCITY FX32(0.28125)

const AcConfig FlameChomp::acConfig = {
    { 0, 0, FX32(8), FX32(8) }, GROUP_CHASER, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const ActorProfile FlameChomp::profile = { construct, FLAME_CHOMP, 0x7C, loadResources };

inline void FlameChomp::die()
{
    updateStateID = UPDATE_MAIN;
    switchState(&FlameChomp::defeatedState, NULL);
}

inline void FlameChomp::drawBall(const Vec3& center, const Vec3& ballScale)
{
    MTX::setTranslation(Game::modelMatrix, center.x, center.y, center.z);
    ballModel.drawAt(Game::modelMatrix, &ballScale);
}

void FlameChomp::onMegaHit()
{
    StageEntity::onMegaHit();
    die();
}

void FlameChomp::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    die();
}

void FlameChomp::onSlidingHit()
{
    StageEntity::onSlidingHit();
    die();
}

void FlameChomp::onStarmanHit()
{
    StageEntity::onStarmanHit();
    die();
}

void FlameChomp::onFireballHit()
{
    StageEntity::onFireballHit();
    die();
}

void FlameChomp::onEntityHit()
{
    StageEntity::onEntityHit();
    die();
}

void FlameChomp::onStomped()
{
    switchState(&FlameChomp::defeatedState, NULL);
}

void FlameChomp::damagePlayer(ActiveCollider& self, Player& player)
{
    if (isInState(&FlameChomp::explodeState)) {
        if (!player.isUnhurtable())
            player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        return;
    }
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL)
            setStompCollision(player);
        return;
    }
    if (player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

s32 FlameChomp::onRender()
{
    if (isInState(&FlameChomp::explodeState))
        return true;
    applyFireballWiggle();
    if (isInState(&FlameChomp::chaseState) && ballCount == 0 && timer < BLINK_TIME && ((timer >> 2) & 1))
        return true;

    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateX(Game::modelMatrix, -FX_Sin(angle));
    MTX::rotateY(Game::modelMatrix, FX_Cos(angle));
    model.drawAt(Game::modelMatrix, &wiggleScale);

    s32 count = ballCount;
    s32 index = trailIndex - 1 - (ballSpacing >> 1);
    fx32 z = position.z - FX32(32);
    for (s32 i = 0; i < count; i++) {
        index -= ballSpacing;
        const Vec2& place = trail[index & (TRAIL_LENGTH - 1)];
        static const Vec3 ballScale(0xB33, 0xB33, 0xB33);
        drawBall(Vec3(place.x, place.y, z), ballScale);
        z -= FX32(1);
    }

    if (isInState(&FlameChomp::spitState)) {
        fx32 size = FX32(1) - ((timer - 1) << 7);
        Vec3 mouth(position.x + (FX_Cos(angle) << 2), position.y + (FX_Sin(angle) << 2), position.z + FX32(31));
        drawBall(mouth, Vec3(size, size, size));
    }
    return true;
}

bool FlameChomp::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState();
    if (model.animID == ANIMATION_SPIT && model.finished())
        model.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(1), 0);
    model.update();
    ballFrame++;
    ballPattern.setFrame((ballFrame % BALL_FRAME_COUNT) << 12);
    Vec2& place = trail[trailIndex++ % TRAIL_LENGTH];
    place.x = position.x;
    place.y = position.y;
    return true;
}

s32 FlameChomp::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 128;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 128;
    renderSize.y = 128;
    properties = 0;
    spawnSettings = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    updateAngle();
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = 0;
    targetVelocity.z = 0;
    accelV = 0;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    model.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(1), 0);
    ballSpacing = BALL_SPACING;
    timer = FIRST_CHASE_TIME;
    updateFunction = NULL;
    switchState(&FlameChomp::chaseState, NULL);
    clearTrail();
    ballCount = BALL_COUNT;
    trailIndex = 0;
    ballFrame = 0;
    return true;
}

bool FlameChomp::defeatedState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.unlink();
        velocity.x = 0;
        velocity.y = FX32(3);
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FX32(-4);
        targetVelocity.z = 0;
        accelV = FX32(-0.1875);
    } else if (updateStep != -1) {
        ballSpacing = MATH_MAX(ballSpacing - 1, DEFEATED_BALL_SPACING);
        updateVerticalVelocity();
        applyVelocity();
    }
    return true;
}

bool FlameChomp::explodeState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        timer = BLAST_TIME;
        activeCollider.unlink();
        Particle::Handler::createParticle(0x13, position);
        Particle::Handler::createParticle(0x14, position);
        Particle::Handler::createParticle(0x15, position);
        Particle::Handler::createParticle(0x16, position);
        Particle::Handler::createParticle(0x17, position);
        Particle::Handler::createParticle(0x18, position);
        Particle::Handler::createParticle(0x19, position);
        SND::playSFX(SFX_EXPLOSION, &position);
        activeCollider.config.detectAttacks = 0;
        activeCollider.config.rect.halfWidth = BLAST_SIZE;
        activeCollider.config.rect.halfHeight = BLAST_SIZE;
        properties = NO_GROUND_POUND | NO_MEGA_KICK | NO_MEGA | NO_STARMAN | NO_SLIDING | NO_BLUE_SHELL | 0x2000
            | NO_FIREBALL | SURVIVES_GOAL;
        spawnSettings = 0;
    } else if (updateStep != -1) {
        activeCollider.link();
        timer--;
        if (timer == 0)
            Base::destroy();
    }
    return true;
}

bool FlameChomp::spitState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        updateAngle();
        timer = SPIT_TIME;
        model.init(ANIMATION_SPIT, FrameCtrl::ONCE, FX32(1), 0);
    } else if (updateStep != -1) {
        timer--;
        if (timer == 1) {
            Vec3 mouth;
            mouth.x = position.x + (FX_Cos(angle) << 2);
            mouth.y = position.y + (FX_Sin(angle) << 2);
            mouth.z = position.z + FX32(32);
            FlameChompFireball* ball = static_cast<FlameChompFireball*>(
                Actor::spawnActor(FlameChompFireball::FLAME_CHOMP_FIREBALL, 0, &mouth, NULL, NULL, NULL));
            if (ball != NULL) {
                SND::playSFX(SFX_SPIT, &position);
                ball->setDirection(angle);
            }
        } else if (timer == 0) {
            ballCount--;
            timer = CHASE_TIME;
            switchState(&FlameChomp::chaseState, NULL);
        }
    }
    return true;
}

bool FlameChomp::chaseState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        steer();
        applyVelocity();
        if (timer != 0)
            timer--;
        if (timer == 0) {
            if (ballCount != 0)
                switchState(&FlameChomp::spitState, NULL);
            else
                switchState(&FlameChomp::explodeState, NULL);
        }
    }
    return true;
}

void FlameChomp::steer()
{
    position += velocity;                   // it looks from where it will be
    u16 way = updateAngle();
    position = lastPosition;
    velocity.x = Math::atMost(Math::atLeast(velocity.x + (FX_Cos(way) >> 5), -SPEED_LIMIT), SPEED_LIMIT);
    targetVelocity.x = velocity.x;
    velocity.y = Math::atMost(Math::atLeast(velocity.y + (FX_Sin(way) >> 5), -SPEED_LIMIT), SPEED_LIMIT);
    targetVelocity.y = velocity.y;
}

u16 FlameChomp::updateAngle()
{
    Vec2 distance;
    getPlayerDistance(distance);
    angle = FX_Atan2Idx(distance.y, distance.x);
    return angle;
}

void FlameChomp::getPlayerDistance(Vec2& distance) const
{
    s32 x, y;
    if (getClosestPlayer(&x, &y) == NULL) {
        distance.x = 0;
        distance.y = 0;
    } else {
        distance.x = x << 12;
        distance.y = y << 12;
    }
}

void FlameChomp::clearTrail()
{
    for (Vec2* place = trail; place < trail + TRAIL_LENGTH; place++) {
        place->x = position.x;
        place->y = position.y;
    }
}

bool FlameChomp::updateState()
{
    return (this->*updateFunction)(NULL);
}

bool FlameChomp::switchState(StateFunction function, void* arg)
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

bool FlameChomp::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!ballModel.create(FS::Cache::getFile(FILE_BALL), 0, 0))
        return false;
    if (!ballPattern.create(&ballModel.renderObj, FS::Cache::getFile(FILE_BALL_PATTERN), 0, ballModel.texture))
        return false;
    ballPattern.setFrame(0);
    return true;
}

bool FlameChomp::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_BALL, false);
    FS::Cache::loadFile(FILE_BALL_PATTERN, false);
    FlameChompFireball::loadResources();
    return true;
}

Object* FlameChomp::construct()
{
    return new FlameChomp;
}
