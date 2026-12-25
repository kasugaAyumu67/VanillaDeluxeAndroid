// ov028
#include "Actors/BowserJr.hpp"
#include "Actors/SpikedBoxLift.hpp"
#include "Actors/TiltMetalDish.hpp"
#include "Actors/KoopaTroopa.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageZoom.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_MODEL = 0x573,
    FILE_BIB_ANIMATION = 0x574,
    FILE_ANIMATION = 0x57C
};

enum { SPRITES = 0x11 };                    // what OAM::loadFilesToVRAM() gets: the shell

enum {
    SFX_FIREBALL_FAILS = 0x125,
    SFX_MINI_BOUNCE = 0x149
};

enum {
    PARTICLE_BUMP_1 = 0x55,
    PARTICLE_BUMP_2,
    PARTICLE_BUMP_3,
    PARTICLE_HIT_1 = 0xB6,
    PARTICLE_HIT_2,
    PARTICLE_HIT_3,
    PARTICLE_HIT_4
};

enum {
    MAX_SHELLS = 11,                        // all Koopa Troopas count
    HIDE_DISTANCE = 32,                     // in pixels
    HIDE_TIME = 64,
    BLINK_TIME = 64,
    BLINK_PAUSE = 8,
    FIREBALL_BLINK_TIME = 5,
    LOSE_BLINK_TIME = 16,
    BUMP_COOLDOWN = 10
};

#define HEAD_ANGLE -0x3000                  // looks straight ahead
#define HEAD_ANGLE_STEP 0xC0
#define ARENA_LEFT FX32(488)                // in Bowser's castle
#define ARENA_RIGHT FX32(824)
#define STOMP_JUMP_VELOCITY FX32(0.34375)
#define HALF_IN_SHELL FX32(5)               // the frame up to which he can be stomped
#define PARTICLE_Z FX32(512)

