// ov012
#include "Actors/Flagpole.hpp"
#include "Actors/GoalFlag.hpp"
#include "Game/Block.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/OAM.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_WHOLE_MODEL = 0x4AA,
    FILE_WHOLE_MODEL_RED = 0x4AB,
    FILE_FLAG_ANIMATION = 0x5A7,
    FILE_FLAG_MODEL = 0x5A8,
    FILE_FLAG_MODEL_RED = 0x5A9
};

enum {                                      // StageLayout::Replacement
    TILE_BASE_LEFT = 0x86,                  // the block the pole stands on, without the pole
    TILE_BASE_RIGHT = 0x87
};

enum { PIECES_WOOD = 2 };                   // of Block::spawnPieces
enum { NOBODY = -1 };

enum { POLE_TILES = 9 };                    // how high it is
enum { HEIGHT_STEP = 18 };                  // pixels for each of heightPoints

#define FLAG_X FX32(-2)                     // from the pole
#define FLAG_Y FX32(106)
#define MODEL_SCALE FX32(0.69922)
#define FLAG_ANIMATION_SPEED FX32(0.5)
#define FLAG_SLIDE_SPEED FX32(1.5)

#define PLAYER_STOP_X FX32(24)              // a mega player doesn't walk on from here
#define MEGA_GOAL_X FX32(72)
#define BROKEN_JUMP_Y FX32(72)
#define BROKEN_VELOCITY_Y FX32(-2)
#define BROKEN_SPIN 0x800

#define MEGA_POINTS 8000
#define MEGA_DESTRUCTION_POINTS 200

#define POINTS_FLAGS ((OAM::Flags)(OAM::NO_TRANSFORM | OAM::BEHIND))

