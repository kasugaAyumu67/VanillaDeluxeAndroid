// ov016
#include "Actors/Mummipokey.hpp"
#include "Actors/BossKey.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_STONE = 0x54F,
    FILE_GROUND = 0x550,
    FILE_ANIMATION = 0x5D0,
    FILE_MODEL = 0x5D1,
    FILE_VISIBILITY = 0x5D2
};

enum { OBJECT_KEY = 0x5D };

enum {
    SFX_COMING = 0xC2,                      // the sand moves
    SFX_APPEAR = 0xC3,
    SFX_DISAPPEAR = 0xC4,
    SFX_SPIT = 0xC5,
    SFX_PART_GONE = 0xC6,
    SFX_MINI_BOUNCE = 0x149,
    SFX_BOSS_DAMAGE = 0x1AE,
    SFX_BOSS_STOMPED = 0x1AF,
    SFX_BOSS_FALLS = 0x1B0,
    SFX_BOSS_GROUND_POUND = 0x1B2,
    SFX_BOSS_DEATH = 0x1B3
};

enum { MUSIC_BOSS = 7 };

enum {
    PARTICLE_BUMP = 0x56,
    PARTICLE_BUMP_2 = 0x57,
    PARTICLE_GROUND_POUND_BIG = 0xE1,
    PARTICLE_GROUND_POUND = 0xE2
};

enum BossParticle {                         // in the boss's file
    PARTICLE_PART_GONE = 0,                 // the first of so many
    PARTICLE_PART_GONE_COUNT = 6,
    PARTICLE_HEAD_GONE = 6,
    PARTICLE_HEAD_GONE_COUNT = 6,
    PARTICLE_EXPLOSION = 0xC,
    PARTICLE_EXPLOSION_2 = 0xD,
    PARTICLE_MEGA_HIT = 0xE,
    PARTICLE_MEGA_HIT_COUNT = 3,
    PARTICLE_BURST = 0x11,
    PARTICLE_BURST_2 = 0x12,
    PARTICLE_BURST_LANDS = 0x13,
    PARTICLE_SQUASHED = 0x16,
    PARTICLE_SQUASHED_COUNT = 5,
    PARTICLE_SAND = 0x1F,                   // these three go on
    PARTICLE_COMING = 0x20,
    PARTICLE_COMING_2 = 0x21
};

enum { SHAKE_IN_GROUND = 7 };

enum { MEGA_SCORE = 10 };

enum {                                      // types of points
    POINTS_GROUND_POUND = 5,
    POINTS_BEATEN = 6
};

enum {                                      // of his animations
    FRAME_POUNDED = 15,
    FRAME_SPIT = 12,
    FRAME_FALLS = 48,
    FRAME_EXPLOSIONS = 60,
    FRAME_DEAD = 64,
    FRAME_FALLS_AGAIN = 65
};

#define GROUND_WIDTH FX32(200)              // from spawnPosition.x on
#define HIDDEN_DEPTH FX32(89)
#define SAND_DEPTH FX32(8)                  // below the place he was put at
#define RISE_SPEED FX32(4)
#define SINK_SPEED FX32(-3)
#define POUND_DEPTH FX32(8)                 // how far a ground pound pushes him down
#define FALL_ACCELERATION FX32(-0.1875)
#define SWAY_SPEED FX32(0.25)
#define SWAY_TIME 0x100                     // a bit of swayTimer: frames to each side
#define JUMP_VELOCITY FX32(0.28125)         // of the player, off his head
#define MOUTH_ANGLE 0x1000                  // his head's while he spits


