// ov013
#include "Actors/Bowser.hpp"
#include "Actors/BowserFlame.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

// How Bowser comes into the stage, and what makes its three kinds different: functions, boxes, files.

enum {
    FILE_BONE0 = 0x4D2,                     // the pieces that Dry Bowser falls into
    FILE_BONE1,
    FILE_BONE2,
    FILE_BONE3,
    FILE_BONE4,
    FILE_BONE5,
    FILE_DRY_ANIMATION = 0x4D8,
    FILE_DRY_MODEL = 0x4D9,
    FILE_SKELETON_ANIMATION = 0x4DA,        // how the skeleton comes out of the lava
    FILE_ANIMATION = 0x576,
    FILE_MODEL = 0x577
};

#define ARENA_SCREEN_MASK 0xF00000          // whole screens of 256 pixels
#define ARENA_WIDTH FX32(132)
#define GRAVITY FX32(-0.1875)

const fx32 Bowser::normalScales[SIZE_COUNT] = { FX32(1.265625), FX32(1.6875) };
const s16 Bowser::facingAngles[2] = { 0x4000, -0x4000 };

const CollisionMgr::PointSensor Bowser::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Bowser::topSensor(CollisionMgr::SENSOR_DONT_MOVE, 0, FX32(72));
const CollisionMgr::PointSensor Bowser::sideSensor(CollisionMgr::SENSOR_POINT, FX32(16), FX32(8));

const AcConfig Bowser::bodyConfig = {
    { FX32(-5), FX32(22), FX32(13), FX32(22) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_FIREBALL), 0, damagePlayerCallback
};
const AcConfig Bowser::headConfig = {
    { FX32(7), 0, FX32(16), FX32(10) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_FIREBALL), 0, damagePlayerCallback
};
const AcConfig Bowser::giantBodyConfig = {
    { FX32(-8), FX32(29), FX32(18), FX32(29) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_FIREBALL), 0, damagePlayerCallback
};
const AcConfig Bowser::giantHeadConfig = {
    { FX32(14), 0, FX32(24), FX32(14) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_FIREBALL), 0, damagePlayerCallback
};

const ActorProfile Bowser::bowserProfile = { constructBowser, BOWSER_ID, 0x95, loadBowser };
const ActorProfile Bowser::dryBowserProfile = { constructDryBowser, DRY_BOWSER_ID, 0x96, loadDryBowser };
const ActorProfile Bowser::giantBowserProfile = { constructGiantBowser, GIANT_BOWSER_ID, 0x97, loadGiantBowser };

s8 Bowser::juniorStatus;
s8 Bowser::fightStatus;

s32 Bowser::onDestroy()
{
    bodyCollider.unlink();
    headCollider.unlink();
    setFightStatus(FIGHT_BOWSER_GONE);
    return 1;
}

void Bowser::onCleanupResources()
{
}

// While it hops with fire: below the mouth.
void Bowser::setGiantHopBody()
{
    bodyCollider.init(this, bodyConfig, LAYER_FRONT);
    bodyCollider.config.rect.x = mouth.x - position.x + FX32(18);
    bodyCollider.config.rect.y = mouth.y - position.y - FX32(26);
    bodyCollider.config.rect.halfWidth = FX32(20);
    bodyCollider.config.rect.halfHeight = FX32(34);
}

void Bowser::setNormalHopBody()
{
    bodyCollider.init(this, bodyConfig, LAYER_FRONT);
    bodyCollider.config.rect.x = mouth.x - position.x + FX32(18);
    bodyCollider.config.rect.y = mouth.y - position.y - FX32(18);
    bodyCollider.config.rect.halfWidth = FX32(14);
    bodyCollider.config.rect.halfHeight = FX32(28);
}

void Bowser::setGiantDashingBody()
{
    bodyCollider.init(this, bodyConfig, LAYER_FRONT);
    bodyCollider.config.rect.x = FX32(18) - giantBodyConfig.rect.x;
    bodyCollider.config.rect.y = giantBodyConfig.rect.y;
    bodyCollider.config.rect.halfWidth = giantBodyConfig.rect.halfWidth + FX32(9);
    bodyCollider.config.rect.halfHeight = giantBodyConfig.rect.halfHeight;
}

