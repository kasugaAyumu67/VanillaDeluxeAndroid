// ov018
#include "Actors/Cheepskipper.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum { OBJECT_KEY = 0x5D, OBJECT_WATER_SPLASH = 0x12E };

enum { SFX_BREAK_BRIDGE = 0x1B1, SFX_BOSS_DEATH = 0x1B3 };

enum {
    PARTICLE_SPLASH = 0x10E,
    PARTICLE_SPLASH_2 = 0x10F,
    PARTICLE_SPLASH_3 = 0x113
};

enum BossParticle {                         // in the boss's file; most are the first of so many
    PARTICLE_KEY = 0,
    PARTICLE_KEY_COUNT = 6,
    PARTICLE_BURN = 6,
    PARTICLE_BURN_2 = 7,
    PARTICLE_BRIDGE = 0xB,
    PARTICLE_BRIDGE_COUNT = 3,
    PARTICLE_SQUASHED = 0xE,
    PARTICLE_SQUASHED_COUNT = 5
};

enum { SHAKE_BRIDGE = 4 };
enum { RIPPLE_STRONG = 3 };

enum {
    BURN_TIME = 78,                         // with burnDelay on top: until it flashes
    DENSITY_STEP = 12
};

#define GRAVITY FX32(-0.1875)
#define DIVE_GRAVITY FX32(-0.375)
#define DIVE_SPEED FX32(-3)
#define LEAP_SPEED FX32(4.875)              // up again, out of the water
#define MIN_JUMP_SPEED FX32(1.75)           // sideways
#define FALL_SPEED FX32(-4)
#define SWIM_DEPTH FX32(12)
#define TURN_STEP 0x800
#define ROLL_STEP 0x450                     // it turns onto its back

const u16 Cheepskipper::jumpVelocities[4] = { FX32(6), FX32(6.125), FX32(6.25), FX32(6.5) };
const s32 Cheepskipper::burnDelays[11] = { -20, -20, -20, -20, -10, 0, 5, 10, 15, 20, 50 };

inline fx32 Cheepskipper::getSurface() const
{
    return Stage::liquidPosition[Game::localPlayerID];
}

inline void Cheepskipper::setFog()
{
    BossFlash::setDensity(fogTable, fogDensity);
}

inline void Cheepskipper::splash()
{
    Vec3 place(position.x, getSurface(), position.z);
    fx32 size = FX32(1.5);
    Particle::Handler::createParticle(PARTICLE_SPLASH, place);
    Particle::Handler::createParticle(PARTICLE_SPLASH_2, place);
    Particle::Handler::createParticle(PARTICLE_SPLASH_3, place);
    place.y -= FX32(8);
    spawnActor(OBJECT_WATER_SPLASH, 0, &place, NULL, &size, NULL);
    SND::playSFX(SFX_SPLASH, &position);
    Liquid::addRipple(position.x, RIPPLE_STRONG);
}

inline void Cheepskipper::leaveKey()
{
    Vec3 place(position);
    spawnActor(OBJECT_KEY, 0, &place, NULL, NULL, NULL);
    defeatStep = DEFEAT_GONE;
    burning = false;
    for (s32 i = 0; i < PARTICLE_KEY_COUNT; i++)
        Particle::Handler::createParticleBoss(PARTICLE_KEY + i, place);
    Particle::Handler::resetPolygonAttributeBoss();
    destroy(true);
}

inline void Cheepskipper::updateFlashing()
{
    if (flashStep == BossFlash::BRIGHTENS) {
        fogDensity += DENSITY_STEP;
        flashTimer--;
        if (flashTimer == 0) {
            flashTimer = 4;
            flashStep = BossFlash::DARKENS;
        }
    } else if (flashStep == BossFlash::DARKENS) {
        fogDensity -= DENSITY_STEP;
        flashTimer--;
        if (flashTimer == 0) {
            flashTimer = 6;
            flashStep = BossFlash::BRIGHTENS;
            flashCount++;
            if (flashCount == 2)
                flashStep = BossFlash::TURNS_WHITE;
        }
    } else if (flashStep == BossFlash::TURNS_WHITE) {
        if (fogDensity < 0xFF) {
            if (fogDensity >= 0xF8)
                fogDensity = 0xFF;
            else
                fogDensity += 8;
        } else {
            flashStep = BossFlash::TURNS_WHITE + 1;
        }
    }
    setFog();
}

