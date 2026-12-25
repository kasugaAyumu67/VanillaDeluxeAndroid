// ov010
#include "Player/Player.hpp"
#include "Actors/Door.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/PlayerResources.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

#define SETTING_SPAWN_TYPE_SHIFT 24         // PlayerSpawnType
#define SETTING_HIGHER_JUMP_SHIFT 16

#define HEAP_SIZE 0x700
#define HEAP_SIZE_DOOR 0x100                // so much more in an area with one
#define HEAP_SIZE_BOSS_DOOR 0x120

const u32 Player::characterAnimFileIDs[2] = { PlayerResources::FILE_PL_MARIO, PlayerResources::FILE_PL_LUIGI };

const AcConfig Player::acConfig = {
    { 0, FX32(8), FX32(3), FX32(8) }, GROUP_PLAYER, ATTACK_NONE,
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_PLAYER_SPECIAL) | AC_BIT(GROUP_2) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_CHASER)
        | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL) | AC_BIT(GROUP_BULLET) | AC_BIT(GROUP_DEBRIS),
    AC_ALL_ATTACKS, 0, activeCallback
};

const AcConfig Player::specialAcConfig = {
    { 0, FX32(8), FX32(6), FX32(6) }, GROUP_PLAYER_SPECIAL, ATTACK_3,
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_CHASER) | AC_BIT(GROUP_BULLET), 0, 0, NULL
};

inline bool hasDoor()
{
    return FS::Cache::getFile(FILE_DOOR) != NULL || FS::Cache::getFile(FILE_GHOST_HOUSE_DOOR) != NULL;
}

inline bool hasBossDoor()
{
    return FS::Cache::getFile(FILE_BOSS_DOOR) != NULL || FS::Cache::getFile(FILE_BOSS_CASTLE_DOOR) != NULL;
}

s32 Player::onCreate()
{
    u8 spawnType = settings >> SETTING_SPAWN_TYPE_SHIFT;
    if (Game::isVS())
        spawnType = SPAWN_VS_LUIGI_PIPE;
    currentPowerup = Game::getPlayerPowerup(linkedPlayerID);
    runtimePowerup = currentPowerup;
    previousPowerup = runtimePowerup;
    fx32 center = Stage::getCameraCenterX(linkedPlayerID);
    direction = position.x > center ? LEFT : RIGHT;

    u32 heapSize = HEAP_SIZE;
    if (hasDoor())
        heapSize += HEAP_SIZE_DOOR;
    if (hasBossDoor())
        heapSize += HEAP_SIZE_BOSS_DOOR;
    if (!prepareResourcesSafe(heapSize, Memory::gameHeapPtr))
        return 0;

    model.setBodyModelOwner(this);
    headAnimID = -1;
    setHeadAnimation(0);
    viewID = Entrance::spawnEntrance[linkedPlayerID]->viewID;
    diffuse.set(GFX::diffuseColor);
    ambient.set(GFX::ambientColor);
    resetUnusedAngles();
    MTX_Identity43_(&handsMatrix);
    MtxFx43* nodes = &model.nodeTransforms.rightWrist;
    for (s32 i = 0; i < 5; i++) {               // the wrists, ankles and the face
        nodes[i].m[3][0] = position.x;
        nodes[i].m[3][1] = position.y;
        nodes[i].m[3][2] = position.z;
    }
    setLinkedActor(NULL);
    visibleFlag = true;
    unk7B6 = 0;
    velocityLimit.x = FX32(8);
    velocityLimit.y = FX32(8);
    velocityLimit.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = 0;
    targetVelocity.z = 0;
    unkC8 = 0x80;
    setJumpTables(settings >> SETTING_HIGHER_JUMP_SHIFT & 0xF);
    reset();

    switch (currentPowerup) {
    case POWERUP_MEGA:
        Game::playerMiniShockedTimer[linkedPlayerID] = 0;
        break;

    case POWERUP_MINI:
        Game::setMegaTimer(linkedPlayerID, 0);
        break;

    default:
        Game::setMegaTimer(linkedPlayerID, 0);
        Game::playerMiniShockedTimer[linkedPlayerID] = 0;
        break;
    }
    unk7BD = 4;
    unk7BE = 0;
    unk7A6 = 0;
    cameraMode = CAMERA_FOLLOWS;

    switch (spawnType) {
    case SPAWN_PIPE_UP:
        spawnPipeUp();
        break;

    case SPAWN_PIPE_DOWN:
        spawnPipeDown();
        break;

    case SPAWN_PIPE_LEFT:
        spawnPipeLeft();
        break;

    case SPAWN_PIPE_RIGHT:
        spawnPipeRight();
        break;

    case SPAWN_DOOR:
        spawnDoor();
        break;

    case SPAWN_VS_LUIGI_PIPE:
        spawnVSPipe();
        break;

    case SPAWN_JUMPING:
        spawnJumping();
        break;

    case SPAWN_SILENT_INVISIBLE_DOOR:
        spawnDoor14();
        break;

    case SPAWN_INVISIBLE_DOOR:
        spawnDoor15();
        break;

    case SPAWN_VINE:
        spawnVine();
        break;

    case SPAWN_MINI_PIPE_UP:
        spawnMiniPipeUp();
        break;

    case SPAWN_MINI_PIPE_DOWN:
        spawnMiniPipeDown();
        break;

    case SPAWN_MINI_PIPE_LEFT:
        spawnMiniPipeLeft();
        break;

    case SPAWN_MINI_PIPE_RIGHT:
        spawnMiniPipeRight();
        break;

    default:
        switch (spawnType) {
        case SPAWN_FALLING:
            switchMainState(&Player::jumpState, NULL);
            break;

        case SPAWN_GROUND_POUNDING: {
            u32 unused = 0;
            switchMainState(&Player::groundPoundState, &unused);
            break;
        }

        case SPAWN_SLIDING:
            if (currentPowerup == POWERUP_SHELL) {
                slideTimer = 16;
                velocity.y = FX32(-4);
                switchMainState(&Player::shellState, NULL);
            } else {
                switchMainState(&Player::slideState, NULL);
            }
            break;

        case SPAWN_SWIMMING: {
            u32 noStroke = true;
            switchMainState(&Player::swimState, &noStroke);
            break;
        }

        default:
            switchMainState(&Player::idleState, NULL);
            break;
        }
        switchTransitionState(&Player::defaultTransitState, NULL);
        velocity.y = -1;                        // so that it finds the ground
        tryUpdateCollision(false);
        break;
    }

    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    specialCollider.init(this, specialAcConfig, LAYER_FRONT);
    pendulum.init(this, 0);
    defeatedFlag = false;
    progressBarObject.init(this);
    if (Game::playerStarmanTimer[linkedPlayerID] > 60) {
        enableInvincibility(BGM_MUTEKI);
        enableStarmanState();
    }
    resetVisibility();
    return 1;
}

