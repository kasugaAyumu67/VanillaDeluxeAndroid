// ov089
#include "Actors/WarpCannon.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMapScene.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x5F8,
    FILE_MODEL = 0x5F9,
    FILE_WORLD_NUMBERS = 0x5FA
};

enum {
    SFX_MARIO_FLIES = 0x44,
    SFX_LUIGI_FLIES = 0x140,
    SFX_RISES = 0x19D,
    SFX_BARREL_MOVES = 0x19E,
    SFX_BARREL_STOPS = 0x19F,
    SFX_TURNS = 0x1A0
};

enum {
    PARTICLE_SHOT_1 = 0x7B,
    PARTICLE_SHOT_2 = 0x7C,
    PARTICLE_SHOT_3 = 0x7D
};

enum {                                      // of the model
    NODE_BATTERY = 2,
    NODE_BARREL = 4,
    NODE_MUZZLE = 8
};

enum { MAX_WORLD = 8, FIRST_WORLD = 5 };    // the ones its front has a number for

enum { PAUSE_TIME = 16 };                   // frames, before each step

enum { ENTRANCE_AFTER_SHOT = 1 };

#define LOWERED 0xA000                      // batteryPosition.x
#define RISEN FX32(48)
#define RISE_SPEED FX32(1)

#define START_ANGLE 0x4000
#define TURN_SPEED 0x200
#define WHOLE_TURN 0xDC00
#define FLAT_ANGLE -0x4000                  // of the barrel
#define SHOOT_ANGLE -0x2000
#define BARREL_SPEED 0x100

#define OPENING_WIDTH FX32(8)               // to each side
#define OPENING_HEIGHT FX32(24)

#define SHOOT_SPEED FX32(4)
#define SHOOT_DIRECTION 0x6000
#define SHOOT_FRAMES 60

const s16 WarpCannon::targetAngles[2] = { -0x1C00, 0x1C00 };
const AcConfig WarpCannon::acConfig = {
    { 0, FX32(-24), FX32(24), FX32(22) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL
};
const ColliderInfo WarpCannon::colliderInfo = {
    FX32(-12), FX32(24), FX32(12), FX32(-16), topCollision, NULL, NULL
};

const WarpCannon::StateFunction WarpCannon::aimFunction = &WarpCannon::aimState;
const WarpCannon::StateFunction WarpCannon::waitFunction = &WarpCannon::waitState;
const WarpCannon::StateFunction WarpCannon::shootFunction = &WarpCannon::shootState;
const WarpCannon::StateFunction WarpCannon::riseFunction = &WarpCannon::riseState;
const WarpCannon::StateFunction WarpCannon::emptyFunction = &WarpCannon::emptyState;
const WarpCannon::StateFunction WarpCannon::turnFunction = &WarpCannon::turnState;

const ActorProfile WarpCannon::profile = { WarpCannon::construct, 0x10D, 0x67, WarpCannon::loadResources };

s32 WarpCannon::onDestroy()
{
    collider.unlink();
    topPlatform.unlink();
    leftPlatform.unlink();
    rightPlatform.unlink();
    return 1;
}

void WarpCannon::onCleanupResources()
{
}

void WarpCannon::updateAnimation()
{
}

s32 WarpCannon::onRender()
{
    Vec3 place = position;
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
#ifdef NSMB_PC
    PC_modelVariant = worldFrame;
#endif
    model.drawAt(Game::modelMatrix, &scale);
    model.getNodePosition(NODE_BARREL, seat);
    model.getNodePosition(NODE_MUZZLE, muzzle);
    return 1;
}

bool WarpCannon::updateMain()
{
    updateState();
    collider.updatePosition();
    topPlatform.follow();
    leftPlatform.follow();
    rightPlatform.follow();
    if (holdsPlayer) {
        Player* player = Game::getPlayer(playerID);
        player->waitInCannon(*this, seat, -barrelAngle, batteryAngle + 0x4400);
        u32 world = settings >> SETTING_WORLD_SHIFT;
        u32 nextWorld = world != 0 ? world - 1 : Save::mainSave.currentWorld;
        Game::worldMapSettings = nextWorld | WorldMapScene::SETTING_NEXT_WORLD;
    }
    playerOnTop = false;
    destroyInactive(0);
    return true;
}

s32 WarpCannon::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    position.x += TILE_SIZE;
    position.y += TILE_SIZE;
    position.z = FX32(384);
    batteryPosition.x = LOWERED;
    batteryPosition.y = 0;
    batteryPosition.z = 0;
    forceRender = true;
    batteryAngle = START_ANGLE;
    unk6C8 = position.y + FX32(32);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    barrelAngle = 0;
    holdsPlayer = false;
    playerOnTop = false;

    worldFrame = settings >> SETTING_WORLD_SHIFT & 0xF;
    if (worldFrame > MAX_WORLD)
        worldFrame = 0;
    if (worldFrame >= FIRST_WORLD)
        worldFrame -= FIRST_WORLD;
    else
        worldFrame = 0;
    worldNumber.setFrame(worldFrame);

    activeCollider.init(this, acConfig, LAYER_FRONT);
    colliderScale.x = FX32(1.125);
    colliderScale.y = FX32(1.125);
    colliderScale.z = FX32(1.125);
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.link();
    initPlatforms();
    activeSize.x = 256;
    activeSize.y = 256;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 256;
    renderSize.y = 256;
    model.init(0, FrameCtrl::ONCE, FX32(1), 0);
    switchState(waitFunction);
    activeCollider.link();
    return 1;
}

