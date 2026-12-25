// ov010
#include "Player/Player.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/PlayerAnimations.hpp"

using Particle::Handler;

// What flies off the players: smoke, dust, stars and splashes. The spawn functions make a burst; the update ones have to
// be called every frame for as long as it lasts.

#define OBJECT_WATER_SPLASH 0x12E

#define IN_FRONT FX32(64)                   // z: before everything the player stands at


const u32 Player::fireworkParticleIDs[3][5] = {
    { 0x47, 0x48, 0x49, 0x4A, 0x4B },
    { 0x42, 0x43, 0x44, 0x45, 0x46 },
    { 0x3D, 0x3E, 0x3F, 0x40, 0x41 }
};

const u32 Player::liquidWaveLevels[8] = { 1, 2, 2, 3, 0, 2, 2, 2 };

const fx32 Player::megaStarOffsetsX[16] = {
    0, FX32(8), FX32(-32), FX32(16), FX32(24), FX32(-24), FX32(32), FX32(-16),
    FX32(-8), FX32(32), FX32(16), FX32(24), FX32(-24), FX32(-32), 0, FX32(16)
};

const fx32 Player::megaStarOffsetsY[16] = {
    0, FX32(16), FX32(-32), FX32(48), FX32(-16), FX32(-48), FX32(32), FX32(64),
    FX32(-64), FX32(-32), FX32(16), FX32(48), FX32(-48), FX32(-16), FX32(32), FX32(64)
};

// Keeps an emitter of the player's going, or starts it.
inline void runEmitter(u32& emitterID, u32 particleID, const Vec3& position)
{
    emitterID = Handler::runEmitter(emitterID, particleID, position, NULL, NULL, NULL, NULL);
}

// The same, but its particles are gone with it.
inline void runEmitterManual(u32& emitterID, u32 particleID, const Vec3& position)
{
    emitterID = Handler::runEmitter(emitterID, particleID, position, NULL, NULL, NULL,
                                    Particle::ControllerManual::getHandlerController());
}

void Player::updateMegaParticles()
{
    if (megaParticlesTimer != 0)
        return;
    u32 i = Game::actorTimer >> 2 & 0xF;
    Vec3 place = getCenteredPosition();
    place.y += megaStarOffsetsY[i];
    place.x += megaStarOffsetsX[i];
    if (Effects::spawn(Effects::EFFECT_STAR, place, linkedPlayerID))
        megaParticlesTimer = 4;
}

void Player::updateStarParticles()
{
    Vec3 place = getCenteredPosition();
    runEmitter(starmanLightStarsEmitter, 0xFB, place);
    runEmitter(starmanDenseStarsEmitter, 0xFC, place);
}

void Player::spawnHandSmokeParticles()
{
    Handler::createParticle(0x73, MTX::getPosition(model.nodeTransforms.leftArm));
    Handler::createParticle(0x73, MTX::getPosition(model.nodeTransforms.rightArm));
}

void Player::spawnFireworkParticles(const Vec3& position)
{
    const u32* particleIDs = fireworkParticleIDs[Net::getRandomBelow(3)];
    for (s32 i = 0; i < 5; i++)
        Handler::createParticle(particleIDs[i], position);
}

void Player::spawnQuicksandParticles()
{
    Vec3 place = position;
    Handler::createParticle(0xA9, place);
}

void Player::spawnMegaGrowParticles()
{
    Vec3 place = position;
    Handler::createParticle(0x21, place);
    Handler::createParticle(0x22, place);
    Handler::createParticle(0x23, place);
    Handler::createParticle(0x24, place);
    Handler::createParticle(0x25, place);
    Handler::createParticle(0x26, place);
    Handler::createParticle(0x27, place);
    Handler::createParticle(0x28, place);
    Handler::createParticle(0x29, place);
    Handler::createParticle(0x2A, place);
    Handler::createParticle(0x2B, place);
    Handler::createParticle(0x2C, place);
}

void Player::spawnDrillSpinWhirlParticles()
{
    Vec3 place = position;
    switch (currentPowerup) {
    case POWERUP_SMALL:
    case POWERUP_MINI:
        Handler::createParticle(0x103, place);
        break;

    default:
        Handler::createParticle(0x9F, place);
        break;
    }
}

void Player::updateDrillSpinParticles()
{
    Vec3 place = position;
    switch (currentPowerup) {
    case POWERUP_SMALL:
    case POWERUP_MINI:
        runEmitter(miniWindForceEmitter, 0x101, place);
        runEmitter(miniWindTwirlEmitter, 0x102, place);
        break;

    case POWERUP_MEGA:
        runEmitter(megaWindForceEmitter, 0x84, place);
        break;

    default:
        runEmitter(windForceEmitter, 0xD6, place);
        runEmitter(windTwirlEmitter, 0xD7, place);
        break;
    }
}

