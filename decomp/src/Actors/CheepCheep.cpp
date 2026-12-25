// ov025
#include "Actors/CheepCheep.hpp"
#include "Actors/Coin.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x5BB,
    FILE_MODEL = 0x5BC
};

enum {
    COIN = 0x42,                            // the object
    WHIRLPOOL = 0xE2
};

enum { DANCE_SPEED = 0x555 };               // a full turn takes 48 frames

#define JUMP_VELOCITY FX32(3)
#define HIGH_JUMP_VELOCITY FX32(6)          // near a player
#define AIR_GRAVITY FX32(-0.1875)
#define WATER_GRAVITY FX32(-0.0625)
#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define NOSE_X FX32(13)                     // in front of its middle
#define CRAWL_CENTER_Y FX32(8)              // from the surface

const u8 CheepCheep::surfaceDirections[4] = {
    CollisionMgr::UP, CollisionMgr::LEFT, CollisionMgr::DOWN, CollisionMgr::RIGHT
};
const s16 CheepCheep::rotationsY[2] = { 0x4000, -0x4000 };
const u16 CheepCheep::paletteOffsets[2] = { 0, 2 };
const s16 CheepCheep::rotationSpeeds[2] = { 0x400, -0x400 };
const fx32 CheepCheep::swingSteps[2] = { FX32(-0.109375), FX32(0.109375) };
const fx32 CheepCheep::slowVelocitiesX[2] = { FX32(0.25), FX32(-0.25) };
const fx32 CheepCheep::redSwingSteps[2] = { FX32(-0.0625), FX32(0.0625) };
const fx32 CheepCheep::chaseRanges[2] = { FX32(104), FX32(-104) };
const fx32 CheepCheep::swingLimits[2] = { FX32(-0.375), FX32(0.375) };
const fx32 CheepCheep::jumpVelocitiesX[2] = { FX32(0.75), FX32(-0.75) };
const fx32 CheepCheep::fleeVelocitiesX[2] = { FX32(0.75), FX32(-0.75) };
const fx32 CheepCheep::slowSwingSteps[2] = { FX32(-0.0078125), FX32(0.0078125) };
const fx32 CheepCheep::velocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx32 CheepCheep::slowSwingLimits[2] = { FX32(-0.0625), FX32(0.0625) };
const fx32 CheepCheep::redSwingLimits[2] = { FX32(-0.25), FX32(0.25) };
const u16 CheepCheep::defaultCoinDelays[COIN_COUNT] = { 128, 104, 80, 56, 32 };
const fx32 CheepCheep::depths[3] = { FX32(16), FX32(32), FX32(48) };
const fx32 CheepCheep::crawlOffsetsY[4] = { -1, 0, FX32(20), 0 };
const CollisionMgr::PointSensor CheepCheep::sensor(CollisionMgr::SENSOR_POINT, 0, 0);
const fx32 CheepCheep::crawlOffsetsX[4] = { 0, FX32(9), 0, FX32(-9) };
const AcConfig CheepCheep::acConfig = {
    { 0, FX32(2), FX32(8), FX32(6) }, GROUP_CHASER, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_STARMAN) | AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const CheepCheep::StateFunction CheepCheep::jumpFunction = &CheepCheep::jumpState;
const CheepCheep::StateFunction CheepCheep::waitFunction = &CheepCheep::waitState;
const CheepCheep::StateFunction CheepCheep::chaseFunction = &CheepCheep::chaseState;
const CheepCheep::StateFunction CheepCheep::crawlFunction = &CheepCheep::crawlState;
const CheepCheep::StateFunction CheepCheep::swimFunction = &CheepCheep::swimState;
const CheepCheep::StateFunction CheepCheep::fleeFunction = &CheepCheep::fleeState;

const ActorProfile CheepCheep::profile = { CheepCheep::construct, CHEEP_CHEEP, 0x28, CheepCheep::loadResources };
const ActorProfile CoinCheepCheep::profile = {
    CoinCheepCheep::construct, COIN_CHEEP_CHEEP, 0x2A, CheepCheep::loadResources
};

u16 CheepCheep::paletteBase;

inline void CheepCheep::swimAhead(const fx32* velocities)
{
    velocity.x = velocities[direction];
    velocity.y = 0;
    velocity.z = 0;
}

inline void CheepCheep::swing(const fx32* steps, const fx32* limits)
{
    u8 up = swingCount & 1;
    velocity.y += steps[up];
    if (velocity.y == limits[up])
        swingCount++;
}

