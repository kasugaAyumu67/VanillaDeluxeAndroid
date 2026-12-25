// ov013
#include "Actors/Bowser.hpp"
#include "Actors/BowserFlame.hpp"
#include "Game/Game.hpp"
#include "Game/Projectile.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Sound/SND.hpp"

// Bowser's attacks: flames from the mouth, and Dry Bowser's bones.

enum { ANIM_ROAR3 = 17 };

enum BossParticle {
    PARTICLE_BURST1 = 21,
    PARTICLE_BURST2
};

enum {
    SFX_ROAR = 0xDB,
    SFX_BREATHES_FIRE = 0xE3,
    SFX_THROWS_BONE = 0x135
};

enum { BURST_COUNT = 5 };

#define FLAME_KIND(kind) ((kind) << BowserFlame::SETTING_KIND_SHIFT)
#define GIANT_FLAME_SCALE FX32(1.25)

// Frames of the animations.
#define THROW_AIM_FRAME FX32(22.5)
#define THROW_FRAME FX32(24)
#define HOP_BREATH_FRAME FX32(34)
#define HOP_FLAME_FRAME FX32(36)
#define HOP_LANDS_FRAME FX32(47)
#define HOP_LEAVES_FRAME FX32(13)           // from here to the next one it can't turn
#define HOP_STANDS_FRAME FX32(50)
#define FIRE_BREATH_FRAME FX32(24)
#define FIRE_FLAME_FRAME FX32(26)
#define BURST_BREATH_FRAME FX32(26)
#define BURST_BREATH_LAST_FRAME FX32(78)
#define BURST_FLAME_FRAME FX32(28)
#define BURST_FLAME_LAST_FRAME FX32(82)
#define BURST_FLAME_FRAMES FX32(13.5)       // from one flame to the next

// The first one goes to the left and up, the last one down; seen from the side, 0x8000 is straight to the left.
const s16 Bowser::burstAngles[BURST_COUNT] = { -0x6200, -0x7480, 0x7970, 0x6680, 0x5400 };

void Bowser::spawnBurstFlame(Vec3& place)
{
    place.x += FX32(12);
    place.y += FX32(10);
    fx32 flameScale = GIANT_FLAME_SCALE;
    u32 angle = (burstAngles[burstCount] << BowserFlame::SETTING_ANGLE_SHIFT) & 0xFFFF0;
    Actor::spawnActor(BowserFlame::BOWSER_FLAME_ID, angle | BowserFlame::AT_AN_ANGLE | FLAME_KIND(kind), &place, NULL,
                      &flameScale, NULL);
}

void Bowser::spawnTripleFlames(Vec3& place)
{
    static const u32 flames[3] = {
        BowserFlame::SPREADS,
        BowserFlame::SLOWS_DOWN,
        BowserFlame::SPREADS | 1 << BowserFlame::SETTING_HEIGHT_SHIFT
    };
    u32 kindSetting = FLAME_KIND(kind);
    fx32 flameScale = GIANT_FLAME_SCALE;
    for (s32 i = 0; i < 3; i++)
        Actor::spawnActor(BowserFlame::BOWSER_FLAME_ID, flames[i] | kindSetting, &place, NULL, &flameScale, NULL);
}

void Bowser::spawnGiantFlame(Vec3& place)
{
    fx32 flameScale = GIANT_FLAME_SCALE;
    Actor::spawnActor(BowserFlame::BOWSER_FLAME_ID,
                      BowserFlame::SLOWS_DOWN | 1 << BowserFlame::SETTING_SHORT_SHIFT | FLAME_KIND(kind), &place, NULL,
                      &flameScale, NULL);
}

void Bowser::spawnFlame(Vec3& place)
{
    fx32 flameScale = FX32(1);
    Actor::spawnActor(BowserFlame::BOWSER_FLAME_ID, BowserFlame::STRAIGHT | FLAME_KIND(kind), &place, NULL, &flameScale,
                      NULL);
}

void Bowser::breatheFlames()
{
    Vec3 place(mouth.x - FX32(12), mouth.y - FX32(6), mouth.z);
    SND::playSFX(SFX_BREATHES_FIRE, &place);
    (this->*spawnFlames)(place);
}

void Bowser::throwBone()
{
    Vec3 place(hand.x, hand.y, hand.z - FX32(16));
    SND::playSFX(SFX_THROWS_BONE, &place);
    Projectiles::spawn(Projectile::DRY_BOWSER_BONE, place, 0, 0, NULL, NULL);
}