bool Cheepskipper::defeatedState(void* arg)
{
    if (updateStep == 0) {
        Game::getPlayer(0)->scoreComboStandard = 0;
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        activeCollider.unlink();
        submerged = ABOVE_SURFACE;
        defeatStep = DEFEAT_HURT;
        burnEmitterIDs[0] = 0;
        burnEmitterIDs[1] = 0;
        burning = true;
        burnTimer = 0;
        burnDelay = burnDelays[((position.y + FX32(8) & 0xF0000) >> 16) - 4];
        if (burnDelay < -20)
            burnDelay = -20;
        if (burnDelay > 20)
            burnDelay = 20;
        if ((u32)position.y < (u32)FX32(-432))
            burnDelay = -30;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        patternAnimation.update();
        switch (defeatStep) {
        case DEFEAT_HURT:
            if (model.finished() && !whiteFlag) {
                playAnimation(ANIMATION_DEATH_1, FrameCtrl::ONCE);
                flashStep = BossFlash::BRIGHTENS;
                flashTimer = 6;
                unk543 = 0;
                flashCount = 0;
                BossFlash::setup();
                fogDensity = 0x80;
                setFog();
                BossFlash::setWhite();
                whiteFlag = true;
                Particle::Handler::setPolygonAttributeBoss(0x8000);
                defeatStep = DEFEAT_TWITCHES;
            }
            break;
        case DEFEAT_TWITCHES:
            if (model.finished()) {
                playAnimation(ANIMATION_DEATH_2, FrameCtrl::LOOPING);
                accelH = 0;
                velocity.x = 0;
                velocity.y = 0;
                accelV = GRAVITY;
                targetVelocity.y = FALL_SPEED;
                defeatStep = DEFEAT_FALLS;
            }
            break;
        case DEFEAT_FALLS:
        case DEFEAT_GONE:
        case DEFEAT_4:
            updateVerticalVelocity();
            applyMovement();
            if ((u16)rotation.z < 0x8000) {
                rotation.z += ROLL_STEP;
                if ((u16)rotation.z >= 0x8000)
                    rotation.z = -0x8000;
            }
            if (position.y < getSurface() && defeatStep == DEFEAT_FALLS)
                leaveKey();
            if (position.y - FX32(16) < getSurface() && submerged == ABOVE_SURFACE) {
                submerged = AT_SURFACE;
                splash();
                leaveKey();
            }
            if (position.y + FX32(16) < getSurface() && submerged == AT_SURFACE) {
                submerged = BELOW_SURFACE;
                velocity.y >>= 10;
                targetVelocity.y >>= 2;
                accelV = GRAVITY;
            }
            if (position.y + FX32(96) < getSurface())
                destroy(true);
            break;
        }
        if (burning) {
            burnTimer++;
            if (burnTimer >= burnDelay + BURN_TIME) {
                updateFlashing();
                if (burnEmitterIDs[0] == 0)
                    SND::playSFX(SFX_BOSS_DEATH, &position);
                burnEmitterIDs[0] = Particle::Handler::runEmitterBoss(burnEmitterIDs[0], PARTICLE_BURN, position, NULL, NULL,
                                                                      NULL, Particle::ControllerManual::getHandlerController());
                burnEmitterIDs[1] = Particle::Handler::runEmitterBoss(burnEmitterIDs[1], PARTICLE_BURN_2, position, NULL, NULL,
                                                                      NULL, Particle::ControllerManual::getHandlerController());
            }
        }
    }
    return true;
}