void Bowser::setNormalDashingBody()
{
    bodyCollider.init(this, bodyConfig, LAYER_FRONT);
    bodyCollider.config.rect.x = FX32(13) - bodyConfig.rect.x;
    bodyCollider.config.rect.y = bodyConfig.rect.y;
    bodyCollider.config.rect.halfWidth = bodyConfig.rect.halfWidth + FX32(5);
    bodyCollider.config.rect.halfHeight = bodyConfig.rect.halfHeight;
}

void Bowser::setGiantTurningBody()
{
    bodyCollider.init(this, giantHeadConfig, LAYER_FRONT);
    bodyCollider.config.rect.x = 0;
    bodyCollider.config.rect.y = FX32(27);
    bodyCollider.config.rect.halfWidth = FX32(22);
    bodyCollider.config.rect.halfHeight = FX32(27);
}

void Bowser::setNormalTurningBody()
{
    bodyCollider.init(this, giantHeadConfig, LAYER_FRONT);
    bodyCollider.config.rect.x = 0;
    bodyCollider.config.rect.y = FX32(20);
    bodyCollider.config.rect.halfWidth = FX32(20);
    bodyCollider.config.rect.halfHeight = FX32(20);
}

void Bowser::setGiantHead()
{
    headCollider.init(this, giantHeadConfig, LAYER_FRONT);
    FxRect& rect = headCollider.config.rect;
    if (rotation.y >= 0) {
        rect.x = mouth.x - position.x - giantHeadConfig.rect.x;
        rect.y = mouth.y - position.y + giantHeadConfig.rect.y;
    } else {
        rect.x = mouth.x - position.x + giantHeadConfig.rect.x;
        rect.y = mouth.y - position.y + giantHeadConfig.rect.y;
    }
    rect.halfWidth = FX32(22);
    rect.halfHeight = FX32(13);
}

void Bowser::setNormalHead()
{
    headCollider.init(this, headConfig, LAYER_FRONT);
    FxRect& rect = headCollider.config.rect;
    if (rotation.y >= 0) {
        rect.x = mouth.x - position.x - headConfig.rect.x;
        rect.y = mouth.y - position.y + headConfig.rect.y;
    } else {
        rect.x = mouth.x - position.x + headConfig.rect.x;
        rect.y = mouth.y - position.y + headConfig.rect.y;
    }
    rect.halfWidth = headConfig.rect.halfWidth;
    rect.halfHeight = headConfig.rect.halfHeight;
}

void Bowser::setGiantBody()
{
    bodyCollider.init(this, giantBodyConfig, LAYER_FRONT);
    if (rotation.y < 0)
        return;
    bodyCollider.config.rect.x = FX32(8) - giantBodyConfig.rect.x;
    bodyCollider.config.rect.y = giantBodyConfig.rect.y;
    bodyCollider.config.rect.halfWidth = giantBodyConfig.rect.halfWidth;
    bodyCollider.config.rect.halfHeight = giantBodyConfig.rect.halfHeight;
}

void Bowser::setNormalBody()
{
    bodyCollider.init(this, bodyConfig, LAYER_FRONT);
    if (rotation.y < 0)
        return;
    bodyCollider.config.rect.x = FX32(8) - bodyConfig.rect.x;
    bodyCollider.config.rect.y = bodyConfig.rect.y;
    bodyCollider.config.rect.halfWidth = bodyConfig.rect.halfWidth;
    bodyCollider.config.rect.halfHeight = bodyConfig.rect.halfHeight;
}

void Bowser::setArena()
{
    switch (kind) {
    case BOWSER:
    case DRY_BOWSER:
        arenaLeft = (position.x & ARENA_SCREEN_MASK) + FX32(64);
        arenaRight = arenaLeft + ARENA_WIDTH;
        arenaLeft -= FX32(4);
        arenaRight -= FX32(4);
        break;
    case GIANT_BOWSER:
        arenaLeft = (position.x & ARENA_SCREEN_MASK) + FX32(64);
        arenaRight = arenaLeft + ARENA_WIDTH;
        arenaLeft -= FX32(160);
        arenaRight -= FX32(144);
        break;
    }
}

void Bowser::beginFight()
{
    walkSide = 0;
    if (kind == GIANT_BOWSER)
        fireTimer = 24;
    else
        fireTimer = 1;
    jumpTimer = 2;
    throwTimer = 4;
    if (kind == GIANT_BOWSER)
        switchState(&Bowser::giantRoarState);
    else if (settings & SETTING_NO_ENTRANCE)
        switchToOtherSide();
    else
        switchState(&Bowser::waitState);
}

