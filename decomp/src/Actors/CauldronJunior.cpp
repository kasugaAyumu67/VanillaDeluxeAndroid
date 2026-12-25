// ov043
#include "Actors/CauldronJunior.hpp"
#include "Actors/BossSwitch.hpp"
#include "Actors/Bowser.hpp"
#include "Actors/BowserJr.hpp"
#include "Actors/Peach.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageView.hpp"
#include "Game/StageZoom.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BONE_1 = 0x4D3,
    FILE_BONE_2,
    FILE_BONE_3,
    FILE_BONE_4,
    FILE_BONE_5,
    FILE_JUNIOR_MODEL = 0x573,
    FILE_JUNIOR_BIB = 0x574,
    FILE_JUNIOR_ANIMATION = 0x580,
    FILE_CAULDRON_ANIMATION = 0x5B9,
    FILE_CAULDRON_MODEL = 0x5BA
};

enum {
    SFX_CAULDRON_JUMPS = 0x172,             // the trampoline's
    SFX_THROWS_BONES = 0x1A6,
    SFX_BONES_FALL_IN = 0x1A7,
    SFX_CAULDRON_RATTLES = 0x1A8,
    SFX_CAULDRON_BREAKS = 0x1A9,
    SFX_CAULDRON_SWELLS = 0x1AA
};

enum {                                      // in the boss's file
    PARTICLE_BREAK_FIRST = 0,
    PARTICLE_BREAK_LAST = 6,
    PARTICLE_MUCH_STEAM = 0xF,
    PARTICLE_STEAM = 0x10,
    PARTICLE_SPLASH_1 = 0x23,
    PARTICLE_SPLASH_2 = 0x24,
    PARTICLE_FIRE_1 = 0x25,
    PARTICLE_FIRE_2 = 0x26
};

enum { SHAKE_CAULDRON = 7 };                // of ViewShaker

enum { NODE_BREW = 1 };                     // of the cauldron

enum { GIANT_BOWSER_SETTINGS = 1 };

enum {
    WIGGLE_PAUSE = 60,                      // frames between two bones
    WIGGLE_OVER = 99
};

enum {                                      // frames of the animations
    FRAME_CAULDRON_RATTLES = 10,
    FRAME_CAULDRON_BOILS = 27,
    FRAME_CAULDRON_SWELLS = 35,
    FRAME_CAULDRON_STILL = 14,
    FRAME_JUNIOR_THROWS = 18,
    FRAME_JUNIOR_THREW = 40,
    FRAME_JUNIOR_BIB_UP = 9,
    FRAME_JUNIOR_JUMPS_IN = 36
};

enum {
    NOTICE_FRAMES = 20,                     // then he laughs
    BOIL_ROUNDS = 10,
    MUCH_STEAM_TIME = 240
};

#define ANIMATION_SPEED FX32(0.5)
#define PLAYER_DISTANCE 160                 // pixels: from there on it begins

#define CAULDRON_Z FX32(256)
#define JUNIOR_Z FX32(192)
#define BONE_Z FX32(128)
#define FIGHT_Z FX32(128)