const u8 Mummipokey::defeatedVolumes[3] = { 127, 70, 40 };
const s16 Mummipokey::lookLimitsLeft[2] = { 0, 0x5000 };
const s16 Mummipokey::lookSpeedsLeft[2] = { -0x400, 0x400 };
const s16 Mummipokey::lookLimitsRight[2] = { 0, -0x5000 };
const s16 Mummipokey::lookSpeedsRight[2] = { 0x400, -0x400 };
const u16 Mummipokey::lookTimes[3] = { 96, 48, 32 };
const u16 Mummipokey::shortLookTimes[3] = { 0, 16, 8 };
const u16 Mummipokey::restTimes[3] = { 128, 96, 64 };
const u8 Mummipokey::pattern[8] = {
    PATTERN_FEINT, PATTERN_SPIT_LOW, PATTERN_APPEAR, PATTERN_FEINT, PATTERN_SPIT_LOW, PATTERN_APPEAR,
    PATTERN_FEINT, PATTERN_SPIT_LOW
};
const u8 Mummipokey::lastPattern[8] = {
    PATTERN_FEINT, PATTERN_SPIT_LOW, PATTERN_APPEAR, PATTERN_FEINT, PATTERN_SPIT_LOW, PATTERN_APPEAR,
    PATTERN_FEINT, PATTERN_SPIT_LOW
};
const fx32 Mummipokey::bumpVelocities[2] = { FX32(4), FX32(-4) };
const fx32 Mummipokey::playerBumpVelocities[2] = { FX32(2), FX32(-2) };
const fx32 Mummipokey::bumpParticleOffsets[2] = { FX32(8), FX32(-8) };
const fx32 Mummipokey::shellParticleOffsets[2] = { FX32(-8), FX32(8) };
const s32 Mummipokey::hitPoints[3] = { 4, 5, 6 };
const AcConfig Mummipokey::acConfig = {
    { 0, 0, 0, 0 }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const ActorProfile Mummipokey::profile = { construct, 0x80, 0x92, loadResources };

const Mummipokey::StateFunction Mummipokey::squashedFunction = &Mummipokey::squashedState;
const Mummipokey::StateFunction Mummipokey::defeatedFunction = &Mummipokey::defeatedState;
const Mummipokey::StateFunction Mummipokey::waitFunction = &Mummipokey::waitState;
const Mummipokey::StateFunction Mummipokey::bumpedFunction = &Mummipokey::bumpedState;
const Mummipokey::StateFunction Mummipokey::hiddenFunction = &Mummipokey::hiddenState;
const Mummipokey::StateFunction Mummipokey::introFunction = &Mummipokey::introState;
const Mummipokey::StateFunction Mummipokey::restFunction = &Mummipokey::restState;
const Mummipokey::StateFunction Mummipokey::explodeFunction = &Mummipokey::explodeState;
const Mummipokey::StateFunction Mummipokey::introEndFunction = &Mummipokey::introEndState;
const Mummipokey::StateFunction Mummipokey::stompedFunction = &Mummipokey::stompedState;
const Mummipokey::StateFunction Mummipokey::groundPoundedFunction = &Mummipokey::groundPoundedState;
const Mummipokey::StateFunction Mummipokey::hideFunction = &Mummipokey::hideState;
const Mummipokey::StateFunction Mummipokey::throwOffFunction = &Mummipokey::throwOffState;
const Mummipokey::StateFunction Mummipokey::spitFunction = &Mummipokey::spitState;
const Mummipokey::StateFunction Mummipokey::appearFunction = &Mummipokey::appearState;
const Mummipokey::StateFunction Mummipokey::lookFunction = &Mummipokey::lookState;
const Mummipokey::StateFunction Mummipokey::appearPartlyFunction = &Mummipokey::appearPartlyState;

s32 Mummipokey::onDestroy()
{
    return 1;
}

void Mummipokey::onCleanupResources()
{
    rootCollider.unlink();
    body1Collider.unlink();
    body2Collider.unlink();
    body3Collider.unlink();
}

// The matrix is for all calls: it stays as it is when the model doesn't have the node.
static inline void updateNodePosition(Model& model, u32 node, MtxFx43& matrix, Vec3& position)
{
    model.getNodeMatrix(node, &matrix);
    VecFx32 middle = { FX32(10), FX32(2), 0 };
    MTX_MultVec43(&middle, &matrix, &position);
}

void Mummipokey::postRender3D()
{
    Vec3 place = groundPosition;
    Vec3s angles(0, 0, 0);
    Vec3 size(FX32(1), FX32(1), FX32(1));
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    groundModel.drawAt(Game::modelMatrix, &size);

    MtxFx43 matrix;
    updateNodePosition(model, NODE_ROOT, matrix, rootPosition);
    updateNodePosition(model, NODE_BODY_1, matrix, body1Position);
    updateNodePosition(model, NODE_BODY_2, matrix, body2Position);
    updateNodePosition(model, NODE_BODY_3, matrix, body3Position);
    updateNodePosition(model, NODE_HEAD, matrix, headPosition);
    model.getNodePosition(NODE_UPPER_JAW, mouthPosition);
}

static inline bool touchesFireball(const ActiveCollider& collider)
{
    return (collider.collidedGroups & AC_BIT(GROUP_FIREBALL)) != 0;
}

void Mummipokey::updateFireballWiggle()
{
    if (touchesFireball(activeCollider) || touchesFireball(rootCollider) || touchesFireball(body1Collider)
        || touchesFireball(body2Collider) || touchesFireball(body3Collider)) {
        wiggleTimer = 24;
        wiggleFactor = FX32(1);
    }
    if (wiggleTimer == 0)
        return;
    wiggleTimer--;
    if (wiggleTimer & 4)
        wiggleFactor += FX32(0.0625);
    else
        wiggleFactor -= FX32(0.0625);
}

bool Mummipokey::updateMain()
{
    updateColliders();
    countDown(riseTimer);
    countDown(bumpCooldown);
    countDown(blinkInterval);
    if (blinkTimer != 0) {
        blinkTimer--;
        if (blinkTimer == 1)
            fogFlag = false;
        updateBlinking();
    }
    updateState();
    if (playersLook) {
        Vec3 head = headPosition;
        Game::setPlayerLookAtPosition(head);
        Game::setPlayerLookingAtTarget(true);
    }
    rootCollider.clearCollision();
    body1Collider.clearCollision();
    body2Collider.clearCollision();
    body3Collider.clearCollision();
    return true;
}

inline void Mummipokey::moveHitbox(ActiveCollider& collider, const FxRect& hitbox)
{
    collider.config.rect.x = hitbox.x;
    collider.config.rect.y = hitbox.y;
    collider.config.rect.halfWidth = hitbox.halfWidth;
    collider.config.rect.halfHeight = hitbox.halfHeight;
}

inline void Mummipokey::initHitbox(ActiveCollider& collider, FxRect& hitbox, fx32 halfHeight)
{
    hitbox.x = 0;
    hitbox.y = 0;
    hitbox.halfWidth = FX32(8);
    hitbox.halfHeight = halfHeight;
    collider.init(this, acConfig, LAYER_FRONT);
    moveHitbox(collider, hitbox);
}

s32 Mummipokey::onCreate()
{
    if (!prepareResourcesSafe(0xC0, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    NNSi_G3dModifyMatFlag(groundModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(groundModel.data, true, NNS_G3D_MATFLAG_EMISSION);
    spawnPosition = position;
    visibilityFrame = 0;
    visibility.setFrame(visibilityFrame);
    position.x += FX32(160);
    groundPosition.x = position.x - FX32(128);
    groundPosition.y = position.y - FX32(40);
    groundPosition.z = FX32(256);
    topY = spawnPosition.y;
    hiddenY = spawnPosition.y - HIDDEN_DEPTH;
    position.y = hiddenY;
    calmTopY = position.y + FX32(80);
    lookTopY = position.y + FX32(56);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    headAngleY = 0;
    damage = 0;
    blinkInterval = 0;
    blinkTimer = 0;
    collidersLinked = true;
    looksAround = false;
    lastPlaces = 0;
    shaking = false;
    inIntro = true;
    riseTimer = 0;
    patternIndex = 0;
    appearsAtOnce = false;
    appearEmitterIDs[0] = 0;
    appearEmitterIDs[1] = 0;
    sandEmitterID = 0;
    groundPounds = 0;
    stomps = 0;
    megaContact = MEGA_NONE;
    forceRender = true;
    playersLook = false;
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    initHitbox(activeCollider, headHitbox, FX32(6));
    activeCollider.link();
    initHitbox(rootCollider, rootHitbox, FX32(8));
    rootCollider.shape = ActiveCollider::ROUND;
    rootCollider.link();
    initHitbox(body1Collider, body1Hitbox, FX32(8));
    body1Collider.shape = ActiveCollider::ROUND;
    body1Collider.link();
    initHitbox(body2Collider, body2Hitbox, FX32(8));
    body2Collider.shape = ActiveCollider::ROUND;
    body2Collider.link();
    initHitbox(body3Collider, body3Hitbox, FX32(8));
    body3Collider.shape = ActiveCollider::ROUND;
    body3Collider.link();
    activeSize.x = 512;
    activeSize.y = 256;
    viewOffset.x = 0;
    viewOffset.y = 128;
    renderSize.x = 128;
    renderSize.y = 128;
    collisionType = COLLISION_UNK1;
    switchState(&waitFunction);
    return 1;
}

void Mummipokey::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

void Mummipokey::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] != NODE_HEAD)
        return;
    const Mummipokey* self = (const Mummipokey*)rs->pRenderObj->ptrUser;
    if (self == NULL || !self->headTurned)
        return;
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    if (self->headAxis == HEAD_TURNS_Y)
        MTX::setRotationY(Game::modelMatrix, self->headAngleY);
    else
        MTX::setRotationX(Game::modelMatrix, self->headAngleX);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void Mummipokey::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool Mummipokey::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!visibility.create(&model.renderObj, FS::Cache::getFile(FILE_VISIBILITY), 0, NULL))
        return false;
    return groundModel.create(FS::Cache::getFile(FILE_GROUND), 0, 0);
}

