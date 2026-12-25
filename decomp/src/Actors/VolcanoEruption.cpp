// ov054
#include "Actors/VolcanoEruption.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/SpriteList.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

GXOamAttr VolcanoEruption::rockPicture[] = {
    LAST_SPRITE(-16, -16, SPRITE_32X32 | SPRITE_256_COLORS, 0, 3)
};

#define OBJECT_GOAL_FLAG 0x24
#define OBJECT_VOLCANO_ERUPTION 0x79
#define OBJECT_UNK95 0x95
#define OBJECT_HIT_BLOCK 0xF0

enum { FILE_MODEL = 0x60A };

enum {
    SFX_ROCK_BREAKS = 0x42,
    SFX_ERUPTION = 0x43,
    SFX_STAR_ATTACK = 0x178
};

enum { SPRITE_FILES = 20 };                 // what loadFilesToVRAM() has for this

#define ROCK_Z FX32(128)
#define ALL_ROCKS_GONE 0xFFFF               // rocks 10 to 15 count as gone from the beginning

#define REST_FRAMES 32
#define FALL_SPEED FX32(-0.5)               // for the collision manager

const CollisionMgr::PointSensor VolcanoEruption::bottomSensorSmall(
    CollisionMgr::SENSOR_ONLY_LOOK | CollisionMgr::SENSOR_BREAK_SOUND | CollisionMgr::SENSOR_STOMP_BLOCKS, 0, FX32(-8));
const fx32 VolcanoEruption::fallVelocitiesY[3] = { FX32(-0.8125), FX32(-1.1875), FX32(-1.5625) };
const CollisionMgr::LineSensorH VolcanoEruption::bottomSensorBig(
    CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_ONLY_LOOK | CollisionMgr::SENSOR_BREAK_SOUND
        | CollisionMgr::SENSOR_STOMP_BLOCKS,
    FX32(-12), FX32(11), FX32(-8));

const fx16 VolcanoEruption::eruptionVelocitiesX[ROCK_COUNT] = {
    FX32(-0.53125), FX32(-0.21875), FX32(-0.125), FX32(-0.03125), FX32(0.0625),
    FX32(0.15625), FX32(0.25), FX32(0.5), FX32(0.125), FX32(0.03125)
};

const AcConfig VolcanoEruption::acConfig = {
    { 0, 0, FX32(6), FX32(6) }, GROUP_DEBRIS, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), 0, AC_NO_BOUNCE, VolcanoEruption::activeCallback
};

const u8 VolcanoEruption::eruptionVelocitySets[3][ROCK_COUNT] = {
    { 8, 3, 6, 0, 4, 7, 2, 5, 9, 1 },
    { 1, 5, 8, 6, 2, 0, 3, 9, 4, 7 },
    { 4, 7, 1, 3, 2, 9, 5, 6, 0, 8 }
};

