// ov040
#include "Actors/BossKey.hpp"
#include "Actors/BossRoomMarker.hpp"
#include "Actors/Peach.hpp"
#include "Actors/RisingMushroom.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageZoom.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum { FILE_MODEL = 0x575 };

enum { OBJECT_MEGA_GOOMBA = 0xF2 };

enum {
    SFX_VOICE_WONDERS = 0x197,
    SFX_KEY = 0x1B5,
    SFX_KEY_BOUNCE = 0x1B6
};

enum {
    PARTICLE_TRAIL = 0xCC,
    PARTICLE_RING = 0xCD,
    PARTICLE_RING_2 = 0xCE
};

#define CLOSE_UP FX32(0.75)

// The room is as wide as the DS's screen, which is the middle of a wide view.
#ifdef NSMB_PC
#define VIEW_SIDE PC_viewSide(0)
#else
#define VIEW_SIDE 0
#endif
#define SPIN 0x800

const CollisionMgr::PointSensor BossKey::sideSensor(CollisionMgr::SENSOR_POINT, FX32(12), FX32(8));
const CollisionMgr::PointSensor BossKey::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const AcConfig BossKey::acConfig = {
    { 0, FX32(18), FX32(12), FX32(18) }, GROUP_ITEM, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL
};
const VecFx32 BossKey::targets[TARGET_COUNT] = {
    { FX32(744), FX32(-464), 0 }, { FX32(904), FX32(-224), 0 }, { FX32(520), FX32(-480), 0 }, { FX32(632), FX32(-464), 0 },
    { FX32(760), FX32(-384), 0 }
};
const BossKey::StateFunction BossKey::sFlying = &BossKey::flyingState;
const BossKey::StateFunction BossKey::sTaken = &BossKey::takenState;
const BossKey::StateFunction BossKey::sStill = &BossKey::stillState;
const ActorProfile BossKey::profile = { construct, BOSS_KEY_ID, 0x79, loadResources };

// The tank's stage scrolls and has no room for the scene. The way out is copied to where the camera is now, from below
// the stage, and Bowser Jr. comes for Peach only now.
#ifdef NSMB_PC
__attribute__((always_inline))          // as it was: nothing else in the program may move (config/pc_layout.txt)
#endif
inline void BossKey::prepareRoom()
{
    s16 left = (Stage::cameraX[0] + VIEW_SIDE) >> 12;
    Stage::stageLayout->stopCamera(left, CAMERA_LEFT);
    Stage::stageLayout->stopCamera((s16)(left + 256), CAMERA_RIGHT);

    Actor* marker = (Actor*)ProcessManager::getNextObjectByObjectID(BossRoomMarker::BOSS_ROOM_MARKER_ID, NULL);
    Vec3 place = marker->position;
    place.x = ((Stage::cameraX[0] + VIEW_SIDE) & 0xFFFF000) + FX32(240);
    marker->position = place;
    place.y -= TILE_SIZE;
    place.x = ((Stage::cameraX[0] + VIEW_SIDE) & 0xFFFF000) + FX32(560);
    spawnActor(BossController::BOSS_CONTROLLER_ID, BossController::SETTING_WIN_SCENE | BossController::MONTY_TANK, &place,
        NULL, NULL, NULL);

    u16 x = TILE_CORNER(TILE_PIXEL(Stage::cameraX[0] + VIEW_SIDE) + 15);
    u16 y = TILE_CORNER(TILE_PIXEL(Stage::cameraY[0]) + 15);
    Stage::stageLayout->copyTiles(x + 384, y, 0, y + 256);
}

static inline RisingMushroom* getNextMushroom(const RisingMushroom* last)
{
    return (RisingMushroom*)ProcessManager::getNextObjectByObjectID(RisingMushroom::RISING_MUSHROOM_ID, last);
}

inline void BossKey::clearMegaGoomba()
{
    Actor* goomba = (Actor*)ProcessManager::getNextObjectByObjectID(OBJECT_MEGA_GOOMBA, NULL);
    Vec3 place = goomba->position;
    place.y += FX32(16);
    Particle::Handler::createSmokePuff(place);
    goomba->destroy();

    RisingMushroom* mushroom = getNextMushroom(NULL);
    while (mushroom != NULL) {
        if (mushroom->updateFunction != &RisingMushroom::hiddenState) {
            place = mushroom->position;
            place.y += FX32(48);
            Particle::Handler::createBigSmokePuff(place);
            mushroom->Base::destroy();
        }
        mushroom = getNextMushroom(mushroom);
    }
}