void Bowser::initSensors()
{
    sensors.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
}

void Bowser::facePlayer()
{
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = facingAngles[direction];
}

void Bowser::setKind()
{
    switch (id) {
    case BOWSER_ID:
        kind = BOWSER;
        size = SIZE_NORMAL;
        renderFunction = &Bowser::renderBowser;
        countActionTimers = &Bowser::countNormalTimers;
        chooseAction = &Bowser::chooseNormalAction;
        flameKind = FLAMES_NORMAL;
        spawnFlames = &Bowser::spawnFlame;
        checkJuniorBeaten = &Bowser::interruptNever;
        checkArenaEnd = &Bowser::checkNormalArenaEnd;
        hurtPlayer = &Bowser::hurtPlayerNormal;
        setBody = &Bowser::setNormalBody;
        setHead = &Bowser::setNormalHead;
        setTurningBody = &Bowser::setNormalTurningBody;
        setDashingBody = &Bowser::setNormalDashingBody;
        setHopBody = &Bowser::setNormalHopBody;
        makeSteps = &Bowser::makeHeavySteps;
        makeDashSteps = &Bowser::makeHeavyDashSteps;
        land = &Bowser::landBowser;
        break;
    case DRY_BOWSER_ID:
        kind = DRY_BOWSER;
        size = SIZE_NORMAL;
        renderFunction = &Bowser::renderDryBowser;
        countActionTimers = &Bowser::countDryTimers;
        chooseAction = &Bowser::chooseDryAction;
        flameKind = FLAMES_NORMAL;
        spawnFlames = &Bowser::spawnFlame;
        checkJuniorBeaten = &Bowser::interruptNever;
        checkArenaEnd = &Bowser::checkDryArenaEnd;
        hurtPlayer = &Bowser::hurtPlayerNormal;
        setBody = &Bowser::setNormalBody;
        setHead = &Bowser::setNormalHead;
        setTurningBody = &Bowser::setNormalTurningBody;
        setDashingBody = &Bowser::setNormalDashingBody;
        setHopBody = &Bowser::setNormalHopBody;
        makeSteps = &Bowser::makeDrySteps;
        makeDashSteps = &Bowser::makeDryDashSteps;
        land = &Bowser::landDry;
        break;
    case GIANT_BOWSER_ID:
        kind = GIANT_BOWSER;
        size = SIZE_GIANT;
        renderFunction = &Bowser::renderGiantBowser;
        countActionTimers = &Bowser::countGiantTimers;
        chooseAction = &Bowser::chooseGiantAction;
        flameKind = FLAMES_GIANT;
        spawnFlames = &Bowser::spawnGiantFlame;
        checkJuniorBeaten = &Bowser::interruptGiant;
        checkArenaEnd = &Bowser::checkGiantArenaEnd;
        hurtPlayer = &Bowser::hurtPlayerGiant;
        setBody = &Bowser::setGiantBody;
        setHead = &Bowser::setGiantHead;
        setTurningBody = &Bowser::setGiantTurningBody;
        setDashingBody = &Bowser::setGiantDashingBody;
        setHopBody = &Bowser::setGiantHopBody;
        makeSteps = &Bowser::makeHeavySteps;
        makeDashSteps = &Bowser::makeHeavyDashSteps;
        land = &Bowser::landGiant;
        break;
    }
}

// The giant one breathes a burst of flames, once, when Bowser Jr. is beaten.
bool Bowser::interruptGiant()
{
    if (!isJuniorBeaten())
        return false;
    switchState(&Bowser::burstState);
    checkJuniorBeaten = &Bowser::interruptNever;
    return true;
}

bool Bowser::interruptNever()
{
    return false;
}

void Bowser::countGiantTimers()
{
    jumpTimer = 16;                         // it never jumps
    if (fireTimer > 0)
        fireTimer--;
}

void Bowser::countDryTimers()
{
    if (jumpTimer <= 0 || fireTimer <= 0 || throwTimer <= 0)
        return;
    fireTimer--;
    jumpTimer--;
    throwTimer--;
}