inline void CheepCheep::swingWide()
{
    u8 up = swingCount & 1;
    velocity.y += swingSteps[up];
    if (up ? velocity.y >= swingLimits[up] : velocity.y <= swingLimits[up]) {
        velocity.y = swingLimits[up];
        swingCount++;
    }
}

inline s16 CheepCheep::getTilt(const Vec3& way) const
{
    if (direction != RIGHT)
        return Math::atan2(way.x, -way.y) + 0x4000;
    return Math::atan2(way.x, way.y) - 0x4000;
}

inline bool CheepCheep::tiltToVelocity(s16 step)
{
    Vec3 way(velocity);
    way.z = 0;
    way = normalizeSafe(way);
    return Math::stepFx<s16>(rotation.x, getTilt(way), step);
}

inline fx32 CheepCheep::getHighestY() const
{
    return Stage::liquidPosition[Game::localPlayerID] - depths[depth];
}

inline void CheepCheep::knockOut(u8 side)
{
    if (type == TYPE_JUMPING) {
        targetVelocity.y = FX32(-4);
        defeat(velocitiesX[side], FX32(3), AIR_GRAVITY, 0);
    } else {
        targetVelocity.y = FX32(-1);
        defeat(velocitiesX[side], FX32(1.5), WATER_GRAVITY, 0);
    }
}

inline void CheepCheep::hurt(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    manualTimerA = 2;                       // it looks at the player it hit
    initRotation = rotationsY[isInFrontOfTarget(player)];
}

s32 CheepCheep::onDestroy()
{
    return true;
}

void CheepCheep::onCleanupResources() {}

void CheepCheep::preRender3D()
{
    model.getMaterialData(0)->texPlttBase = paletteBase + paletteOffsets[palette];
#ifdef NSMB_PC
    PC_modelVariant = palette;
#endif
}

s32 CheepCheep::onRender()
{
    if (type != TYPE_CRAWLING) {
        StageEntity3DAnm::onRender();
        return true;
    }
    Vec3 place(position);
    Vec3s angles(rotation);
    if (manualTimerA != 0)
        angles.y = initRotation;
    place.y += CRAWL_CENTER_Y;
    applyFireballWiggle();
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::translate(Game::modelMatrix, 0, rotationTranslation.y, 0);
    if (direction != RIGHT)
        MTX::rotateX(Game::modelMatrix, angles.x);
    else
        MTX::rotateX(Game::modelMatrix, -angles.x);
    MTX::translate(Game::modelMatrix, 0, -rotationTranslation.y, 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return true;
}

bool CheepCheep::updateMain()
{
    updateState();
    if (type == TYPE_NORMAL || type == TYPE_COINS || type == TYPE_COINS_WAITING || type == TYPE_SPAWNED) {
        if (dancing) {
            rotation.z += DANCE_SPEED;
            danceAngle += DANCE_SPEED;
            if (danceAngle >= 0x10000) {
                rotation.z = 0;
                danceAngle = 0;
                dancing = false;
            }
        }
    }
    updateCoins();
    if (destroyInactive(0) && hasCoins())
        destroyCoins();
    inWhirlpool = false;
    countDown(manualTimerA);
    return true;
}

void CheepCheep::destroyCoins()
{
    for (s32 i = 0; i < COIN_COUNT; i++) {
        if (coinGUIDs[i] == 0)
            continue;
        Base* coin = ProcessManager::getObjectByID(coinGUIDs[i]);
        if (coin != NULL)
            coin->destroy();
    }
}

void CheepCheep::updateCoins()
{
    if (coinsToSpawn != 0) {
        Vec3 place(position);
        Actor* coin = spawnActor(COIN, Coin::TYPE_CHEEP_CHEEP_TRAIL, &place, NULL, NULL, NULL);
        if (coin != NULL)
            coinGUIDs[coinsToSpawn - 1] = coin->guid;
        coinsToSpawn--;
    }
    if (!hasCoins())
        return;

    trailX[trailIndex] = position.x;
    trailY[trailIndex] = position.y;
    trailIndex++;
    if (trailIndex >= TRAIL_LENGTH)
        trailIndex = 0;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        if (coinGUIDs[i] == 0)
            continue;
        Actor* coin = (Actor*)ProcessManager::getObjectByID(coinGUIDs[i]);
        if (coin == NULL) {
            coinGUIDs[i] = 0;
            continue;
        }
        u16 index = trailIndex - coinDelays[i];
        if ((s16)index < 0)
            index += TRAIL_LENGTH;
        Vec3 place(trailX[index], trailY[index] - FX32(8), position.z);
        coin->position = place;
    }
    if (!skipRender())
        permanentDestroy = true;
}