const u8 VolcanoEruption::eruptionScaleSets[10][ROCK_COUNT] = {
    { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 1, 0, 0, 1, 0, 0, 0, 0 },
    { 0, 0, 1, 0, 1, 0, 1, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 },
    { 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
    { 1, 0, 1, 0, 0, 1, 0, 0, 0, 0 },
    { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 1, 0, 0, 0, 0, 1, 0, 1 },
    { 0, 0, 0, 0, 1, 0, 0, 1, 1, 0 }
};

const u16 VolcanoEruption::fallOffsetFactors[6][ROCK_COUNT] = {
    { 128, 160, 64, 112, 192, 96, 176, 48, 144, 80 },
    { 240, 96, 144, 80, 192, 32, 128, 160, 96, 112 },
    { 64, 224, 80, 240, 112, 160, 96, 176, 208, 192 },
    { 48, 176, 128, 16, 224, 64, 96, 144, 80, 32 },
    { 128, 64, 224, 192, 144, 48, 112, 96, 32, 64 },
    { 176, 160, 96, 240, 48, 208, 224, 96, 48, 16 }
};

const ActorProfile VolcanoEruption::profile = {
    VolcanoEruption::construct, OBJECT_VOLCANO_ERUPTION, 0x8C, VolcanoEruption::loadResources
};

// The game tests only the first word of a pointer to a member function.
template <class T> static inline bool isSet(const T& function) { return *(const u32*)&function != 0; }

static inline Vec2 getScroll(u32 playerID, u32 background)
{
    return Vec2(Stage::scrollX[playerID][background], Stage::scrollY[playerID][background]);
}

// The volcano belongs to the foreground, whose scrolling isn't the tiles'. The scrolling counts downward.
static inline fx32 getScreenX(const Vec2& rock, const Vec2& tiles, const Vec2& foreground)
{
    return tiles.x + (rock.x - foreground.x);
}

static inline fx32 getScreenY(const Vec2& rock, const Vec2& tiles, const Vec2& foreground)
{
    return -(tiles.y - (rock.y + foreground.y));
}

void VolcanoEruption::onBlockHit()
{
}

s32 VolcanoEruption::getRockSlot(ActiveCollider& collider) const
{
    for (s32 i = 0; i < ROCK_COUNT; i++) {
        if (activeRocks & 1 << i && &collider == &rockColliders[i])
            return i;
    }
    return -1;
}

void VolcanoEruption::spawnBrokenRock(s32 rockID)
{
    Vec3 place;
    place.z = FX32(512);
    if (updateFunction == &VolcanoEruption::eruptState) {
        Vec2 tiles = getScroll(Game::localPlayerID, Stage::BG_TILES);
        Vec2 foreground = getScroll(Game::localPlayerID, Stage::BG_FOREGROUND);
        place.x = getScreenX(rockPositions[rockID], tiles, foreground);
        place.y = getScreenY(rockPositions[rockID], tiles, foreground);
    }
    else {
        place.x = rockPositions[rockID].x;
        place.y = rockPositions[rockID].y;
    }
    Effects::spawn(Effects::EFFECT_VOLCANO_DEBRIS, place, 0, 0, -1, (bigRocks & 1 << rockID) != 0);
}

inline void VolcanoEruption::removeRock(s32 rockID)
{
    rockColliders[rockID].unlink();
    activeRocks &= ~(1 << rockID);
    hiddenRocks |= 1 << rockID;
}

void VolcanoEruption::onStageBeaten(Player& player)
{
    for (s32 i = 0; i < ROCK_COUNT; i++) {
        if (activeRocks & 1 << i && !(hiddenRocks & 1 << i)) {
            spawnBrokenRock(i);
            removeRock(i);
        }
    }
    Base::destroy();
}

VolcanoEruption* VolcanoEruption::erupt(const Vec3& position, u8 viewID)
{
    FxRect box = { 0, 0, FX32(8), FX32(8) };
    if (Stage::isOutsidePlayerRange(position, box, viewID))
        return NULL;
    SND::playSFX(SFX_ERUPTION, &position);
    return (VolcanoEruption*)Actor::spawnActor(OBJECT_VOLCANO_ERUPTION, 0, &position, NULL, NULL, NULL);
}

s32 VolcanoEruption::onDestroy()
{
    for (s32 i = 0; i < ROCK_COUNT; i++)
        rockColliders[i].unlink();
    return 1;
}

void VolcanoEruption::onCleanupResources()
{
}

s32 VolcanoEruption::onRender()
{
    if (updateFunction == &VolcanoEruption::waitState)
        return 1;
    bool erupting = updateFunction == &VolcanoEruption::eruptState;
    Vec2 tiles;
    Vec2 foreground;
    if (erupting) {
        tiles = getScroll(Game::localPlayerID, Stage::BG_TILES);
        foreground = getScroll(Game::localPlayerID, Stage::BG_FOREGROUND);
    }

    for (s32 i = 0; i < ROCK_COUNT; i++) {
        if (hiddenRocks & 1 << i)
            continue;
        if (erupting) {
            fx32 x = getScreenX(rockPositions[i], tiles, foreground);
            fx32 y = getScreenY(rockPositions[i], tiles, foreground);
            OAM::drawSprite(rockPicture, x, y, (OAM::Flags)rockDrawPriority[i], 0, 0, &rockScales[i], rockRotations[i].x,
                            NULL, OAM::SETTINGS_NONE);
        }
        else {
            Vec3 place(rockPositions[i].x, rockPositions[i].y, ROCK_Z);
            Vec3s angles = rockRotations[i];
            scale.x = rockScales[i].x;
            scale.y = rockScales[i].x;
            scale.z = rockScales[i].x;
            StageActor::wrapPosition(place, &angles, true);
            MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
            MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
            rockModel.drawAt(Game::modelMatrix, &scale);
        }
    }
    return 1;
}

bool VolcanoEruption::updateMain()
{
    updateState();
    return true;
}

s32 VolcanoEruption::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(rockModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(rockModel.data, true, NNS_G3D_MATFLAG_EMISSION);
    closestPlayerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
    Vec2 tiles = getScroll(Game::localPlayerID, Stage::BG_TILES);
    Vec2 foreground = getScroll(Game::localPlayerID, Stage::BG_FOREGROUND);
    position.x = foreground.x + (position.x - tiles.x);
    position.y = -(foreground.y - (position.y + tiles.y));
    switchState(&VolcanoEruption::eruptState);
    return 1;
}

bool VolcanoEruption::onPrepareResources()
{
    return rockModel.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool VolcanoEruption::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    OAM::loadFilesToVRAM(SPRITE_FILES);
    return true;
}

void VolcanoEruption::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    VolcanoEruption* eruption = (VolcanoEruption*)self.owner;
    if (other.owner->actorType == ACTOR_PLAYER) {
        Player* player = (Player*)other.owner;
        if (isBelowCamera(eruption->position.y, self, player->linkedPlayerID))
            return;
        if (player->isMega() || Game::playerStarmanTimer[player->linkedPlayerID] != 0) {
            s32 rockID = eruption->getRockSlot(self);
            if (rockID != -1) {
                eruption->destroyedRocks |= 1 << rockID;
                Vec3 place(eruption->rockPositions[rockID].x, eruption->rockPositions[rockID].y, ROCK_Z);
                SND::playSFX(SFX_STAR_ATTACK, &place);
                SND::playSFX(SFX_ROCK_BREAKS, &place);
                place.x -= eruption->position.x;
                place.y -= eruption->position.y;
                eruption->getScorePointsRegular(1, place.x, place.y, player->linkedPlayerID);
            }
            self.collisionState |= ActiveCollider::DONE;
            return;
        }
        player->dealDamage(*eruption, 0, FX32(4), DAMAGE_HIT);
    }
    else if (other.owner->actorType == ACTOR_STAGE_ENTITY) {
        if (other.owner->id != OBJECT_HIT_BLOCK && other.owner->id != OBJECT_UNK95)
            return;
        s32 rockID = eruption->getRockSlot(self);
        if (rockID != -1) {
            eruption->destroyedRocks |= 1 << rockID;
            SND::playSFX(SFX_ROCK_BREAKS, &eruption->position);
        }
    }
}

