// ov013
#include "Actors/Bowser.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// How the fight ends. The bridge goes away below Bowser, or it was hit often enough: it falls. The first Bowser falls
// into lava and comes back up as a skeleton, Dry Bowser's bones fly up from below, the giant one shakes the ground.

enum BossParticle {
    PARTICLE_LAVA_BONES = 2,
    PARTICLE_GIANT_CRASH1 = 7,
    PARTICLE_GIANT_CRASH_LAST = 11
};

enum {
    SFX_RUNS_ON_AIR = 0xD2,
    SFX_FALLS = 0xD3,
    SFX_FALLS_IN_LAVA = 0xD4,
    SFX_DRY_CRASH = 0xD5,
    SFX_GIANT_CRASH = 0xD7,
    SFX_LAVA_BUBBLES = 0xDC,
    SFX_CRY = 0xE0,
    SFX_FAR_CRY = 0xE1
};

enum BowserShake {
    SHAKE_DRY_CRASH = 6,
    SHAKE_GIANT_CRASH = 9
};

enum { BOWSER_JR_ID = 0x71 };

enum LavaJumpStep {                         // of lavaJumpStep
    LAVA_STARTS,
    LAVA_WAITS,
    LAVA_RISES,
    LAVA_CRIES,
    LAVA_STAYS_UP,
    LAVA_SINKS
};

#define FALL_VELOCITY_X FX32(1.25)          // away from the player
#define FALL_VELOCITY_Y FX32(2.75)
#define FALL_SLOWDOWN FX32(0.03125)
#define BEHIND_BRIDGE_Z FX32(-384)
#define IN_FRONT_Z FX32(511)
#define LAVA_EFFECT_Z FX32(512)
#define RISE_VELOCITY FX32(1.0625)
#define SINK_VELOCITY FX32(-0.8125)
#define SKELETON_GRAVITY FX32(-0.01171875)
#define HEAD_Y FX32(80)                     // from its position
#define BELOW_VIEW_Y FX32(-144)             // from the top of the screen
#define TURN_ANGLE 0x444

const s8 Bowser::lavaPieceModels[PIECE_COUNT] = { 0, 1, 1, 2, 2, 3, 4, NO_BONE };

inline void Bowser::stopAtRightEnd()
{
    if (velocity.x > 0 && getRightX() > arenaRight + FX32(4))
        velocity.x = 0;
}

inline void Bowser::flyOffPlayer()
{
    if (getHorizontalDirectionToPlayer(position) != RIGHT) {
        slowdown = -FALL_SLOWDOWN;
        velocity.x = FALL_VELOCITY_X;
    } else {
        slowdown = FALL_SLOWDOWN;
        velocity.x = -FALL_VELOCITY_X;
    }
    velocity.y = FALL_VELOCITY_Y;
    velocity.z = 0;
}

inline void Bowser::beginFall(u16 time)
{
    position.z = BEHIND_BRIDGE_Z;
    startFalling();
    turnsHead = false;
    stateTimer = time;
    flyOffPlayer();
    fallStatus = FALLS;
    updateStep = 1;
}

inline void Bowser::updateFall()
{
    updateAnimation();
    updateVerticalVelocity();
    slowDown();
    stopAtRightEnd();
    applyMovement();
}

// Then it waits for Bowser Jr. to go away.
bool Bowser::giantFallState(bool switching)
{
    if (updateStep == 0) {
        beginFall(180);
    } else if (updateStep == -1) {
        if (ProcessManager::getNextObjectByObjectID(BOWSER_JR_ID, NULL) == NULL)
            destroy(true);
    } else if (updateStep == 1) {
        updateFall();
        if (isStateTimeOver()) {
            shake(SHAKE_GIANT_CRASH, SFX_GIANT_CRASH);
            stateTimer = 60;
            updateStep = 2;
        } else if (stateTimer == 170) {
            SND::playSFX(SFX_FALLS, &position);
        } else if (stateTimer == 146) {
            SND::playSFX(SFX_FAR_CRY, &position);
        }
    } else if (updateStep == 2) {
        if (isStateTimeOver()) {
            Vec3 place(Stage::cameraX[Game::localPlayerID] + FX32(128), FX32(-416), FX32(257));
#ifdef NSMB_PC
            place.x += PC_viewSide(Game::localPlayerID);
#endif
            for (u32 i = PARTICLE_GIANT_CRASH1; i <= PARTICLE_GIANT_CRASH_LAST; i++)
                Particle::Handler::createParticleBoss(i, place);
            fallStatus = FALLEN;
            stateTimer = 60;
            updateStep = 3;
        }
    } else if (updateStep == 3) {
        if (isStateTimeOver())
            updateStep = -1;
    }
    return true;
}

