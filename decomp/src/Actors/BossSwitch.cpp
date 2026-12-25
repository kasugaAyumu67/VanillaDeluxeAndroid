// ov013
#include "Actors/BossController.hpp"
#include "Actors/BossSwitch.hpp"
#include "Actors/Bowser.hpp"
#include "Actors/Peach.hpp"
#include "Actors/Switch.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Save.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// The scene in the castles' last rooms goes on like BossKey's: the wall to the right opens, the player walks on to
// Bowser Jr., and he runs off with Peach. In the last castle she comes free instead.

enum { SFX_PRESSED = 8 };

enum {
    BRIDGE_PIECES = 14,
    LAST_BRIDGE_PIECES = 20,
    CAGE_TILES = 4
};

#define CLOSE_UP FX32(0.75)

// The room is as wide as the DS's screen, which is the middle of a wide view.
#ifdef NSMB_PC
#define VIEW_SIDE PC_viewSide(0)
#else
#define VIEW_SIDE 0
#endif
#define HALF_TILE FX32(8)

const u16 BossSwitch::pictures[PICTURE_COUNT] = { 9, 10, 11 };
const ActorProfile BossSwitch::profile = { construct, BOSS_SWITCH_ID, 0x9B, NULL };

static inline Peach* getPeach()
{
    return (Peach*)ProcessManager::getNextObjectByObjectID(Peach::PEACH_ID, NULL);
}

s32 BossSwitch::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 BossSwitch::onRender()
{
    if (state != &BossSwitch::bridgeState) {
        Vec2 unscaled(FX32(1), FX32(1));
        s16 pivot[2] = { 0, -8 };
        OAM::drawSprite(Switch::pictures[pictures[picture]], position.x, position.y, OAM::FLAGS_NONE, 0, 0, &unscaled,
                        rotation.z, pivot, OAM::SETTINGS_NONE);
    }
    return 1;
}

s32 BossSwitch::onCreate()
{
    onFloor = settings & SETTING_ON_FLOOR;
    position.x += HALF_TILE;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    collider.initEx(this, FX32(-8), FX32(16), FX32(16), 0, onTouchTop, onTouchBottom, onTouchSide, 0, 0, NULL);
    collider.link();
    pressed = false;
    picture = 0;
    boss = BOSS_UNKNOWN;
    switchState(&BossSwitch::waitState, 0);
    forceUpdate = true;
    collisionType = COLLISION_UNK1;
    return 1;
}

bool BossSwitch::updateMain()
{
    updateState();
    collider.updatePosition();
    return true;
}

bool BossSwitch::updateState()
{
    return (this->*state)(0);
}

inline void BossSwitch::prepareScene()
{
    picture = 0;
    timer = 10;
    bridgePosition = position;
    bridgePosition.x -= FX32(48);
    if (!onFloor)
        bridgePosition.y -= TILE_SIZE;
    phase = PHASE_BRIDGE;
    wallPosition = position;
    unk494 = wallPosition.x + FX32(32);
    wallPosition.x += TILE_SIZE;
    wallPosition.y += FX32(64);
    if (boss == BossController::LAST_CASTLE)
        getPeach()->told = true;
}

inline void BossSwitch::updateBridge()
{
    timer--;
    if (timer == 0) {
        Particle::Handler::createSmokePuff(bridgePosition);
        Stage::stageLayout->changeTile(TILE_PIXEL(bridgePosition.x), TILE_PIXEL(-bridgePosition.y),
                                       StageLayout::REPLACE_WITH_NOTHING);
        Block::spawnPieces(bridgePosition.x, bridgePosition.y, Block::UPWARDS, 1, ACTOR_NORMAL, 3, 4);
        timer = 5;
        bridgePosition.x -= TILE_SIZE;
        picture++;
        if (picture >= (boss != BossController::LAST_CASTLE ? BRIDGE_PIECES : LAST_BRIDGE_PIECES)) {
            timer = 120;
            phase = PHASE_WAITS_FOR_FALL;
        }
    } else if (picture == 0 && timer == 9) {
        Stage::setZoom(FX32(1), 20, 0, 0);
    }
}

inline void BossSwitch::openWall()
{
    if (wallTilesGone == 0) {
        Stage::endFlags |= Stage::END_PLAYER_TURNS;
        Stage::requests |= Stage::STAGE_HIDES_HUD;
    }
    phaseTimer = 8;
    bool isOpen = false;
    switch (boss) {
    case BossController::BOWSER:
        isOpen = breakWallTile(4);
        break;
    case BossController::DRY_BOWSER:
        isOpen = breakWallTile(4);
        break;
    case BossController::LAST_CASTLE:
        wallPosition = getPeach()->position;
        wallPosition.x -= TILE_SIZE;
        breakCage();
        phase = PHASE_FREES_PEACH;
        break;
    default:
        Stage::endFlags |= Stage::END_OVER;
        break;
    }
    if (isOpen) {
        phase = PHASE_WALL_IS_OPEN;
        phaseTimer = 31;
    }
}