const u16 BowserJr::runnerActions3[1] = { ACTION_RUN };
const u16 BowserJr::runnerActions1[1] = { ACTION_RUN };
const u16 BowserJr::runnerJumpsActions2[1] = { ACTION_RUN };
const u16 BowserJr::runnerJumpsActions1[1] = { ACTION_RUN };
const u16 BowserJr::runnerActions2[1] = { ACTION_RUN };
const u16 BowserJr::throwerActions1[2] = { ACTION_RUN, ACTION_THROW };
const u16 BowserJr::throwerActions2[2] = { ACTION_RUN, ACTION_THROW };
const u16 BowserJr::throwerJumpsActions2[2] = { ACTION_RUN, ACTION_THROW };
const s16 BowserJr::shakeSteps[2] = { 0x400, -0x400 };
const u16 BowserJr::throwerJumpsActions1[2] = { ACTION_RUN, ACTION_THROW };
const u16 BowserJr::runnerJumpsActions3[2] = { ACTION_JUMP, ACTION_RUN };
const s16 BowserJr::fastTurnSteps[2] = { 0x800, -0x800 };
const u16 BowserJr::guardTimes[PHASE_COUNT] = { 128, 128, 0 };
const u16 BowserJr::throwerJumpsActions3[3] = { ACTION_JUMP, ACTION_RUN, ACTION_THROW };
const u16 BowserJr::throwerActionCounts[PHASE_COUNT] = { 2, 2, 3 };
const u16 BowserJr::runnerActionCounts[PHASE_COUNT] = { 1, 1, 1 };
const u16 BowserJr::throwerJumpsActionCounts[PHASE_COUNT] = { 2, 2, 3 };
const u16 BowserJr::throwerActions3[3] = { ACTION_RUN, ACTION_RUN, ACTION_THROW };
const u16 BowserJr::runnerJumpsActionCounts[PHASE_COUNT] = { 1, 1, 2 };
const fx32 BowserJr::walkVelocities[2] = { FX32(1), FX32(-1) };
const fx32 BowserJr::runnerSlowVelocities[2] = { FX32(1), FX32(-1) };
const fx32 BowserJr::runnerFastestVelocities[2] = { FX32(2.5), FX32(-2.5) };
const fx32 BowserJr::throwerVelocities2[2] = { FX32(2), FX32(-2) };
const fx32 BowserJr::throwerJumpVelocitiesX[2] = { FX32(1.5), FX32(-1.5) };
const fx32 BowserJr::runnerJumpVelocitiesX[2] = { FX32(1.5), FX32(-1.5) };
const fx32 BowserJr::throwerVelocities3[2] = { FX32(2.5), FX32(-2.5) };
const fx32 BowserJr::throwerVelocities1[2] = { FX32(2), FX32(-2) };
const fx32 BowserJr::runnerFastVelocities[2] = { FX32(2), FX32(-2) };
const u16 BowserJr::unk58CByType[TYPE_COUNT] = { 1, 0, 0, 1 };
const fx32 BowserJr::bumpVelocities[2] = { FX32(2), FX32(-2) };
const fx32 BowserJr::megaBumpOffsetsX[2] = { FX32(14), FX32(-14) };
const fx32 BowserJr::bumpOffsetsX[2] = { FX32(8), FX32(-8) };
const fx32 BowserJr::jumpDistances[2] = { FX32(88.5), FX32(-88.5) };
const u16 BowserJr::guardsAgainstJumps[TYPE_COUNT] = { true, false, false, true };
const fx32 BowserJr::throwerAccels[PHASE_COUNT] = { FX32(0.09375), FX32(0.09375), FX32(0.125) };
const fx32 BowserJr::runnerAccels[PHASE_COUNT] = { FX32(0.125), FX32(0.125), FX32(0.125) };
const fx32 BowserJr::throwerSkidAccels[PHASE_COUNT] = { FX32(0.015625), FX32(0.0234375), FX32(0.03125) };
const fx32 BowserJr::runnerSkidAccels[PHASE_COUNT] = { FX32(0.015625), FX32(0.0234375), FX32(0.03125) };
const fx32 BowserJr::guardSpeeds[PHASE_COUNT] = { FX32(0.5), FX32(0.5), FX32(1) };
const CollisionMgr::PointSensor BowserJr::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor BowserJr::sideSensor(CollisionMgr::SENSOR_POINT, FX32(4), FX32(6));
const fx32 BowserJr::guardAccels[PHASE_COUNT] = { FX32(0.0234375), FX32(0.0234375), FX32(0.046875) };
const s32 BowserJr::stompPoints[PHASE_COUNT] = { 4, 5, 6 };
const fx32 BowserJr::hopSpeeds[PHASE_COUNT] = { FX32(1), FX32(1), FX32(2) };
const fx32 BowserJr::throwSpeeds[PHASE_COUNT] = { FX32(0.5), FX32(1), FX32(1.5) };
const fx32 BowserJr::normalBibs[TYPE_COUNT] = { BIB_OVER_MOUTH, BIB_DOWN, BIB_DOWN, BIB_OVER_MOUTH };
const fx32 BowserJr::jumpVelocitiesY[TYPE_COUNT] = { FX32(5), FX32(5.5), FX32(5.5), FX32(5) };
const fx32 BowserJr::unguardSpeeds[TYPE_COUNT] = { FX32(-0.5), FX32(-1), FX32(-1), FX32(-0.5) };
const AcConfig BowserJr::acConfig = {
    { 0, FX32(16), FX32(16), FX32(14) }, GROUP_ENTITY, ATTACK_ENTITY,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const BowserJr::StateFunction BowserJr::endFunction = &BowserJr::endState;
const BowserJr::StateFunction BowserJr::introFunction = &BowserJr::introState;
const BowserJr::StateFunction BowserJr::bridgeGoneFunction = &BowserJr::bridgeGoneState;
const BowserJr::StateFunction BowserJr::fleeFunction = &BowserJr::fleeState;
const BowserJr::StateFunction BowserJr::fleeCrouchFunction = &BowserJr::fleeCrouchState;
const BowserJr::StateFunction BowserJr::fleeTurnFunction = &BowserJr::fleeTurnState;
const BowserJr::StateFunction BowserJr::skidFunction = &BowserJr::skidState;
const BowserJr::StateFunction BowserJr::holdShellFunction = &BowserJr::holdShellState;
const BowserJr::StateFunction BowserJr::guardFunction = &BowserJr::guardState;
const BowserJr::StateFunction BowserJr::landFunction = &BowserJr::landState;
const BowserJr::StateFunction BowserJr::crouchFunction = &BowserJr::crouchState;
const BowserJr::StateFunction BowserJr::runFunction = &BowserJr::runState;
const BowserJr::StateFunction BowserJr::walkFunction = &BowserJr::walkState;
const BowserJr::StateFunction BowserJr::hopFunction = &BowserJr::hopState;
const BowserJr::StateFunction BowserJr::knockedOverFunction = &BowserJr::knockedOverState;
const BowserJr::StateFunction BowserJr::downFunction = &BowserJr::downState;
const BowserJr::StateFunction BowserJr::standFunction = &BowserJr::standState;
const BowserJr::StateFunction BowserJr::fumeFunction = &BowserJr::fumeState;
const BowserJr::StateFunction BowserJr::loseFunction = &BowserJr::loseState;
const BowserJr::StateFunction BowserJr::damagedFunction = &BowserJr::damagedState;
const BowserJr::StateFunction BowserJr::loseGetUpFunction = &BowserJr::loseGetUpState;
const BowserJr::StateFunction BowserJr::unguardFunction = &BowserJr::unguardState;
const BowserJr::StateFunction BowserJr::loseLieFunction = &BowserJr::loseLieState;
const BowserJr::StateFunction BowserJr::throwFunction = &BowserJr::throwState;
const BowserJr::StateFunction BowserJr::takeShellFunction = &BowserJr::takeShellState;
const BowserJr::StateFunction BowserJr::jumpFunction = &BowserJr::jumpState;

const ActorProfile BowserJr::profile = { construct, BOWSER_JR, 0x83, loadResources };

inline bool BowserJr::isDown() const
{
    return isInState(knockedOverFunction) || isInState(downFunction);
}

Actor* BowserJr::spawn(const Vec3& position)
{
    return spawnActor(BOWSER_JR, 1 << SETTING_WITH_BOWSER_SHIFT, &position, NULL, NULL, NULL);
}

s32 BowserJr::onDestroy()
{
    return 1;
}

void BowserJr::onCleanupResources()
{
}

void BowserJr::postRender3D()
{
    Vec3 hand;
    if (direction != 0)
        model.getNodePosition(NODE_LEFT_HAND, hand);
    else
        model.getNodePosition(NODE_RIGHT_HAND, hand);
    model.getNodePosition(NODE_HEAD, headPosition);
    u16 drawsShell = holdsShell;
    if (!drawsShell && thrownShell == SHELL_JUST_THROWN) {
        thrownShell--;
        drawsShell = true;
    }
    if (drawsShell) {
        s16 pivot[2] = { 0, -22 };
        Vec2 size(FX32(1), FX32(1));
        shellAnimation.drawSprite(handPosition.x, handPosition.y, (OAM::Flags)direction, 0, 3, &size, rotation.x, pivot,
                                  (OAM::Settings)0);
    }
    handPosition = hand;
}

bool BowserJr::updateMain()
{
    countDown(unk57E);
    countDown(bumpCooldown);
    countDown(blinkPause);
    if (blinkTimer != 0) {
        blinkTimer--;
        if (blinkTimer == 1)
            fogFlag = false;
        updateBlink();
    }
    if (thrownShellTimer != 0) {
        thrownShellTimer--;
        if (thrownShellTimer == 1) {
            thrownShellTimer = 0;
            KoopaTroopa* shell = (KoopaTroopa*)ProcessManager::getObjectByID(shellGUID);
            if (shell != NULL)
                shell->enableACEntityDetection();
        }
    }
    if (withBowser && events.first != 0) {
        if (Stage::events & (1ULL << (events.first - 1))) {
            noZoom = true;
            switchState(bridgeGoneFunction);
        }
    }
    updateState();
    if (withBowser)
        keepInArena();
    else
        keepOnLift();
    if (isInState(standFunction) || isInState(hopFunction) || isInState(walkFunction) || isInState(runFunction)
        || isInState(skidFunction) || isInState(crouchFunction) || isInState(jumpFunction) || isInState(landFunction)
        || isInState(takeShellFunction) || isInState(holdShellFunction) || isInState(throwFunction)) {
        turnsHead = true;
        turnHeadToPlayer();
    } else {
        turnsHead = false;
        headAngle = HEAD_ANGLE;
    }
    if (!isInState(introFunction) && !noZoom) {
        Stage::addZoomPoint(position.x);
        unk568 &= ~4;
    }
    return true;
}

s32 BowserJr::onCreate()
{
    if (!prepareResourcesSafe(0xC0, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    u32 bits = settings;
    noZoom = bits >> SETTING_NO_ZOOM_SHIFT & 0xF;
    type = bits >> SETTING_TYPE_SHIFT & 0xF;
    waitsForEvent = bits >> SETTING_WAITS_SHIFT & 0xF;
    withBowser = bits >> SETTING_WITH_BOWSER_SHIFT & 0xF;
    speedLevel = bits >> SETTING_SPEED_SHIFT & 0xF;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    unk58C = unk58CByType[type];
    normalBib = normalBibs[type];
    setBib(normalBib);
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    setStandingBox(scale.x);
    activeCollider.link();
    applyHitbox();
    activeSize.x = 32;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 64;
    renderSize.y = 64;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(18);
    renderOffset.x = 0;
    renderOffset.y = FX32(-1);
    centerOffset.x = 0;
    centerOffset.y = FX32(16);
    centerOffset.z = 0;
    accelV = FX32(-0.1875);
    targetVelocity.x = FX32(2);
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    forceRender = true;
    unk57E = 0;
    thrownShellTimer = 0;
    decisions = 0;
    damage = 0;
    unk568 = 0;
    actionIndex = 0;
    onDish = false;
    noTurnTimer = 0;
    groundPounds = 0;
    stomps = 0;
    shellFrame = 0;
    megaHit = MEGA_NONE;
    hopsFirst = false;
    turnsHead = false;
    headAngle = HEAD_ANGLE;
    dizzyEmitterID = 0;
    guardEmitterIDs[0] = 0;
    guardEmitterIDs[1] = 0;
    beaten = false;
    liftGUID = 0;
    dishGUID = 0;
    if (!withBowser) {
        activeCollider.config.detectGroups &= ~AC_BIT(GROUP_FIREBALL);
        activeCollider.config.detectAttacks &= ~AC_BIT(ATTACK_FIREBALL);
        switchState(introFunction);
    } else {
        properties = NO_MEGA;
        spawnSettings = 0;
        position.z = FX32(192);
        events.first = 0;
        events.second = 0;
        switchState(standFunction);
    }
    waitTimer = 0;
    forceUpdate = true;
    collisionType = COLLISION_UNK1;
    return 1;
}

bool BowserJr::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return bibAnimation.create(&model.renderObj, FS::Cache::getFile(FILE_BIB_ANIMATION), 0, NULL);
}

void BowserJr::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

void BowserJr::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] != NODE_HEAD)              // the command's node
        return;
    BowserJr* junior = (BowserJr*)rs->pRenderObj->ptrUser;
    if (junior == NULL || !junior->turnsHead)
        return;
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationY(Game::modelMatrix, junior->headAngle);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void BowserJr::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool BowserJr::updateDefeated()
{
    rotation.x += 0x300;
    updateVerticalVelocity();
    applyVelocity();
    model.update();
    if (skipRender()) {
        visible = false;
        updateStateID = UPDATE_MAIN;
        switchState(endFunction);
    }
    return true;
}