const fx32 Flagpole::brokenVelocitiesX[2] = { FX32(-4), FX32(4) };
const u16 Flagpole::heightPoints[HEIGHT_COUNT] = { POINTS_8000, 7, 6, 5, 4, 3, 2, 1 };
const AcConfig Flagpole::poleAcConfig = {
    { 0, FX32(72), FX32(3), FX32(72) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, NULL
};
const AcConfig Flagpole::topAcConfig = {
    { 0, FX32(147), FX32(3), FX32(3) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, Flagpole::topCallback
};
const AcConfig Flagpole::aboveAcConfig = {
    { FX32(8), FX32(528), FX32(6), FX32(384) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0, Flagpole::aboveCallback
};
const s32 Flagpole::heightScores[HEIGHT_COUNT] = { 8000, 4000, 2000, 1000, 800, 400, 200, 100 };

const Flagpole::StateFunction Flagpole::slideFunction = &Flagpole::slideState;
const Flagpole::StateFunction Flagpole::waitFunction = &Flagpole::waitState;
const Flagpole::StateFunction Flagpole::brokenFunction = &Flagpole::brokenState;
const Flagpole::StateFunction Flagpole::endFunction = &Flagpole::endState;

const ActorProfile Flagpole::profile = { Flagpole::construct, 0x24, 0x31, Flagpole::loadResources };
const ColliderInfo Flagpole::baseColliderInfo = {
    FX32(-16), 0, FX32(16), FX32(-16), Flagpole::baseTopCallback, NULL, Flagpole::baseSideCallback
};

s32 Flagpole::onDestroy()
{
    baseCollider.unlink();
    aboveCollider.unlink();
    topCollider.unlink();
    return 1;
}

void Flagpole::onCleanupResources()
{
}

static inline void setModelMatrix(const Vec3& position, const Vec3s& rotation)
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
}

s32 Flagpole::onRender()
{
    Vec3 modelPosition(position);
    Vec3s modelRotation(rotation);
    if (isBroken) {
        modelRotation.y = 0;
        applyFireballWiggle();
        wrapPosition(modelPosition, &modelRotation, true);
        setModelMatrix(modelPosition, modelRotation);
        wholeModel.matrix = Game::modelMatrix;
        wholeModel.draw(&wiggleScale);
        Vec2 place(poleX + FX32(12), pointsY);
        OAM::drawSprite(Effect::pointsPictures[points - 1], place.x, place.y, POINTS_FLAGS, 0, 1, NULL, 0, NULL,
                        OAM::SETTINGS_NONE);
    } else {
        modelPosition = flagPosition;
        applyFireballWiggle();
        wrapPosition(modelPosition, &modelRotation, true);
        setModelMatrix(modelPosition, modelRotation);
        model.matrix = Game::modelMatrix;
        model.draw(&wiggleScale);
        if (points != POINTS_NONE) {
            Vec3 place(position);
            place.x -= FX32(16);
            place.y = pointsY;
            OAM::drawSprite(Effect::pointsPictures[points - 1], place.x, place.y, POINTS_FLAGS, 0, 1, NULL, 0, NULL,
                            OAM::SETTINGS_NONE);
        }
    }
    return 1;
}

s32 Flagpole::onUpdate()
{
    Player* player = Game::getPlayer(Game::localPlayerID);
    baseCollider.unlink();
    aboveCollider.unlink();
    topCollider.unlink();
    if (!player->isMega()) {
        baseCollider.link();
        aboveCollider.link();
        topCollider.link();
    } else if (updateFunction != &brokenFunction) {
        Vec3 place(player->position);
        if (place.x >= position.x + PLAYER_STOP_X) {
            player->velH = 0;
            place.x = position.x + PLAYER_STOP_X;
            player->position = place;
        }
    }
    updateState();
    destroyInactive(0);
    lastTopTouched = topTouched;
    topTouched = false;
    return 1;
}

s32 Flagpole::onCreate()
{
    isSecretExit = settings >> SETTING_SECRET_EXIT_SHIFT & 0xF;
    if (!isInActiveView())
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    flagPosition.x = position.x + FLAG_X;
    flagPosition.y = position.y + FLAG_Y;
    flagPosition.z = 0;
    poleX = position.x - FX32(16);
    poleTopY = position.y + FX32(128);
    poleBottomY = position.y;
    pointsY = position.y;
    position.y -= FX32(16);
    points = POINTS_NONE;
    isBroken = false;
    lastTopTouched = false;
    topTouched = false;

    activeCollider.init(this, poleAcConfig, 0);
    activeCollider.link();
    topCollider.init(this, topAcConfig, 0);
    topCollider.link();
    aboveCollider.init(this, aboveAcConfig, 0);
    aboveCollider.link();
    colliderScale.x = FX32(1);
    colliderScale.y = FX32(1);
    colliderScale.z = FX32(1);
    baseCollider.init(this, baseColliderInfo, 0, 0, &colliderScale);
    baseCollider.link();

    scale.x = MODEL_SCALE;
    scale.y = MODEL_SCALE;
    scale.z = MODEL_SCALE;
    rotation.y = -0x4000;
    Stage::flagpoleX = position.x + FX32(2);
    switchState(waitFunction);
    model.init(0, FrameCtrl::LOOPING, FLAG_ANIMATION_SPEED, 0);
    collisionType = 0;
    return 1;
}

bool Flagpole::onPrepareResources()
{
    if (!isSecretExit) {
        void* flagModel = FS::Cache::getFile(FILE_FLAG_MODEL);
        if (!model.create(flagModel, FS::Cache::getFile(FILE_FLAG_ANIMATION), 0, 0, 0))
            return false;
        return wholeModel.create(FS::Cache::getFile(FILE_WHOLE_MODEL), 0, 0);
    }
    void* flagModel = FS::Cache::getFile(FILE_FLAG_MODEL_RED);
    if (!model.create(flagModel, FS::Cache::getFile(FILE_FLAG_ANIMATION), 0, 0, 0))
        return false;
    return wholeModel.create(FS::Cache::getFile(FILE_WHOLE_MODEL_RED), 0, 0);
}

bool Flagpole::endState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        model.update();
    return true;
}

// The player slides down, and the flag with it.
bool Flagpole::slideState()
{
    if (updateStep == 0) {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        updateStep++;
        forceRender = true;
    } else if (updateStep != -1) {
        Player* player = Game::getPlayer(grabbedPlayerID);
        if (player->actionFlag & PlayerBase::ACTION_FLAGPOLE_SLIDE) {
            flagPosition.y -= FLAG_SLIDE_SPEED;
            pointsY += FLAG_SLIDE_SPEED;
            SND::playSFXContinuous(SFX_GOAL_FLAG, &flagPosition);
            if (flagPosition.y <= poleBottomY) {
                flagPosition.y = poleBottomY;
                switchState(endFunction);
                player->actionFlag |= PlayerBase::ACTION_FLAGPOLE_END;
            }
        }
        model.update();
    }
    return true;
}

bool Flagpole::brokenState()
{
    if (updateStep == 0) {
        updateStep++;
        removePoleTiles();
        direction = getHorizontalDirectionToPlayer(position);
        position.y += BROKEN_JUMP_Y;
        velocity.x = brokenVelocitiesX[direction];
        velocity.y = BROKEN_VELOCITY_Y;
        forceRender = true;
        permanentDestroy = true;
        Stage::megaGoalX = position.x + MEGA_GOAL_X;
    } else if (updateStep != -1) {
        applyMovement();
        if (direction != RIGHT)
            rotation.z -= BROKEN_SPIN;
        else
            rotation.z += BROKEN_SPIN;
    }
    return true;
}

bool Flagpole::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        checkGrabbed();
        model.update();
    }
    return true;
}

