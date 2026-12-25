// ov120
#include "Actors/Skewer.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_SKEWER = 0x554 };

enum {
    OBJECT_SKEWER_DOWN = 0xD8,
    OBJECT_SKEWER_UP,
    OBJECT_SKEWER_LEFT,
    OBJECT_SKEWER_RIGHT,
    OBJECT_DISTANCED_SKEWER_DOWN,
    OBJECT_DISTANCED_SKEWER_UP,
    OBJECT_DISTANCED_SKEWER_LEFT,
    OBJECT_DISTANCED_SKEWER_RIGHT
};

enum { SFX_SKEWER_HIT = 0x8A };
enum { SHAKE_SKEWER = 4 };                  // of ViewShaker
enum { SPLASH_1 = 0x110, SPLASH_2 = 0x111 };        // particles
enum { RIPPLE_OUT = 2, RIPPLE_IN = 3 };

enum { RETRACT_TIME_REGULAR = 110, RETRACT_TIME_FAST = 27, RETRACT_TIME_SLOW = 200 };

#define WAY FX32(256)                       // from in to out
#define MODEL_OFFSET FX32(224)              // the model's middle is behind its tip

#define SKEWER_AC_CONFIG(x, y, halfWidth, halfHeight) { \
    { x, y, halfWidth, halfHeight }, GROUP_ENTITY, ATTACK_NONE, \
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), 0, 0, \
    StageEntity::damagePlayerCallback }

const AcConfig Skewer::downTipAcConfig = SKEWER_AC_CONFIG(0, FX32(8), FX32(24), FX32(8));
const AcConfig Skewer::upPillarAcConfig = SKEWER_AC_CONFIG(0, FX32(-224), FX32(29), FX32(208));
const AcConfig Skewer::upTipAcConfig = SKEWER_AC_CONFIG(0, FX32(-8), FX32(24), FX32(8));
const AcConfig Skewer::leftPillarAcConfig = SKEWER_AC_CONFIG(FX32(224), 0, FX32(208), FX32(29));
const AcConfig Skewer::leftTipAcConfig = SKEWER_AC_CONFIG(FX32(8), 0, FX32(8), FX32(8));
const AcConfig Skewer::downPillarAcConfig = SKEWER_AC_CONFIG(0, FX32(224), FX32(29), FX32(208));
const AcConfig Skewer::rightPillarAcConfig = SKEWER_AC_CONFIG(FX32(-224), 0, FX32(208), FX32(29));
const AcConfig Skewer::rightTipAcConfig = SKEWER_AC_CONFIG(FX32(-8), 0, FX32(8), FX32(8));

const s16 Skewer::distanceTableFast[EXPAND_TIME_FAST] = {
    8, 15, 23, 32, 40, 49, 58, 67, 77, 86, 96, 107, 117, 128, 139, 150, 162, 173, 185, 198, 210, 223, 236, 249, 256,
    256, 256
};
const s16 Skewer::distanceTableRegular[EXPAND_TIME_REGULAR] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 16, 17, 19, 21, 25, 29, 34, 41, 48, 55, 64, 74, 84, 94,
    104, 114, 124, 134, 144, 154, 164, 174, 184, 194, 204, 214, 224, 234, 244, 254, 256, 256
};
const s16 Skewer::distanceTableSlow[EXPAND_TIME_SLOW] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 17, 17, 18, 19,
    21, 22, 24, 26, 28, 30, 33, 36, 39, 42, 45, 48, 51, 54, 57, 60, 63, 66, 69, 72, 75, 78, 81, 84, 87, 90, 93, 96,
    99, 102, 105, 108, 111, 114, 117, 120, 123, 126, 129, 132, 135, 138, 141, 144, 147, 150, 153, 156, 159, 162,
    165, 168, 171, 174, 177, 180, 183, 186, 189, 192, 195, 198, 201, 204, 207, 210, 213, 216, 219, 222, 225, 228,
    231, 234, 237, 240, 243, 246, 249, 252, 255, 256
};