s32 Bowser::onCreate()
{
    static const s32 heapSizes[KIND_COUNT] = { 0x100, 0xC0, 0xC0 };
    setKind();
    if (!prepareResourcesSafe(heapSizes[kind], Memory::gameHeapPtr))
        return 0;
    facePlayer();
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    initSensors();
    (this->*setBody)();
    bodyCollider.link();
    (this->*setHead)();
    headCollider.link();
    stop();
    accelV = GRAVITY;
    targetVelocity.x = FX32(4);
    targetVelocity.y = FX32(-8);
    targetVelocity.z = 0;
    shudderTimer = -1;
    flashing = false;
    keepsInView = false;
    shellHitsLeft = 3;
    touchTimer = 0;
    squashingPlayer = NULL;
    wantedNodes = 0;
    flashTimer = 0;
    hitPoints = kind == GIANT_BOWSER ? 30 : 9;
    setArena();
    scale.x = normalScales[size];
    scale.y = normalScales[size];
    scale.z = normalScales[size];
    bridgeGone = false;
    fallStatus = NOT_BEATEN;
    beginFight();
    setJuniorStatus(JUNIOR_FIGHTS);
    setFightStatus(FIGHT_ON);
    model.setCommandCallback(modelCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
    model.setOwner(this);
    collisionType = COLLISION_UNK1;
    forceUpdate = true;
    return 1;
}

bool Bowser::onPrepareResources()
{
    static const u32 boneFiles[BONE_MODEL_COUNT] = {
        FILE_BONE0, FILE_BONE1, FILE_BONE2, FILE_BONE3, FILE_BONE4, FILE_BONE5
    };
    switch (kind) {
    case BOWSER: {
        void* modelFile = FS::Cache::getFile(FILE_MODEL);
        if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
            return false;
        void* skeletonFile = FS::Cache::getFile(FILE_DRY_MODEL);
        if (!skeleton.create(skeletonFile, FS::Cache::getFile(FILE_SKELETON_ANIMATION), 0, 0, 0))
            return false;
        break;
    }
    case DRY_BOWSER: {
        void* modelFile = FS::Cache::getFile(FILE_DRY_MODEL);
        if (!model.create(modelFile, FS::Cache::getFile(FILE_DRY_ANIMATION), 0, 0, 0))
            return false;
        for (s32 i = 0; i < BONE_MODEL_COUNT; i++) {
            if (!boneModels[i].create(FS::Cache::getFile(boneFiles[i]), 0, 0))
                return false;
        }
        break;
    }
    case GIANT_BOWSER: {
        void* modelFile = FS::Cache::getFile(FILE_MODEL);
        if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
            return false;
        break;
    }
    }
    return true;
}

bool Bowser::loadGiantBowser()
{
    BowserFlame::loadGiantResources();
    FS::Cache::loadFileToOverlay(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

bool Bowser::loadDryBowser()
{
    BowserFlame::loadResources();
    FS::Cache::loadFileToOverlay(FILE_DRY_MODEL, false);
    FS::Cache::loadFile(FILE_DRY_ANIMATION, false);
    FS::Cache::loadFileToOverlay(FILE_BONE0, false);
    FS::Cache::loadFileToOverlay(FILE_BONE1, false);
    FS::Cache::loadFileToOverlay(FILE_BONE2, false);
    FS::Cache::loadFileToOverlay(FILE_BONE3, false);
    FS::Cache::loadFileToOverlay(FILE_BONE4, false);
    FS::Cache::loadFileToOverlay(FILE_BONE5, false);
    return true;
}

bool Bowser::loadBowser()
{
    BowserFlame::loadResources();
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFileToOverlay(FILE_DRY_MODEL, false);
    FS::Cache::loadFileToOverlay(FILE_SKELETON_ANIMATION, false);
    return true;
}

s32 Bowser::getFightStatus()
{
    return fightStatus;
}

void Bowser::setFightStatus(s32 status)
{
    fightStatus = status;
}

bool Bowser::isJuniorBeaten()
{
    return juniorStatus == JUNIOR_BEATEN;
}

s32 Bowser::getJuniorStatus()
{
    return juniorStatus;
}

void Bowser::setJuniorStatus(s32 status)
{
    juniorStatus = status;
}

Object* Bowser::constructGiantBowser()
{
    return new Bowser;
}

Bowser::Piece::Piece()
{
}

Bowser::Piece::~Piece()
{
}

Object* Bowser::constructDryBowser()
{
    return new Bowser;
}

Object* Bowser::constructBowser()
{
    return new Bowser;
}
