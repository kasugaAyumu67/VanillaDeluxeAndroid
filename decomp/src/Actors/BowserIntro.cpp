// ov013
#include "Actors/Bowser.hpp"
#include "Actors/CauldronJunior.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

// How the fight begins: Bowser leaps in, roars, and then the player and the clock go on.

enum { DRY_ANIM_WALK = 1 };

enum { PARTICLE_DRY_LANDING = 15 };

enum { DRY_LANDING_SHAKE = 0 };

enum {
    SFX_LEAPS = 0xD6,
    SFX_DRY_ROAR = 0xDA,
    SFX_ROAR = 0xDB
};

#define LANDING_DISTANCE FX32(2)            // from the ground: then it has landed
#define FIRST_STEP_VELOCITY FX32(-0.515625)

// Frames of the animations.
#define GIANT_ROAR_FRAME FX32(23)
#define GIANT_ROAR_LAST_FRAME FX32(96)
#define DRY_MUSIC_FRAME FX32(50)
#define DRY_ROAR_FRAME FX32(54)
#define ROAR_FRAME FX32(28)
#define ROAR_LAST_FRAME FX32(95)

bool Bowser::giantRoarState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        stop();
        Game::setPlayerInCutscene(true);
        startRoar();
        landed = false;
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING)
            stop();
        if (model.frameController.currentFrame == GIANT_ROAR_FRAME) {
            shakeForRoar();
            SND::playSFX(SFX_ROAR, &position);
        } else if (model.frameController.currentFrame == GIANT_ROAR_LAST_FRAME) {
            ViewShaker::reset();
            endOpening();
            Stage::zoomCenter = Stage::ZOOM_AROUND_ROOM;
            keepsInView = true;
            Base* junior = ProcessManager::getNextObjectByObjectID(CauldronJunior::CAULDRON_JUNIOR_ID, NULL);
            static_cast<CauldronJunior*>(junior)->fightIsOn = true;
        }
        if (model.finished())
            switchToWalk();
    }
    return true;
}

// Dry Bowser comes a step closer before its first bones.
bool Bowser::firstStepState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = true;
        model.pushAnimation(DRY_ANIM_WALK, 10, FrameCtrl::ONCE, FX32(0.75), 0);
        velocity.x = FIRST_STEP_VELOCITY;
        velocity.y = 0;
        velocity.z = 0;
        Stage::zoomCenter = Stage::ZOOM_AROUND_ROOM;
        keepsInView = true;
        endOpening();
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        stopAtTiles();
        (this->*makeSteps)();
        lookAtPlayer();
        if (model.finished())
            switchState(&Bowser::throwState);
    }
    return true;
}

bool Bowser::dryRoarState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        stop();
        startRoar();
        landed = false;
        SND::playSFX(SFX_LEAPS, &position);
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING) {
            stop();
            if (!landed) {
                Particle::Handler::createParticleBoss(PARTICLE_DRY_LANDING, position);
                Game::setPlayerInCutscene(true);
                shake(DRY_LANDING_SHAKE, 0xD8);
                landed = true;
            }
        }
        if (model.frameController.currentFrame == DRY_MUSIC_FRAME)
            SND::playStageBGM(BGM_BOSS);
        else if (model.frameController.currentFrame == DRY_ROAR_FRAME)
            SND::playSFX(SFX_DRY_ROAR, &position);
        if (model.finished())
            switchState(&Bowser::firstStepState);
    }
    return true;
}

bool Bowser::roarState(bool switching)
{
    if (updateStep == 0) {
        turnsHead = false;
        stop();
        startRoar();
        landed = false;
        updateStep++;
    } else if (updateStep == 1) {
        updateAnimation();
        updateVerticalVelocity();
        applyMovement();
        if (sensors.updateGroundCollision() != CollisionMgr::NOTHING) {
            stop();
            if (!landed) {
                (this->*land)();
                Game::setPlayerInCutscene(true);
                landed = true;
            }
        }
        if (model.frameController.currentFrame == ROAR_FRAME) {
            shakeForRoar();
            SND::playSFX(SFX_ROAR, &position);
            SND::playStageBGM(BGM_BOSS);
        } else if (model.frameController.currentFrame == ROAR_LAST_FRAME) {
            endOpening();
            Stage::zoomCenter = Stage::ZOOM_AROUND_ROOM;
            keepsInView = true;
            ViewShaker::reset();
        }
        if (model.finished())
            switchToWalk();
    }
    return true;
}

void Bowser::endOpening()
{
    Game::getPlayer(0)->endCutscene();
    Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
    Stage::clockStops &= ~Stage::CLOCK_BOSS;
}

bool Bowser::leapInState(bool switching)
{
    if (updateStep == 0) {
        stop();
        startLeap();
        turnsHead = false;
        SND::playSFX(SFX_LEAPS, &position);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        Vec3 place = position;
        Vec3 ground;
        if (CollisionMgr::raycastSolidTileDown(place, ground) && position.y - ground.y <= LANDING_DISTANCE) {
            if (kind == DRY_BOWSER)
                switchState(&Bowser::dryRoarState);
            else
                switchState(&Bowser::roarState);
        }
    }
    return true;
}

// Bowser Jr.'s scene comes first: its event ends this.
bool Bowser::waitState(bool switching)
{
    if (updateStep == 0) {
        stop();
        turnsHead = false;
        updateStep++;
    } else if (updateStep != -1) {
        if (Stage::events & (1ULL << (events.first - 1))) {
            stateArg = 0;
            switchState(&Bowser::leapInState);
        }
    }
    return true;
}