bool Mummipokey::explodeState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateExplosions();
        visibility.setFrame(visibilityFrame);
        updateDefeatedSound();
        if (stateTimer == 0 && explodedParts >= PART_COUNT) {
            Vec3 place;
            place.x = headPosition.x;
            place.y = headPosition.y + FX32(8);
            place.z = headPosition.z;
            spawnActor(OBJECT_KEY, 0, &place, NULL, NULL, NULL);
            destroy(true);
        }
        model.update();
    }
    return true;
}

// First an explosion at each part, from the bottom to the top, then they disappear in the same order.
void Mummipokey::updateExplosions()
{
    countDown(stateTimer);
    Vec3 place;
    bool explodes = false;
    if (stateTimer == 80) {
        place = rootPosition;
        explodes = true;
    } else if (stateTimer == 72) {
        place = body1Position;
        explodes = true;
    } else if (stateTimer == 64) {
        place = body2Position;
        explodes = true;
    } else if (stateTimer == 56) {
        place = body3Position;
        explodes = true;
    } else if (stateTimer == 48) {
        place = headPosition;
        explodes = true;
    }
    if (explodes) {
        SND::playSFX(SFX_BOSS_DEATH, &place);
        Particle::Handler::createParticleBoss(PARTICLE_EXPLOSION, place);
        Particle::Handler::createParticleBoss(PARTICLE_EXPLOSION_2, place);
    }

    if (stateTimer != 0 || explodedParts >= PART_COUNT)
        return;
    countDown(partTimer);
    if (partTimer != 0)
        return;
    partTimer = 8;
    visibilityFrame += FX32(1);
    if (explodedParts == 0)
        place = rootPosition;
    else if (explodedParts == 1)
        place = body1Position;
    else if (explodedParts == 2)
        place = body2Position;
    else if (explodedParts == 3)
        place = body3Position;
    else if (explodedParts == 4)
        place = headPosition;
    explodedParts++;
    SND::playSFX(SFX_PART_GONE, &place);
    if (explodedParts == PART_COUNT) {
        for (u32 i = 0; i < PARTICLE_HEAD_GONE_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_HEAD_GONE + i, place);
    } else {
        for (u32 i = 0; i < PARTICLE_PART_GONE_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_PART_GONE + i, place);
    }
}

inline void Mummipokey::startShaking()
{
    ViewShaker::start(SHAKE_IN_GROUND, viewID);
    shaking = true;
}

inline void Mummipokey::stopShaking()
{
    if (shaking) {
        ViewShaker::reset();
        shaking = false;
    }
}

inline void Mummipokey::startBlinking(u16 frames)
{
    fogFlag = true;
    blinkPhase = 0;
    blinkInterval = 0;
    blinkTimer = frames;
}

inline bool Mummipokey::rise(fx32 end)
{
    if (position.y < end)
        return false;
    position.y = end;
    return true;
}

inline bool Mummipokey::sink()
{
    if (position.y > hiddenY)
        return false;
    position.y = hiddenY;
    return true;
}

inline void Mummipokey::keepPlayerOnHead()
{
    Player* player = Game::getPlayer(hitPlayerID);
    Vec3 place = player->position;
    place.y = headPosition.y + FX32(6);
    player->position = place;
}

inline void Mummipokey::keepAbovePound()
{
    if (position.y <= poundedY - POUND_DEPTH)
        position.y = poundedY - POUND_DEPTH;
}