bool Cheepskipper::squashedState(void* arg)
{
    if (updateStep == 0) {
        Game::getPlayer(0)->scoreComboStandard = 0;
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        for (s32 i = 0; i < PARTICLE_SQUASHED_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_SQUASHED + i, position);
        squashed = true;
        squashTimer = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (squashTimer < 8) {
            squash.x += FX32(0.25);
            squash.y -= FX32(0.125);
        } else {
            squash.x -= FX32(0.25);
            squash.y += FX32(0.125);
        }
        Vec3 size(squash);
        if (size.y <= 0)
            size.y = FX32(0.125);
        wiggleScale.x = FX_Mul(size.x, scale.x);
        wiggleScale.y = FX_Mul(size.y, scale.y);
        wiggleScale.z = FX_Mul(size.z, scale.z);
        squashTimer++;
        if (squashTimer == 7)
            Game::getPlayer(0)->doJump(FX32(6.28125), 0, false, true, 0);
        if (squashTimer >= 16) {
            wiggleScale.x = scale.x;
            wiggleScale.y = scale.y;
            wiggleScale.z = scale.z;
            squashed = false;
            switchState(&Cheepskipper::defeatedState, NULL);
        }
    }
    return true;
}

bool Cheepskipper::jumpState(void* arg)
{
    getClosestPlayer(NULL, NULL);
    if (updateStep == 0) {
        fx32 speed = jumpVelocities[(u8)(Net::getRandom() & 3)];
        velocity.y = speed;
        targetVelV = -speed;
        lastSwimVelocity = velocity.x;
        if (MATH_ABS(velocity.x) < MIN_JUMP_SPEED)
            velocity.x = unitDirection[direction] * MIN_JUMP_SPEED;
        accelV = GRAVITY;
        updateStep++;
        return true;
    }
    if (updateStep == -1) {
        targetVelV = 0;
        accelV = 0;
        return true;
    }

    applyVelocity();
    updateVerticalVelocityClamped();
    if (rotation.x != 0) {
        Math::atan2(-velocity.y, velocity.x * unitDirection[direction]);
        Math::lerp(rotation.x, 0, 8, 0x2000);
    }

    // The bridge stops it when it comes from below, but not Mega Mario's bump.
    CollisionMgr::Result touched = CollisionMgr::NOTHING;
    if (!bumped && position.x > roomLeft + FX32(32) && position.x < roomRight - FX32(32)
            && position.y + FX32(5) >= getSurface())
        touched = collisionMgr.updateGroundCollision();
    else
        collisionMgr.collisionResult = CollisionMgr::NOTHING;
    if (touched) {
        SND::playSFX(SFX_BREAK_BRIDGE, &position);
        ViewShaker::start(SHAKE_BRIDGE, viewID);
        Vec3 place(bodyPosition);
        place.y -= FX32(24);
        for (s32 i = 0; i < PARTICLE_BRIDGE_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_BRIDGE + i, place);
        velocity.y = FX32(3);
    }

    if (velocity.y < 0) {
        if (submerged && position.y - FX32(32) < getSurface()) {
            endJump(JUMPER_BOSS);
            submerged = false;
        }
        if (position.y + SWIM_DEPTH < getSurface()) {
            splash();
            velocity.x = swimVelocities[getStage()][direction];
            velocity.y = FX32(-1.5);
            bumped = false;
            switchState(&Cheepskipper::swimState, NULL);
            return true;
        }
    }

    model.update();
    if (move == MOVE_HURT) {
        patternAnimation.update();
        if (model.finished() && lastMove == MOVE_JUMPS) {
            model.init(ANIMATION_JUMP, FrameCtrl::LOOPING, FX32(0.5), 0);
            lastMove = move;
            move = MOVE_JUMPS;
        }
    }
    return true;
}

bool Cheepskipper::diveState(void* arg)
{
    Player* player = getClosestPlayer(NULL, NULL);
    if (updateStep == 0) {
        model.init(ANIMATION_JUMP, FrameCtrl::LOOPING, FX32(0.5), 0);
        move = MOVE_JUMPS;
        accelV = DIVE_GRAVITY;
        targetVelV = DIVE_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        s8 playerID = player->linkedPlayerID;
        applyVelocity();
        updateVerticalVelocityClamped();
        position.x += Stage::cameraSpeed[playerID].x;
        if (position.y + SWIM_DEPTH > getSurface()) {
            splash();
            switchState(&Cheepskipper::jumpState, NULL);
            return true;
        }
        if (velocity.y == targetVelV)
            targetVelV = LEAP_SPEED;
        s16 angle = Math::atan2(-velocity.y, velocity.x * unitDirection[direction]);
        rotation.x = angle;
        Math::lerp(rotation.x, angle, 8, 0x1000);
        model.update();
    }
    return true;
}