void Player::spawnSpinJumpStarParticles()
{
    Vec3 place = position;
    Handler::createParticle(0xF3, place);
    Handler::createParticle(0xF4, place);
}

void Player::updateWallSlideParticles(const Vec3& position, u8 direction)
{
    if (direction == LEFT)
        runEmitter(leftWallSlideSmokeEmitter, 0x10A, position);
    else
        runEmitter(rightWallSlideSmokeEmitter, 0x10B, position);
}

void Player::spawnWallJumpParticles(const Vec3& position, u8 direction)
{
    if (direction == LEFT) {
        Handler::createParticle(0x104, position);
        Handler::createParticle(0x105, position);
        Handler::createParticle(0x106, position);
    } else {
        Handler::createParticle(0x107, position);
        Handler::createParticle(0x108, position);
        Handler::createParticle(0x109, position);
    }
}

void Player::spawnFenceHitParticles(const Vec3& position)
{
    Handler::createParticle(0x117, position);
    Handler::createParticle(0x118, position);
}

// Mini Mario on the water: right and left are the sides of it that they fly off to.
void Player::updateWaterWalkingParticlesRight()
{
    runEmitter(miniWaterWalkDotsRightEmitter, 0x5A, position);
    runEmitter(miniWaterWalkSplashRightEmitter, 0x5B, position);
}

void Player::updateWaterWalkingParticlesLeft()
{
    runEmitter(miniWaterWalkDotsLeftEmitter, 0x58, position);
    runEmitter(miniWaterWalkSplashLeftEmitter, 0x59, position);
}

void Player::updateWaterWalkingParticles()
{
    if (velH < 0)
        updateWaterWalkingParticlesRight();
    else if (velH > 0)
        updateWaterWalkingParticlesLeft();
}

void Player::updateWalkParticles()
{
    if (animID == ANIM_MEGA_WALK) {
        if (collisionFlag & TOUCHES_LIQUID) {
            fx32 depth = liquidY - position.y;
            Vec3 place(position.x, position.y + sensors.bottom.y, position.z);
            if (depth > FX32(48)) {
                if (isBodyAnimationPassing(0)) {
                    if (direction == LEFT) {
                        Handler::createParticle(0x8D, place);
                        Handler::createParticle(0x8E, place);
                    } else {
                        Handler::createParticle(0x89, place);
                        Handler::createParticle(0x8A, place);
                    }
                } else if (isBodyAnimationPassing(19)) {
                    if (direction == LEFT) {
                        Handler::createParticle(0x8F, place);
                        Handler::createParticle(0x90, place);
                    } else {
                        Handler::createParticle(0x8B, place);
                        Handler::createParticle(0x8C, place);
                    }
                }
            } else if (depth < FX32(16)) {
                if (isBodyAnimationPassing(0) || isBodyAnimationPassing(19)) {
                    fx32 size = FX32(1.5);
                    place.x = position.x + (direction == LEFT ? FX32(-16) : FX32(16));
                    place.y = liquidY;
                    place.z = position.z + FX32(32);
                    Handler::createParticle(0x10E, place);
                    Handler::createParticle(0x10F, place);
                    Handler::createParticle(0x113, place);
                    Actor::spawnActor(OBJECT_WATER_SPLASH, 0, &place, NULL, &size, NULL);
                    if (Stage::liquidType[linkedPlayerID] == LIQUID_WATER)
                        Liquid::addRipple(position.x, 2);
                }
            }
            return;
        }
        if (collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND))
            return;
        if (isBodyAnimationPassing(0))
            Handler::createParticle(direction == LEFT ? 0x3B : 0x39, position);
        else if (isBodyAnimationPassing(19))
            Handler::createParticle(direction == LEFT ? 0x3C : 0x3A, position);
        return;
    }

    if (collisionFlag & TOUCHES_SLIPPERY_GROUND) {
        if (physicsFlag & PHYSICS_SLIPPING)
            return;
        if (velH < 0) {
            runEmitter(rightSlipWalkDustEmitter, 0xBD, position);
            runEmitter(rightSlipWalkStarsEmitter, 0xBF, position);
        } else if (velH > 0) {
            runEmitter(leftSlipWalkDustEmitter, 0xBE, position);
            runEmitter(leftSlipWalkStarsEmitter, 0xC0, position);
        }
        return;
    }
    if (environmentFlag & ENVIRONMENT_SNOW) {
        if (velH < 0)
            runEmitter(leftSnowDustEmitter, 0xF0, position);
        else if (velH > 0)
            runEmitter(rightSnowDustEmitter, 0xF1, position);
        return;
    }
    if (environmentFlag & ENVIRONMENT_SAND || lastCollisionFlag & TOUCHES_QUICKSAND_TOP) {
        if (velH < 0)
            runEmitter(leftSandDustEmitter, 0xEC, position);
        else if (velH > 0)
            runEmitter(rightSandDustEmitter, 0xED, position);
        return;
    }
    if (isMini() && collisionFlag & TOUCHES_LIQUID && physicsFlag & PHYSICS_WALKING_ON_WATER)
        updateWaterWalkingParticles();
    else if (collisionFlag & TOUCHES_LIQUID && !(collisionFlag & TOUCHES_WATER))
        updateWaterWalkingParticles();
}