bool BowserJr::chooseAction()
{
    s32 distanceX;
    s32 distanceY;
    Player* player = getClosestPlayer(&distanceX, &distanceY);
    decisions++;
    if (guardsAgainstJumps[type]) {
        if (distanceX < 0)
            distanceX = -distanceX;
        if (distanceX <= HIDE_DISTANCE && !(player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)) {
            s8 view = Game::localPlayerID;
            bool underWater = false;
            if (Stage::liquidType[view] == LIQUID_WATER && Stage::liquidPosition[view] > player->position.y)
                underWater = true;
            if (!underWater) {
                switchState(guardFunction);
                if (phase != PHASE_COUNT - 1)
                    guardTimer = HIDE_TIME;
                return true;
            }
        }
    }
    if (isInState(standFunction) && waitTimer == 0 && !turning) {
        s32 action = getNextAction();
        if (action == ACTION_THROW && getActorCount(KoopaTroopa::KOOPA_TROOPA) >= MAX_SHELLS)
            action = ACTION_RUN;
        if (action <= ACTION_RUN) {
            lastAction = action;
            if (isRunner()) {
                if (hopsFirst)
                    switchState(hopFunction);
                else
                    switchState(runFunction);
            } else {
                switchState(hopFunction);
            }
            return true;
        }
        if (action == ACTION_THROW) {
            lastAction = action;
            switchState(takeShellFunction);
            return true;
        }
        if (action == ACTION_JUMP && !isAtWallOrEdge(&bottomSensor)) {
            lastAction = action;
            switchState(crouchFunction);
            return true;
        }
    }
    return false;
}

