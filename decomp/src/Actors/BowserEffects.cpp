// ov013
#include "Actors/Bowser.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

// Bowser's particles, the sounds that go with them, and how it shakes the screen.

enum BossParticle {                         // of the boss's own file
    PARTICLE_LAVA_BUBBLES1 = 12,            // these four: the first Bowser's
    PARTICLE_LAVA_BUBBLES2,
    PARTICLE_BOWSER_LANDS,
    PARTICLE_DRY_LANDS,
    PARTICLE_LAVA_SPLASH1 = 16,
    PARTICLE_LAVA_SPLASH2,
    PARTICLE_GIANT_BREATH1 = 19,
    PARTICLE_GIANT_BREATH2,
    PARTICLE_GIANT_LANDS = 34
};

enum {
    SFX_HEAVY_STEP = 0xD0,
    SFX_DRY_STEP = 0xD1,
    SFX_LANDS = 0xD7,
    SFX_DRY_LANDS = 0xD9
};

enum BowserShake {                          // ViewShaker::Kind
    SHAKE_STEP = 0,
    SHAKE_LANDS = 3,
    SHAKE_SQUASH = 3,
    SHAKE_ROAR = 7,
    SHAKE_ROAR_BURST = 8
};

#define LAVA_EFFECT_Z FX32(512)

// The frames of the animations where a foot comes down.
#define WALK_LEFT_FRAME FX32(20)
#define WALK_RIGHT_FRAME FX32(40)
#define WALK_BACK_RIGHT_FRAME FX32(22)      // the walk played backwards
#define WALK_BACK_LEFT_FRAME FX32(4)
#define DASH_RIGHT_FRAME FX32(7)
#define DASH_LEFT_FRAME FX32(1.5)
#define DRY_DASH_RIGHT_FRAME FX32(1.5)
#define DRY_DASH_LEFT_FRAME FX32(8)

const u32 Bowser::stepParticles[KIND_COUNT] = { 15, 16, 39 };
const fx32 Bowser::stepSpeeds[KIND_COUNT] = { FX32(0.5), FX32(1.5), FX32(0.5) };
const u32 Bowser::hitParticles1[KIND_COUNT] = { 0, 3, 12 };
const u32 Bowser::hitParticles2[KIND_COUNT] = { 1, 4, 13 };
const u32 Bowser::hitParticles3[KIND_COUNT] = { 2, 5, 14 };
const u32 Bowser::breathParticles[KIND_COUNT][2] = { { 3, 4 }, { 6, 7 }, { 17, 18 } };
const u32 Bowser::crumbParticles[KIND_COUNT][5] = {
    { 7, 8, 9, 10, 11 },
    { 10, 11, 12, 13, 14 },
    { 27, 28, 29, 30, 31 }
};

void Bowser::spawnHitParticles(const Vec3& place)
{
    Particle::Handler::createParticleBoss(hitParticles1[kind], place);
    Particle::Handler::createParticleBoss(hitParticles2[kind], place);
    Particle::Handler::createParticleBoss(hitParticles3[kind], place);
}

void Bowser::spawnBreathParticles()
{
    switch (flameKind) {
    case FLAMES_NORMAL:
        Particle::Handler::createParticleBoss(breathParticles[kind][0], mouth);
        Particle::Handler::createParticleBoss(breathParticles[kind][1], mouth);
        break;
    case FLAMES_GIANT:
    case FLAMES_TRIPLE:
        Particle::Handler::createParticleBoss(PARTICLE_GIANT_BREATH1, mouth);
        Particle::Handler::createParticleBoss(PARTICLE_GIANT_BREATH2, mouth);
        break;
    }
}

void Bowser::landGiant()
{
    Particle::Handler::createParticleBoss(PARTICLE_GIANT_LANDS, position);
    shake(SHAKE_LANDS, SFX_LANDS);
}

void Bowser::landDry()
{
    Particle::Handler::createParticleBoss(PARTICLE_DRY_LANDS, position);
    shake(SHAKE_STEP, SFX_DRY_LANDS);
}

void Bowser::landBowser()
{
    Particle::Handler::createParticleBoss(PARTICLE_BOWSER_LANDS, position);
    shake(SHAKE_LANDS, SFX_LANDS);
}

// A step takes two frames: in the first one it asks onRender() for the foot's place, in the next one there is dust.
void Bowser::makeDryDashSteps()
{
    if (wantedNodes & WANTS_LEFT_FOOT) {
        Particle::Handler::createParticleBoss(stepParticles[kind], leftFoot);
        SND::playSFX(SFX_DRY_STEP, &position);
        wantedNodes &= ~WANTS_LEFT_FOOT;
        return;
    }
    if (wantedNodes & WANTS_RIGHT_FOOT) {
        Particle::Handler::createParticleBoss(stepParticles[kind], rightFoot);
        SND::playSFX(SFX_DRY_STEP, &position);
        wantedNodes &= ~WANTS_RIGHT_FOOT;
        return;
    }
    fx32 frame = model.frameController.currentFrame;
    fx32 last = frame - stepSpeeds[kind];
    if (wentPast(frame, last, DRY_DASH_RIGHT_FRAME))
        wantedNodes |= WANTS_RIGHT_FOOT;
    else if (wentPast(frame, last, DRY_DASH_LEFT_FRAME))
        wantedNodes |= WANTS_LEFT_FOOT;
}