void WarpCannon::initPlatforms()
{
    topPlatform.init(this, FX32(24), FX32(9), FX32(-24), FX32(9));
    topPlatform.link();
    leftPlatform.init(this, FX32(-24), FX32(9), FX32(-32), FX32(-4));
    leftPlatform.link();
    rightPlatform.init(this, FX32(32), FX32(-4), FX32(24), FX32(9));
    rightPlatform.link();
}

bool WarpCannon::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return worldNumber.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_WORLD_NUMBERS), 0, model.texture);
}

void WarpCannon::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

void WarpCannon::modelCallback(NNSG3dRS* state)
{
    NNSG3dJntAnmResult* joint = state->pJntAnmResult;
    s32 node = NNS_G3dRSGetCurrentNodeID(state);
    WarpCannon* cannon = (WarpCannon*)state->pRenderObj->ptrUser;
    if (cannon == NULL)
        return;
    if (node == NODE_BATTERY) {
        joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
        joint->trans.x = cannon->batteryPosition.x;
        joint->trans.y = cannon->batteryPosition.y;
        joint->trans.z = cannon->batteryPosition.z;
        MTX::setRotationX(Game::modelMatrix, cannon->batteryAngle);
        MTX::getRotation(Game::modelMatrix, state->pJntAnmResult->rot);
    }
    if (node == NODE_BARREL) {
        state->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
        MTX::setRotationZ(Game::modelMatrix, cannon->barrelAngle);
        MTX::getRotation(Game::modelMatrix, state->pJntAnmResult->rot);
    }
}

void WarpCannon::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool WarpCannon::emptyState()
{
    if (updateStep == 0) {
        updateStep++;
        holdsPlayer = false;
    } else if (updateStep != -1) {
        model.update();
    }
    return true;
}

bool WarpCannon::shootState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = FX32(1);
        velocity.z = 0;
        timer = PAUSE_TIME;
    } else if (updateStep != -1) {
        if (timer != 0)
            timer--;
        if (timer == 0) {
            Player* player = Game::getPlayer(playerID);
            if (player->shootFromCannon(*this, SHOOT_SPEED, -barrelAngle, SHOOT_DIRECTION, true, true, SHOOT_FRAMES)) {
                switchState(emptyFunction);
                Entrance::setTargetEntrance(ENTRANCE_AFTER_SHOT);
                if (Game::getPlayerCharacter(playerID) == 0)
                    SND::playSFX(SFX_MARIO_FLIES, &position);
                else
                    SND::playSFX(SFX_LUIGI_FLIES, &position);
                Vec3 way = Vec3::sub(muzzle, seat);
                way.normalize();
                VecFx16 axis;
                axis.x = way.x;
                axis.y = way.y;
                axis.z = way.z;
                Particle::Handler::createParticleAxis(PARTICLE_SHOT_1, muzzle, &axis);
                Particle::Handler::createParticleAxis(PARTICLE_SHOT_2, muzzle, &axis);
                Particle::Handler::createParticleAxis(PARTICLE_SHOT_3, muzzle, &axis);
            }
            model.update();
        }
    }
    return true;
}