s32 CheepCheep::onCreate()
{
    type = settings & SETTING_TYPE;
    surface = settings >> SETTING_SURFACE_SHIFT & 0xF;
    slow = settings >> SETTING_SLOW_SHIFT & 0xF;
    if (id == CHEEP_CHEEP) {
        depth = 0;
        centerOffset.x = 0;
        centerOffset.y = FX32(2);
        centerOffset.z = 0;
    } else {
        depth = 0;
        centerOffset.x = 0;
        centerOffset.y = FX32(2);
        centerOffset.z = 0;
        type = type != 0 ? TYPE_COINS_WAITING : TYPE_COINS;
    }
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    spawnY = position.y;
    coinsToSpawn = 0;
    trailIndex = 0;
    unkD24 = 0;
    dancing = false;
    danceAngle = 0;
    for (s32 i = 0; i < TRAIL_LENGTH; i++) {
        trailX[i] = position.x;
        trailY[i] = position.y;
    }
    u8 odd = 0;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        coinGUIDs[i] = 0;
        coinDelays[i] = defaultCoinDelays[i];
        unkCEC[i] = 0;
        unkD44[i] = odd;
        unkD00[i] = odd ? FX32(-0.25) : FX32(0.25);
        odd ^= 1;
    }
    activeSize.x = 32;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 32;
    renderSize.y = 32;
    model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    if (type == TYPE_SPAWNED || type == TYPE_SPAWNED_CHASING || type == TYPE_CRAWLING || type == TYPE_COINS)
        direction = settings >> SETTING_DIRECTION_SHIFT;
    else
        direction = getHorizontalDirectionToPlayer(position);
    rotation.y = rotationsY[direction];
    if (slow != 0)
        swimAhead(slowVelocitiesX);
    else
        swimAhead(velocitiesX);
    swingCount = 0;
    defeatedInWater = false;
    swings = false;
    chaseStep = CHASE_LOOKING;
    palette = 0;
    inWhirlpool = false;

    if (type == TYPE_NORMAL) {
        switchState(swimFunction);
    } else if (type == TYPE_CRAWLING) {
        activeSize.x = 32;
        activeSize.y = 64;
        viewOffset.x = 0;
        viewOffset.y = 0;
        renderSize.x = 32;
        renderSize.y = 64;
        position.x += crawlOffsetsX[surface];
        position.y += crawlOffsetsY[surface];
        rotationTranslation.x = 0;
        rotationTranslation.y = -CRAWL_CENTER_Y;
        renderOffset.x = 0;
        renderOffset.y = 0;
        collisionMgr.init(this, &sensor, &sensor, &sensor, NULL);
        collisionMgr.attachToTile(surfaceDirections[surface], direction);
        rotation.x = collisionMgr.surfaceAngle;
        switchState(crawlFunction);
    } else if (type == TYPE_CHASING) {
        palette = 1;
        slow = 0;
        swimAhead(velocitiesX);
        switchState(chaseFunction);
    } else if (type == TYPE_COINS) {
        coinsToSpawn = COIN_COUNT;
        swings = true;
        swimAhead(velocitiesX);
        switchState(swimFunction);
    } else if (type == TYPE_COINS_WAITING) {
        swings = true;
        coinsToSpawn = COIN_COUNT;
        switchState(waitFunction);
    } else if (type == TYPE_JUMPING) {
        velocity.x = jumpVelocitiesX[direction];
        switchState(jumpFunction);
    } else if (type == TYPE_SPAWNED_CHASING) {
        palette = 1;
        slow = 0;
        swimAhead(velocitiesX);
        switchState(chaseFunction);
    } else {
        switchState(swimFunction);
    }
    return 1;
}

bool CheepCheep::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool CheepCheep::fleeState()
{
    if (updateStep == 0) {
        updateStep++;
        turning = true;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = fleeVelocitiesX[direction];
        accelH = FX32(0.03125);
    } else if (updateStep != -1) {
        if ((Game::actorTimer & 7) == 0)
            swingWide();
        tiltSmoothly();
        updateHorizontalVelocity();
        applyVelocity();
        updateTurnRotation();
        stayBelowSurface();
        updateMusicEvents();
        model.frameController.update();
    }
    return true;
}

bool CheepCheep::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        rotation.y = 0;
        turning = false;
    } else if (updateStep != -1) {
        s32 dx;
        s32 dy;
        getClosestPlayer(&dx, &dy);
        if (MATH_ABS(dx) <= 88 && MATH_ABS(dy) <= 96) {
            direction = dx < 0 ? RIGHT : LEFT;
            switchState(fleeFunction);
        }
        model.frameController.update();
    }
    return true;
}