bool Mummipokey::defeatedState()
{
    if (updateStep == 0) {
        updateStep++;
        SND::stopBGM(30);
        playAnimation(ANIMATION_DEAD, FrameCtrl::ONCE);
        velocity.x = 0;
        velocity.y = RISE_SPEED;
        stopShaking();
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        Game::getPlayer(Stage::stageClearerID)->scoreComboStandard = 0;
        stateTimer = 81;
        partTimer = 0;
        explodedParts = 0;
        soundFrame = 0;
    } else if (updateStep != -1) {
        applyMovement();
        bool isUp = rise(topY);
        fx32 frame = getFrameNumber();
        if (frame >= FX32(FRAME_EXPLOSIONS))
            updateExplosions();
        updateDefeatedSound();
        if (frame >= FX32(FRAME_DEAD) && isUp)
            switchState(&explodeFunction);
        model.update();
    }
    return true;
}

void Mummipokey::updateDefeatedSound()
{
    fx32 frame = getFrameNumber();
    if (frame != FX32(FRAME_FALLS) && frame != FX32(FRAME_FALLS_AGAIN))
        return;
    if (soundFrame == frame)
        return;
    soundFrame = frame;
    s32 fall = 0;
    if (frame == FX32(FRAME_FALLS_AGAIN))
        fall = 1;
    SND::playSFX(SFX_BOSS_FALLS, &position, defeatedVolumes[fall]);
}

bool Mummipokey::squashedState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_HIP_DAMAGE, FrameCtrl::ONCE);
        velocity.x = 0;
        velocity.y = SINK_SPEED;
        squashTimer = 60;
        squashStep = SQUASH_FLATTENS;
        poundedY = position.y;
        Game::getPlayer(hitPlayerID)->tryEnterTransition(true);
        startBlinking(32);
    } else if (updateStep == -1) {
        Game::getPlayer(hitPlayerID)->leaveTransition();
    } else {
        applyMovement();
        keepPlayerOnHead();
        keepAbovePound();
        switch (squashStep) {
        case SQUASH_FLATTENS:
            scale.y -= FX32(0.0625);
            scale.x += FX32(0.0625);
            if (scale.x >= FX32(1.5)) {
                scale.x = FX32(1.5);
                squashTimer = 32;
                squashStep++;
            }
            break;
        case SQUASH_WAITS:
            countDown(squashTimer);
            if (squashTimer == 0)
                squashStep++;
            break;
        default:
            scale.y += FX32(0.125);
            scale.x -= FX32(0.125);
            if (scale.x <= FX32(1)) {
                scale.x = FX32(1);
                scale.y = FX32(1);
                scale.z = FX32(1);
                switchState(&defeatedFunction);
                unlinkColliders();
            }
            break;
        }
        model.update();
    }
    return true;
}

bool Mummipokey::bumpedState()
{
    if (updateStep == 0) {
        updateStep++;
        accelH = FX32(0.1875);
        velocity.y = 0;
        targetVelocity.x = 0;
        playAnimation(ANIMATION_DAMAGE, FrameCtrl::ONCE);
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        applyMovement();
        fx32 left = spawnPosition.x;
        fx32 right = left + GROUND_WIDTH;
        if (position.x <= left)
            position.x = left;
        if (position.x >= right)
            position.x = right;
        if (velocity.x == targetVelocity.x)
            switchState(&hideFunction);
        model.update();
    }
    return true;
}

bool Mummipokey::throwOffState()
{
    if (updateStep == 0) {
        updateStep++;
        Player* player = Game::getPlayer(hitPlayerID);
        thrownPlayerID = hitPlayerID;
        player->leaveTransition();
        Vec3 place = player->position;
        fx32 speed = place.x >= position.x ? FX32(6) : FX32(-6);
        player->velocity.x = speed;
        player->velH = speed;
        player->doTallJump(FX32(3.5), 8, true, true, 0);
        place.y = poundedPlayerY;
        player->position = place;
        player->subActionFlag |= PlayerBase::SUB_ACTION_NO_GROUND_POUND;
        velocity.x = 0;
        velocity.y = FX32(3);
    } else if (updateStep == -1) {
        Game::getPlayer(thrownPlayerID)->actionFlag &= ~PlayerBase::ACTION_BOUNCY_BRICKS_JUMP;
        linkColliders();
    } else {
        bool isUp = rise(poundedY);
        updateVerticalVelocity();
        applyMovement();
        if (model.finished() && isUp) {
            velocity.x = 0;
            switchState(&hideFunction);
        }
        model.update();
    }
    return true;
}

bool Mummipokey::groundPoundedState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_HIP_DAMAGE, FrameCtrl::ONCE);
        cooldownA = 32;
        poundedY = position.y;
        velocity.x = 0;
        velocity.y = SINK_SPEED;
        forceRender = true;
    } else if (updateStep == -1) {
        forceRender = false;
    } else {
        updateVerticalVelocity();
        applyMovement();
        keepPlayerOnHead();
        keepAbovePound();
        if (getFrameNumber() == FX32(FRAME_POUNDED))
            switchState(&throwOffFunction);
        model.update();
    }
    return true;
}

bool Mummipokey::stompedState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_DAMAGE, FrameCtrl::ONCE);
        velocity.y = position.y > lookTopY ? FX32(2) : FX32(3.5);
        stopShaking();
        velocity.x = 0;
        accelV = FALL_ACCELERATION;
        targetVelocity.x = 0;
        targetVelocity.y = FX32(-4);
        targetVelocity.z = 0;
        createSandBurst();
        SND::playSFX(SFX_DISAPPEAR, &position);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        bool isHidden = sink();
        if (model.finished() && isHidden)
            switchState(&hiddenFunction);
        model.update();
    }
    return true;
}