bool VolcanoEruption::rocksFallingState()
{
    if (updateStep == 0) {
        rockSpawnCooldown = 0;
        skippedRocks = 0;
        bigRocks = 0;
        rockSet = Net::getRandomBelow(4) + 7;
        fallSpreadSet = Net::getRandomBelow(6);
        fallScalesSet = Net::getRandomBelow(10);
        fastBigRocksCount = 1;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    if (allRocksHidden()) {
        destroy(true);
        return true;
    }
    if (rockSet != 0 && rockSpawnCooldown-- == 0) {
        rockSpawnCooldown = Net::getRandomBelow(8) + 16;
        s32 rockID = getFreeRockSlot();
        if (rockID != -1) {
            spawnFallingRock(rockID);
            rockSet--;
        }
    }

    for (s32 i = 0; i < ROCK_COUNT; i++) {
        u16 bit = 1 << i;
        if (!(activeRocks & bit))
            continue;
        if (destroyedRocks & bit) {
            spawnBrokenRock(i);
            removeRock(i);
            if (hiddenRocks == ALL_ROCKS_GONE) {
                destroy(true);
                return true;
            }
            continue;
        }
        rockPositions[i].x += rockVelocities[i].x;
        rockPositions[i].y += rockVelocities[i].y;
        Vec3 place(rockPositions[i].x, rockPositions[i].y, ROCK_Z);
        if (bigRocks & bit)
            Particle::Handler::createBigRockSmoke(place.x, place.y, place.z);
        else
            Particle::Handler::createRockSmoke(place.x, place.y, place.z);
        if (bigRocks & bit)
            collisionMgr.init(this, &bottomSensorBig, NULL, NULL, NULL);
        else
            collisionMgr.init(this, &bottomSensorSmall, NULL, NULL, NULL);

        // The collision manager looks where the actor is.
        Vec3 crater = position;
        position.x = rockPositions[i].x;
        position.y = rockPositions[i].y;
        velocity.y = FALL_SPEED;
        collisionMgr.playerID = -1;
        CollisionMgr::Result result = collisionMgr.updateGroundCollision();
        if (result != CollisionMgr::NOTHING) {
            spawnBrokenRock(i);
            if (bigRocks & bit)
                Particle::Handler::createBigRockExplosion(place.x, place.y, place.z);
            else
                Particle::Handler::createRockExplosion(place.x, place.y, place.z);
            if (!(result & CollisionMgr::BRICK_HIT))
                SND::playSFX(SFX_ROCK_BREAKS, &place);
            removeRock(i);
            if (hiddenRocks == ALL_ROCKS_GONE) {
                destroy(true);
                return true;
            }
        }
        velocity.y = 0;
        position = crater;

        rockRotations[i].x += 0x80;
        rockRotations[i].z += 0x700;
        rockColliders[i].config.rect.x = rockPositions[i].x - position.x;
        rockColliders[i].config.rect.y = rockPositions[i].y - position.y;
        if (!(hiddenRocks & bit)
            && rockPositions[i].y < FX32(-32) - (Stage::cameraY[closestPlayerID] + Stage::cameraWidth[closestPlayerID])) {
            hiddenRocks |= bit;
            rockColliders[i].unlink();
        }
    }
    return true;
}

void VolcanoEruption::spawnFallingRock(s32 rockID)
{
    Player* player = Game::getPlayer(closestPlayerID);
    fx32 above;
    if (eruptionScaleSets[fallScalesSet][rockID] != 0) {
        bigRocks |= 1 << rockID;
        rockScales[rockID].x = FX32(1);
        rockScales[rockID].y = FX32(1);
        above = FX32(16);
    }
    else {
        rockScales[rockID].x = FX32(0.5);
        rockScales[rockID].y = FX32(0.5);
        above = FX32(8);
    }
    // Ahead of the player who runs.
    rockPositions[rockID].x = Stage::cameraX[closestPlayerID] + (player->velocity.x << 5)
                              + (fallOffsetFactors[fallSpreadSet][rockID] << 12);
#ifdef NSMB_PC
    rockPositions[rockID].x += PC_viewSide(closestPlayerID);
#endif
    rockPositions[rockID].y = above - Stage::cameraY[closestPlayerID];
    const StageActor* flag = (const StageActor*)ProcessManager::getNextObjectByObjectID(OBJECT_GOAL_FLAG, NULL);
    if (flag != NULL && viewID == flag->viewID && rockPositions[rockID].x > flag->position.x - FX32(32)) {
        skippedRocks |= 1 << rockID;
        return;
    }

    rockVelocities[rockID].x = 0;
    u32 speed = Net::getRandomBelow(3);
    if (bigRocks & 1 << rockID && speed == 2) {
        if (fastBigRocksCount != 0)
            fastBigRocksCount--;
        else
            speed = Net::getRandomBelow(4) != 0;
    }
    rockVelocities[rockID].y = fallVelocitiesY[speed];
    rockRotations[rockID].x = Net::getRandomBelow(16) << 12;
    rockRotations[rockID].y = Net::getRandomBelow(16) << 12;
    rockRotations[rockID].z = Net::getRandomBelow(16) << 12;
    rockDrawPriority[rockID] = OAM::PRIORITY_0;
    destroyedRocks &= ~(1 << rockID);
    activeRocks |= 1 << rockID;
    hiddenRocks &= ~(1 << rockID);

    ActiveCollider& collider = rockColliders[rockID];
    collider.init(this, acConfig, 0);
    collider.link();
    collider.config.rect.x = rockPositions[rockID].x - position.x;
    collider.config.rect.y = rockPositions[rockID].y - position.y;
    if (bigRocks & 1 << rockID) {
        collider.config.rect.halfWidth = FX32(8);
        collider.config.rect.halfHeight = FX32(8);
    }
    else {
        collider.config.rect.halfWidth = FX32(4);
        collider.config.rect.halfHeight = FX32(4);
    }
}

bool VolcanoEruption::waitState()
{
    if (updateStep == 0) {
        if (Stage::exclusiveFlag != 0) {
            destroy(true);
            return true;
        }
        Stage::exclusiveFlag++;
        cooldownA = REST_FRAMES;
        updateStep++;
    }
    else if (updateStep == -1) {
        Stage::exclusiveFlag--;
    }
    else if (cooldownA == 0) {
        switchState(&VolcanoEruption::rocksFallingState);
        return true;
    }
    return true;
}

bool VolcanoEruption::eruptState()
{
    if (updateStep == 0) {
        rockSpawnCooldown = 0;
        rockSet = Net::getRandomBelow(3);
        activeRocks = 0;
        hiddenRocks = ALL_ROCKS_GONE;
        bigRocks = 0;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    if (allRocksHidden()) {
        activeRocks = 0;
        switchState(&VolcanoEruption::waitState);
        return true;
    }
    if (rockSpawnCooldown-- == 0) {
        rockSpawnCooldown = Net::getRandomBelow(4) + 2;
        s32 rockID = getFreeRockSlot();
        if (rockID != -1 && rockID < ROCK_COUNT)
            spawnEruptingRock(rockID);
    }

    for (s32 i = 0; i < ROCK_COUNT; i++) {
        u16 bit = 1 << i;
        if (!(activeRocks & bit))
            continue;
        if (rockDrawPrioTimer[i] != 0) {
            rockDrawPrioTimer[i]--;
            if (rockDrawPrioTimer[i] == 0)
                rockDrawPriority[i] = OAM::PRIORITY_2;      // out of the crater: in front of the volcano
        }
        rockPositions[i].x += rockVelocities[i].x;
        rockPositions[i].y += rockVelocities[i].y;
        rockRotations[i].x += rockVelocities[i].x >> 2;
        rockScales[i].x += FX32(0.00390625);
        if (rockScales[i].x > FX32(0.5))
            rockScales[i].x = FX32(0.5);
        rockScales[i].y = rockScales[i].x;
        hiddenRocks &= ~bit;
        if (rockPositions[i].y - FX32(32) > -Stage::cameraY[closestPlayerID])
            hiddenRocks |= bit;
    }
    return true;
}

bool VolcanoEruption::skipRender()
{
    return activeRocks == hiddenRocks;
}

void VolcanoEruption::spawnEruptingRock(s32 rockID)
{
    fx32 size = Net::getRandomBelow(3) == 0 ? FX32(0.25) : FX32(0.125);
    rockScales[rockID].x = size;
    rockScales[rockID].y = size;
    rockPositions[rockID].x = position.x;
    rockPositions[rockID].y = position.y;
    rockVelocities[rockID].x = eruptionVelocitiesX[eruptionVelocitySets[rockSet][rockID]];
    rockVelocities[rockID].y = (Net::getRandomBelow(4) << 9) + FX32(2);
    rockRotations[rockID].x = Net::getRandomBelow(16) << 12;
    rockDrawPriority[rockID] = OAM::PRIORITY_3;
    rockDrawPrioTimer[rockID] = 8;
    activeRocks |= 1 << rockID;
    hiddenRocks &= ~(1 << rockID);
}

s32 VolcanoEruption::getFreeRockSlot() const
{
    for (s32 i = 0; i < ROCK_COUNT; i++) {
        if (!(activeRocks & 1 << i) && !(skippedRocks & 1 << i))
            return i;
    }
    return -1;
}

bool VolcanoEruption::updateState()
{
    if (!isSet(updateFunction))
        switchState(&VolcanoEruption::eruptState);
    return (this->*updateFunction)();
}

bool VolcanoEruption::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

Object* VolcanoEruption::construct()
{
    return new VolcanoEruption;
}