bool CheepCheep::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        accelV = AIR_GRAVITY;
        velocity.x = velocitiesX[direction];
        velocity.y = JUMP_VELOCITY;
        velocity.z = 0;
        targetVelocity.y = FX32(-4);
    } else if (updateStep != -1) {
        tiltSmoothly();
        updateVerticalVelocity();
        applyMovement();
        fx32 surfaceY = Stage::liquidPosition[Game::localPlayerID];
        if (position.y <= surfaceY) {
            position.y = surfaceY;
            s32 dx;
            s32 dy;
            getClosestPlayer(&dx, &dy);
            if (MATH_ABS(dx) < 64)
                velocity.y = HIGH_JUMP_VELOCITY;
            else
                velocity.y = JUMP_VELOCITY;
        }
        model.frameController.update();
    }
    return true;
}

bool CheepCheep::crawlState()
{
    if (updateStep == 0) {
        updateStep++;
        crawlSpeed = unitDirection[direction] * FX32(0.5);
        lostSurface = false;
    } else if (updateStep != -1) {
        if (!lostSurface) {
            s16 angle = collisionMgr.surfaceAngle;
            velocity.x = FX_Mul(crawlSpeed, FX_Cos(angle));
            velocity.y = FX_Mul(crawlSpeed, FX_Sin(angle));
            velocity.z = 0;
            applyVelocity();
            currentSurface = ((u16)rotation.x + 0x2000 & 0xC000) >> 14;
            if (collisionMgr.updateAttached() == CollisionMgr::NOTHING)
                lostSurface = true;
            Math::lerp(rotation.x, angle, 8, 0x2000, 0x100);
            activeCollider.rotatePosition(rotation.x, 0, CRAWL_CENTER_Y);
        } else {
            if (collisionMgr.updateAttached() != CollisionMgr::NOTHING)
                lostSurface = false;
        }
        model.frameController.update();
    }
    return true;
}

bool CheepCheep::chaseState()
{
    if (updateStep == 0) {
        updateStep++;
        chaseCooldown = 0;
        return true;
    }
    if (updateStep == -1)
        return true;

    Player& player = *getClosestPlayer(NULL, NULL);
    if (chaseStep == CHASE_LOOKING || chaseStep == CHASE_TURNING_BACK) {
        countDown(chaseCooldown);
        if (chaseStep == CHASE_TURNING_BACK && tiltToVelocity(0x100))
            chaseStep = CHASE_LOOKING;

        Vec3 high(0, position.y - FX32(96), 0);         // the corners of what it sees
        Vec3 low(0, position.y + FX32(96), 0);
        if (direction == RIGHT) {
            high.x = position.x + chaseRanges[direction];
            low.x = position.x + NOSE_X;
        } else {
            low.x = position.x + chaseRanges[direction];
            high.x = position.x - NOSE_X;
        }
        const Vec3& place = player.position;
        if (high.x >= place.x && low.x <= place.x && high.y <= place.y && low.y >= place.y && chaseCooldown == 0) {
            chaseStep = CHASE_RUSHING;
            model.init(0, FrameCtrl::LOOPING, FX32(2), 0);
        }
        swimState();
        stayBelowSurface();
        return true;
    }

    Vec3 target(player.position);
    Vec3 way = Vec3::sub(target, position);
    Math::stepFx<s16>(rotation.x, getTilt(way), 0x100);
    way.z = 0;
    way = normalizeSafe(way);
    way *= FX32(0.75);
    velocity.x = way.x;
    velocity.y = way.y;
    velocity.z = 0;
    applyVelocity();
    Vec2 distance(MATH_ABS(target.x - position.x), MATH_ABS(target.y - position.y));
    if (distance.x < FX32(2) && distance.y < FX32(2)) {
        chaseCooldown = 8;
        chaseStep = CHASE_TURNING_BACK;
    }
    stayBelowSurface();
    if (direction == RIGHT) {                           // it doesn't turn around
        if (position.x + NOSE_X >= target.x)
            chaseStep = CHASE_TURNING_BACK;
    } else {
        if (position.x - NOSE_X < target.x)
            chaseStep = CHASE_TURNING_BACK;
    }
    if (chaseStep == CHASE_TURNING_BACK) {
        swimAhead(velocitiesX);
        swingCount = 0;
        model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    }
    updateAnimationSpeed();
    model.frameController.update();
    return true;
}

