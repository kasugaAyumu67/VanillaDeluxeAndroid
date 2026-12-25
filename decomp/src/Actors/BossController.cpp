// ov040
#include "Actors/BossController.hpp"
#include "Actors/BossRoomMarker.hpp"
#include "Actors/BossSwitch.hpp"
#include "Actors/Peach.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageView.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x57D,
    FILE_MODEL = 0x57E,
    FILE_VISIBILITY = 0x57F
};

enum { OBJECT_MONTY_TANK = 0x2B };

enum {
    SFX_JR_LAND = 0x37,
    SFX_WALL = 0x177,
    SFX_JR_SURPRISE = 0x190,
    SFX_JR_BARK = 0x192,
    SFX_JR_LAUGH = 0x193,
    SFX_JR_FOOTSTEP = 0x194,
    SFX_JR_JUMP = 0x195
};

enum { WALL_TILE = 0x88 };                  // for changeTile()

enum {                                      // the worlds with a second way out, counted from 0
    WORLD_2 = 1,
    WORLD_5 = 4
};

#define CLOSE_UP FX32(0.75)
#define WALL_TILE_FRAMES 8
#define WALL_PAUSE 60

const u32 BossController::resourcesHeapSize[2] = { 0xC0, 0xC0 };
const CollisionMgr::PointSensor BossController::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const s32 BossController::triggerDistances[BOSS_COUNT] = { 128, 128, 96, 144, 112, 128, 128, 128, 96 };
const BossController::StateFunction BossController::sSetup = &BossController::setupState;
const BossController::StateFunction BossController::sBattleSetup = &BossController::battleSetupState;
const BossController::StateFunction BossController::sWinCutscene = &BossController::winCutsceneState;
const BossController::StateFunction BossController::sBattle = &BossController::battleState;
const BossController::StateFunction BossController::sCommonBossCutscene = &BossController::commonBossCutsceneState;
const BossController::StateFunction BossController::sPeteyPiranhaCutscene = &BossController::peteyPiranhaCutsceneState;
const BossController::StateFunction BossController::sStartBossCutscene = &BossController::startBossCutsceneState;
const BossController::StateFunction BossController::sPreBossCutscene = &BossController::preBossCutsceneState;
const ActorProfile BossController::profile = { construct, BOSS_CONTROLLER_ID, 0x84, loadResources };

// The left wall's first tile, seen from the right wall that has just grown.
inline Vec3 BossController::getLeftWallPosition(fx32 distance) const
{
    Vec3 place = wallPosition;
    place.x -= distance;
    place.y -= TILE_SIZE;
    return place;
}

// The next tile comes on top; count is how many there will be.
inline void BossController::raiseWall(u32 count)
{
    wallPosition.y += TILE_SIZE;
    wallTiles++;
    timer = WALL_TILE_FRAMES;
    if (wallTiles >= count) {
        phase = BATTLE_PAUSE;
        timer = WALL_PAUSE;
    }
}

inline void BossController::spawnPeach(const Vec3& place)
{
    Actor* actor = spawnActor(Peach::PEACH_ID, Peach::SETTING_CARRIED_OFF, &place, NULL, NULL, NULL);
    if (actor != NULL) {
        peachGUID = actor->guid;
        peach = (Peach*)ProcessManager::getObjectByID(peachGUID);
    }
}

BossController::~BossController()
{
}

s32 BossController::onDestroy()
{
    return 1;
}

void BossController::onCleanupResources()
{
}

s32 BossController::onCreate()
{
    skipsScene = false;
    boss = getBoss(settings);
    isWinScene = (settings & SETTING_WIN_SCENE) != 0;
    zoneID = getZone(settings);
    if (!prepareResourcesSafe(resourcesHeapSize[isWinScene], Memory::gameHeapPtr))
        return 0;
    if (!isWinScene && Save::animationPlayed()) {
        skipsScene = true;
        visible = false;
    }
    spawnY = position.y;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    if (isWinScene)
        rotation.y = 0;
    else
        rotation.y = directionalRotationY[direction];
    animationFrame = 0;
    visibilityAnimation.setFrame(animationFrame);
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    activeSize.x = 32;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 64;
    renderSize.y = 64;
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    accelV = FX32(-0.1875);
    targetVelocity.x = FX32(2);
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    forceUpdate = true;
    collisionType = COLLISION_UNK1;
    peachSpawned = false;
    unk534 = 0;

    if (!isWinScene) {
        switchState(sSetup);
    } else {
        switchState(sWinCutscene);
        Vec3 place = position;
        place.x += FX32(32);
        spawnPeach(place);
    }
    if (boss != MONTY_TANK) {
        Rectangle<fx32> zone;
        StageZone::get(zoneID, &zone);
        Stage::stageLayout->stopCamera((s16)((zone.x + zone.width) >> 12), CAMERA_RIGHT);
    }
    return 1;
}