bool WarpCannon::aimState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = PAUSE_TIME;
    } else if (updateStep != -1) {
        if (timer != 0)
            timer--;
        if (timer == 1)
            SND::playSFX(SFX_BARREL_MOVES, &position);
        if (timer == 0) {
            barrelAngle += BARREL_SPEED;
            if (barrelAngle >= SHOOT_ANGLE) {
                barrelAngle = SHOOT_ANGLE;
                SND::playSFX(SFX_BARREL_STOPS, &position);
                switchState(shootFunction);
            }
        }
    }
    return true;
}

// Almost once around, and the barrel goes down on the way.
bool WarpCannon::turnState()
{
    if (updateStep == 0) {
        updateStep++;
        targetAngle = targetAngles[1];
        timer = PAUSE_TIME;
        turnedAngle = 0;
        barrelLowered = false;
    } else if (updateStep != -1) {
        if (timer != 0)
            timer--;
        if (timer == 1)
            SND::playSFX(SFX_BARREL_MOVES, &position);
        if (timer == 0) {
            barrelAngle -= BARREL_SPEED;
            if (barrelAngle <= FLAT_ANGLE) {
                barrelAngle = FLAT_ANGLE;
                if (!barrelLowered) {
                    SND::playSFX(SFX_BARREL_STOPS, &position);
                    barrelLowered = true;
                }
            }
            batteryAngle += TURN_SPEED;
            turnedAngle += TURN_SPEED;
            if (turnedAngle >= WHOLE_TURN) {
                batteryAngle = targetAngle;
                switchState(aimFunction);
            }
            SND::playSFXContinuous(SFX_TURNS, &position);
        }
    }
    return true;
}

bool WarpCannon::riseState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = PAUSE_TIME;
    } else if (updateStep != -1) {
        if (timer != 0)
            timer--;
        if (timer == 1)
            SND::playSFX(SFX_RISES, &position);
        if (timer == 0) {
            batteryPosition.x += RISE_SPEED;
            if (batteryPosition.x >= RISEN) {
                batteryPosition.x = RISEN;
                switchState(turnFunction);
            }
        }
    }
    return true;
}

bool WarpCannon::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        enterStep = ENTER_WAITS;
    } else if (updateStep != -1) {
        if (enterStep == ENTER_WAITS) {
            if (playerOnTop) {
                Player* player = Game::getPlayer(topPlayerID);
                if (player->getCannonTrigger()) {
                    enterStep = ENTER_CLIMBS_IN;
                    Vec3 opening = player->position;
                    opening.x = position.x;
                    opening.y = position.y + OPENING_HEIGHT;
                    player->enterCannon(opening);
                    Stage::clockStops |= Stage::CLOCK_BOSS;
                    Stage::busyFlags |= Stage::BUSY_TRANSITION;
                }
            }
        } else if (enterStep == ENTER_CLIMBS_IN) {
            if (Game::getPlayer(topPlayerID)->subActionFlag & PlayerBase::SUB_ACTION_IN_PIPE_CANNON) {
                playerID = topPlayerID;
                holdsPlayer = true;
                collider.unlink();
                topPlatform.unlink();
                leftPlatform.unlink();
                rightPlatform.unlink();
                switchState(riseFunction);
            }
        }
    }
    return true;
}

void WarpCannon::topCollision(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    if (static_cast<Player&>(other).isMega())
        return;
    WarpCannon& cannon = static_cast<WarpCannon&>(self);
    fx32 distance = other.position.x - self.position.x;
    if (MATH_ABS(distance) <= OPENING_WIDTH) {
        cannon.topPlayerID = other.linkedPlayerID;
        cannon.playerOnTop = true;
    }
}

bool WarpCannon::updateState()
{
    if (updateFunction == NULL)
        switchState(waitFunction);
    return (this->**updateFunction)();
}

bool WarpCannon::switchState(const StateFunction& function)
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

bool WarpCannon::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_WORLD_NUMBERS, false);
    return true;
}

Object* WarpCannon::construct()
{
    return new WarpCannon;
}