// Its pieces go with particles that fly up.
bool Bowser::lavaBonesState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        renderFunction = &Bowser::renderPieces;
        // The sign of cameraY is wrong here; the pieces move before anybody sees them.
        Vec3 place(position.x, Stage::cameraY[Game::localPlayerID] + BELOW_VIEW_Y, position.z);
        emitterIDs[0] = 0;
        initPieces(place, lavaPieceModels, PIECE_COUNT);
        stateTimer = 200;
        updateStep++;
    } else if (updateStep == -1) {
        destroy(true);
    } else if (updateStep == 1) {
        Vec3 place(position.x, BELOW_VIEW_Y - Stage::cameraY[Game::localPlayerID], LAVA_EFFECT_Z);
        emitterIDs[0] = Particle::Handler::runEmitterBoss(emitterIDs[0], PARTICLE_LAVA_BONES, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
        Vec3 places[7];
        getParticlePlaces(places, emitterIDs[0], 7);
        for (s32 i = 0; i < 7; i++)
            pieces[i].moveTo(places[i]);
        if (stateTimer != 0)
            stateTimer--;
        if (stateTimer < 190)
            setFightStatus(FIGHT_BOWSER_GONE);
        if (stateTimer == 0) {
            renderFunction = NULL;
            updateStep = -1;
        }
    }
    return true;
}

bool Bowser::dryFallState(bool switching)
{
    if (updateStep == 0) {
        beginFall(150);
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        updateFall();
        if (isStateTimeOver()) {
            shake(SHAKE_DRY_CRASH, SFX_DRY_CRASH);
            stateTimer = 60;
            updateStep = 2;
        } else if (stateTimer == 140) {
            SND::playSFX(SFX_FALLS, &position);
        } else if (stateTimer == 122) {
            SND::playSFX(SFX_FAR_CRY, &position);
        }
    } else if (updateStep == 2) {
        if (isStateTimeOver())
            switchState(&Bowser::lavaBonesState);
    }
    return true;
}

// The skeleton comes out of the lava once and is gone.
bool Bowser::skeletonState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        velocity.x = 0;
        velocity.y = RISE_VELOCITY;
        velocity.z = 0;
        runLavaBubbles();
        SND::playSFXContinuous(SFX_LAVA_BUBBLES, &position);
        skeleton.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        renderFunction = &Bowser::renderSkeleton;
        updateStep++;
    } else if (updateStep == -1) {
        destroy(true);
    } else if (updateStep == 1) {
        skeleton.update();
        SND::playSFXContinuous(SFX_LAVA_BUBBLES, &position);
        runLavaBubbles();
        applyMovement();
        if (position.y + HEAD_Y >= Stage::liquidPosition[Game::localPlayerID]) {
            rotation.y = facingAngles[getHorizontalDirectionToPlayer(position)];
            updateStep = 2;
        }
    } else if (updateStep == 2) {
        skeleton.update();
        applyMovement();
        SND::playSFXContinuous(SFX_LAVA_BUBBLES, &position);
        runLavaBubbles();
        if (position.y + FX32(48) >= Stage::liquidPosition[Game::localPlayerID] + FX32(16)) {
            stateTimer = 100;
            SND::playSFX(SFX_CRY, &position);
            stop();
            accelV = SKELETON_GRAVITY;
            updateStep = 3;
        }
    } else if (updateStep == 3) {
        skeleton.update();
        updateVerticalVelocity();
        applyMovement();
        runLavaBubbles();
        SND::playSFXContinuous(SFX_LAVA_BUBBLES, &position);
        if (isStateTimeOver())
            updateStep = -1;
    }
    return true;
}