inline s32 BowserJr::takeAction(s32 currentPhase, const u16* actions1, const u16* actions2, const u16* actions3,
                                const u16* counts)
{
    s32 action;
    if (currentPhase == 0)
        action = actions1[actionIndex];
    else if (currentPhase == 1)
        action = actions2[actionIndex];
    else
        action = actions3[actionIndex];
    actionIndex++;
    if (actionIndex >= counts[currentPhase])
        actionIndex = 0;
    return action;
}

s32 BowserJr::getNextAction()
{
    u32 currentPhase = getPhase();
    s32 action;
    if (type == TYPE_THROWER)
        action = takeAction(currentPhase, throwerActions1, throwerActions2, throwerActions3, throwerActionCounts);
    else if (type == TYPE_THROWER_JUMPS)
        action = takeAction(currentPhase, throwerJumpsActions1, throwerJumpsActions2, throwerJumpsActions3,
                            throwerJumpsActionCounts);
    else if (type == TYPE_RUNNER)
        action = takeAction(currentPhase, runnerActions1, runnerActions2, runnerActions3, runnerActionCounts);
    else
        action = takeAction(currentPhase, runnerJumpsActions1, runnerJumpsActions2, runnerJumpsActions3,
                            runnerJumpsActionCounts);
    if (currentPhase >= PHASE_COUNT - 1)
        currentPhase = PHASE_COUNT - 1;
    phase = currentPhase;
    return action;
}