s32 BossKey::onRender()
{
    if (isVisible) {
        followPlayer();
        Vec3 place = position;
        Vec3s angles = rotation;
        place.y += FX32(12);
        applyFireballWiggle();
        wrapPosition(place, &angles, true);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotateX(Game::modelMatrix, angles.x);
        MTX::rotateY(Game::modelMatrix, angles.y);
        MTX::rotateZ(Game::modelMatrix, angles.z);
        model.matrix = Game::modelMatrix;
        model.draw(&wiggleScale);
    }
    return 1;
}

void BossKey::followPlayer()
{
    fx32 y = FX32(-2);
    fx32 z = FX32(4);
    if (updateFunction != &sTaken || Stage::stageClearerID == -1)
        return;
    linkedPlayerID = Stage::stageClearerID;
    Player* player = Game::getPlayer(Stage::stageClearerID);
    if (player->currentPowerup == POWERUP_SMALL) {
        z += FX32(1);
        if (player->getCrouchKeyHeld())
            y += FX32(2);
    } else if (player->currentPowerup == POWERUP_SUPER) {
        if (player->getCrouchKeyHeld())
            y += FX32(1);
    }
    attachToPlayerHands(z, y, 0);
}

bool BossKey::updateMain()
{
    updateState();
    return true;
}

s32 BossKey::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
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
    position.z = FX32(384);
    scale.x = FX32(4.5);
    scale.y = FX32(4.5);
    scale.z = FX32(4.5);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.unlink();
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    direction = getHorizontalDirectionToPlayer(position);
    alpha = 0xFF;

    if (settings & SETTING_ALONE)
        prepareRoom();
    controllerGUID = ProcessManager::getNextObjectByObjectID(BossController::BOSS_CONTROLLER_ID, NULL)->guid;
    controllerSettings = ProcessManager::getObjectByID(controllerGUID)->settings;
    boss = BossController::getBoss(controllerSettings);
    zoneID = BossController::getZone(controllerSettings);
    if (boss == BossController::MEGA_GOOMBA)
        clearMegaGoomba();
    switchState(sFlying);
    collisionType = COLLISION_UNK1;
    forceUpdate = true;
    isVisible = true;
    return 1;
}

bool BossKey::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

void BossKey::thrownStop()
{
    activeCollider.config.callback = simplePlayerActiveCallback;
    switchState(sFlying);
}

void BossKey::thrown()
{
    rotation.y = 0;
}

bool BossKey::stillState()
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