const u8 CauldronJunior::wiggleCounts[4] = { 11, 7, 11 };
const u8 CauldronJunior::wiggleTimes[4] = { 4, 4, 3 };
const s16 CauldronJunior::wiggleAngles[4] = { 0x400, 0x400, 0x200 };
const s16 CauldronJunior::wiggleMiddles[4] = { 0, 0, 0x4000 };
const u8 CauldronJunior::boneModelIDs[CAULDRON_BONE_COUNT] = { 2, 0, 4, 0, 1, 3, 1 };
const CollisionMgr::PointSensor CauldronJunior::bottomSensor(CollisionMgr::SENSOR_POINT, 0, FX32(-8));
const fx32 CauldronJunior::throwHeights[CAULDRON_BONE_COUNT] = {
    FX32(96), FX32(76), FX32(80), FX32(56), FX32(64), FX32(52), FX32(72)
};
const s32 CauldronJunior::throwDurations[CAULDRON_BONE_COUNT + 1] = { 60, 50, 40, 52, 38, 45, 42, 48 };
const s16 CauldronJunior::boneAngles[CAULDRON_BONE_COUNT][3] = {
    { 0, -0x2000, 0 }, { 0, -0x2000, 0 }, { 0x4000, -0x4000, 0 }, { 0, -0x2000, 0 },
    { 0, -0x2000, 0 }, { 0, -0x2000, 0 }, { 0, -0x2000, 0 }
};
const VecFx32 CauldronJunior::boneOffsets[CAULDRON_BONE_COUNT] = {
    { FX32(44), FX32(8), FX32(48) }, { FX32(28), FX32(4), FX32(32) }, { FX32(32), FX32(16), FX32(16) },
    { FX32(24), FX32(8), 0 }, { FX32(16), FX32(8), FX32(48) }, { FX32(4), FX32(4), FX32(16) }, { FX32(12), FX32(8), 0 }
};

const ActorProfile CauldronJunior::profile = { construct, CAULDRON_JUNIOR_ID, 0x86, loadResources };

static inline Peach* getPeach()
{
    return static_cast<Peach*>(ProcessManager::getNextObjectByObjectID(Peach::PEACH_ID, NULL));
}

static inline EventIDs getSwitchEvents()
{
    return static_cast<BossSwitch*>(ProcessManager::getNextObjectByObjectID(BossSwitch::BOSS_SWITCH_ID, NULL))->events;
}

// The picture stays in the room.
static inline void stopCamera()
{
    Rectangle<fx32> zone;
    StageZone::get(0, &zone);
    fx32 right = zone.x + zone.width;
    Stage::stageLayout->stopCamera((s16)(zone.x >> 12), CAMERA_LEFT);
    Stage::stageLayout->stopCamera((s16)(right >> 12), CAMERA_RIGHT);
}

bool BoneThrow::update(Vec3& position, s32 bone)
{
    if (frames[bone] >= durations[bone])
        return true;
    frames[bone]++;
    s32 frame = frames[bone];
    fx32 height = FX_Mul(curvatures[bone], (frame * (durations[bone] - frame)) << 12);
    Math::step(position.x, target.x, stepsX[bone]);
    position.y -= heights[bone];
    Math::step(position.y, target.y, stepsY[bone]);
    position.y += height;
    heights[bone] = height;
    return false;
}

void BoneThrow::start(const Vec3& target_, const Vec3& position, s32 bone, fx32 height, s32 duration)
{
    Vec3 distance = Vec3::sub(target_, position);
    target = target_;
    frames[bone] = 0;
    heights[bone] = 0;
    durations[bone] = duration;
    curvatures[bone] = FX_Div(height << 3, (durations[bone] * durations[bone]) << 12) >> 1;
    fx32 time = durations[bone] << 12;
    fx32 stepY = FX_Div(distance.y, time);
    stepsY[bone] = MATH_ABS(stepY);
    fx32 stepX = FX_Div(distance.x, time);
    stepsX[bone] = MATH_ABS(stepX);
}

BoneThrow::~BoneThrow()
{
}

BoneThrow::BoneThrow()
{
}

static inline void drawModel(Model& model, const Vec3& position, const Vec3s& rotation, const Vec3& scale)
{
    Vec3 place = position;
    Vec3s angles = rotation;
    StageActor::wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model.drawAt(Game::modelMatrix, &scale);
}

inline void CauldronJunior::updateFire()
{
    fireEmitters[0] = Particle::Handler::runEmitterBoss(fireEmitters[0], PARTICLE_FIRE_1, position, NULL, NULL, NULL, NULL);
    fireEmitters[1] = Particle::Handler::runEmitterBoss(fireEmitters[1], PARTICLE_FIRE_2, position, NULL, NULL, NULL, NULL);
}