void Bowser::makeHeavyDashSteps()
{
    if (wantedNodes & WANTS_LEFT_FOOT) {
        Particle::Handler::createParticleBoss(stepParticles[kind], leftFoot);
        shake(SHAKE_STEP, SFX_HEAVY_STEP);
        wantedNodes &= ~WANTS_LEFT_FOOT;
        return;
    }
    if (wantedNodes & WANTS_RIGHT_FOOT) {
        Particle::Handler::createParticleBoss(stepParticles[kind], rightFoot);
        shake(SHAKE_STEP, SFX_HEAVY_STEP);
        wantedNodes &= ~WANTS_RIGHT_FOOT;
        return;
    }
    fx32 frame = model.frameController.currentFrame;
    fx32 last = frame - stepSpeeds[kind];
    if (wentPast(frame, last, DASH_RIGHT_FRAME))
        wantedNodes |= WANTS_RIGHT_FOOT;
    else if (wentPast(frame, last, DASH_LEFT_FRAME))
        wantedNodes |= WANTS_LEFT_FOOT;
}

void Bowser::makeDrySteps()
{
    fx32 frame = model.frameController.currentFrame;
    if (velocity.x < 0) {
        fx32 last = frame - stepSpeeds[kind];
        if (wentPast(frame, last, WALK_LEFT_FRAME) || wentPast(frame, last, WALK_RIGHT_FRAME))
            SND::playSFX(SFX_DRY_STEP, &position);
    } else if (velocity.x > 0) {
        fx32 last = frame + stepSpeeds[kind];
        if (wentBackPast(frame, last, WALK_BACK_RIGHT_FRAME) || wentBackPast(frame, last, WALK_BACK_LEFT_FRAME))
            SND::playSFX(SFX_DRY_STEP, &position);
    }
}

void Bowser::makeHeavySteps()
{
    if (wantedNodes & WANTS_LEFT_FOOT) {
        Particle::Handler::createParticleBoss(stepParticles[kind], leftFoot);
        shake(SHAKE_STEP, SFX_HEAVY_STEP);
        wantedNodes &= ~WANTS_LEFT_FOOT;
        return;
    }
    if (wantedNodes & WANTS_RIGHT_FOOT) {
        Particle::Handler::createParticleBoss(stepParticles[kind], rightFoot);
        shake(SHAKE_STEP, SFX_HEAVY_STEP);
        wantedNodes &= ~WANTS_RIGHT_FOOT;
        return;
    }
    fx32 frame = model.frameController.currentFrame;
    if (velocity.x < 0) {
        fx32 last = frame - stepSpeeds[kind];
        if (wentPast(frame, last, WALK_LEFT_FRAME))
            wantedNodes |= WANTS_LEFT_FOOT;
        else if (wentPast(frame, last, WALK_RIGHT_FRAME))
            wantedNodes |= WANTS_RIGHT_FOOT;
    } else if (velocity.x > 0) {
        fx32 last = frame + stepSpeeds[kind];
        if (wentBackPast(frame, last, WALK_BACK_RIGHT_FRAME))
            wantedNodes |= WANTS_RIGHT_FOOT;
        else if (wentBackPast(frame, last, WALK_BACK_LEFT_FRAME))
            wantedNodes |= WANTS_LEFT_FOOT;
    }
}

void Bowser::spawnCrumbs(const Vec3& place)
{
    for (s32 i = 0; i < 5; i++)
        Particle::Handler::createParticleBoss(crumbParticles[kind][i], place);
}

// On the lava where Bowser is.
void Bowser::runLavaBubbles()
{
    Vec3 place(position.x, Stage::liquidPosition[Game::localPlayerID], LAVA_EFFECT_Z);
    emitterIDs[0] = Particle::Handler::runEmitterBoss(emitterIDs[0], PARTICLE_LAVA_BUBBLES1, place, NULL,
                                                      NULL, NULL, NULL);
    emitterIDs[1] = Particle::Handler::runEmitterBoss(emitterIDs[1], PARTICLE_LAVA_BUBBLES2, place, NULL,
                                                      NULL, NULL, NULL);
}

void Bowser::spawnLavaSplash()
{
    Vec3 place(position.x, Stage::liquidPosition[Game::localPlayerID], LAVA_EFFECT_Z);
    Particle::Handler::createParticleBoss(PARTICLE_LAVA_SPLASH1, place);
    Particle::Handler::createParticleBoss(PARTICLE_LAVA_SPLASH2, place);
}

void Bowser::shakeForRoarBurst()
{
    ViewShaker::start(SHAKE_ROAR_BURST, viewID);
}

void Bowser::shakeForRoar()
{
    ViewShaker::start(SHAKE_ROAR, viewID);
}

void Bowser::shakeForSquash()
{
    ViewShaker::start(SHAKE_SQUASH, Game::getLocalPlayer()->viewID);
    fx32 y = Stage::getCameraCenterY(0);
    Vec3 place(Stage::getCameraCenterX(0), y, position.z);
    SND::playSFX(SFX_LANDS, &place);
}

// With a sound from the middle of the screen.
void Bowser::shake(u8 viewShake, s32 sfxID)
{
    ViewShaker::start(viewShake, Game::getLocalPlayer()->viewID);
    fx32 y = Stage::getCameraCenterY(0);
    Vec3 place(Stage::getCameraCenterX(0), y, position.z);
    SND::playSFX(sfxID, &place);
}