const FxRect Skewer::boundingRectangles[DIRECTION_COUNT] = {
    { 0, FX32(224), FX32(32), FX32(448) },
    { 0, FX32(-224), FX32(32), FX32(448) },
    { FX32(224), 0, FX32(448), FX32(32) },
    { FX32(-224), 0, FX32(448), FX32(32) }
};

u32 Skewer::syncTimer = 0xFFFFFFFF;
bool SkewerMgr::frameLocked;
SkewerMgr SkewerMgr::managers[Skewer::SPEED_COUNT];

const ActorProfile DistancedSkewerLeft::profile = {
    DistancedSkewerLeft::construct, OBJECT_DISTANCED_SKEWER_LEFT, 0x10E, Skewer::loadResources
};
const ActorProfile DistancedSkewerRight::profile = {
    DistancedSkewerRight::construct, OBJECT_DISTANCED_SKEWER_RIGHT, 0x10F, Skewer::loadResources
};
const ActorProfile DistancedSkewerUp::profile = {
    DistancedSkewerUp::construct, OBJECT_DISTANCED_SKEWER_UP, 0x10D, Skewer::loadResources
};
const ActorProfile DistancedSkewerDown::profile = {
    DistancedSkewerDown::construct, OBJECT_DISTANCED_SKEWER_DOWN, 0x10C, Skewer::loadResources
};
const ActorProfile SkewerUp::profile = { SkewerUp::construct, OBJECT_SKEWER_UP, 0x109, Skewer::loadResources };
const ActorProfile SkewerLeft::profile = { SkewerLeft::construct, OBJECT_SKEWER_LEFT, 0x10A, Skewer::loadResources };
const ActorProfile SkewerRight::profile = { SkewerRight::construct, OBJECT_SKEWER_RIGHT, 0x10B, Skewer::loadResources };
const ActorProfile SkewerDown::profile = { SkewerDown::construct, OBJECT_SKEWER_DOWN, 0x108, Skewer::loadResources };

Skewer::~Skewer()
{
}

bool Skewer::playerCollision(ActiveCollider& self, ActiveCollider& other)
{
    return false;
}

s32 Skewer::onDestroy()
{
    SkewerMgr::managers[speed].unlink(this);
    pillarCollider.unlink();
    tipCollider.unlink();
    return 1;
}

void Skewer::onCleanupResources()
{
}

s32 Skewer::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    switch (pillarDirection) {
    case DOWN:
        place.y += MODEL_OFFSET;
        angle.z = 0;
        break;
    case UP:
        place.y -= MODEL_OFFSET;
        angle.z = -0x8000;
        break;
    case LEFT:
        place.x += MODEL_OFFSET;
        angle.z = -0x4000;
        break;
    case RIGHT:
        place.x -= MODEL_OFFSET;
        angle.z = 0x4000;
        break;
    }
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

u32 Skewer::getSkewerCount()
{
    u32 count = 0;
    for (s32 i = 0; i < SPEED_COUNT; i++)
        count += SkewerMgr::managers[i].count;
    return count;
}

void Skewer::programStart()
{
    if ((settings & SETTING_TIMING) >> 24 == TIMING_STARTS_EXPANDED) {
        independentTimer = expandDelay + expandDuration;
    } else if (settings & SETTING_WAITS) {
        syncTimerOffset = 0;
        independentTimer = 0;
    } else {
        syncTimerOffset = expandDelay;
        independentTimer = expandDelay;
    }
}