bool BossSwitch::bridgeState(s32 arg)
{
    if (updateStep == 0) {
        prepareScene();
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case PHASE_BRIDGE:
        updateBridge();
        break;
    case PHASE_WAITS_FOR_FALL:
        if (Bowser::getFightStatus() == Bowser::FIGHT_BOWSER_GONE) {
            if (boss == BossController::LAST_CASTLE) {
                Vec3 place = Game::getPlayer(0)->position;
                place.x += FX32(320);
                place.y += FX32(48);
                Stage::zoomCenter = Stage::ZOOM_AROUND_POINT;
                Stage::zoomCenterX = place.x;
                Stage::zoomCenterY = -place.y;
                Stage::setZoom(CLOSE_UP, 240, 0, 0);
            } else {
                Stage::setZoom(CLOSE_UP, 30, 0, 0);
            }
            Game::getPlayer(0)->physicsFlag |= Player::PHYSICS_BOSS_DEFEATED;
            timer = 80;
            phase = PHASE_WAITS_FOR_POSE;
        }
        break;
    case PHASE_WAITS_FOR_POSE:
        if (!(Stage::endFlags & Stage::END_PLAYER_POSED))
            break;
        Stage::endFlags |= Stage::END_COUNTS_TIME;
        if (boss == BossController::LAST_CASTLE) {
            wallTilesGone = 0;
            phase = PHASE_PAUSE;
            phaseTimer = 60;
        } else if (Save::animationPlayed()) {
            phase = PHASE_COUNTS_TIME;
        } else {
            wallTilesGone = 0;
            phase = PHASE_PAUSE;
            phaseTimer = 10;
        }
        break;
    case PHASE_PAUSE:
        phaseTimer--;
        if (phaseTimer != 0)
            break;
        if (boss != BossController::LAST_CASTLE) {
            cameraGoalX = (Stage::cameraX[0] + FX32(192)) & 0xFFF000;
#ifdef NSMB_PC
            if (VIEW_SIDE != 0)         // the DS's picture ends with the room here, a wide one behind it
                cameraGoalX = (Stage::scrollLimitRight[0] - VIEW_SIDE) & 0xFFF000;
#endif
            phaseTimer = 68;
            wallTilesGone = 0;
            phase = PHASE_OPENS_WALL;
        } else {
            StageLayout::cameraGoalX = FX32(112);
            Vec3 place = Game::getPlayer(0)->position;
            place.y += FX32(32);
            Stage::zoomCenterX = place.x;
            Stage::zoomCenterY = -place.y;
            Stage::zoomCenter = Stage::ZOOM_AROUND_POINT;
            Stage::setZoom(FX32(1), 40, 0, 0);
            Stage::requests |= Stage::STAGE_HIDES_HUD;
            phaseTimer = 60;
            wallTilesGone = 0;
            phase = PHASE_FREES_PEACH;
        }
        break;
    case PHASE_OPENS_WALL:
        phaseTimer--;
        if (phaseTimer == 0)
            openWall();
        break;
    case PHASE_WALL_IS_OPEN:
        phaseTimer--;
        if (phaseTimer == 0) {
            Stage::setZoom(FX32(1), 20, 0, 0);
            StageLayout::cameraGoalX = cameraGoalX;
            StageLayout::goalSet = true;
            phaseTimer = 30;
            phase = PHASE_CAMERA_LEAVES;
        }
        break;
    case PHASE_CAMERA_LEAVES:
        phaseTimer--;
        if (phaseTimer == 0) {
            Stage::endFlags |= Stage::END_PLAYER_WALKS;
            phase = PHASE_PLAYER_WALKS;
        }
        break;
    case PHASE_PLAYER_WALKS:
        if (Stage::cameraX[0] >= cameraGoalX - FX32(48)) {
            Stage::endFlags &= ~Stage::END_PLAYER_WALKS;
            phase = PHASE_PEACH_IS_NEAR;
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
            phaseTimer = 300;
        }
        break;
    case PHASE_WAITS_FOR_BOWSER_JR:
        if (Stage::endFlags & Stage::END_BOWSER_JR_IS_GONE) {
            Stage::endFlags |= Stage::END_OVER;
            phase = PHASE_DONE;
        }
        break;
    case PHASE_COUNTS_TIME:
        if (!(Stage::endFlags & Stage::END_COUNTS_TIME)) {
            phaseTimer = 90;
            phase = PHASE_FADES;
        }
        break;
    case PHASE_FADES:
        phaseTimer--;
        if (phaseTimer == 0) {
            Game::fader.fadingMode = FadeMask::MODE_PLAYER_ON_SCREEN;
            Stage::endFlags |= Stage::END_OVER;
            phase = PHASE_DONE;
        }
        break;
    case PHASE_FREES_PEACH:
        phaseTimer--;
        if (phaseTimer == 0) {
            wallPosition = getPeach()->position;
            wallPosition.x -= FX32(32);
            breakCage();
            phase = PHASE_TELLS_PEACH;
        }
        break;
    case PHASE_TELLS_PEACH:
        getPeach()->told = true;
        phase = PHASE_LAST_CASTLE_DONE;
        break;
    }
    return true;
}

