// ov013
#include "Actors/Bowser.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"

// What Bowser does when he was hit: pushed away by Mega Mario or a shell, squashed or broken by a stomp of Mega Mario.

enum { DRY_ANIM_DAMAGE2 = 13 };

enum BossParticle {
    PARTICLE_DRY_SKULL,                     // Dry Bowser's pieces go with these
    PARTICLE_DRY_BONES
};

enum { SKULL_COUNT = 1, BONE_COUNT = 7 };

#define SHELL_PUSH_SPEED FX32(1.125)
#define PUSH_VELOCITY_Y FX32(2)
#define PUSH_FRAMES 80
#define PIECES_Y FX32(24)                   // where they come out, from its position
#define PIECES_Z FX32(624)
#define SQUASH_STEP FX32(0.35400390625)     // a frame
#define SQUASH_MAX FX32(3.125)
#define UNSQUASH_STEP FX32(1.416015625)
#define SQUASH_WIDENING FX32(2.25)          // it gets wider by a part of 1 / 2.25 of how flat it is
#define SQUASH_HEIGHT FX32(0.625)
#define DRY_SQUASH_STEP FX32(0.40625)
#define DRY_SQUASH_MAX FX32(7.5)

const s8 Bowser::pieceModels[PIECE_COUNT] = { 5, 0, 1, 1, 2, 2, 3, 4 };

inline void Bowser::beginPush(fx32 speed)
{
    if (pushedRight) {
        slowdown = -speed / PUSH_FRAMES;
        velocity.x = speed;
    } else {
        slowdown = speed / PUSH_FRAMES;
        velocity.x = -speed;
    }
    velocity.y = PUSH_VELOCITY_Y;
    velocity.z = 0;
}

// It slides to the arena's end at most and turns to the player when the animation is over.
inline void Bowser::updatePush()
{
    updateAnimation();
    slowDown();
    updateVerticalVelocity();
    if (rotation.y > 0) {
        if (velocity.x > 0) {
            if (getFrontX() >= arenaRight + FX32(16))
                velocity.x = 0;
        } else if (velocity.x < 0) {
            if (getBackX() <= arenaLeft)
                velocity.x = 0;
        }
    } else {
        if (velocity.x > 0) {
            if (getBackX() >= arenaRight + FX32(16))
                velocity.x = 0;
        } else if (velocity.x < 0) {
            if (getFrontX() <= arenaLeft)
                velocity.x = 0;
        }
    }
    applyMovement();
    stopAtTiles();
    if (model.finished()) {
        if (getHorizontalDirectionToPlayer(position) != RIGHT)
            switchState(&Bowser::turnLeftState);
        else
            switchState(&Bowser::turnRightState);
    }
}

bool Bowser::pushedState(bool switching)
{
    static const fx32 speeds[2] = { FX32(1.125), FX32(1.25) };
    if (updateStep == 0) {
        turnsHead = false;
        startKnockBack();
        beginPush(speeds[stateArg & ARG_FAST]);
        updateStep++;
    } else if (updateStep == -1) {
        headAngle = 0;
    } else if (updateStep == 1) {
        updatePush();
    }
    return true;
}

bool Bowser::shellHitState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        startKnockBack();
        beginPush(SHELL_PUSH_SPEED);
        updateStep++;
    } else if (updateStep == -1) {
        headAngle = 0;
    } else if (updateStep == 1) {
        updatePush();
    }
    return true;
}

// Dry Bowser, stomped while it jumped or hopped.
bool Bowser::shatterState(bool switching)
{
    if (updateStep == 0) {
        model.pushAnimation(DRY_ANIM_DAMAGE2, 2, FrameCtrl::ONCE, FX32(0.5), 0);
        stop();
        turnsHead = false;
        fallStatus = FALLS;
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        if (model.finished())
            switchState(&Bowser::bonesState);
    }
    return true;
}

bool Bowser::unusedDamageState(bool switching)
{
    if (updateStep == 0) {
        startUnusedDamage();
        stop();
        turnsHead = false;
        fallStatus = FALLS;
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        if (model.finished())
            switchToFall();
    }
    return true;
}