void BossController::postRender3D()
{
}

bool BossController::updateMain()
{
    updateState();
    return true;
}

bool BossController::winCutsceneState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, FX32(1), 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        position.z = FX32(64);
        unk53C = 0;
        phase = WIN_WAITS_FOR_PLAYER;
        if (Save::animationPlayed()) {
            timer = 80;
            phase = WIN_SKIPPED;
        }
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case WIN_WAITS_FOR_PLAYER:
        if (Stage::endFlags & Stage::END_PLAYER_WALKS)
            phase = WIN_WAITS_TO_BE_SEEN;
        break;
    case WIN_WAITS_TO_BE_SEEN:
        if (Stage::endFlags & Stage::END_PEACH_IS_SEEN) {
            velocity.x = 0;
            velocity.y = 0;
            velocity.z = 0;
            model.init(ANIMATION_SURPRISE, FrameCtrl::ONCE, FX32(1), 0);
            SND::playSFX(SFX_JR_SURPRISE, &position);
            phase = WIN_SURPRISED;
        }
        break;
    case WIN_SURPRISED:
        if (model.finished())
            phase = WIN_WAITS_FOR_ZOOM;
        break;
    case WIN_WAITS_FOR_ZOOM:
        if (Stage::cameraZoom[0] == CLOSE_UP) {
            timer = 10;
            phase = WIN_PAUSE;
        }
        break;
    case WIN_PAUSE:
        timer--;
        if (timer == 0) {
            model.init(ANIMATION_BARK, FrameCtrl::LOOPING, FX32(1), 0);
            SND::playSFX(SFX_JR_BARK, &position);
            timer = 0;
            phase = WIN_BARKS;
        }
        break;
    case WIN_BARKS:                         // twice; timer counts how often
        if (model.getFrame() == 0) {
            timer++;
            if (timer >= 2) {
                model.init(ANIMATION_CARRY, FrameCtrl::LOOPING, FX32(1), 0);
                Stage::endFlags &= ~Stage::END_PEACH_IS_SEEN;
                phase = WIN_TURNS;
            } else {
                SND::playSFX(SFX_JR_BARK, &position);
            }
        }
        break;
    case WIN_TURNS:
        rotation.y += directionalRotationYVelocity[RIGHT];
        if (rotation.y == directionalRotationY[RIGHT]) {
            velocity.x = FX32(2);
            timer = 18;
            phase = WIN_STARTS_RUNNING;
        }
        break;
    case WIN_STARTS_RUNNING:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_PEACH_IS_TAKEN;
            timer = 60;
            // Mini Mario sees the sign turn around.
            if ((Save::mainSave.currentWorld == WORLD_2 || Save::mainSave.currentWorld == WORLD_5)
                && Game::getPlayer(0)->currentPowerup == POWERUP_MINI)
                timer = 90;
            phase = WIN_RUNS;
        }
        updateHorizontalVelocity();
        applyMovement();
        if (model.getFrame() == 3 || model.getFrame() == 13)
            SND::playSFX(SFX_JR_FOOTSTEP, &position);
        break;
    case WIN_RUNS:
        if (model.getFrame() == 3 || model.getFrame() == 13)
            SND::playSFX(SFX_JR_FOOTSTEP, &position);
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_BOWSER_JR_IS_GONE;
            phase = WIN_IS_GONE;
        }
        updateHorizontalVelocity();
        applyMovement();
        break;
    case WIN_IS_GONE:
        updateHorizontalVelocity();
        applyMovement();
        break;
    case WIN_SKIPPED:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_BOWSER_JR_IS_GONE;
            phase = WIN_DONE;
        }
        break;
    }
    model.update();
    return true;
}