bool Mummipokey::hideState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_HIDE, FrameCtrl::ONCE);
        velocity.y = SINK_SPEED;
        createSandBurst();
        SND::playSFX(SFX_DISAPPEAR, &position);
        startShaking();
    } else if (updateStep == -1) {
        unlinkColliders();
    } else {
        applyMovement();
        bool isHidden = sink();
        if (position.y < hiddenY + FX32(8))
            unlinkColliders();
        if (model.finished() && isHidden) {
            stopShaking();
            switchState(&hiddenFunction);
        }
        model.update();
    }
    return true;
}

bool Mummipokey::restState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_WAIT, FrameCtrl::LOOPING);
        stateTimer = restTimes[getStage()];
    } else if (updateStep != -1) {
        sway();
        applyMovement();
        if (stateTimer != 0) {
            stateTimer--;
        } else {
            velocity.x = 0;
            switchState(&hideFunction);
        }
        model.update();
    }
    return true;
}

bool Mummipokey::spitState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_ATTACK, FrameCtrl::ONCE);
        spitFrame = 0;
        headTurned = true;
        headAxis = HEAD_TURNS_Y;
        headAngleY = MOUTH_ANGLE;
        aimed = false;
        velocity.y = 0;
        if (direction != RIGHT)
            swayTimer = 0;
        else
            swayTimer = SWAY_TIME;
    } else if (updateStep != -1) {
        sway();
        applyMovement();
        if (!aimed) {
            if (aim()) {
                s16 angle = direction == RIGHT ? spitAngle + MOUTH_ANGLE : 0x8000 + MOUTH_ANGLE - spitAngle;
                if (angle >= 0x3000)
                    angle = 0x3000;
                if (angle < -0x800)
                    angle = -0x800;
                headAngleY = angle;
                aimed = true;
                spitAngle = direction == RIGHT ? angle - MOUTH_ANGLE : 0x8000 + MOUTH_ANGLE - angle;
            } else {
                switchState(&restFunction);
                headTurned = false;
                aimed = false;
            }
        } else {
            fx32 frame = getFrameNumber();
            if (frame == FX32(FRAME_SPIT) && spitFrame != frame) {
                Vec3 place = mouthPosition;
                Vec3 size(FX32(1), FX32(1), FX32(1));
                Projectiles::spawn(Projectile::MUMMIPOKEY_STONE, place, 0, spitAngle, &size, NULL);
                spitFrame = frame;
                SND::playSFX(SFX_SPIT, &position);
            }
            if (model.finished()) {
                switchState(&restFunction);
                headTurned = false;
            }
            model.update();
        }
    }
    return true;
}

inline Vec3 Mummipokey::getSandPosition() const
{
    Vec3 place = position;
    place.y = spawnPosition.y - SAND_DEPTH;
    return place;
}

inline void Mummipokey::updateSandParticles()
{
    Vec3 place = getSandPosition();
    sandEmitterID = Particle::Handler::runEmitterBoss(sandEmitterID, PARTICLE_SAND, place, NULL, NULL, NULL, NULL);
}

bool Mummipokey::appearState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_APPEAR, FrameCtrl::ONCE);
        SND::playSFX(SFX_COMING, &position);
        if (appearsAtOnce) {
            stateTimer = 32;
        } else {
            velocity.y = RISE_SPEED;
            stateTimer = 0;
        }
    } else if (updateStep == -1) {
        appearsAtOnce = false;
    } else {
        countDown(stateTimer);
        if (stateTimer == 1) {
            velocity.y = RISE_SPEED;
            createSandBurst();
            SND::playSFX(SFX_APPEAR, &position);
        }
        if (stateTimer == 0) {
            applyMovement();
            bool isUp = rise(topY);
            if (position.y >= calmTopY)
                stopShaking();
            if (model.finished() && isUp)
                switchState(&spitFunction);
            updateSandParticles();
            model.update();
        } else {
            updateAppearParticles();
        }
    }
    return true;
}

// He has looked around: what now?
inline void Mummipokey::switchAfterLook()
{
    headTurned = false;
    if (trick == TRICK_FEINT) {
        switchState(&hideFunction);
    } else if (trick == TRICK_SPIT_LOW) {
        if (direction == getHorizontalDirectionToPlayer(position))
            switchState(&spitFunction);
        else
            switchState(&hideFunction);
    } else if (direction == getHorizontalDirectionToPlayer(position)) {
        appearsAtOnce = false;
        switchState(&appearFunction);
    } else {
        switchState(&hideFunction);
    }
}

bool Mummipokey::lookState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_WAIT, FrameCtrl::LOOPING);
        s32 stage = getStage();
        stateTimer = lookTimes[stage];
        if (direction != getHorizontalDirectionToPlayer(position)) {
            looksAround = true;
            lookTurns = 0;
            lookDirection = 1;
            headAngleX = 0;
            headTurned = true;
            headAxis = HEAD_TURNS_X;
            trick = TRICK_NONE;
        } else if (trick != TRICK_NONE) {
            stateTimer = shortLookTimes[stage];
        }
        if (direction != RIGHT)
            swayTimer = 0;
        else
            swayTimer = SWAY_TIME;
    } else if (updateStep != -1) {
        sway();
        velocity.y = 0;
        applyMovement();
        countDown(stateTimer);
        if (stateTimer == 0 && !looksAround)
            switchAfterLook();
        if (looksAround && turnHead()) {
            lookTurns++;
            if (lookTurns < 2) {
                lookDirection ^= 1;
            } else {
                looksAround = false;
                headTurned = false;
            }
        }
        model.update();
    }
    return true;
}