// Dry Bowser falls to pieces.
bool Bowser::bonesState(bool switching)
{
    if (updateStep == 0) {
        emitterIDs[0] = 0;
        emitterIDs[1] = 0;
        stateTimer = 1;
        updateStep = 1;
    } else if (updateStep == -1) {
        destroy(true);
    } else if (updateStep == 1) {
        Vec3 place(position.x, position.y + PIECES_Y, position.z);
        emitterIDs[0] = Particle::Handler::runEmitterBoss(emitterIDs[0], PARTICLE_DRY_SKULL, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
        emitterIDs[1] = Particle::Handler::runEmitterBoss(emitterIDs[1], PARTICLE_DRY_BONES, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
        if (isStateTimeOver()) {
            initPieces(Vec3(position.x, position.y + PIECES_Y, position.z), pieceModels, PIECE_COUNT);
            stateTimer = 200;
            renderFunction = &Bowser::renderPieces;
            updateStep = 2;
        }
    } else if (updateStep == 2) {
        updateAnimation();
        Vec3 place(position.x, position.y + PIECES_Y, position.z);
        emitterIDs[0] = Particle::Handler::runEmitterBoss(emitterIDs[0], PARTICLE_DRY_SKULL, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
        emitterIDs[1] = Particle::Handler::runEmitterBoss(emitterIDs[1], PARTICLE_DRY_BONES, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
        Vec3 skulls[SKULL_COUNT];
        Vec3 bones[BONE_COUNT];
        getParticlePlaces(skulls, emitterIDs[0], SKULL_COUNT);
        getParticlePlaces(bones, emitterIDs[1], BONE_COUNT);
        for (u32 i = 0; i < SKULL_COUNT; i++)
            pieces[i].moveTo(Vec3(skulls[i].x, skulls[i].y, PIECES_Z));
        for (u32 i = 0; i < BONE_COUNT; i++)
            pieces[SKULL_COUNT + i].moveTo(Vec3(bones[i].x, bones[i].y, PIECES_Z));
        if (isStateTimeOver()) {
            renderFunction = NULL;
            updateStep = -1;
        }
    }
    return true;
}

inline void Bowser::beginSquash()
{
    startDamage();
    turnsHead = false;
    bodyCollider.unlink();
    headCollider.unlink();
    stop();
    squash = FX32(1);
    squashingPlayer = Game::getLocalPlayer();
    playerVelocityH = squashingPlayer->velocity.x;
    squashingPlayer->tryEnterTransition(true);
    updateStep++;
}

// The player that stands on it goes down with it.
inline void Bowser::movePlayerAlong(fx32 height)
{
    Vec3 place = squashingPlayer->position;
    place.y = mouth.y + height;
    squashingPlayer->position = place;
}

bool Bowser::drySquashedState(bool switching)
{
    if (updateStep == 0) {
        beginSquash();
    } else if (updateStep == 1) {
        updateAnimation();
        scale.z = FX_Mul((squash - FX32(1)) / 12 + FX32(1), normalScales[SIZE_NORMAL]);
        scale.y = (normalScales[SIZE_NORMAL] << 12) / squash;
        movePlayerAlong(FX32(12) / squash);         // next to nothing; it was meant to be 12 pixels / squash
        squash += DRY_SQUASH_STEP;
        if (squash >= DRY_SQUASH_MAX - DRY_SQUASH_STEP) {
            squash = DRY_SQUASH_MAX;
            shakeForSquash();
            squashingPlayer->leaveTransition();
            switchState(&Bowser::bonesState);
        }
    }
    return true;
}

bool Bowser::unsquashState(bool switching)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        fx32 width = ((squash - FX32(1)) << 12) / SQUASH_WIDENING + FX32(1);
        fx32 height = FX_Mul(squash, SQUASH_HEIGHT);
        fx32 normal = normalScales[size];
        if (height < FX32(1))
            height = FX32(1);
        scale.z = FX_Mul(width, normal);
        scale.y = (normal << 12) / height;
        squash -= UNSQUASH_STEP;
        if (squash < FX32(1)) {
            squash = FX32(1);
            scale.x = normal;
            scale.y = normal;
            scale.z = normal;
            switchToFall();
        }
    }
    return true;
}

bool Bowser::squashedState(bool switching)
{
    static const fx32 playerHeights[SIZE_COUNT] = { FX32(12), FX32(16) };
    if (updateStep == 0) {
        beginSquash();
    } else if (updateStep == 1) {
        updateAnimation();
        fx32 width = ((squash - FX32(1)) << 12) / SQUASH_WIDENING + FX32(1);
        fx32 height = FX_Mul(squash, SQUASH_HEIGHT);
        fx32 normal = normalScales[size];
        if (height < FX32(1))
            height = FX32(1);
        scale.z = FX_Mul(width, normal);
        scale.y = (normal << 12) / height;
        movePlayerAlong(playerHeights[size] / height);
        squash += SQUASH_STEP;
        if (squash > SQUASH_MAX) {
            squash = SQUASH_MAX;
            squashingPlayer->velH = playerVelocityH;
            squashingPlayer->leaveTransition();
            squashingPlayer->doJump(FX32(5), 0, true, true, 0);
            shakeForSquash();
            switchState(&Bowser::unsquashState);
        }
    }
    return true;
}