// Whether a foot comes down in this frame.
bool Player::isStepping()
{
    switch (animID) {
    case ANIM_WAIT:
        return false;

    case ANIM_WALK:
        if (characterID == LUIGI)
            return isBodyAnimationPassing(15) || isBodyAnimationPassing(45);
        return isBodyAnimationPassing(9) || isBodyAnimationPassing(34);

    case ANIM_CARRY_WALK:
        return isBodyAnimationPassing(15) || isBodyAnimationPassing(45);

    case ANIM_RUN:
        if (characterID == LUIGI)
            return isBodyAnimationPassing(15) || isBodyAnimationPassing(45);
        return isBodyAnimationPassing(7) || isBodyAnimationPassing(38);

    case ANIM_DASH:
    case ANIM_DASH_2:
        return isBodyAnimationPassing(7) || isBodyAnimationPassing(40);

    case ANIM_MEGA_WALK:
        return isBodyAnimationPassing(5) || isBodyAnimationPassing(25);
    }
    return false;
}

void Player::updateElectrocutionParticles()
{
    Vec3 place = getCenteredPosition();
    switch (currentPowerup) {
    case POWERUP_SMALL:
    case POWERUP_MINI:
        runEmitterManual(smallElectricCircularSparksEmitter, 0x62, place);
        runEmitterManual(smallElectricStraightSparksEmitter, 0x63, place);
        runEmitterManual(smallElectricFlashingStarsEmitter, 0x64, place);
        runEmitterManual(smallElectricLightFlashEmitter, 0x65, place);
        break;

    default:
        runEmitter(electricCircularSparksEmitter, 0x66, place);
        runEmitter(electricStraightSparksEmitter, 0x67, place);
        runEmitter(electricFlashingStarsEmitter, 0x68, place);
        runEmitter(electricLightFlashEmitter, 0x69, place);
        break;
    }
}

void Player::updateLavaFireParticles()
{
    Vec3 place = position;
    runEmitter(lavaFireEmitter, 0x82, place);
}

void Player::emptyBumpFunc()
{
}

// Where it goes into water and comes out again.
void Player::updateLiquidParticles()
{
    Vec3 surface(position.x, liquidY, position.z);
    if (damageTileType == DAMAGE_TILE_LAVA || damageTileType == DAMAGE_TILE_POISON)
        return;

    if (collisionFlag & TOUCHES_LIQUID && !(lastCollisionFlag & TOUCHES_LIQUID)) {
        fx32 size;
        switch (currentPowerup) {
        case POWERUP_SMALL:
        case POWERUP_MINI:
            size = FX32(1);
            Handler::createParticle(0x114, surface);
            Handler::createParticle(0x115, surface);
            Handler::createParticle(0x116, surface);
            break;

        case POWERUP_MEGA:
            size = FX32(3);
            Handler::createParticle(0x110, surface);
            Handler::createParticle(0x111, surface);
            Handler::createParticle(0x112, surface);
            break;

        default:
            size = FX32(1.5);
            Handler::createParticle(0x10E, surface);
            Handler::createParticle(0x10F, surface);
            Handler::createParticle(0x113, surface);
            break;
        }
        surface.y -= FX32(8);
        Actor::spawnActor(OBJECT_WATER_SPLASH, 0, &surface, NULL, &size, NULL);
        if (currentPowerup == POWERUP_MINI)
            playSFXUnique(SFX_LAND_WATER_MINI, &position);
        else
            playSFXUnique(SFX_LAND_WATER, &position);
    } else if (!(collisionFlag & TOUCHES_LIQUID) && lastCollisionFlag & TOUCHES_LIQUID) {
        switch (currentPowerup) {
        case POWERUP_SMALL:
        case POWERUP_MINI:
            Handler::createParticle(0xE7, surface);
            Handler::createParticle(0xE8, surface);
            Handler::createParticle(0xE9, surface);
            break;

        default:
            Handler::createParticle(0xE4, surface);
            Handler::createParticle(0xE5, surface);
            Handler::createParticle(0xE6, surface);
            break;
        }
    }

    if (Stage::liquidType[linkedPlayerID] == LIQUID_WATER
        && (collisionFlag & TOUCHES_LIQUID) != (lastCollisionFlag & TOUCHES_LIQUID)) {
        Liquid::addRipple(position.x, liquidWaveLevels[currentPowerup]);
    }
}