bool Mummipokey::appearPartlyState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_APPEAR, FrameCtrl::ONCE);
        stateTimer = 32;
        lookTopY = hiddenY + FX32(56);
        calmLookY = hiddenY + FX32(48);
        if (trick != TRICK_NONE && trick != TRICK_SPIT_LOW) {
            lookTopY = hiddenY + FX32(32);
            calmLookY = hiddenY + FX32(24);
        }
        SND::playSFX(SFX_COMING, &position);
    } else if (updateStep != -1) {
        countDown(stateTimer);
        if (stateTimer == 1) {
            velocity.y = FX32(2);
            riseTimer = 10;
            createSandBurst();
            linkColliders();
            SND::playSFX(SFX_APPEAR, &position);
        }
        if (stateTimer == 0) {
            applyMovement();
            bool isUp = rise(lookTopY);
            if (position.y >= calmLookY)
                stopShaking();
            if (model.finished() && isUp)
                switchState(&lookFunction);
            model.update();
        } else {
            updateAppearParticles();
        }
    }
    return true;
}

bool Mummipokey::hiddenState()
{
    if (updateStep == 0) {
        updateStep++;
        stateTimer = 64;
        place = Net::getRandomBelow(PLACE_COUNT);
        if (lastPlaces & 1 << place) {              // not the same twice: one of the other half
            u8 other = Net::getRandomBelow(PLACE_COUNT / 2);
            if (place < PLACE_COUNT / 2)
                place = other + PLACE_COUNT / 2;
            else
                place = other;
        }
        halfPlace = Net::getRandomBelow(2);
        return true;
    }
    if (updateStep == -1)
        return true;
    fx32 x = getPlaceX() + (halfPlace << 15);
    if (stateTimer != 0) {
        stateTimer--;
        return true;
    }

    Player* player = getClosestPlayer(NULL, NULL);
    Vec3 playerPosition = player->position;
    fx32 distance = player->isMega() ? FX32(64) : FX32(32);
    for (u8 i = 0; i < 6; i++) {
        if (x - distance > playerPosition.x || x + distance < playerPosition.x)
            break;
        u8 last = place;
        place = Net::getRandomBelow(6);
        if (last < 6)
            place += 6;
        if (lastPlaces & 1 << place)
            place++;
        x = getPlaceX();
        if (x >= spawnPosition.x + GROUND_WIDTH)
            x = spawnPosition.x + GROUND_WIDTH;
    }
    lastPlaces = 0;
    lastPlaces |= 1 << place;
    position.x = x;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];

    trick = TRICK_NONE;
    appearsAtOnce = false;
    bool appears = false;
    s32 stage = getStage();
    if (stage != 0) {
        u8 step = stage == 1 ? pattern[patternIndex] : lastPattern[patternIndex];
        patternIndex++;
        if (patternIndex >= PATTERN_LENGTH)
            patternIndex = 0;
        if (step == PATTERN_APPEAR) {
            appearsAtOnce = true;
            switchState(&appearFunction);
            linkColliders();
            riseTimer = 10;
            appears = true;
        } else if (step == PATTERN_FEINT) {
            trick = TRICK_FEINT;
        } else {
            trick = TRICK_SPIT_LOW;
        }
    }
    if (!appears)
        switchState(&appearPartlyFunction);
    startShaking();
    return true;
}

bool Mummipokey::introEndState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_WAIT, FrameCtrl::LOOPING);
        stateTimer = 128;
    } else if (updateStep != -1) {
        if (stateTimer == 96) {
            Game::getPlayer(hitPlayerID)->endCutscene();
            inIntro = false;
            Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
            Stage::clockStops &= ~Stage::CLOCK_BOSS;
        }
        if (stateTimer != 0) {
            stateTimer--;
        } else {
            patternIndex = Net::getRandomBelow(PATTERN_LENGTH);
            switchState(&spitFunction);
        }
        model.update();
    }
    return true;
}

bool Mummipokey::introState()
{
    if (updateStep == 0) {
        updateStep++;
        stateTimer = 64;
        playersLook = true;
    } else if (updateStep != -1) {
        countDown(stateTimer);
        if (stateTimer == 32) {
            playAnimation(ANIMATION_APPEAR, FrameCtrl::ONCE);
            SND::playSFX(SFX_COMING, &position);
        }
        if (stateTimer == 1) {
            velocity.y = RISE_SPEED;
            createSandBurst();
            SND::playSFX(SFX_APPEAR, &position);
            SND::playStageBGM(MUSIC_BOSS);
            Game::setPlayerInCutscene(true);
        }
        if (stateTimer == 0) {
            applyMovement();
            bool isUp = rise(topY);
            if (model.finished() && isUp) {
                ViewShaker::reset();
                shaking = false;
                switchState(&introEndFunction);
            }
            model.update();
        } else if (stateTimer <= 32) {
            updateAppearParticles();
        }
    }
    return true;
}

bool Mummipokey::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        if (Stage::events & (u64)1 << (events.first - 1)) {
            switchState(&introFunction);
            startShaking();
            Stage::stageLayout->stopCamera((s16)((spawnPosition.x - FX32(32)) >> 12), CAMERA_LEFT);
        }
    }
    return true;
}

// Between straight ahead and 0x5000 to the side where the player is.
bool Mummipokey::turnHead()
{
    if (direction != RIGHT) {
        headAngleX += lookSpeedsLeft[lookDirection];
        if (headAngleX < lookLimitsLeft[1] && headAngleX > lookLimitsLeft[0])
            return false;
        headAngleX = lookLimitsLeft[lookDirection];
        return true;
    }
    headAngleX += lookSpeedsRight[lookDirection];
    if (headAngleX < lookLimitsRight[0] && headAngleX > lookLimitsRight[1])
        return false;
    headAngleX = lookLimitsRight[lookDirection];
    return true;
}