// The walls grow tile by tile, then the boss is told to begin.
bool BossController::battleState()
{
    if (updateStep == 0) {
        timer = 1;
        phase = BATTLE_WALLS_GROW;
        if (boss == MONTY_TANK) {
            phase = BATTLE_PAUSE;
            timer = WALL_PAUSE;
        }
        wallPosition.x += TILE_SIZE;
        wallTiles = 0;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case BATTLE_BEGINS:
        phase = BATTLE_WALLS_GROW;
        timer = 1;
        break;
    case BATTLE_WALLS_GROW:
        timer--;
        if (timer != 0)
            break;
        switch (boss) {
        case MUMMIPOKEY:
            createRightWall(4, true);
            createLeftWall(4, getLeftWallPosition(FX32(256)), true);
            break;
        case LAKITHUNDER:
            createRightWall(5, true);
            break;
        case PETEY_PIRANHA:
            // Without the scene the camera has to get there first.
#ifdef NSMB_PC
            if (!skipsScene || (PC_viewSide(0) != 0 ? Stage::scrollLimitLeft[0] == (zoneX & 0xFFF000)
                                                    : (zoneX & 0xFFF000) == Stage::cameraX[0])) {
#else
            if (!skipsScene || (zoneX & 0xFFF000) == Stage::cameraX[0]) {
#endif
                createRightWall(5, false);
                createLeftWall(4, getLeftWallPosition(FX32(288)), true);
                if (phase == BATTLE_PAUSE && skipsScene)
                    timer = 10;
            } else {
                timer = 1;
            }
            break;
        case MEGA_GOOMBA:                   // all at once
            do {
                createRightWall(4, false);
                createLeftWall(4, getLeftWallPosition(FX32(384)), false);
            } while (phase != BATTLE_PAUSE);
            break;
        case CHEEPSKIPPER:
            createRightWall(4, true);
            createLeftWall(4, getLeftWallPosition(FX32(288)), false);
            break;
        case BOWSER:
        case DRY_BOWSER:
            createBowserWalls(4);
            break;
        default:
            phase = BATTLE_PAUSE;
            timer = WALL_PAUSE;
            break;
        }
        break;
    case BATTLE_PAUSE:
        if (boss == MONTY_TANK) {
            wakeBoss();
            if (!skipsScene)
                SND::playStageBGM(BGM_BOSS);
            Base::destroy();
        } else {
            if (timer != 0)
                timer--;
            if (timer == 0)
                phase = BATTLE_STARTED;
        }
        break;
    case BATTLE_STARTED:
        bindCameraToZone();
        if (boss != LAKITHUNDER)
            wakeBoss();
        if (boss == CHEEPSKIPPER)
            SND::playStageBGM(BGM_BOSS);
        if (boss == MONTY_TANK || boss == LAST_CASTLE) {
            Base::destroy();
        } else {
            Vec3 place = peach->position;
            place.x -= FX32(32);
            position = place;
            rotation.y = 0;
            switchState(sWinCutscene);
        }
        break;
    }
    model.update();
    return true;
}

void BossController::createLakithunderLeftWall()
{
    Vec3 place = wallPosition;
    place.y += FX32(224);
    place.x -= FX32(400);
    for (s32 i = 0; i < 9; i++) {
        Stage::stageLayout->changeTile(TILE_PIXEL(place.x), TILE_PIXEL(-place.y), WALL_TILE);
        place.y -= TILE_SIZE;
    }
}

void BossController::createBowserWalls(u16 count)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(wallPosition.x), TILE_PIXEL(-wallPosition.y), WALL_TILE);
    Vec3 place = wallPosition;
    place.x += HALF_TILE;
    place.y -= HALF_TILE;
    Particle::Handler::createSmokePuff(place);
    SND::playSFX(SFX_WALL, &place);
    raiseWall(count);
}

void BossController::createLeftWall(u32 count, const Vec3& place, bool effects)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(place.x + TILE_SIZE), TILE_PIXEL(-place.y), WALL_TILE);
    Vec3 smoke = place;
    if (effects) {
        smoke.x += TILE_SIZE + HALF_TILE;
        smoke.y -= HALF_TILE;
        Particle::Handler::createSmokePuff(smoke);
        SND::playSFX(SFX_WALL, &smoke);
    }

    // These two are higher than the right wall. createRightWall() has been here already.
    if ((boss == MUMMIPOKEY || boss == CHEEPSKIPPER) && wallTiles >= count) {
        Stage::stageLayout->changeTile(TILE_PIXEL(place.x + TILE_SIZE), TILE_PIXEL(-wallPosition.y), WALL_TILE);
        if (effects) {
            smoke.y += TILE_SIZE + HALF_TILE;
            Particle::Handler::createSmokePuff(smoke);
        }
        if (boss == CHEEPSKIPPER) {
            Stage::stageLayout->changeTile(TILE_PIXEL(place.x + TILE_SIZE), TILE_PIXEL(-(wallPosition.y + TILE_SIZE)),
                WALL_TILE);
        }
    }
}