inline void CauldronJunior::updateSteam(u32 particleID)
{
    steamEmitter = Particle::Handler::runEmitterBoss(steamEmitter, particleID, brewPosition, NULL, NULL, NULL, NULL);
}

s32 CauldronJunior::onRender()
{
    if (!cauldronBroken) {
        drawModel(cauldronModel, position, rotation, scale);
        updateBrewPosition();
    }
    drawModel(juniorModel, juniorPosition, juniorRotation, juniorScale);
    if (bonesVisible) {
        Vec3 boneScale(FX32(1), FX32(1), FX32(1));
        for (s32 i = 0; i < CAULDRON_BONE_COUNT; i++)
            drawModel(boneModels[boneModelIDs[i]], bonePositions[i], boneRotations[i], boneScale);
    }
    return 1;
}

void CauldronJunior::updateBrewPosition()
{
    MtxFx43 matrix;
    cauldronModel.getNodeMatrix(NODE_BREW, &matrix);
    VecFx32 origin = { 0, 0, 0 };
    MTX_MultVec43(&origin, &matrix, &brewPosition);
}

s32 CauldronJunior::onCreate()
{
    if (!prepareResourcesSafe(0xE0, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = CAULDRON_Z;
    juniorPosition = position;
    juniorPosition.z = JUNIOR_Z;
    juniorPosition.x -= FX32(80);
    juniorRotation.y = directionalRotationY[LEFT];
    juniorScale.x = FX32(1);
    juniorScale.y = FX32(1);
    juniorScale.z = FX32(1);
    bibFrame = BIB_DOWN;
    bibAnimation.setFrame(bibFrame);
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);

    for (s32 i = 0; i < CAULDRON_BONE_COUNT; i++) {
        bonePositions[i].x = juniorPosition.x;
        bonePositions[i].y = juniorPosition.y;
        bonePositions[i].z = juniorPosition.z;
        bonePositions[i].x -= boneOffsets[i].x;
        bonePositions[i].y += boneOffsets[i].y;
        bonePositions[i].z = boneOffsets[i].z + BONE_Z;
        boneRotations[i].x = boneAngles[i][0];
        boneRotations[i].y = boneAngles[i][1];
        boneRotations[i].z = boneAngles[i][2];
    }
    cauldronBroken = false;
    bonesVisible = true;
    steamEmitter = 0;
    fireEmitters[0] = 0;
    fireEmitters[1] = 0;
    forceUpdate = true;
    collisionType = COLLISION_UNK1;
    switchState(&CauldronJunior::waitState, 0);
    return 1;
}

bool CauldronJunior::updateMain()
{
    updateState();
    Stage::focusBetween(position, Stage::FOCUS_MOVES_SLOWLY, viewID);
    return true;
}

bool CauldronJunior::updateState()
{
    return (this->*updateFunction)(0);
}

bool CauldronJunior::leaveState(s32)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        juniorModel.update();
        if (juniorModel.getFrame() == FRAME_JUNIOR_JUMPS_IN) {
            getPeach()->told = true;
            EventIDs switchEvents = getSwitchEvents();
            Vec3 place = juniorPosition;
            place.z = FIGHT_Z;
            static_cast<StageEntity*>(BowserJr::spawn(place))->events = switchEvents;
            Base::destroy();
            Stage::requests &= ~Stage::STAGE_HIDES_HUD;
        }
    }
    return true;
}