void Mummipokey::sway()
{
    swayTimer++;
    if (swayTimer & SWAY_TIME)
        velocity.x = SWAY_SPEED;
    else
        velocity.x = -SWAY_SPEED;
    updateSandParticles();
}

void Mummipokey::updateAppearParticles()
{
    Vec3 place = getSandPosition();
    appearEmitterIDs[0] = Particle::Handler::runEmitterBoss(appearEmitterIDs[0], PARTICLE_COMING, place, NULL, NULL, NULL,
                                                            NULL);
    appearEmitterIDs[1] = Particle::Handler::runEmitterBoss(appearEmitterIDs[1], PARTICLE_COMING_2, place, NULL, NULL, NULL,
                                                            NULL);
}

void Mummipokey::createSandBurst()
{
    Vec3 place = getSandPosition();
    Particle::Handler::createParticleBoss(PARTICLE_BURST, place);
    Particle::Handler::createParticleBoss(PARTICLE_BURST_2, place);
    fx32 ground = spawnPosition.y - SAND_DEPTH;
    place.y = ground;
    Particle::Handler::createParticleBossSimpleCollisionY(PARTICLE_BURST_LANDS, place, &ground);
}

bool Mummipokey::aim()
{
    Player* player = getClosestPlayer(NULL, NULL);
    Vec3 place = player->position;
    Vec3 center = player->centerOffset;
    Vec3 distance = Vec3::sub(Vec3::add(place, center), mouthPosition);
    distance.z = 0;
    if (direction != getHorizontalDirectionToPlayer(position))
        return false;
    spitAngle = Math::atan2(distance.x, -distance.y) - 0x4000;
    return true;
}

void Mummipokey::linkColliders()
{
    if (collidersLinked)
        return;
    activeCollider.link();
    rootCollider.link();
    body1Collider.link();
    body2Collider.link();
    body3Collider.link();
    collidersLinked = true;
}

void Mummipokey::unlinkColliders()
{
    if (!collidersLinked)
        return;
    activeCollider.unlink();
    rootCollider.unlink();
    body1Collider.unlink();
    body2Collider.unlink();
    body3Collider.unlink();
    collidersLinked = false;
}

void Mummipokey::updateColliders()
{
    headHitbox.x = headPosition.x - position.x;
    headHitbox.y = headPosition.y - position.y - FX32(2);
    moveHitbox(activeCollider, headHitbox);
    rootHitbox.x = rootPosition.x - position.x;
    rootHitbox.y = rootPosition.y - position.y;
    moveHitbox(rootCollider, rootHitbox);
    body1Hitbox.x = body1Position.x - position.x;
    body1Hitbox.y = body1Position.y - position.y;
    moveHitbox(body1Collider, body1Hitbox);
    body2Hitbox.x = body2Position.x - position.x;
    body2Hitbox.y = body2Position.y - position.y;
    moveHitbox(body2Collider, body2Hitbox);
    body3Hitbox.x = body3Position.x - position.x;
    body3Hitbox.y = body3Position.y - position.y;
    moveHitbox(body3Collider, body3Hitbox);
}

s32 Mummipokey::getStage() const
{
    if (damage >= 2 * DAMAGE_STAGE)
        return 2;
    if (damage >= DAMAGE_STAGE)
        return 1;
    return 0;
}

inline void Mummipokey::scoreAtHead(u32 points)
{
    getScorePointsRegular(points, 0, MATH_ABS(headPosition.y - position.y) + FX32(24), linkedPlayerID);
}

inline void Mummipokey::createSquashParticles()
{
    Vec3 place = position;
    place.y += FX32(76);
    for (u32 i = 0; i < PARTICLE_SQUASHED_COUNT; i++)
        Particle::Handler::createParticleBoss(PARTICLE_SQUASHED + i, place);
}

inline void Mummipokey::bumpPlayer(u8 direction)
{
    Vec2 speed(playerBumpVelocities[direction], FX32(2));
    Game::getPlayer(Game::localPlayerID)->tryBump(speed);
    velocity.x = bumpVelocities[direction ^ 1];
}

void Mummipokey::onBlueShellHit()
{
    switchState(&bumpedFunction);
    bumpPlayer(getHorizontalDirectionToPlayer(position));
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    s32 stage = getStage();
    damage += DAMAGE_STOMP;
    if (reactToDamage(false))
        SND::playSFX(SFX_HIT, &position);
    else
        scoreAtHead(hitPoints[stage]);
}

void Mummipokey::onEntityHit()
{
}

void Mummipokey::onStarmanHit()
{
}

void Mummipokey::onSlidingHit()
{
}

void Mummipokey::onFireballHit()
{
    if (blinkTimer != 0)
        return;
    fogFlag = true;
    blinkInterval = 0;
    blinkTimer = 5;
    blinkPhase = 1;
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    damage += DAMAGE_FIREBALL;
    if (reactToDamage(true))
        SND::playSFX(SFX_HIT, &position);
}

void Mummipokey::onGroundPound()
{
    if (isInState(groundPoundedFunction))
        return;
    Player* player = Game::getPlayer(Game::localPlayerID);
    Vec3 playerPosition = player->position;
    if (player->isMega()) {
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        SND::playSFX(SFX_GROUND_POUND, &playerPosition);
        createSquashParticles();
        hitPlayerID = linkedPlayerID;
        Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
        scoreAtHead(POINTS_BEATEN);
        switchState(&squashedFunction);
        return;
    }

    Vec3 place = playerPosition;
    place.z += FX32(64);
    if (player->isMini() || player->currentPowerup == POWERUP_SMALL)
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
    else
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND_BIG, place);
    SND::playSFX(SFX_BOSS_GROUND_POUND, &position);

    if (stomps != 0)
        damage = DAMAGE_MAX;
    else
        damage += DAMAGE_GROUND_POUND;
    if (isBeaten()) {
        switchState(&defeatedFunction);
        scoreAtHead(POINTS_BEATEN);
        startBlinking(16);
        unlinkColliders();
    } else {
        hitPlayerID = linkedPlayerID;
        player = Game::getPlayer(hitPlayerID);
        poundVelocity = player->velocity.y;
        poundedPlayerY = playerPosition.y;
        player->tryEnterTransition(true);
        switchState(&groundPoundedFunction);
        startBlinking(16);
        unlinkColliders();
        scoreAtHead(POINTS_GROUND_POUND);
    }
    groundPounds++;
}