void BowserJr::turnHeadToPlayer()
{
    Player* player = getClosestPlayer(NULL, NULL);
    Vec3 place = player->position;
    VecFx32 offset = player->centerOffset;
    Vec3 distance = Vec3::sub(position, Vec3::add(place, offset));
    distance.z = 0;
    distance.y = position.y - place.y;
    if (direction == getHorizontalDirectionToPlayer(position)) {
        fx32 width = distance.x;
        if (width < 0)
            width = -width;
        s16 angle = Math::atan2(width, -distance.y);
        if (angle <= 0x2000)
            angle = 0x2000;
        else if (angle >= 0x5000)
            angle = 0x5000;
        headAngle = -(s16)(angle - 0x1000);
    } else {
        Math::stepFx<s16>(headAngle, HEAD_ANGLE, HEAD_ANGLE_STEP);
    }
}

void BowserJr::updateFootsteps()
{
    fx32 frame = getNextFrame();
    if ((frame == FX32(3) || frame == FX32(13)) && lastStepFrame != frame) {
        SND::playSFX(SFX_JR_FOOTSTEP, &position);
        lastStepFrame = frame;
    }
}

bool BowserJr::isAtWallOrEdge(const CollisionMgr::PointSensor* sensor) const
{
    fx32 x = position.x + sensor->x + jumpDistances[direction];
    if (CollisionMgr::getTileType(x, position.y + sensor->y - FX32(4)) == 0)
        return true;
    return CollisionMgr::getTileType(x, position.y + sensor->y + FX32(8)) != 0;
}