bool Bowser::throwState(bool switching)
{
    if (updateStep == 0) {
        stop();
        turnsHead = true;
        turnTimer = 0;
        startThrow();
        bonesLeft = 3;
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        levelHeadThrowing();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (model.frameController.currentFrame == THROW_AIM_FRAME) {
            wantedNodes |= WANTS_HAND;
        } else if (model.frameController.currentFrame == THROW_FRAME) {
            wantedNodes &= ~WANTS_HAND;
            throwBone();
        }
        if (turnToPlayer())
            return true;
        if (model.finished()) {
            bonesLeft--;
            if (bonesLeft != 0)
                model.frameController.currentFrame = 0;
            else
                switchToWalk();
        }
    }
    return true;
}

// Fire with a little jump, so that the flame is higher.
bool Bowser::hopFireState(bool switching)
{
    if (updateStep == 0) {
        stop();
        turnsHead = true;
        turnTimer = 0;
        startHopFire();
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        levelHeadBreathing();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        (this->*setHopBody)();
        bodyCollider.link();
        u32 frame = model.frameController.currentFrame;
        if (frame == HOP_BREATH_FRAME) {
            spawnBreathParticles();
        } else if (frame == HOP_FLAME_FRAME) {
            breatheFlames();
        } else if (frame == HOP_LANDS_FRAME) {
            (this->*land)();
        } else if (frame <= HOP_LEAVES_FRAME || frame >= HOP_STANDS_FRAME) {
            if (turnToPlayer())
                return true;
        }
        if (model.finished()) {
            (this->*setBody)();
            bodyCollider.link();
            stateTimer = 2;
            updateStep = 2;
        }
    } else if (updateStep == 2) {
        if (isStateTimeOver())
            switchToWalk();
    }
    return true;
}

bool Bowser::fireState(bool switching)
{
    if (updateStep == 0) {
        stop();
        turnsHead = true;
        turnTimer = 0;
        startFire();
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        if ((this->*checkJuniorBeaten)())
            return true;
        levelHeadBreathing();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (model.frameController.currentFrame == FIRE_BREATH_FRAME)
            spawnBreathParticles();
        else if (model.frameController.currentFrame == FIRE_FLAME_FRAME)
            breatheFlames();
        if (turnToPlayer())
            return true;
        if (model.finished()) {
            (this->*setBody)();
            bodyCollider.link();
            switchToWalk();
        }
    }
    return true;
}

// The giant one, once Bowser Jr. is beaten: five flames while it raises and lowers its head. From then on all its other
// flames come in threes.
bool Bowser::burstState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        stop();
        landed = false;
        model.pushAnimation(ANIM_ROAR3, 8, FrameCtrl::ONCE, FX32(0.5), 0);
        burstCount = 0;
        emitterIDs[0] = 0;
        emitterIDs[1] = 0;
        flameKind = FLAMES_BURST;
        spawnFlames = &Bowser::spawnBurstFlame;
        updateStep++;
    } else if (updateStep == -1) {
        ViewShaker::reset();
        flameKind = FLAMES_TRIPLE;
        spawnFlames = &Bowser::spawnTripleFlames;
    } else if (updateStep == 1) {
        updateAnimation();
        s32 number = burstCount;
        u32 frame = model.frameController.currentFrame;
        if (frame >= BURST_BREATH_FRAME && frame <= BURST_BREATH_LAST_FRAME) {
            s16 angle = burstAngles[number];
            Vec3 way(FX_Mul(FX_Cos(angle), FX32(10)), FX_Mul(FX_Sin(angle), FX32(10)), 0);
            way.normalizeSafe();
            VecFx16 axis = { way.x, way.y, way.z };
            emitterIDs[0] = Particle::Handler::runEmitterBoss(emitterIDs[0], PARTICLE_BURST1, mouth, &axis,
                                                              NULL, NULL, NULL);
            emitterIDs[1] = Particle::Handler::runEmitterBoss(emitterIDs[1], PARTICLE_BURST2, mouth, &axis,
                                                              NULL, NULL, NULL);
        }
        if (frame >= (u32)(number * BURST_FLAME_FRAMES + BURST_FLAME_FRAME) && frame <= BURST_FLAME_LAST_FRAME) {
            if (burstCount == 0) {
                shakeForRoarBurst();
                SND::playSFX(SFX_ROAR, &position);
            }
            breatheFlames();
            burstCount++;
        }
        if (model.finished()) {
            fireTimer = 12;
            countActionTimers = &Bowser::countNormalTimers;
            switchToWalk();
        }
    }
    return true;
}

void Bowser::countNormalTimers()
{
    if (jumpTimer <= 0 || fireTimer <= 0)
        return;
    fireTimer--;
    jumpTimer--;
}