void Mummipokey::onMegaHit()
{
}

void Mummipokey::onMegaKicked()
{
}

void Mummipokey::onStomped()
{
    if (megaContact == MEGA_STOMPS) {
        megaContact = MEGA_NONE;
        hitPlayerID = linkedPlayerID;
        scoreAtHead(POINTS_BEATEN);
        switchState(&squashedFunction);
        Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        createSquashParticles();
        return;
    }
    if (megaContact == MEGA_BUMPS) {
        megaContact = MEGA_NONE;
        switchState(&bumpedFunction);
        u8 side = getHorizontalDirectionToPlayer(position);
        Vec3 place;
        place.x = headPosition.x + bumpParticleOffsets[side];
        place.y = headPosition.y - FX32(16);
        place.z = FX32(512);
        for (u32 i = 0; i < PARTICLE_MEGA_HIT_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_MEGA_HIT + i, place);
        bumpPlayer(side);
        return;
    }

    Player* player = Game::getPlayer(stompingPlayerID);
    Vec3 place = player->position;
    if (isInState(appearPartlyFunction) && riseTimer != 0) {
        player->leaveTransition();
        player->doJump(player->constants->jumpVelocity + FX32(0.34375), 0, true, true, 0);
        fx32 speed = player->velH >> 2;
        if (MATH_ABS(speed) < FX32(2))
            speed = place.x >= position.x ? FX32(2) : FX32(-2);
        player->velH = speed;
        player->velocity.x = speed;
        player->position = place;
        return;
    }
    s32 stage = getStage();
    if (groundPounds != 0)
        damage = DAMAGE_MAX;
    else
        damage += DAMAGE_STOMP;
    if (!reactToDamage(false))
        scoreAtHead(hitPoints[stage]);
    stomps++;
}

void Mummipokey::damagePlayer(ActiveCollider& self, Player& player)
{
    if (&self != &activeCollider) {
        if (player.isMega()) {
            setStompCollision(player);
            megaContact = MEGA_BUMPS;
        } else {
            hurtPlayer(player);
        }
        return;
    }

    stompSFX = SFX_STOMP;
    if (riseTimer != 0)
        stompSFX = -1;
    if (player.isMega()) {
        linkedPlayerID = player.linkedPlayerID;
        setStompCollision(player);
        if (updatePlayerStomp(self, JUMP_VELOCITY, true, true) != STOMP_NONE)
            megaContact = MEGA_STOMPS;
        else
            megaContact = MEGA_BUMPS;
        return;
    }
    bool miniGroundPound = false;
    if (player.isMini()) {
        if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
            miniGroundPound = true;
        stompSFX = -1;
    }
    PlayerStompType stomp = updatePlayerStomp(self, JUMP_VELOCITY, true, true);
    if (stomp == STOMP_NONE) {
        hurtPlayer(player);
    } else if (stomp == STOMP_MINI) {
        SND::playSFX(SFX_MINI_BOUNCE, &position);
    } else {
        if (miniGroundPound) {
            Vec3 place = player.position;
            place.z += FX32(64);
            Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
            SND::playSFX(SFX_STOMP, &position);
        }
        setStompCollision(player);
        stompingPlayerID = player.linkedPlayerID;
    }
}

void Mummipokey::hurtPlayer(Player& player)
{
    if (player.getShellState() == SHELL_IDLE) {
        if (bumpCooldown != 0)
            return;
        u8 side = getHorizontalDirectionToPlayer(position);
        Vec2 speed(playerBumpVelocities[side], FX32(2));
        player.tryBump(speed);
        bumpCooldown = 10;
        Vec3 place = player.position;
        place.x += shellParticleOffsets[side];
        place.y += FX32(8);
        place.z = FX32(512);
        Particle::Handler::createParticle(PARTICLE_BUMP, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_2, place);
    } else {
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    }
}

void Mummipokey::entityCollision(ActiveCollider& self, StageActor& actor)
{
}

bool Mummipokey::reactToDamage(bool fireball)
{
    if (isBeaten()) {
        switchState(&defeatedFunction);
        scoreAtHead(POINTS_BEATEN);
        startBlinking(16);
        unlinkColliders();
        return true;
    }
    if (!fireball) {
        switchState(&stompedFunction);
        startBlinking(32);
        unlinkColliders();
    }
    return false;
}

void Mummipokey::updateBlinking()
{
    if (blinkInterval != 0 || blinkTimer <= 1)
        return;
    blinkPhase = (blinkPhase + 1) & 1;
    fogFlag = blinkPhase == 0;
    blinkInterval = 8;
}

bool Mummipokey::updateState()
{
    if (updateFunction == NULL)
        switchState(&waitFunction);
    return (this->**updateFunction)();
}

bool Mummipokey::switchState(const StateFunction* function)
{
    if (updateFunction != function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Mummipokey::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_VISIBILITY, false);
    FS::Cache::loadFile(FILE_GROUND, false);
    FS::Cache::loadFile(FILE_STONE, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    BossKey::loadResources();
    return true;
}

Object* Mummipokey::construct()
{
    return new Mummipokey;
}