void BossSwitch::breakCage()
{
    for (s32 i = 0; i < CAGE_TILES; i++) {
        Stage::stageLayout->changeTile(TILE_PIXEL(wallPosition.x), TILE_PIXEL(-wallPosition.y),
                                       StageLayout::REPLACE_WITH_NOTHING);
        Block::spawnPieces(wallPosition.x, wallPosition.y, Block::UPWARDS, 1, ACTOR_NORMAL, 3, 4);
        Vec3 smoke = wallPosition;
        smoke.x += HALF_TILE;
        smoke.y -= HALF_TILE;
        Particle::Handler::createSmokePuff(smoke);
        wallPosition.x += TILE_SIZE;
    }
}

bool BossSwitch::breakWallTile(s32 tiles)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(wallPosition.x), TILE_PIXEL(-wallPosition.y),
                                   StageLayout::REPLACE_WITH_NOTHING);
    Block::spawnPieces(wallPosition.x, wallPosition.y, Block::UPWARDS, 1, ACTOR_NORMAL, 3, 7);
    Vec3 smoke = wallPosition;
    smoke.x += HALF_TILE;
    smoke.y -= HALF_TILE;
    Particle::Handler::createSmokePuff(smoke);
    wallPosition.y -= TILE_SIZE;
    wallTilesGone++;
    return wallTilesGone >= (u32)tiles;
}

bool BossSwitch::pressedState(s32 arg)
{
    if (updateStep == 0) {
        Player* player = Game::getPlayer(0);
        player->scoreComboStandard = 0;
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        player->beginBossDefeatCutscene();
        picture = 1;
        timer = 2;
        eventID = events.first - 1;
        SND::playSFX(SFX_PRESSED, &position);
        collider.initEx(this, FX32(-8), FX32(4), FX32(8), 0, onTouchTop, onTouchBottom, onTouchSide, 0, 0, NULL);
        updateStep++;
    } else if (updateStep != -1) {
        if (timer != 0)
            timer--;
        if (timer == 0) {
            picture++;
            if (picture >= PICTURE_COUNT - 1) {
                setTimedEvent(eventID, 0, true, false, false);
                switchState(&BossSwitch::bridgeState, 0);
                Game::setPlayerLookAtPosition(Vec3(position.x - FX32(64), position.y - FX32(64), position.z));
                Game::setBossSwitchPosition(Vec3(position.x + FX32(4), position.y, position.z));
            }
        }
    }
    return true;
}

bool BossSwitch::waitState(s32 arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (boss == BOSS_UNKNOWN) {
            Base* controller = ProcessManager::getNextObjectByObjectID(BossController::BOSS_CONTROLLER_ID, NULL);
            if (controller != NULL) {
                controllerSettings = ProcessManager::getObjectByID(controller->guid)->settings;
                boss = BossController::getBoss(controllerSettings);
                zone = BossController::getZone(controllerSettings);
            }
        }
        if (pressed) {
            collider.unlink();
            switchState(&BossSwitch::pressedState, 0);
            if (boss == BOSS_UNKNOWN)
                boss = BossController::LAST_CASTLE;
        }
    }
    return true;
}

bool BossSwitch::switchState(StateFunction next, s32 arg)
{
    if (state == next)
        return true;
    if (isSet(state)) {
        updateStep = -1;
        (this->*state)(arg);
    }
    state = next;
    if (isSet(state)) {
        updateStep = 0;
        (this->*state)(arg);
    }
    return true;
}

void BossSwitch::onTouchSide(StageActor& self, StageActor& other)
{
}

void BossSwitch::onTouchBottom(StageActor& self, StageActor& other)
{
}

void BossSwitch::onTouchTop(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    BossSwitch& bossSwitch = static_cast<BossSwitch&>(self);
    if (bossSwitch.unk4A6 == 0)
        bossSwitch.pressed = true;
}

Object* BossSwitch::construct()
{
    return new BossSwitch;
}