bool Cheepskipper::swimState(void* arg)
{
    if (updateStep == 0) {
        model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, FX32(0.5), 0);
        move = MOVE_SWIMS;
        submerged = false;
        updateStep++;
    } else if (updateStep != -1) {
        s8 playerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
        applyVelocity();
        updateHorizontalVelocity();
        if (position.y + SWIM_DEPTH < getSurface()) {
            velocity.y += FX32(0.125);
            if (velocity.y > FX32(0.25))
                velocity.y = FX32(0.25);
        } else {
            position.y = getSurface() - SWIM_DEPTH;
            velocity.y = 0;
            accelH = FX32(0.125);
        }

        // It turns around near the edge of the picture.
        if (targetVelocity.x == velocity.x) {
            fx32 left = Stage::cameraX[playerID];
#ifdef NSMB_PC
            fx32 width = Stage::cameraWidth[playerID];
            if (PC_viewSide(playerID) != 0) {
                left = roomLeft;
                width = FX32(256);
            }
            if ((velocity.x > 0 && left + width - FX32(48) < position.x)
#else
            if ((velocity.x > 0 && left + Stage::cameraWidth[playerID] - FX32(48) < position.x)
#endif
                    || (velocity.x < 0 && left + FX32(48) > position.x))
                targetVelocity.x = -targetVelocity.x;
        }
        direction = velocity.x < 0;
        if (targetVelocity.x > 0 && velocity.x > FX32(-0.125)) {
            rotation.y += TURN_STEP;
            if (rotation.y > directionalRotationY[RIGHT])
                rotation.y = directionalRotationY[RIGHT];
        } else if (targetVelocity.x < 0 && velocity.x < FX32(0.125)) {
            rotation.y -= TURN_STEP;
            if (rotation.y < directionalRotationY[LEFT])
                rotation.y = directionalRotationY[LEFT];
        }
        if (MATH_ABS(velocity.x) > FX32(1)) {
            s16 angle = Math::atan2(-velocity.y, velocity.x * unitDirection[direction]);
            rotation.x = angle;
            Math::lerp(rotation.x, angle, 0x40, 0x800);
        }
        model.update();

        if (rotation.y == directionalRotationY[direction]) {
            bool hasRoom = true;
            if (direction == RIGHT) {
                if (position.x > roomRight - FX32(112))
                    hasRoom = false;
            } else {
                if (position.x < roomLeft + FX32(112))
                    hasRoom = false;
            }
            if (hasRoom && !waitsForTurn(JUMPER_BOSS)) {
                submerged = true;
                switchState(&Cheepskipper::diveState, NULL);
            }
        }
    }
    return true;
}

bool Cheepskipper::waitState(void* arg)
{
    if (updateStep == 0) {
        accelH = FX32(0.0625);
        model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, FX32(0.5), 0);
        move = MOVE_SWIMS;
        position.x += FX32(48);
        spawnPosition = position;
        updateStep++;
    } else if (updateStep != -1 && (eventMask & Stage::events)) {
        Game::getPlayer(0)->endCutscene();
        roomLeft = Stage::cameraX[0];
#ifdef NSMB_PC
        roomLeft += PC_viewSide(0);
#endif
        roomRight = roomLeft + FX32(256);
        Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
        Stage::clockStops &= ~Stage::CLOCK_BOSS;
        switchState(&Cheepskipper::swimState, NULL);
        for (s32 i = 0; i < JUMPER_COUNT; i++)
            jumping[i] = false;
        turn = JUMPER_COUNT;                // endJump() begins the first round
        endJump(JUMPER_BOSS);
        spawnPhase = 1;
    }
    return true;
}

bool Cheepskipper::switchState(StateFunction function, void* arg)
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