void Skewer::prepareCollision()
{
    // The tip is a trapezoid.
    switch (pillarDirection) {
    case DOWN:
        pillarCollider.init(this, downPillarAcConfig, 0);
        tipCollider.init(this, downTipAcConfig, 0);
        tipCollider.shape = ActiveCollider::TRAPEZOID_V;
        tipCollider.trapV.topLeft = FX32(-16);
        tipCollider.trapV.topRight = FX32(16);
        tipCollider.trapV.bottomLeft = FX32(-1);
        tipCollider.trapV.bottomRight = FX32(1);
        break;
    case UP:
        pillarCollider.init(this, upPillarAcConfig, 0);
        tipCollider.init(this, upTipAcConfig, 0);
        tipCollider.shape = ActiveCollider::TRAPEZOID_V;
        tipCollider.trapV.topLeft = FX32(-1);
        tipCollider.trapV.topRight = FX32(1);
        tipCollider.trapV.bottomLeft = FX32(-16);
        tipCollider.trapV.bottomRight = FX32(16);
        break;
    case LEFT:
        pillarCollider.init(this, leftPillarAcConfig, 0);
        tipCollider.init(this, leftTipAcConfig, 0);
        tipCollider.shape = ActiveCollider::TRAPEZOID_H;
        tipCollider.trapH.leftTop = FX32(1);
        tipCollider.trapH.leftBottom = FX32(-1);
        tipCollider.trapH.rightTop = FX32(16);
        tipCollider.trapH.rightBottom = FX32(-16);
        break;
    case RIGHT:
        pillarCollider.init(this, rightPillarAcConfig, 0);
        tipCollider.init(this, rightTipAcConfig, 0);
        tipCollider.shape = ActiveCollider::TRAPEZOID_H;
        tipCollider.trapH.leftTop = FX32(16);
        tipCollider.trapH.leftBottom = FX32(-16);
        tipCollider.trapH.rightTop = FX32(1);
        tipCollider.trapH.rightBottom = FX32(-1);
        break;
    }
    pillarCollider.layerID = layerFlag[(settings & SETTING_BEHIND) >> 31];
    tipCollider.layerID = layerFlag[(settings & SETTING_BEHIND) >> 31];
    pillarCollider.link();
    tipCollider.link();
}

void Skewer::installStates()
{
    static const MovementProgram expandPrograms[SPEED_COUNT] = {
        { EXPAND_TIME_REGULAR, &Skewer::expandingRegular },
        { EXPAND_TIME_FAST, &Skewer::expandingFast },
        { EXPAND_TIME_SLOW, &Skewer::expandingSlow }
    };
    static const MovementProgram retractPrograms[SPEED_COUNT] = {
        { RETRACT_TIME_REGULAR, &Skewer::retractingRegular },
        { RETRACT_TIME_FAST, &Skewer::retractingFast },
        { RETRACT_TIME_SLOW, &Skewer::retractingSlow }
    };
    expandDuration = expandPrograms[speed].duration;
    expandFormula = expandPrograms[speed].formula;
    retractDuration = retractPrograms[speed].duration;
    retractFormula = retractPrograms[speed].formula;
}

s32 Skewer::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    switch (id) {
    case OBJECT_SKEWER_DOWN:
        distanced = false;
        pillarDirection = DOWN;
        break;
    case OBJECT_SKEWER_UP:
        distanced = false;
        pillarDirection = UP;
        break;
    case OBJECT_SKEWER_LEFT:
        distanced = false;
        pillarDirection = LEFT;
        break;
    case OBJECT_SKEWER_RIGHT:
        distanced = false;
        pillarDirection = RIGHT;
        break;
    case OBJECT_DISTANCED_SKEWER_DOWN:
        distanced = true;
        pillarDirection = DOWN;
        break;
    case OBJECT_DISTANCED_SKEWER_UP:
        distanced = true;
        pillarDirection = UP;
        break;
    case OBJECT_DISTANCED_SKEWER_LEFT:
        distanced = true;
        pillarDirection = LEFT;
        break;
    case OBJECT_DISTANCED_SKEWER_RIGHT:
        distanced = true;
        pillarDirection = RIGHT;
        break;
    }
    speed = (settings & SETTING_SPEED) >> 28;
    SkewerMgr::managers[speed].link(this);
    if (pillarDirection == DOWN || pillarDirection == UP)
        originPos = position.y;
    else if (pillarDirection == LEFT || pillarDirection == RIGHT)
        originPos = position.x;
    if (settings & SETTING_BEHIND)
        position.z = FX32(-384);
    else
        position.z = FX32(128);
    position.z += getSkewerCount() * FX32(0.0625);      // each a little farther to the front than the last one

    expandDelay = (settings & SETTING_EXPAND_DELAY) >> 12;
    if (distanced)
        expandDelay = (u8)expandDelay;
    retractDelay = settings & SETTING_RETRACT_DELAY;
    if (distanced)
        retractDelay = (u8)retractDelay;
    installStates();
    programStart();
    prepareCollision();
    submerged = position.y <= Stage::liquidPosition[Game::localPlayerID];
    collisionType = COLLISION_UNK1;
    return 1;
}