// Also when it comes back after it lost a life in Mario vs. Luigi.
void Player::reset()
{
    Game::setPlayerDead(linkedPlayerID, false);
    movementState = NULL;
    metaState = NULL;
    jumpKeysTimer = 0;
    sidesPushed = 0;
    groundPoundTimer = 0;
    groundPoundFlag = false;
    riddenCloudGUID = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    velH = 0;
    targetVelH = 0;
    externalForceH = 0;
    groundAngle = 0;
    renderShell = currentPowerup == POWERUP_SHELL;
    fenceRotation = 0x8000;
    pushTimer = 0;
    perspectiveScale = FX32(1);
    consecutiveJumps = 3;
    consecutiveJumpTimer = 0;
    jumpDuration = 0;
    unkBAA = 2;
    unkBAB = 0;
    powerupSwitchStep = 0;
    rotationAngle = 0;
    rotation.y = getDirectionalRotation(direction);
    targetVelV = FX32(-4);
    unkB72 = 0;
    unkAF4 = 0;
    accelV = jumpCurveAccel->jumpGravity;

    fetchPowerupParams();
    modelScale = constants->scale;
    modelWidth = constants->width;
    modelHeight = constants->height;
    stompScale = FX32(1);
    stompTimer = 0;
    stompState = 0;
    powerupScaleOffset = 0;
    forceShrinkMegaSound = false;
    fx32 size = FX_Mul(modelScale, FX32(0.9));
    scale.x = size;
    scale.y = size;
    scale.z = size;
    lookAtActive = false;
    lookAtRotation = 0;

    collisionMgr.reset();
    hitboxPosition.x = FX_Mul(acConfig.rect.x, modelScale);
    hitboxPosition.y = FX_Mul(acConfig.rect.y, modelScale);
    setupCollisionMgr(SHAPE_FAST);
    collisionMgr.lastPosition.x = collisionMgr.linkedPosition->x;
    collisionMgr.lastPosition.y = collisionMgr.linkedPosition->y;
    CollisionMgr::setPlayerUpdate();
    hitsTiles = true;
    collisionFlag = 0;
    lastCollisionFlag = 0;

    skidTurn = false;
    unhurtableTimer = 0;
    damageCooldown = 0;
    noItemTimer = 0;
    scoreComboStandard = 0;
    scoreJumpVariation = 0;
    scoreComboStarman = 0;
    scoreComboSliding = 0;
    scoreComboSliding = 0;                      // BUG: again; scoreComboBlueShell and scoreComboFenceSlam stay as they are
    groundPoundRotateTimer = 0;
    unkBB9 = 0;
    wallSlideLeftTimer = 0;
    wallSlideRightTimer = 0;
    carryKeyTimer = 0;
    unkB86 = 0;
    wallSlideLockTimer = 0;
    megaParticlesTimer = 0;
    unkB88 = 0;
    fireballImmunityTimer = 0;
    slideTimer = 0;
    ignoreDeformingTimer = 0;
    waterStandTimer = 0;
    leftHeldTimer = 0;
    rightHeldTimer = 0;
    pipeLockTimer = 0;
    waterBrakeTimer = 0;
    actionFlag = 0;
    subActionFlag = 0;
    physicsFlag = PHYSICS_ENTRANCE_OUT;
    tryUpdateLayerPosition();
    bottomTileType = 0;
    lastBottomTileType = 0;

    unusedEmitter1 = 0;
    lavaFireEmitter = 0;
    unusedEmitter2 = 0;
    unusedEmitter3 = 0;
    smallElectricCircularSparksEmitter = 0;
    smallElectricStraightSparksEmitter = 0;
    smallElectricFlashingStarsEmitter = 0;
    smallElectricLightFlashEmitter = 0;
    electricCircularSparksEmitter = 0;
    electricStraightSparksEmitter = 0;
    electricFlashingStarsEmitter = 0;
    electricLightFlashEmitter = 0;
    unusedEmitter4 = 0;
    starmanLightStarsEmitter = 0;
    starmanDenseStarsEmitter = 0;
    rightWallSlideSmokeEmitter = 0;
    leftWallSlideSmokeEmitter = 0;
    miniWindForceEmitter = 0;
    miniWindTwirlEmitter = 0;
    windForceEmitter = 0;
    windTwirlEmitter = 0;
    cannonSmokeEmitter = 0;
    rightSnowDustEmitter = 0;
    leftSnowDustEmitter = 0;
    rightSandDustEmitter = 0;
    leftSandDustEmitter = 0;
    miniWaterWalkDotsLeftEmitter = 0;
    miniWaterWalkSplashLeftEmitter = 0;
    miniWaterWalkDotsRightEmitter = 0;
    miniWaterWalkSplashRightEmitter = 0;
    leftSlipWalkDustEmitter = 0;
    leftSlipWalkStarsEmitter = 0;
    rightSlipWalkDustEmitter = 0;
    rightSlipWalkStarsEmitter = 0;
    rightSlipSkidDustEmitter = 0;
    rightSlipSkidStarsEmitter = 0;
    leftSlipSkidForceEmitter = 0;
    leftSlipSkidDustEmitter = 0;
    leftSlipSkidStarsEmitter = 0;
    rightSlipSkidForceEmitter = 0;
    slipSlideDustEmitter = 0;
    slipSlideStarsEmitter = 0;
    rightSmokeLeftEmitter = 0;
    rightSmokeRightEmitter = 0;
    leftSmokeLeftEmitter = 0;
    leftSmokeRightEmitter = 0;
    megaBubblesEmitter = 0;
    megaWindForceEmitter = 0;
    worldCannonSmokeEmitter = 0;
    leftWaterSurfaceSwimMegaSplashEmitter = 0;
    rightWaterSurfaceSwimMegaSplashEmitter = 0;
    leftWaterSurfaceSwimSplashEmitter = 0;
    rightWaterSurfaceSwimSplashEmitter = 0;
    leftMegaSlideSmokeEmitter = 0;
    rightMegaSlideSmokeEmitter = 0;
    megaRightHandLedgeDustEmitter = 0;
    megaLeftHandLedgeDustEmitter = 0;
    megaRightFootLedgeDustEmitter = 0;
    megaLeftFootLedgeDustEmitter = 0;
    ledgeDustEmitter = 0;
    for (s32 i = 0; i < 3; i++) {
        oneUpStarsEmitters[i] = 0;
        oneUpStarsSmallEmitters[i] = 0;
    }
}

void Player::updateLayerPosition()
{
    if (isInFrontOfFence())
        position.z = FX32(256);
    else if (isBehindFence())
        position.z = FX32(-128);
}

void Player::tryUpdateLayerPosition()
{
    if (!(subActionFlag & SUB_ACTION_KEEP_LAYER))
        updateLayerPosition();
}

bool Player::onPrepareResources()
{
    if (!model.create(characterID, characterAnimFileIDs[characterID]))
        return false;
    if (Game::isVS())
        return true;
    if (hasDoor()) {
        door = new Door;
        if (door == NULL || !door->init(false))
            return false;
        door->position = position;
    }
    if (hasBossDoor()) {
        bossDoor = new Door;
        if (bossDoor == NULL || !bossDoor->init(true))
            return false;
        bossDoor->position = position;
    }
    return true;
}