void BossController::createRightWall(u32 count, bool effects)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(wallPosition.x), TILE_PIXEL(-wallPosition.y), WALL_TILE);
    if (effects) {
        Vec3 smoke = wallPosition;
        smoke.x += HALF_TILE;
        smoke.y -= HALF_TILE;
        Particle::Handler::createSmokePuff(smoke);
        SND::playSFX(SFX_WALL, &smoke);
    }
    raiseWall(count);
}

void BossController::bindCameraToZone()
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    fx32 right = zone.x + zone.width;
    Stage::stageLayout->stopCamera((s16)(zone.x >> 12), CAMERA_LEFT);
    Stage::stageLayout->stopCamera((s16)(right >> 12), CAMERA_RIGHT);
}

bool BossController::commonBossCutsceneState()
{
    if (updateStep == 0) {
        updateStep++;
        phase = 0;
        velocity.x = 0;
        velocity.y = 0;
        leavingStep = LEAVING_CROUCHES;
        if (boss == PETEY_PIRANHA) {
            playAnimation(ANIMATION_JUMP_UP);
            velocity.x = FX32(3);
            velocity.y = FX32(6);
            leavingStep = LEAVING_FALLS;
        } else {
            playAnimation(ANIMATION_JUMP_START);
        }
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (leavingStep) {
    case LEAVING_CROUCHES:
        if (model.finished()) {
            SND::playSFX(SFX_JR_JUMP, &position);
            playAnimation(ANIMATION_JUMP_UP);
            leavingStep = LEAVING_RISES;
            velocity.x = FX32(3);
            velocity.y = FX32(4.75);
        }
        break;
    case LEAVING_RISES:
        updateVerticalVelocity();
        applyMovement();
        if (velocity.y < 0) {
            playAnimation(ANIMATION_JUMP_DOWN);
            leavingStep = LEAVING_FALLS;
        }
        break;
    case LEAVING_FALLS:
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        break;
    }

    FxRect box = { 0, (fx32)viewOffset.y << 12, FX32(16), (fx32)renderSize.y << 11 };
    if (Stage::isOutsideCamera(position, box, Game::localPlayerID)) {
        switchState(sBattle);
        if (boss == LAKITHUNDER)
            wakeBoss();
    }
    model.update();
    return true;
}

bool BossController::peteyPiranhaCutsceneState()
{
    if (updateStep == 0) {
        updateStep++;
        phase = 0;
        playAnimation(ANIMATION_JUMP_START);
        leavingStep = LEAVING_CROUCHES;
        velocity.x = 0;
        velocity.y = 0;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (leavingStep) {
    case LEAVING_CROUCHES:
        if (model.finished()) {
            velocity.x = FX32(1.75);
            velocity.y = FX32(6);
            phase++;
            SND::playSFX(SFX_JR_JUMP, &position);
            playAnimation(ANIMATION_JUMP_UP);
            leavingStep = LEAVING_RISES;
        }
        break;
    case LEAVING_RISES:
        updateVerticalVelocity();
        applyMovement();
        if (velocity.y < 0) {
            playAnimation(ANIMATION_JUMP_DOWN);
            leavingStep = LEAVING_FALLS;
        }
        break;
    case LEAVING_FALLS:
        updateVerticalVelocity();
        applyMovement();
        if (isOnGround()) {
            velocity.x = 0;
            velocity.y = 0;
            SND::playSFX(SFX_JR_LAND, &position);
        }
        if (phase == 1 && velocity.y < 0 && spawnY + FX32(64) > position.y) {
            wakeBoss();
            velocity.x = 0;
            velocity.y = 0;
            playAnimation(ANIMATION_LAND);
            leavingStep = LEAVING_LANDED;
            velocity.x = 0;
            velocity.y = 0;
        }
        break;
    case LEAVING_LANDED:
        if (model.getFrame() == 6)
            switchState(sCommonBossCutscene);
        break;
    }
    model.update();
    return true;
}

// He turns to the boss.
bool BossController::startBossCutsceneState()
{
    if (updateStep == 0) {
        updateStep++;
        direction ^= 1;
        model.init(ANIMATION_SCENE_WAIT, FrameCtrl::LOOPING, FX32(0.5), 0);
        return true;
    }
    if (updateStep == -1)
        return true;

    if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
        if (boss == PETEY_PIRANHA)
            switchState(sPeteyPiranhaCutscene);
        else
            switchState(sCommonBossCutscene);
    }
    model.update();
    return true;
}

bool BossController::preBossCutsceneState()
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_LAUGH);
        laughTimer = 20;
        return true;
    }
    if (updateStep == -1)
        return true;

    model.update();
    if (model.finished())
        switchState(sStartBossCutscene);
    laughTimer--;
    if (laughTimer == 0)
        SND::playSFX(SFX_JR_LAUGH, &position);
    return true;
}