bool BossKey::takenState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = 80;
        rotation.y = 0;
        phase = PHASE_WAITS_FOR_POSE;
        unk51C = 0;
        Stage::setZoom(CLOSE_UP, 30, 0, 0);
        return true;
    }
    if (updateStep == -1)
        return true;

    if (Game::getPlayer(Stage::stageClearerID)->transitioningFlag)
        isVisible = false;

    switch (phase) {
    case PHASE_WAITS_FOR_POSE:
        if (!(Stage::endFlags & Stage::END_PLAYER_POSED))
            break;
        Stage::endFlags |= Stage::END_COUNTS_TIME;
        // The rooms with two ways out are shown every time.
        if (Save::animationPlayed() && boss != BossController::MUMMIPOKEY && boss != BossController::PETEY_PIRANHA) {
            phase = PHASE_COUNTS_TIME;
            break;
        }
        wallPosition = target;
        wallPosition.x += TILE_SIZE;
        wallPosition.y += FX32(64);
        if (settings & SETTING_ALONE)
            cameraGoalX = (Stage::cameraX[0] + (Stage::cameraWidth[0] + FX32(160))) & 0xFFFF000;
        else
            cameraGoalX = (Stage::cameraX[0] + Stage::cameraWidth[0]) & 0xFFFF000;
#ifdef NSMB_PC
        if (VIEW_SIDE != 0) {           // the DS's picture ends with the room here, a wide one behind it
            cameraGoalX = (Stage::scrollLimitRight[0] - VIEW_SIDE) & 0xFFFF000;
            if (settings & SETTING_ALONE)
                cameraGoalX += FX32(160);
        }
#endif
        if (boss == BossController::MONTY_TANK) {
            timer = 68;
            phase = PHASE_NO_WALL;
            break;
        }
        if (boss == BossController::LAKITHUNDER || boss == BossController::PETEY_PIRANHA)
            wallPosition.y += TILE_SIZE;
        wallTilesGone = 0;
        timer = 68;
        phase = PHASE_OPENS_WALL;
        break;
    case PHASE_OPENS_WALL:
        timer--;
        if (timer == 0) {
            if (wallTilesGone == 0) {
                Stage::endFlags |= Stage::END_PLAYER_TURNS;
                Stage::requests |= Stage::STAGE_HIDES_HUD;
            }
            timer = 8;
            bool isOpen = false;
            switch (boss) {
            case BossController::MUMMIPOKEY:
                isOpen = breakWallTile(4);
                break;
            case BossController::LAKITHUNDER:
                isOpen = breakWallTile(5);
                break;
            case BossController::PETEY_PIRANHA:
                isOpen = breakWallTile(5);
                break;
            case BossController::MEGA_GOOMBA:
                isOpen = breakWallTile(4);
                break;
            case BossController::CHEEPSKIPPER:
                isOpen = breakWallTile(4);
                break;
            }
            if (isOpen) {
                timer = 31;
                phase = PHASE_WALL_IS_OPEN;
            }
        }
        break;
    case PHASE_NO_WALL:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_PLAYER_TURNS;
            timer = 8;
            phase = PHASE_WALL_IS_OPEN;
        }
        break;
    case PHASE_WALL_IS_OPEN:
        timer--;
        if (timer == 0) {
            Stage::setZoom(FX32(1), 20, 0, 0);
            StageLayout::cameraGoalX = cameraGoalX;
            StageLayout::goalSet = true;
            timer = boss == BossController::MONTY_TANK ? 10 : 30;
            phase = PHASE_CAMERA_LEAVES;
        }
        break;
    case PHASE_CAMERA_LEAVES:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_PLAYER_WALKS;
            phase = PHASE_PLAYER_WALKS;
        }
        break;
    case PHASE_PLAYER_WALKS:
        if (Stage::cameraX[0] >= cameraGoalX - FX32(80)) {
            Stage::endFlags &= ~Stage::END_PLAYER_WALKS;
            if (Save::animationPlayed()) {
                timer = 30;
                phase = PHASE_WAITS_FOR_WALK;
            } else {
                phase = PHASE_PEACH_IS_NEAR;
            }
        }
        break;
    case PHASE_PEACH_IS_NEAR:
        if (Stage::cameraX[0] >= cameraGoalX - FX32(56)) {
            Stage::endFlags |= Stage::END_PEACH_IS_SEEN;
            phase = PHASE_CAMERA_ARRIVES;
        }
        break;
    case PHASE_CAMERA_ARRIVES:
        if (cameraGoalX == Stage::cameraX[0]) {
            Stage::stageLayout->stopCamera((s16)((cameraGoalX + VIEW_SIDE) >> 12), CAMERA_LEFT);
            Stage::stageLayout->stopCamera((s16)(((cameraGoalX + VIEW_SIDE) >> 12) + 256), CAMERA_RIGHT);
            Stage::zoomCenter = Stage::ZOOM_AROUND_ROOM;
            Stage::setZoom(CLOSE_UP, 20, 0, 0);
            phase = PHASE_WAITS_FOR_BOWSER_JR;
            timer = 300;
        }
        break;
    case PHASE_WAITS_FOR_BOWSER_JR:
        if (Stage::endFlags & Stage::END_BOWSER_JR_IS_GONE) {
            Stage::endFlags |= Stage::END_OVER;
            phase = PHASE_DONE;
        }
        break;
    case PHASE_WAITS_FOR_WALK:
        timer--;
        if (timer == 0) {
            Vec3 player = Game::getPlayer(0)->position;
            SND::playSFX(SFX_VOICE_WONDERS, &player);
            ((Peach*)ProcessManager::getNextObjectByObjectID(Peach::PEACH_ID, NULL))->told = true;
            timer = 60;
            phase = PHASE_SIGN_TURNS;
        }
        break;
    case PHASE_SIGN_TURNS:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_PLAYER_WALKS;
            timer = 120;
            phase = PHASE_LEAVES;
        }
        break;
    case PHASE_LEAVES:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_OVER;
            phase = PHASE_DONE;
        }
        break;
    case PHASE_COUNTS_TIME:
        if (!(Stage::endFlags & Stage::END_COUNTS_TIME)) {
            timer = 90;
            phase = PHASE_FADES;
        }
        break;
    case PHASE_FADES:
        timer--;
        if (timer == 0) {
            Game::fader.fadingMode = FadeMask::MODE_PLAYER_ON_SCREEN;
            Stage::endFlags |= Stage::END_OVER;
            phase = PHASE_DONE;
        }
        break;
    }
    return true;
}