bool BowserJr::slowDownAnimation(fx32 step)
{
    animationSpeed -= step;
    if (animationSpeed <= 0)
        animationSpeed = 0;
    model.setSpeed(animationSpeed);
    return true;
}

bool BowserJr::speedUpAnimation(fx32 step, fx32 limit)
{
    animationSpeed += step;
    if (animationSpeed >= limit)
        animationSpeed = limit;
    model.setSpeed(animationSpeed);
    return true;
}

void BowserJr::keepInArena()
{
    if (position.x <= ARENA_LEFT)
        position.x = ARENA_LEFT;
    if (position.x >= ARENA_RIGHT)
        position.x = ARENA_RIGHT;
}

void BowserJr::keepOnLift()
{
    if (beaten)
        return;
    fx32 left;
    fx32 right;
    u8 found = 0;
    if (liftGUID != 0) {
        SpikedBoxLift* lift = (SpikedBoxLift*)ProcessManager::getObjectByID(liftGUID);
        if (lift != NULL) {
            left = lift->getLeft() + FX32(1);
            right = lift->getRight() - FX32(1);
            found++;
        }
    }
    if (dishGUID != 0) {
        TiltMetalDish* dish = (TiltMetalDish*)ProcessManager::getObjectByID(dishGUID);
        if (dish != NULL) {
            dish->getEnds(left, right);
            found++;
        }
    }
    if (found == 0)
        return;
    if (position.x <= left)
        position.x = left;
    if (position.x >= right)
        position.x = right;
}

bool BowserJr::updateTurn(bool fast)
{
    if (turning) {
        bool over = false;
        if (!fast) {
            if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity))
                over = true;
        } else {
            if (rotateToTarget((s16*)directionalRotationY, (s16*)fastTurnSteps))
                over = true;
        }
        if (over) {
            turning = false;
            return true;
        }
        hitbox.x = FX_Mul(FX_Mul(rotation.y, FX32(0.5)), scale.y);
        applyHitbox();
    }
    return false;
}

void BowserJr::onMegaWalkShockwave()
{
}

void BowserJr::onBlueShellHit()
{
    if (isDown())
        return;
    switchState(knockedOverFunction);
    Vec2 bump(bumpVelocities[getHorizontalDirectionToPlayer(position)], FX32(2));
    Game::getPlayer(Game::localPlayerID)->tryBump(bump);
    addPoints(1);
}

void BowserJr::onGroundPound()
{
    Player* player = Game::getPlayer(Game::localPlayerID);
    if (player->isMega()) {
        Game::addMegaDestructionScore(linkedPlayerID, 10);
        damage = DAMAGE_MAX;
        hit();
        SND::playSFX(SFX_JR_MEGA_STOMPED, &position);
        SND::playSFX(SFX_GROUND_POUND_MEGA, &position);
        spawnHitParticles();
        return;
    }
    bool hurts = false;
    getPhase();
    if (isThrower()) {
        if (isInState(downFunction))
            hurts = true;
    } else {
        if (!isInState(guardFunction))
            hurts = true;
    }
    if (!hurts)
        return;
    if (stomps != 0)
        damage = DAMAGE_MAX;
    else
        damage += DAMAGE_GROUND_POUND;
    if (!hit())
        addPoints(5);
    spawnHitParticles();
    groundPounds++;
}

void BowserJr::onSlidingHit()
{
}

void BowserJr::onEntityHit()
{
    if (isDown())
        return;
    switchState(knockedOverFunction);
    addPoints(1);
}