bool Bowser::updateLavaJump()
{
    fx32 surface = Stage::liquidPosition[Game::localPlayerID];
    switch (lavaJumpStep) {
    case LAVA_STARTS:
        stateTimer = 20;
        lavaJumpStep = LAVA_WAITS;
        break;
    case LAVA_WAITS:
        if (isStateTimeOver()) {
            velocity.x = 0;
            velocity.y = RISE_VELOCITY;
            velocity.z = 0;
            lavaJumpStep = LAVA_RISES;
        }
        break;
    case LAVA_RISES:
        applyMovement();
        if (position.y + HEAD_Y > surface) {
            rotation.y = facingAngles[getHorizontalDirectionToPlayer(position)];
            SND::playSFX(SFX_CRY, &position);
            lavaJumpStep = LAVA_CRIES;
        }
        break;
    case LAVA_CRIES:
        applyMovement();
        if (position.y + FX32(64) > surface + FX32(32)) {
            stateTimer = 14;
            lavaJumpStep = LAVA_STAYS_UP;
        }
        break;
    case LAVA_STAYS_UP:
        if (isStateTimeOver()) {
            velocity.x = 0;
            velocity.y = SINK_VELOCITY;
            velocity.z = 0;
            lavaJumpStep = LAVA_SINKS;
        }
        break;
    case LAVA_SINKS:
        applyMovement();
        if (position.y + HEAD_Y < surface - FX32(4)) {
            stateTimer = 14;
            rotation.y = facingAngles[getHorizontalDirectionToPlayer(position)];
            lavaJumpStep = LAVA_WAITS;
            return true;
        }
        break;
    }
    return false;
}

bool Bowser::lavaState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        startLavaFlailing();
        runLavaBubbles();
        lavaJumpStep = LAVA_STARTS;
        lavaJumpsLeft = 1;
        updateStep++;
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        updateAnimation();
        SND::playSFXContinuous(SFX_LAVA_BUBBLES, &position);
        runLavaBubbles();
        if (updateLavaJump()) {
            lavaJumpsLeft--;
            if (lavaJumpsLeft <= 0) {
                stateTimer = 20;
                updateStep = 2;
            }
        }
    } else if (updateStep == 2) {
        updateAnimation();
        SND::playSFXContinuous(SFX_LAVA_BUBBLES, &position);
        runLavaBubbles();
        if (isStateTimeOver())
            switchState(&Bowser::skeletonState);
    }
    return true;
}

bool Bowser::fallState(bool switching)
{
    if (updateStep == 0) {
        flyOffPlayer();
        position.z = IN_FRONT_Z;
        stateTimer = 10;
        startFalling();
        turnsHead = false;
        fallStatus = FALLS;
        updateStep = 1;
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        updateFall();
        lookAtPlayer();
        if (stateTimer != 0 && isStateTimeOver())
            SND::playSFX(SFX_FALLS, &position);
        if (position.y < Stage::liquidPosition[Game::localPlayerID]) {
            emitterIDs[0] = 0;
            emitterIDs[1] = 0;
            spawnLavaSplash();
            runLavaBubbles();
            SND::playSFX(SFX_FALLS_IN_LAVA, &position);
            updateStep = 2;
        }
    } else if (updateStep == 2) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        if (position.y + HEAD_Y < Stage::liquidPosition[Game::localPlayerID] - FX32(4)) {
            runLavaBubbles();
            switchState(&Bowser::lavaState);
        }
    }
    return true;
}

// Only when it doesn't look straight to the left.
inline void Bowser::turnOnRight()
{
    if (rotation.y == -0x4000)
        return;
    rotation.y += TURN_ANGLE;
    if (rotation.y >= 0x4000)
        rotation.y = 0x4000;
}

// It runs on the spot until its piece of the bridge goes away.
bool Bowser::bridgeGoneState(bool switching)
{
    if (updateStep == 0) {
        startFlailing();
        ViewShaker::reset();
        fallStatus = FALLS;
        bodyCollider.unlink();
        headCollider.unlink();
        stop();
        turnsHead = false;
        stateTimer = 90;
        updateStep++;
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        updateAnimation();
        SND::playSFXContinuous(SFX_RUNS_ON_AIR, &position);
        turnOnRight();
        Vec3 ground;
        if (isStateTimeOver()) {
            stateTimer = 1;
            updateStep++;
        } else if (position.x >= arenaRight - FX32(8)) {
            stateTimer = 64;
            updateStep++;
        } else if (!CollisionMgr::raycastSolidTileDown(position, ground)) {
            stateTimer = 38;
            updateStep++;
        }
    } else if (updateStep == 2) {
        updateAnimation();
        SND::playSFXContinuous(SFX_RUNS_ON_AIR, &position);
        turnOnRight();
        if (isStateTimeOver())
            switchToFall();
    }
    return true;
}
