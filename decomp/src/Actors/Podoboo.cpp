// ov048
#include "Actors/Podoboo.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/LoopView.hpp"
#include "PC/View.hpp"
#endif

enum {
    SFX_LEAVES_LAVA = 0x8C,
    SFX_FALLS_INTO_LAVA = 0x8D
};

enum {
    OAM_FILES = 0x15,
    PICTURE_TRAIL = 7,                          // the first of them
    TRAIL_PICTURE_COUNT = 4,
    TRAIL_PICTURE_TIME = 3,
    TRAIL_INTERVAL = 4,
    FIRST_TRAIL_INTERVAL = 8
};

#define SIZE 0x3F00
#define SUBMERGED_DEPTH FX32(20)
#define RISE_VELOCITY FX32(8)

const u16 Podoboo::lavaDrawFlags[2] = { OAM::PRIORITY_0, OAM::PRIORITY_2 };
const AcConfig Podoboo::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};
const u16 Podoboo::pictureIDs[2][FRAME_COUNT] = { { 0, 1, 2, 1, 0, 3, 4, 3 }, { 0, 1, 5, 1, 0, 3, 6, 3 } };

// By the height in tiles from the lava to where it was placed. Negative: the riseTimer. It was probably meant to be
// that many frames, but the timer has no sign.
const fx32 Podoboo::jumpVelocities[JUMP_VELOCITY_COUNT] = {
    FX32(1), FX32(2.25), FX32(3), FX32(3.5), FX32(4), FX32(4.5), FX32(4.875), FX32(5.25), FX32(5.625), FX32(6),
    FX32(6.375), FX32(6.625), FX32(6.875), FX32(7.25), FX32(7.5), FX32(7.75), FX32(8), -4, -8, -12, -16, -20, -24, -28,
    -32
};

const Podoboo::StateFunction Podoboo::jumpFunction = &Podoboo::jumpState;
const ActorProfile Podoboo::profile = { construct, 0x39, 0x47, loadResources };

s32 Podoboo::onRender()
{
#ifdef NSMB_PC
    if (PC_behindLoop(position.x))
        return true;
#endif
    u16 flags = drawFlags;
    if (manualTimerA != 0 && flags == OAM::PRIORITY_0)
        flags += OAM::PRIORITY_1;
    Vec2 drawScale(FX32(1), FX32(1));
    s16 pivot[2] = { 0, 0 };

    Vec3 center(position.x, position.y + FX32(8), 0);
    bool showsBall = !inLava;
#ifdef NSMB_PC
    if (showsBall && PC_hasModel(PC_MODEL_PODOBOO)) {
        PCPicture model;
        model.place = center;
        model.place.z = layerPosition[backLayer];
        model.angle = rotation.x;
        model.pivotY = 0;
        model.scale.x = model.scale.y = model.scale.z = FX32(1);
        model.turn = 0;
        model.tilt = (s16)PC_clamp(-velocity.y, FX32(-4), FX32(4)) / 2;       // it looks where it goes, as good as 45 degrees
        PC_drawInstead(model, PC_MODEL_PODOBOO, PC_MOTION_WALK, 0);
        showsBall = false;
        if (flags == OAM::PRIORITY_0)
            flags = OAM::PRIORITY_1;                    // its trail is behind the model, not in front
    }
#endif
    if (showsBall) {
        OAM::drawSprite(pictures[picture], center.x, center.y, (OAM::Flags)(u8)flags, 0, 3,
                        &drawScale, rotation.x, pivot, OAM::SETTINGS_NONE);
    }
    for (u8 i = 0; i < TRAIL_COUNT; i++) {
        if (trailActive[i]) {
            OAM::drawSprite(pictures[PICTURE_TRAIL + trailPictures[i]], trailPositions[i].x,
                            trailPositions[i].y, (OAM::Flags)(u8)flags, 0, 3, &drawScale, rotation.x, pivot,
                            OAM::SETTINGS_NONE);
        }
    }
    return true;
}

bool Podoboo::updateMain()
{
    if (waitTimer != 0)
        waitTimer--;
    updateState();
    destroyInactive(0);
    if (manualTimerA != 0)
        manualTimerA--;
    return true;
}

s32 Podoboo::onCreate()
{
    position.z = FX32(384);
    spawnY = position.y;
    inLava = false;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    accelV = FX32(-0.125);
    velocity.x = 0;
    velocity.y = FX32(4);
    velocity.z = 0;
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    drawFlags = OAM::PRIORITY_0;
    for (u8 i = 0; i < TRAIL_COUNT; i++)
        trailActive[i] = false;
    switchState(jumpFunction);
    return true;
}