void BowserJr::onMegaKicked()
{
}

void BowserJr::onMegaHit()
{
}

void BowserJr::onStarmanHit()
{
}

void BowserJr::onFireballHit()
{
    if (isInState(guardFunction) || isInState(fumeFunction)) {
        // While he fumes nothing is heard either.
        if (isInState(guardFunction))
            SND::playSFX(SFX_FIREBALL_FAILS, &position);
        return;
    }
    damage += DAMAGE_FIREBALL;
    takeHit(true);
    fogFlag = true;
    blinkTimer = FIREBALL_BLINK_TIME;
    blinkPause = 0;
    blinkOff = true;
    SND::playSFX(SFX_JR_FIREBALL_DAMAGE, &position);
    if (isBeaten()) {
        activeCollider.unlink();
        switchState(loseFunction);
        SND::playSFX(SFX_HIT, &position);
    }
}

void BowserJr::onStomped()
{
    if (megaHit == MEGA_STOMPED) {
        Game::addMegaDestructionScore(linkedPlayerID, 10);
        damage = DAMAGE_MAX;
        hit();
        SND::playSFX(SFX_JR_MEGA_STOMPED, &position);
        spawnHitParticles();
        return;
    }
    if (megaHit == MEGA_BUMPED) {
        if (isDown())
            return;
        switchState(knockedOverFunction);
        SND::playSFX(SFX_HIT_WALL_2, &position);
        fx32 x = position.x + megaBumpOffsetsX[getHorizontalDirectionToPlayer(position)];
        Vec3 place(x, position.y + FX32(16), PARTICLE_Z);
        Particle::Handler::createParticle(PARTICLE_BUMP_1, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_2, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_3, place);
        return;
    }
    s32 currentPhase = getPhase();
    megaHit = MEGA_NONE;
    if (groundPounds != 0)
        damage = DAMAGE_MAX;
    damage += DAMAGE_STOMP;
    if (!hit())
        addPoints(stompPoints[currentPhase]);
    else
        SND::playSFX(SFX_JR_DAMAGE, &position);
    stomps++;
}

bool BowserJr::hit()
{
    takeHit(false);
    if (isBeaten())
        return true;
    SND::playSFX(SFX_JR_DAMAGE, &position);
    return false;
}

void BowserJr::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isMega()) {
        linkedPlayerID = player.linkedPlayerID;
        setStompCollision(player);
        if (updatePlayerStomp(self, STOMP_JUMP_VELOCITY, false, true) != STOMP_NONE)
            megaHit = MEGA_STOMPED;
        else
            megaHit = MEGA_BUMPED;
        return;
    }
    stompSFX = SFX_STOMP;
    if (isThrower())
        touchThrower(self, player);
    else
        touchRunner(self, player);
}

void BowserJr::touchRunner(ActiveCollider& self, Player& player)
{
    bool canStomp = true;
    if ((isInState(guardFunction) || isInState(unguardFunction)) && shellFrame > HALF_IN_SHELL)
        canStomp = false;
    if (canStomp) {
        if (player.isMini())
            stompSFX = -1;
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, false, true);
        if (stomp != STOMP_NONE) {
            if (stomp != STOMP_MINI) {
                linkedPlayerID = player.linkedPlayerID;
                setStompCollision(player);
            } else {
                SND::playSFX(SFX_MINI_BOUNCE, &position);
            }
            return;
        }
    }
    hurtPlayer(player);
}