bool Skewer::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_SKEWER), 0, 0);
}

bool Skewer::loadResources()
{
    FS::Cache::loadFile(FILE_SKEWER, false);
    return true;
}

bool Skewer::updateMain()
{
    u32 timer = Game::actorTimer;
    if (timer != syncTimer) {
        SkewerMgr::synchronize(0);
        syncTimer = timer;
    }
    destroyInactive(0);
    return true;
}

Skewer::Step Skewer::getStepInfo(u32& stepTime, bool& reachedPeak, u32 timer) const
{
    u32 starts[STEP_COUNT + 1];
    starts[STEP_RETRACTED] = 0;
    starts[STEP_EXPANDING] = expandDelay;
    starts[STEP_EXPANDED] = starts[STEP_EXPANDING] + expandDuration;
    starts[STEP_RETRACTING] = starts[STEP_EXPANDED] + retractDelay;
    starts[STEP_COUNT] = starts[STEP_RETRACTING] + retractDuration;
    reachedPeak = false;
    if (timer == starts[STEP_EXPANDED])
        reachedPeak = true;
    for (s32 step = 0; step < STEP_COUNT; step++) {
        if (timer >= starts[step] && timer < starts[step + 1]) {
            stepTime = timer - starts[step];
            return (Step)step;
        }
    }
    return STEP_INVALID;
}

void Skewer::onReachedPeak()
{
    ViewShaker::start(SHAKE_SKEWER, viewID);
    if (!SkewerMgr::isFrameUnlocked())
        return;
    fx32 z = position.z;
    fx32 y = Stage::getCameraCenterY(0);
    Vec3 place(Stage::getCameraCenterX(0), y, z);
    SND::playSFX(SFX_SKEWER_HIT, &place);
    SkewerMgr::lockFrame();
}

fx32 Skewer::retractingSlow(u32 time)
{
    return WAY - WAY / (s32)retractDuration * time;
}

fx32 Skewer::retractingFast(u32 time)
{
    return WAY - FX32(distanceTableFast[time]);
}

fx32 Skewer::retractingRegular(u32 time)
{
    return WAY - WAY / (s32)retractDuration * time;
}

fx32 Skewer::expandingSlow(u32 time)
{
    return FX32(distanceTableSlow[time]);
}

fx32 Skewer::expandingFast(u32 time)
{
    return FX32(distanceTableFast[time]);
}

fx32 Skewer::expandingRegular(u32 time)
{
    return FX32(distanceTableRegular[time]);
}