void Player::emptyTransitFunc()
{
}

// Its feet come down under water.
void Player::trySpawnMegaWaterLandParticles()
{
    if (liquidY - position.y > FX32(48))
        spawnMegaWaterLandParticles();
}

void Player::spawnMegaWaterLandParticles()
{
    Vec3 place(position.x, position.y + sensors.bottom.y, position.z);
    Handler::createParticle(0x87, place);
    Handler::createParticle(0x88, place);
}

void Player::trySpawnWaterLandParticles()
{
    if (liquidY - position.y > FX32(24))
        spawnWaterLandParticles();
}

void Player::spawnWaterLandParticles()
{
    Handler::createParticle(0xEE, position);
    Handler::createParticle(0xEF, position);
}

void Player::spawnGroundPoundLandParticles()
{
    if (collisionFlag & TOUCHES_LIQUID)
        return;
    Vec3 place = position;
    place.z += IN_FRONT;
    if (isMega()) {
        Handler::createParticle(0x2D, place);
        Handler::createParticle(0x2E, place);
        Handler::createParticle(0x2F, place);
        Handler::createParticle(0x30, place);
        Handler::createParticle(0x31, place);
    } else {
        Handler::createParticle(0xE1, place);
    }
}

void Player::spawnTripleJumpLandParticles()
{
    if (collisionFlag & TOUCHES_LIQUID)
        return;
    Vec3 place = position;
    place.z += IN_FRONT;
    Handler::createParticle(0xE2, place);
}

void Player::spawnMegaLandParticles()
{
    if (collisionFlag & (TOUCHES_LIQUID | TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND))
        return;
    Vec3 place = position;
    place.z += IN_FRONT;
    Handler::createParticle(0x34, place);
}

void Player::updateMegaSlideParticles()
{
    Vec3 place = position;
    if (velH > 0)
        runEmitter(leftMegaSlideSmokeEmitter, 0x33, place);
    else if (velH < 0)
        runEmitter(rightMegaSlideSmokeEmitter, 0x32, place);
}

void Player::updateSlipperySlideParticles()
{
    Vec3 place = position;
    runEmitter(slipSlideDustEmitter, 0xC1, place);
    runEmitter(slipSlideStarsEmitter, 0xC2, place);
}

void Player::updateSlipperySkidParticles()
{
    Vec3 place = position;
    place.z += IN_FRONT;
    if (velH > 0) {
        runEmitter(rightSlipSkidDustEmitter, 0xC4, place);
        runEmitter(rightSlipSkidStarsEmitter, 0xC6, place);
        runEmitter(leftSlipSkidForceEmitter, 0xC8, place);
    } else if (velH < 0) {
        runEmitter(leftSlipSkidDustEmitter, 0xC3, place);
        runEmitter(leftSlipSkidStarsEmitter, 0xC5, place);
        runEmitter(rightSlipSkidForceEmitter, 0xC7, place);
    }
}

// Under its feet when it skids.
void Player::updateSmokeParticles()
{
    Vec3 place = position;
    place.z += IN_FRONT;
    if (isMega()) {
        if (!(collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND))) {
            if (velH < 0) {
                runEmitter(leftSmokeLeftEmitter, 0x37, place);
                runEmitter(leftSmokeRightEmitter, 0x38, place);
            } else if (velH > 0) {
                runEmitter(rightSmokeLeftEmitter, 0x35, place);
                runEmitter(rightSmokeRightEmitter, 0x36, place);
            }
        }
    } else {
        Handler::createSmokePuff(place.x, place.y, place.z);
    }
}

void Player::updateOneUpParticles()
{
    Vec3 place = getCenteredPosition();
    place.z += IN_FRONT;
    for (s32 i = 0; i < 3; i++) {
        if (oneUpSparkleTimer[i] != 0) {
            switch (currentPowerup) {
            case POWERUP_SMALL:
            case POWERUP_MINI:
                runEmitter(oneUpStarsSmallEmitters[i], 0x81, place);
                break;

            default:
                runEmitter(oneUpStarsEmitters[i], 0x80, place);
                break;
            }
            oneUpSparkleTimer[i]--;
        } else {
            oneUpStarsEmitters[i] = 0;
            oneUpStarsSmallEmitters[i] = 0;
        }
    }
}