bool BossKey::breakWallTile(s32 tiles)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(wallPosition.x), TILE_PIXEL(-wallPosition.y),
                                   StageLayout::REPLACE_WITH_NOTHING);
    Block::spawnPieces(wallPosition.x, wallPosition.y, Block::UPWARDS, 1, ACTOR_NORMAL, 3, 7);
    Vec3 smoke = wallPosition;
    smoke.z = position.z;
    Particle::Handler::createSmokePuff(smoke);
    wallPosition.y -= TILE_SIZE;
    wallTilesGone++;
    return wallTilesGone >= (u32)tiles;
}

bool BossKey::flyingState()
{
    if (updateStep == 0) {
        updateStep++;
        accelV = FX32(-0.1875);
        u32 index = boss;
        if (index >= TARGET_COUNT)
            index = 0;
        velH = 0;
        Actor* marker = (Actor*)ProcessManager::getNextObjectByObjectID(BossRoomMarker::BOSS_ROOM_MARKER_ID, NULL);
        target.x = targets[index].x;
        target.y = targets[index].y;
        target.z = targets[index].z;
        if (marker != NULL) {
            target = marker->position;
            target.y -= TILE_SIZE;
            target.x -= HALF_TILE;
        }
        arc.init(target, position, FX32(80), 40);
        target.x += TILE_SIZE;
        ringEmitterIDs[0] = 0;
        ringEmitterIDs[1] = 0;
        trailEmitterID = 0;
        updateRing();
        updateTrail();
        SND::playSFX(SFX_KEY, &position);
        return true;
    }
    if (updateStep == -1)
        return true;

    if (updateStep == FLYING_ARC) {
        if (arc.process(position)) {
            velocity.x = 0;
            velH = 0;
            activeCollider.link();
            updateStep++;
            velocity.y = FX32(2);
            landedPosition = position;
            SND::playSFX(SFX_KEY_BOUNCE, &position);
        }
        rotation.y += SPIN;
        updateTrail();
        updateRing();
    } else if (updateStep == FLYING_BOUNCES) {
        checkTaken();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING && velocity.y < 0) {
            velocity.y = -velocity.y;
            if (velocity.y <= FX32(0.1875)) {
                velocity.y = 0;
                velocity.x = 0;
            }
            velocity.y >>= 1;
            if (velocity.y > 0)
                SND::playSFX(SFX_KEY_BOUNCE, &position);
        }
        rotation.y += SPIN;
        updateRing();
        if (velocity.y != 0)
            updateTrail();
    } else {
        checkTaken();
        rotation.y += SPIN;
        updateRing();
    }
    return true;
}

void BossKey::updateTrail()
{
    trailEmitterID = Particle::Handler::runEmitter(trailEmitterID, PARTICLE_TRAIL, position, NULL, NULL, NULL, NULL);
}

void BossKey::updateRing()
{
    ringEmitterIDs[0] = Particle::Handler::runEmitter(ringEmitterIDs[0], PARTICLE_RING, position, NULL, NULL, NULL,
                                                      NULL);
    ringEmitterIDs[1] = Particle::Handler::runEmitter(ringEmitterIDs[1], PARTICLE_RING_2, position, NULL, NULL, NULL,
                                                      NULL);
}

bool BossKey::checkTaken()
{
    if (activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER)) {
        Stage::stageClearerID = activeCollider.collidedPlayerID;
        activeCollider.unlink();
        switchState(sTaken);
        Player* player;
        if (Game::getPlayerCount() == 1)
            player = Game::getLocalPlayer();
        else
            player = Game::getPlayer(Stage::stageClearerID);
        SND::playSFX(SFX_KEY, &position);
        player->physicsFlag |= PlayerBase::PHYSICS_BOSS_DEFEATED;
        Vec3 place = position;
        Game::setBossSwitchPosition(place);
    }
    return false;
}

void BossKey::onBlockHit()
{
    velocity.y = FX32(2);
}

bool BossKey::updateState()
{
    if (updateFunction == NULL)
        switchState(sFlying);
    return (this->**updateFunction)();
}

bool BossKey::switchState(const StateFunction& function)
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

bool BossKey::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* BossKey::construct()
{
    return new BossKey;
}