void Skewer::update()
{
    u32 period = retractDuration + expandDelay + expandDuration + retractDelay;
    u32 timer;
    if ((settings & SETTING_TIMING) >> 24 == TIMING_SYNCHRONIZED) {
        timer = (syncTimerOffset + Game::actorTimer - SkewerMgr::managers[speed].startTimer) % period;
    } else {
        independentTimer++;
        independentTimer %= period;
        timer = independentTimer;
    }

    u32 stepTime = 0;
    bool reachedPeak = false;
    Step step = getStepInfo(stepTime, reachedPeak, timer);
    fx32 distance;
    switch (step) {
    case STEP_RETRACTED:
        distance = 0;
        break;
    case STEP_EXPANDING:
        distance = (this->*expandFormula)(stepTime);
        break;
    case STEP_EXPANDED:
        distance = WAY;
        break;
    case STEP_RETRACTING:
        distance = (this->*retractFormula)(stepTime);
        break;
    case STEP_INVALID:
        return;
    }
    if (reachedPeak)
        onReachedPeak();
    if (distanced) {
        switch ((settings & SETTING_DISTANCE) >> 20) {
        case DISTANCE_7_TILES:
            distance = distance * 7 / 16;
            break;
        case DISTANCE_14_TILES:
            distance = distance * 14 / 16;
            break;
        case DISTANCE_10_TILES:
            distance = distance * 10 / 16;
            break;
        }
    }
    switch (pillarDirection) {
    case DOWN:
        position.y = originPos - distance;
        break;
    case UP:
        position.y = originPos + distance;
        break;
    case LEFT:
        position.x = originPos - distance;
        break;
    case RIGHT:
        position.x = originPos + distance;
        break;
    }

    fx32 surface = Stage::liquidPosition[Game::localPlayerID];
    s8 nowSubmerged = position.y <= surface;
    if (submerged == nowSubmerged)
        return;
    Vec3 place(position.x, surface, FX32(512));
    SND::playSFX(SFX_SPLASH, &position);
    if (nowSubmerged) {
        Particle::Handler::createParticle(SPLASH_1, place);
        Particle::Handler::createParticle(SPLASH_2, place);
        Liquid::addRipple(position.x, RIPPLE_IN);
    } else {
        Liquid::addRipple(position.x, RIPPLE_OUT);
    }
    submerged = nowSubmerged;
}

bool Skewer::isInCamera() const
{
    FxRect box = boundingRectangles[pillarDirection];
    return !Stage::isOutsideCamera(position, box, getClosestPlayer(NULL, NULL)->linkedPlayerID);
}

bool SkewerMgr::synchronize(u32 unused)
{
    unlockFrame();
    for (s32 i = 0; i < Skewer::SPEED_COUNT; i++) {
        SkewerMgr& manager = managers[i];
        if (manager.count != 0) {
            if (!manager.active)
                manager.tryActivate();
            else
                manager.updateList();
        }
    }
    return true;
}

bool SkewerMgr::unlink(Skewer* skewer)
{
    for (s32 i = 0; i < SKEWERS_MAX; i++) {
        if (list[i] == skewer) {
            list[i] = NULL;
            count--;
            if (count == 0)
                active = false;
            return true;
        }
    }
    return false;
}

bool SkewerMgr::link(Skewer* skewer)
{
    if (count >= SKEWERS_MAX)
        return false;
    if (count == 0)
        startTimer = Game::actorTimer;
    for (s32 i = 0; i < SKEWERS_MAX; i++) {
        if (list[i] == NULL) {
            list[i] = skewer;
            count++;
            return true;
        }
    }
    return false;
}

void SkewerMgr::tryActivate()
{
    for (s32 i = 0; i < SKEWERS_MAX; i++) {
        if (list[i] != NULL && list[i]->isInCamera()) {
            startTimer = Game::actorTimer;
            active = true;
            return;
        }
    }
}

void SkewerMgr::updateList()
{
    for (s32 i = 0; i < SKEWERS_MAX; i++) {
        if (list[i] != NULL)
            list[i]->update();
    }
}

bool SkewerMgr::isFrameUnlocked()
{
    return !frameLocked;
}

void SkewerMgr::lockFrame()
{
    frameLocked = true;
}

void SkewerMgr::unlockFrame()
{
    frameLocked = false;
}

SkewerMgr::~SkewerMgr()
{
}

SkewerMgr::SkewerMgr()
{
    count = 0;
    startTimer = 0;
    active = false;
    for (s32 i = 0; i < SKEWERS_MAX; i++)
        list[i] = NULL;
}

Object* DistancedSkewerRight::construct()
{
    return new Skewer;
}

Object* DistancedSkewerLeft::construct()
{
    return new Skewer;
}

Object* DistancedSkewerUp::construct()
{
    return new Skewer;
}

Object* DistancedSkewerDown::construct()
{
    return new Skewer;
}

Object* SkewerRight::construct()
{
    return new Skewer;
}

Object* SkewerLeft::construct()
{
    return new Skewer;
}

Object* SkewerUp::construct()
{
    return new Skewer;
}

Object* SkewerDown::construct()
{
    return new Skewer;
}