bool BossController::battleSetupState()
{
    if (updateStep == 0) {
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    if (!skipsScene) {
        model.update();
        updateVerticalVelocity();
        applyMovement();
        if (isOnGround()) {
            if (boss == LAKITHUNDER)
                createLakithunderLeftWall();
            switchState(sPreBossCutscene);
        }
    } else {
        if (boss == LAKITHUNDER) {
            createLakithunderLeftWall();
            wakeBoss();
        }
        switchState(sBattle);
    }
    return true;
}

bool BossController::setupState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_SCENE_WAIT, FrameCtrl::LOOPING, FX32(0.5), 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        return true;
    }
    if (updateStep == -1)
        return true;

    if (!peachSpawned) {
        peachSpawned = true;
        if (boss != MONTY_TANK && boss != LAST_CASTLE) {
            Vec3 place;
            if (boss == BOWSER || boss == DRY_BOWSER) {
                Actor* bossSwitch = (Actor*)ProcessManager::getNextObjectByObjectID(BossSwitch::BOSS_SWITCH_ID, NULL);
                wallPosition = bossSwitch->position;
                wallPosition.y += TILE_SIZE;
                place = wallPosition;
                place.x += FX32(208);
                place.y -= FX32(48);
            } else {
                Actor* marker = (Actor*)ProcessManager::getNextObjectByObjectID(BossRoomMarker::BOSS_ROOM_MARKER_ID, NULL);
                wallPosition = marker->position;
                place = wallPosition;
                switch (boss) {
                case MUMMIPOKEY:
                    place.x += FX32(192);
                    place.y -= FX32(16);
                    break;
                case LAKITHUNDER:
                    place.x += FX32(208);
                    place.y -= FX32(16);
                    break;
                case PETEY_PIRANHA:
                    place.x += FX32(192);
                    place.y -= FX32(16);
                    break;
                case MEGA_GOOMBA:
                    place.x += FX32(208);
                    place.y -= FX32(32);
                    break;
                case CHEEPSKIPPER:
                    place.x += FX32(192);
                    place.y -= FX32(48);
                    break;
                }
            }
            spawnPeach(place);
        }
    }

    updateVerticalVelocity();
    applyMovement();
    if (isOnGround())
        velocity.y = 0;

    s32 distanceX;
    s32 distanceY;
    Player* player = getClosestPlayer(&distanceX, &distanceY);
    if (distanceX < 0)
        distanceX = -distanceX;
    if (distanceX < triggerDistances[boss]) {
        player->subActionFlag |= PlayerBase::SUB_ACTION_RELEASE_KEYS;
        player->velH = 0;
        if (player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            player->beginCutscene(true);
            Stage::busyFlags |= Stage::BUSY_BOSS_SCENE;
            SND::stopBGM(30);
            Stage::clockStops |= Stage::CLOCK_BOSS;
            if (boss == MONTY_TANK) {
                Actor* tank = (Actor*)ProcessManager::getNextObjectByObjectID(OBJECT_MONTY_TANK, NULL);
                tank->position.x -= FX32(352);
            } else {
                Rectangle<fx32> zone;
                StageZone::get(zoneID, &zone);
                Stage::stageLayout->stopCamera((s16)(zone.x >> 12), CAMERA_LEFT);
                zoneX = zone.x;
            }
            switchState(sBattleSetup);
            Stage::spawningDisabled = true;
        }
    }
    model.update();
    return true;
}

void BossController::onFireballHit()
{
}

bool BossController::updateState()
{
    if (updateFunction == NULL)
        switchState(sSetup);
    return (this->**updateFunction)();
}

bool BossController::switchState(const StateFunction& function)
{
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool BossController::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return visibilityAnimation.create(&model.renderObj, FS::Cache::getFile(FILE_VISIBILITY), 0, NULL);
}

bool BossController::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_VISIBILITY, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    Peach::loadResources();
    return true;
}

Object* BossController::construct()
{
    return new BossController;
}