void Flagpole::removePoleTiles()
{
    u16 left = TILE_CORNER(poleX >> 12);
    u16 y = TILE_CORNER(-(poleTopY >> 12));
    s32 right = left + 16;
    for (s32 i = 0; i < POLE_TILES; i++) {
        Stage::stageLayout->changeTile(left, y, StageLayout::REPLACE_WITH_NOTHING);
        Stage::stageLayout->changeTile((u16)right, y, StageLayout::REPLACE_WITH_NOTHING);
        y += 16;
    }
    Stage::stageLayout->changeTile(left, y, TILE_BASE_LEFT);
    Stage::stageLayout->changeTile((u16)right, y, TILE_BASE_RIGHT);
    fx32 piecesY = FX32(8) - (y << 12);
    fx32 piecesX = right << 12;
    Block::spawnPieces(piecesX, piecesY, Block::UPWARDS, 1, ACTOR_NORMAL, NOBODY, PIECES_WOOD);
    Block::spawnPieces(piecesX, piecesY, Block::RIGHTWARDS, 1, ACTOR_NORMAL, NOBODY, PIECES_WOOD);
}

bool Flagpole::checkGrabbed()
{
    if (!(activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER)) || Stage::getSecondsLeft() == 0)
        return false;
    grabbedPlayerID = activeCollider.collidedPlayerID;
    Player* player = Game::getPlayer(grabbedPlayerID);
    if (player->transitioningFlag)
        return false;

    bool breaks = false;
    if (player->isMega()) {
        breaks = true;
        activeCollider.unlink();
    }
    isBroken = breaks;
    player->grabFlagpole(Vec3(poleX + FX32(16), flagPosition.y, 0));
    if (breaks) {
        Game::addMegaDestructionScore(grabbedPlayerID, MEGA_DESTRUCTION_POINTS);
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        points = POINTS_8000;
        Game::addPlayerScore(grabbedPlayerID, MEGA_POINTS);
        SND::playSFX(SFX_MEGA_HIT, &flagPosition);
        switchState(brokenFunction);
        baseCollider.unlink();
        aboveCollider.unlink();
    } else {
        switchState(slideFunction);
    }

    Stage::endFlags |= Stage::END_PLAYER_0 << grabbedPlayerID;
    if (Game::getPlayerCount() == 2)
        Game::getPlayer(grabbedPlayerID ^ 1)->tryEnterTransition(true);
    Stage::stageClearerID = grabbedPlayerID;
    forceUpdate = true;
    player->scoreComboStandard = 0;

    if (!breaks) {
        u16 height = 0;
        u16 distance = (poleTopY - player->position.y) >> 12;
        if ((s16)distance < 0)
            distance = 0;
        while (distance - HEIGHT_STEP >= 0) {
            distance -= HEIGHT_STEP;
            height++;
        }
        if (height >= HEIGHT_COUNT - 1)
            height = HEIGHT_COUNT - 1;
        points = heightPoints[height];
        if (height == 0 && lastTopTouched)
            points = POINTS_ONE_UP;
        if (points == POINTS_ONE_UP) {
            SND::playSFX(SFX_ONE_UP, &flagPosition);
            Game::gainPlayerLife(grabbedPlayerID);
        } else {
            Game::addPlayerScore(grabbedPlayerID, heightScores[height]);
        }
    }
    Game::setExit(settings);
    return true;
}

bool Flagpole::updateState()
{
    if (updateFunction == NULL)
        switchState(waitFunction);
    return (this->**updateFunction)();
}

bool Flagpole::switchState(const StateFunction& function)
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

void Flagpole::aboveCallback(ActiveCollider& self, ActiveCollider& other)
{
    Player* player = (Player*)other.owner;
    if (player->isMega() || player->actorType != ACTOR_PLAYER)
        return;
    Vec3 place(player->position);
    place.x = Stage::flagpoleX;
    player->position = place;
    player->velH = 0;
}

void Flagpole::topCallback(ActiveCollider& self, ActiveCollider& other)
{
    Flagpole* flagpole = (Flagpole*)self.owner;
    if (!((Player*)other.owner)->isMega())
        flagpole->topTouched = true;
}

void Flagpole::baseSideCallback(StageActor& self, StageActor& other)
{
}

void Flagpole::baseTopCallback(StageActor& self, StageActor& other)
{
}

bool Flagpole::loadResources()
{
    FS::Cache::loadFile(FILE_FLAG_MODEL, false);
    FS::Cache::loadFile(FILE_WHOLE_MODEL, false);
    FS::Cache::loadFile(FILE_FLAG_MODEL_RED, false);
    FS::Cache::loadFile(FILE_WHOLE_MODEL_RED, false);
    FS::Cache::loadFile(FILE_FLAG_ANIMATION, false);
    GoalFlag::loadResources();
    return true;
}

Object* Flagpole::construct()
{
    return new Flagpole;
}