bool CheepCheep::swimState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if ((Game::actorTimer & 7) == 0) {
            if (swings)
                swingWide();
            else if (slow != 0)
                swing(slowSwingSteps, slowSwingLimits);
            else
                swing(redSwingSteps, redSwingLimits);
        }
        if (palette == 0 && !swings)
            velocity.y = 0;
        if (chaseStep == CHASE_LOOKING) {
            tiltSmoothly();
            updateMusicEvents();
        }
        applyVelocity();
        updateAnimationSpeed();
        model.frameController.update();
    }
    return true;
}

void CheepCheep::updateMusicEvents()
{
    if (SND::bgmVariables[2] > 0) {
        dancing = true;
        danceAngle = 0;
    }
}

bool CheepCheep::updateTurnRotation()
{
    if (turning && rotateToTarget((s16*)rotationsY, (s16*)rotationSpeeds))
        turning = false;
    return false;
}

void CheepCheep::updateAnimationSpeed()
{
    if (chaseStep == CHASE_RUSHING)
        return;
    model.frameController.speed = inWhirlpool ? FX32(2) : FX32(0.5);
}

bool CheepCheep::updateDefeated()
{
    releaseCoins();
    if (type == TYPE_JUMPING && position.y <= getHighestY() && !defeatedInWater) {
        targetVelocity.y = FX32(-1);
        velocity.y = FX32(1.5);
        accelV = WATER_GRAVITY;
        defeatedInWater = true;
    }
    StageEntity::updateDefeated();
    return true;
}

void CheepCheep::onFireballHit()
{
    activeCollider.unlink();
    model.frameController.speed = FX32(0.5);
    releaseCoins();
    spawnCoin();
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    knockOut(direction);
}

void CheepCheep::onEntityHit()
{
    activeCollider.unlink();
    model.frameController.speed = FX32(0.5);
    releaseCoins();
    knockOut(direction);
}

void CheepCheep::onStarmanHit()
{
    model.frameController.speed = FX32(0.5);
    releaseCoins();
    StageEntity::onStarmanHit();
    if (type == TYPE_JUMPING) {
        targetVelocity.y = FX32(-4);
        velocity.y = FX32(3);
        accelV = AIR_GRAVITY;
    } else {
        targetVelocity.y = FX32(-1);
        velocity.y = FX32(1.5);
        accelV = WATER_GRAVITY;
    }
}

void CheepCheep::onBlockHit()
{
    if (type == TYPE_JUMPING) {
        StageEntity::onBlockHit();
        return;
    }
    activeCollider.unlink();
    targetVelocity.y = FX32(-1);
    defeat(velocitiesX[blockHitDirection], FX32(1.5), WATER_GRAVITY, 0);
    SND::playSFX(SFX_HIT, &position);
}

void CheepCheep::onStomped()
{
    activeCollider.unlink();
}

// Only one that jumps out of the water can be stomped.
void CheepCheep::damagePlayer(ActiveCollider& self, Player& player)
{
    if (isInState(jumpFunction)) {
        if (updateStateID == UPDATE_DEFEATED)
            return;
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
        if (stomp == STOMP_NONE) {
            hurt(player);
        } else if (stomp != STOMP_MINI) {
            defeat(0, 0, AIR_GRAVITY, 1);
            setStompCollision(player);
        }
        return;
    }
    if (player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    hurt(player);
}

void CheepCheep::entityCollision(ActiveCollider& self, StageActor& actor)
{
    CheepCheep& fish = *(CheepCheep*)self.owner;
    if (actor.id == WHIRLPOOL)
        fish.inWhirlpool = true;
}

void CheepCheep::releaseCoins()
{
    if (!hasCoins())
        return;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        if (coinGUIDs[i] == 0)
            continue;
        Coin* coin = (Coin*)ProcessManager::getObjectByID(coinGUIDs[i]);
        if (coin != NULL)
            coin->detach(direction);
    }
}

bool CheepCheep::stayBelowSurface()
{
    fx32 highestY = getHighestY();
    if (position.y < highestY)
        return false;
    position.y = highestY;
    return true;
}

bool CheepCheep::updateState()
{
    if (updateFunction == NULL)
        switchState(swimFunction);
    return (this->**updateFunction)();
}

bool CheepCheep::switchState(const StateFunction& function)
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

bool CheepCheep::loadResources()
{
    void* file = FS::Cache::loadFile(FILE_MODEL, false);
    if (file != NULL) {
        NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0);
        paletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* CoinCheepCheep::construct()
{
    return new CoinCheepCheep;
}

Object* CheepCheep::construct()
{
    return new CheepCheep;
}