void BowserJr::touchThrower(ActiveCollider& self, Player& player)
{
    bool canStomp = false;
    bool canHurt = true;
    bool hurtsFromSides = false;            // when he can be stomped; else he only stands in the way
    if ((isInState(guardFunction) || isInState(unguardFunction)) && shellFrame <= HALF_IN_SHELL)
        canStomp = true;
    if (isInState(downFunction) || isInState(hopFunction) || isInState(crouchFunction) || isInState(jumpFunction)
        || isInState(landFunction)) {
        canStomp = true;
        hurtsFromSides = true;
    }
    if (isInState(knockedOverFunction) || isInState(downFunction)) {
        canHurt = false;
        if (isInState(downFunction))
            hurtsFromSides = false;
    }
    if (canStomp) {
        if (player.isMini())
            stompSFX = -1;
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, false, true);
        if (stomp != STOMP_NONE) {
            if (stomp != STOMP_MINI) {
                linkedPlayerID = player.linkedPlayerID;
                setStompCollision(player);
            } else {
                SND::playSFX(SFX_MINI_BOUNCE, &position);
            }
            canHurt = false;
        } else if (!hurtsFromSides) {
            player.limitedHorizontalWarp(-self.intersectionDistX[0] << 1);
            canHurt = false;
            player.velH = 0;
        }
    }
    if (canHurt)
        hurtPlayer(player);
}

void BowserJr::spawnHitParticles()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    Vec3 center = Vec3::add(position, centerOffset);
    Vec3 playerCenter = Vec3::add(player->position, player->centerOffset);
    Vec3 place;
    place.x = (playerCenter.x + center.x) >> 1;
    place.y = (playerCenter.y + center.y) >> 1;
    place.z = PARTICLE_Z;
    Particle::Handler::createParticle(PARTICLE_HIT_1, place);
    Particle::Handler::createParticle(PARTICLE_HIT_2, place);
    Particle::Handler::createParticle(PARTICLE_HIT_3, place);
    Particle::Handler::createParticle(PARTICLE_HIT_4, place);
}

bool BowserJr::takeHit(bool byFireball)
{
    fogFlag = true;
    blinkOff = false;
    blinkPause = 0;
    blinkTimer = BLINK_TIME;
    if (isBeaten()) {
        forceRender = false;
        SND::playSFX(SFX_JR_CRY, &position);
        switchState(loseFunction);
        activeCollider.unlink();
        velocity.x = 0;
        blinkTimer = LOSE_BLINK_TIME;
        addPoints(6);
        return true;
    }
    SND::playSFX(SFX_JR_DAMAGE_VOICE, &position);
    if (!byFireball) {
        activeCollider.unlink();
        Player* player = Game::getPlayer(linkedPlayerID);
        stompingPlayerID = linkedPlayerID;
        playerVelocityH = player->velH;
        player->tryEnterTransition(true);
        switchState(damagedFunction);
        hopsFirst = true;
        velocity.x = 0;
        actionIndex = 0;
    }
    return false;
}

void BowserJr::hurtPlayer(Player& player)
{
    if (player.getShellState() == SHELL_IDLE) {
        if (bumpCooldown != 0)
            return;
        u8 side = getHorizontalDirectionToPlayer(position);
        player.tryBump(Vec2(bumpVelocities[side], FX32(2)));
        Vec3 place = position;
        place.x += bumpOffsetsX[side];
        place.y += FX32(8);
        place.z = PARTICLE_Z;
        Particle::Handler::createParticle(PARTICLE_BUMP_2, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_3, place);
        bumpCooldown = BUMP_COOLDOWN;
        return;
    }
    if (!player.isUnhurtable())
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void BowserJr::updateBlink()
{
    if (blinkPause != 0 || blinkTimer <= 1)
        return;
    blinkOff = (blinkOff + 1) & 1;
    if (!blinkOff)
        fogFlag = true;
    else
        fogFlag = false;
    blinkPause = BLINK_PAUSE;
}

s32 BowserJr::getPhase() const
{
    if (damage < DAMAGE_PHASE)
        return 0;
    return damage < DAMAGE_PHASE * 2 ? 1 : 2;
}

bool BowserJr::updateState()
{
    if (updateFunction == NULL)
        switchState(runFunction);
    return (this->**updateFunction)();
}

bool BowserJr::switchState(const StateFunction& function)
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

bool BowserJr::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_BIB_ANIMATION, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    OAM::loadFilesToVRAM(SPRITES);
    return true;
}

Object* BowserJr::construct()
{
    return new BowserJr;
}