bool CauldronJunior::laughState(s32)
{
    if (updateStep == 0) {
        juniorModel.init(JUNIOR_LAUGHS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        SND::playSFX(SFX_JR_LAUGH, &position);
        stopCamera();
        Stage::resetFocus();
        updateStep++;
    } else if (updateStep != -1) {
        juniorModel.update();
        if (juniorModel.getFrame() == FRAME_JUNIOR_BIB_UP) {
            bibFrame = BIB_OVER_MOUTH;
            bibAnimation.setFrame(bibFrame);
        }
        if (fightIsOn)
            switchState(&CauldronJunior::leaveState, 0);
    }
    return true;
}

bool CauldronJunior::turnToPlayerState(s32)
{
    if (updateStep == 0) {
        juniorModel.init(JUNIOR_IS_GLAD, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        juniorRotation.y += directionalRotationYVelocity[LEFT];
        if (juniorRotation.y == -0x4000)
            switchState(&CauldronJunior::laughState, 0);
        juniorModel.update();
    }
    return true;
}

bool CauldronJunior::cheerState(s32)
{
    if (updateStep == 0) {
        juniorModel.init(JUNIOR_CHEERS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        updateStep++;
    } else if (updateStep != -1) {
        if (juniorModel.finished())
            switchState(&CauldronJunior::turnToPlayerState, 0);
        juniorModel.update();
    }
    return true;
}

bool CauldronJunior::boilState(s32)
{
    if (updateStep == 0) {
        cauldronModel.init(CAULDRON_SHAKES, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        juniorModel.init(JUNIOR_WATCHES, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        SND::playSFX(SFX_CAULDRON_JUMPS, &position);
        timer = 0;
        phase = BOIL_STARTS;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case BOIL_STARTS: {
        u32 frame = cauldronModel.getFrame();
        if (frame == FRAME_CAULDRON_RATTLES) {
            SND::playSFX(SFX_CAULDRON_RATTLES, &position);
        } else if (frame == FRAME_CAULDRON_BOILS) {
            cauldronModel.init(CAULDRON_BOILS, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
            timer = 0;
            phase = BOIL_GOES_ON;
        }
        break;
    }
    case BOIL_GOES_ON:
        if (cauldronModel.getFrame() == 0) {
            timer++;
            if (timer == BOIL_ROUNDS) {
                // The rest of the first animation.
                cauldronModel.init(CAULDRON_SHAKES, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
                cauldronModel.setFrame(FRAME_CAULDRON_BOILS);
                phase = BOIL_SHAKES;
                ViewShaker::start(SHAKE_CAULDRON, Game::getLocalPlayer()->viewID);
            }
        }
        break;
    case BOIL_SHAKES:
        if (cauldronModel.finished()) {
            cauldronModel.init(CAULDRON_SWELLS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
            timer = 0;
            steamEmitter = 0;
            phase = BOIL_SWELLS;
        } else if (cauldronModel.getFrame() == FRAME_CAULDRON_SWELLS) {
            SND::playSFX(SFX_CAULDRON_SWELLS, &position);
        }
        break;
    case BOIL_SWELLS:
        if (cauldronModel.finished()) {
            cauldronBroken = true;
            EventIDs switchEvents = getSwitchEvents();
            Vec3 place = position;
            place.z = FIGHT_Z;
            StageEntity* bowser = static_cast<StageEntity*>(
                spawnActor(Bowser::GIANT_BOWSER_ID, GIANT_BOWSER_SETTINGS, &place, NULL, NULL, NULL));
            bowser->events.first = 0;
            bowser->events.second = switchEvents.first;
            switchState(&CauldronJunior::cheerState, 0);
            for (u32 particle = PARTICLE_BREAK_FIRST; particle <= PARTICLE_BREAK_LAST; particle++)
                Particle::Handler::createParticleBoss(particle, position);
            ViewShaker::start(ViewShaker::MEGA_GROUND_POUND, Game::getLocalPlayer()->viewID);
            SND::playStageBGM(BGM_FINAL_KUPPA);
            SND::playSFX(SFX_CAULDRON_BREAKS, &position);
            getPeach()->told = true;
        } else if (cauldronModel.getFrame() == FRAME_CAULDRON_STILL) {
            ViewShaker::reset();
        }
        break;
    }
    cauldronModel.update();
    juniorModel.update();
    steamTime++;
    updateSteam(steamTime < MUCH_STEAM_TIME ? PARTICLE_STEAM : PARTICLE_MUCH_STEAM);
    return true;
}

bool CauldronJunior::turnToCauldronState(s32)
{
    if (updateStep == 0) {
        timer = 0;
        updateStep++;
    } else if (updateStep != -1) {
        juniorRotation.y += directionalRotationYVelocity[RIGHT];
        if (juniorRotation.y == directionalRotationY[RIGHT])
            switchState(&CauldronJunior::boilState, 0);
        cauldronModel.update();
        juniorModel.update();
        updateSteam(PARTICLE_STEAM);
        steamTime++;
    }
    return true;
}

bool CauldronJunior::throwState(s32)
{
    if (updateStep == 0) {
        juniorModel.init(JUNIOR_THROWS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        boneTarget.x = position.x;
        boneTarget.y = position.y;
        boneTarget.z = position.z;
        boneTarget.y += FX32(16);
        for (s32 i = 0; i < CAULDRON_BONE_COUNT; i++)
            boneThrow.start(boneTarget, bonePositions[i], i, throwHeights[i], throwDurations[i] + 10);
        timer = 30;
        soundTimer = 0;
        steamTime = 0;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    if (timer == 0) {
        for (s32 i = 0; i < CAULDRON_BONE_COUNT; i++) {
            boneThrow.update(bonePositions[i], i);
            if (i == 0 || i == 2)
                boneRotations[i].y += 0x400;
        }
    }
    if (juniorModel.finished()) {
        bonesVisible = false;
        switchState(&CauldronJunior::turnToCauldronState, 0);
    } else if (juniorModel.getFrame() == FRAME_JUNIOR_THROWS) {
        timer = 0;
        if (soundTimer == 0) {
            SND::playSFX(SFX_JR_THROW, &position);
            SND::playSFX(SFX_THROWS_BONES, &juniorPosition);
            soundTimer = 1;
        }
    }
    u32 frame = juniorModel.getFrame();
    if (frame >= FRAME_JUNIOR_THREW) {
        if (frame == FRAME_JUNIOR_THREW) {
            SND::playSFX(SFX_BONES_FALL_IN, &position);
            Particle::Handler::createParticleBoss(PARTICLE_SPLASH_1, position);
            Particle::Handler::createParticleBoss(PARTICLE_SPLASH_2, position);
        }
        cauldronModel.update();
    } else {
        updateFire();
    }
    juniorModel.update();
    return true;
}

bool CauldronJunior::noticeState(s32)
{
    if (updateStep == 0) {
        juniorModel.init(JUNIOR_NOTICES, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        soundTimer = NOTICE_FRAMES;
        updateStep++;
    } else if (updateStep != -1) {
        soundTimer--;
        if (soundTimer == 0)
            SND::playSFX(SFX_JR_LAUGH, &position);
        if (juniorModel.finished())
            switchState(&CauldronJunior::throwState, 0);
        juniorModel.update();
        updateFire();
    }
    return true;
}

// The bones lie there, and one of them moves now and then. Only the first one really does.
bool CauldronJunior::waitState(s32)
{
    if (updateStep == 0) {
        cauldronModel.init(CAULDRON_BOILS, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        juniorModel.init(JUNIOR_WAITS, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        wiggleCount = 0;
        wiggleTimer = 1;
        wigglingBone = 0;
        lastWigglingBone = 7;
        phase = 0;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    if (phase == 0) {
        s32 distanceX;
        s32 distanceY;
        Player* player = getClosestPlayer(&distanceX, &distanceY);
        if (MATH_ABS(distanceX) <= PLAYER_DISTANCE) {
            player->subActionFlag |= Player::SUB_ACTION_RELEASE_KEYS;
            player->velH = 0;
            if (player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
                player->transitionFlag |= Player::TRANSITION_FINAL_BOSS;
                player->beginCutscene(true);
                Stage::busyFlags |= Stage::BUSY_BOSS_SCENE;
                SND::stopBGM(30);
                Stage::clockStops |= Stage::CLOCK_BOSS;
                Stage::requests |= Stage::STAGE_HIDES_HUD;
                stopCamera();
                phase = 1;
            }
        }
    }

    wiggleTimer--;
    if (wiggleTimer == 0) {
        if (wigglingBone == 0) {
            wiggleTimer = wiggleTimes[wigglingBone];
            if ((wiggleCount & 1) == 0)
                boneRotations[wigglingBone].x = wiggleMiddles[wigglingBone] + wiggleAngles[wigglingBone];
            else
                boneRotations[wigglingBone].x = wiggleMiddles[wigglingBone] - wiggleAngles[wigglingBone];
            wiggleCount++;
            if (wiggleCount == wiggleCounts[wigglingBone]) {
                boneRotations[wigglingBone].x = wiggleMiddles[wigglingBone];
                wiggleCount = WIGGLE_OVER;
            }
        } else {
            wiggleCount = WIGGLE_OVER;
        }
        if (wiggleCount == WIGGLE_OVER) {
            if (phase == 0) {
                wiggleCount = 0;
                wiggleTimer = WIGGLE_PAUSE;
                wigglingBone = Net::getRandom() & 3;
                if ((wigglingBone == 0 || wigglingBone == 2) && wigglingBone == lastWigglingBone)
                    wigglingBone = Net::getRandom() & 3;
                lastWigglingBone = wigglingBone;
            } else {
                getPeach()->told = true;
                switchState(&CauldronJunior::noticeState, 0);
                Stage::spawningDisabled = true;
            }
        }
    } else if (phase != 0 && wigglingBone != 0) {
        wiggleTimer = 1;
    }
    juniorModel.update();
    updateFire();
    return true;
}

bool CauldronJunior::switchState(StateFunction function, s32 arg)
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

bool CauldronJunior::onPrepareResources()
{
    void* cauldronFile = FS::Cache::getFile(FILE_CAULDRON_MODEL);
    if (!cauldronModel.create(cauldronFile, FS::Cache::getFile(FILE_CAULDRON_ANIMATION), 0, 0, 0))
        return false;
    void* juniorFile = FS::Cache::getFile(FILE_JUNIOR_MODEL);
    if (!juniorModel.create(juniorFile, FS::Cache::getFile(FILE_JUNIOR_ANIMATION), 0, 0, 0))
        return false;
    if (!bibAnimation.create(&juniorModel.renderObj, FS::Cache::getFile(FILE_JUNIOR_BIB), 0, NULL))
        return false;
    const u32 boneFiles[CAULDRON_BONE_MODELS] = { FILE_BONE_1, FILE_BONE_2, FILE_BONE_3, FILE_BONE_4, FILE_BONE_5 };
    for (s32 i = 0; i < CAULDRON_BONE_MODELS; i++) {
        if (!boneModels[i].create(FS::Cache::getFile(boneFiles[i]), 0, 0))
            return false;
    }
    return true;
}

bool CauldronJunior::loadResources()
{
    FS::Cache::loadFileToOverlay(FILE_CAULDRON_MODEL, false);
    FS::Cache::loadFileToOverlay(FILE_CAULDRON_ANIMATION, false);
    FS::Cache::loadFile(FILE_JUNIOR_MODEL, false);
    FS::Cache::loadFile(FILE_JUNIOR_BIB, false);
    FS::Cache::loadFile(FILE_JUNIOR_ANIMATION, false);
    Bowser::loadGiantBowser();
    FS::Cache::loadFileToOverlay(FILE_BONE_1, false);
    FS::Cache::loadFileToOverlay(FILE_BONE_2, false);
    FS::Cache::loadFileToOverlay(FILE_BONE_3, false);
    FS::Cache::loadFileToOverlay(FILE_BONE_4, false);
    FS::Cache::loadFileToOverlay(FILE_BONE_5, false);
    BowserJr::loadResources();
    return true;
}

Object* CauldronJunior::construct()
{
    return new CauldronJunior;
}
