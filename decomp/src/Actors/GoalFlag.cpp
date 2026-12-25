// ov012
#include "Actors/GoalFlag.hpp"
#include "Game/Game.hpp"
#include "Game/StageActor.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum { OBJECT_GOAL_FLAG = 0xEC };

enum {
    FILE_FLAG_ANIMATION = 0x5C4,
    FILE_FLAG_MODEL = 0x5C5
};

enum { SFX_FLAG_FLUTTERS = 0x12B };

#define FLAG_Z FX32(-128)                   // behind the castle
#define HIDDEN_HEIGHT FX32(-48)
#define FULL_HEIGHT FX32(-1)
#define RISE_SPEED FX32(2)

const ActorProfile GoalFlag::profile = { GoalFlag::construct, 0xEC, 0xC7, GoalFlag::loadResources };

BOOL GoalFlag::playerInCastle;

bool GoalFlag::riseState(void*)
{
    enum { BEGIN, WAIT, RISE };

    if (stateStep == -1)
        return true;
    if (stateStep == BEGIN) {
        stateStep++;
    } else if (stateStep == WAIT) {
        if (playerInCastle) {
            stateStep++;
            SND::playSFX(SFX_FLAG_FLUTTERS, &position);
            height += RISE_SPEED;
        }
    } else {
        height += RISE_SPEED;
        if (height > FULL_HEIGHT)
            height = FULL_HEIGHT;
    }
    return true;
}

bool GoalFlag::updateState(void* arg)
{
    if (!isSet(state))
        switchState(&GoalFlag::riseState, NULL);
    return (this->*state)(arg);
}

bool GoalFlag::switchState(StateFunction function, void* arg)
{
    if (state == function)
        return true;
    if (isSet(state)) {
        stateStep = -1;
        (this->*state)(arg);
    }
    prevState = state;
    state = function;
    stateStep = 0;
    (this->*state)(arg);
    return true;
}

s32 GoalFlag::onUpdate()
{
    position.x = StageLayout::goalX;
    position.y = StageLayout::goalY;
    position.z = FLAG_Z;
    updateState(NULL);
    model.update();
    return 1;
}

s32 GoalFlag::onRender()
{
    Vec3 modelPosition(position.x, position.y + height, position.z);
    Vec3s modelRotation(rotation);
    StageActor::wrapPosition(modelPosition, &modelRotation, true);
    MTX::setTranslation(Game::modelMatrix, modelPosition.x, modelPosition.y, modelPosition.z);
#ifdef NSMB_PC
    PC_modelVariant = Game::getPlayerCharacter(Game::localPlayerID) == LUIGI;
#endif
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

s32 GoalFlag::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    playerInCastle = false;
    height = HIDDEN_HEIGHT;
    switchState(&GoalFlag::riseState, NULL);
    return 1;
}

bool GoalFlag::onPrepareResources()
{
    void* flagModel = FS::Cache::getFile(FILE_FLAG_MODEL);
    return model.create(flagModel, FS::Cache::getFile(FILE_FLAG_ANIMATION), 0, 0, 0);
}

GoalFlag::~GoalFlag()
{
}

GoalFlag::GoalFlag() : state(NULL), prevState(NULL)
{
}

bool GoalFlag::spawn()
{
    Vec3 place(StageLayout::goalX, StageLayout::goalY, FLAG_Z);
    return Actor::spawnActor(OBJECT_GOAL_FLAG, 0, &place, NULL, NULL, NULL) != NULL;
}

bool GoalFlag::loadResources()
{
    FS::Cache::loadFile(FILE_FLAG_MODEL, false);
    FS::Cache::loadFile(FILE_FLAG_ANIMATION, false);
    return true;
}

Object* GoalFlag::construct()
{
    return new GoalFlag;
}