bool Podoboo::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        waitTimer = 0;
        velocity.y = 0;
        trailTimer = TRAIL_INTERVAL;
        riseTimer = 0;
    } else if (updateStep != -1) {
        if (waitTimer == 0) {
            if (riseTimer != 0)
                riseTimer--;
            if (riseTimer == 0)
                updateVerticalVelocity();
            applyVelocity();
            if (isLavaAt(SUBMERGED_DEPTH)) {
                fx32 depth = spawnY - position.y;
                u16 height = ((u16)(MATH_ABS(depth) >> 16) + 1) % JUMP_HEIGHT_COUNT;
                fx32 jumpVelocity = jumpVelocities[height];
                if (jumpVelocity < 0) {
                    riseTimer = jumpVelocity;
                    velocity.y = RISE_VELOCITY;
                } else {
                    velocity.y = jumpVelocity;
                }
                waitTimer = (getRandom() >> 16 & 0x3F) | 0x40;
                activeCollider.config.detectGroups &= ~acConfig.detectGroups;
                activeCollider.config.detectAttacks &= ~acConfig.detectAttacks;
                inLava = true;
                SND::playSFX(SFX_FALLS_INTO_LAVA, &position);
            }
            animationFrame = (animationFrame + 1) % FRAME_COUNT;
            picture = pictureIDs[velocity.y < 0][animationFrame];
            updateTrail();
            if (trailTimer != 0) {
                trailTimer--;
            } else {
                trailTimer = TRAIL_INTERVAL;
                spawnTrail();
            }
        } else {
            updateTrail();
            animationFrame = 0;
            picture = pictureIDs[0][animationFrame];
            trailTimer = FIRST_TRAIL_INTERVAL;
            if (waitTimer == 1) {
                SND::playSFX(SFX_LEAVES_LAVA, &position);
                inLava = false;
                activeCollider.config.detectGroups |= acConfig.detectGroups;
                activeCollider.config.detectAttacks |= acConfig.detectAttacks;
            }
        }
        drawFlags = lavaDrawFlags[isLavaAt(0)];
        checkSplash();
    }
    return true;
}

void Podoboo::checkSplash()
{
    if (Stage::liquidType[Game::localPlayerID] != LIQUID_LAVA)
        return;
    fx32 surface = Stage::liquidPosition[Game::localPlayerID];
    if ((lastPosition.y <= surface && surface < position.y) || (position.y <= surface && surface < lastPosition.y)) {
        Liquid::addRipple(position.x, 1);
        Particle::Handler::createLavaParticles(Vec3(position.x, surface, position.z));
    }
}

bool Podoboo::isLavaAt(fx32 offsetY) const
{
    if (CollisionMgr::getTileType(position.x, position.y + offsetY) == (TILE_HARMFUL | DAMAGE_TILE_LAVA))
        return true;
    return Stage::liquidType[Game::localPlayerID] == LIQUID_LAVA
        && Stage::liquidPosition[Game::localPlayerID] > position.y + offsetY;
}

bool Podoboo::updateDefeatedMega()
{
    applyVelocity();
    updateVerticalVelocity();
    updateTrail();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

bool Podoboo::updateDefeated()
{
    updateVerticalVelocity();
    applyVelocity();
    updateTrail();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

void Podoboo::updateTrail()
{
    for (u8 i = 0; i < TRAIL_COUNT; i++) {
        if (trailActive[i]) {
            trailTimers[i]++;
            if (trailTimers[i] >= TRAIL_PICTURE_TIME) {
                trailTimers[i] = 0;
                trailPictures[i]++;
                if (trailPictures[i] >= TRAIL_PICTURE_COUNT)
                    trailActive[i] = false;
            }
        }
    }
}

void Podoboo::spawnTrail()
{
    for (u8 i = 0; i < TRAIL_COUNT; i++) {
        if (!trailActive[i]) {
            trailActive[i] = true;
            trailPositions[i].x = position.x - FX32(4) + ((getRandom() >> 16 & 7) << 12);
            trailPositions[i].y = position.y + FX32(8);
            trailPositions[i].z = position.z;
            trailTimers[i] = 0;
            trailPictures[i] = 0;
            break;
        }
    }
}

void Podoboo::onBlueShellHit()
{
    Game::getPlayer(linkedPlayerID)->dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void Podoboo::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable())
        return;
    if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT) && Game::getPlayerCount() == 1)
        manualTimerA = 2;
}

bool Podoboo::updateState()
{
    if (updateFunction == NULL)
        switchState(jumpFunction);
    return (this->**updateFunction)();
}

bool Podoboo::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Podoboo::loadResources()
{
    OAM::loadFilesToVRAM(OAM_FILES);
    return true;
}

Object* Podoboo::construct()
{
    return new Podoboo;
}
