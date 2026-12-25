#include "Game/Game.hpp"
#include "Entity/Scene.hpp"
#include "Game/Entrance.hpp"
#include "Game/Stage.hpp"
#include "Game/SceneOverlay.hpp"
#include "Game/StageScene.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/GFX.hpp"
#include "Player/PlayerBase.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

bool Game::megaMushroomExists;
u8 Game::clearedAtStart1;
u8 Game::clearedAtStart2;
u8 Game::clearedAtStart3;
u8 Game::clearedAtStart4;
u8 Game::clearedByVSMenu;
u8 Game::clearedWithStage;
u32 Game::clearedAtStart5;
u8 Game::clearedBySetExit1;
u8 Game::clearedBySetExit2;
u8 Game::clearedBySetExit3;
u8 Game::clearedWithStageArray[8];

u8 Game::holdKeyMode;
u16 Game::currentNodeSettings;
u32 Game::visiblePlaneSub;
u32 Game::worldMapSettings;
u32 Game::sceneTimer;
u32 Game::actorTimer;
Fader Game::fader;
MtxFx43 Game::modelMatrix;

#define RANDOM_SEED 1

namespace Game {

u8 checkpointNode;
u8 checkpointWorld;
bool checkpointCollected;
s32 progressBarPosition;
bool luigiMode;
u8 randomCallCount;
Random random(RANDOM_SEED);
u32 randomSeed;
u16 backdropColor;
u32 localPlayerID;
s32 vsMode;
u32 visiblePlaneMain;
u32 wrapType;
u32 currentWorldNode;
fx32 wrapX;
fx32 scrollingWrapX;
fx32 scrollingWrapLeft;
fx32 localCameraX;
u32 flags;
u8 secretExit;
u32 mapFlags;
u32 controls[PLAYER_MAX];
BackupParams backupParams;
WrapFunction wrapFunction;
const WrapFunction wrapFunctions[3] = { wrapPositionNone, wrapPositionStatic, wrapPositionScrolling };

void setSoundMode(OptionSave::Sound mode)
{
    Save::optionSave.soundMode = mode;
    switch (mode) {
    case OptionSave::SURROUND:
        SND::Internal::setOutputEffect(NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND);
        break;
    case OptionSave::HEADPHONES:
        SND::Internal::setOutputEffect(NNS_SND_CAPTURE_OUTPUT_EFFECT_HEADPHONE);
        break;
    default:
        SND::Internal::setOutputEffect(NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL);
        break;
    }
}

void loadBackupParams()
{
    setPlayerLives(0, backupParams.lives);
    setPlayerCoins(0, backupParams.coins);
    setPlayerScore(0, backupParams.score);
    setPlayerPowerup(0, backupParams.powerup);
    setPlayerInventoryPowerup(0, backupParams.inventoryPowerup);
    Save::mainSave.tempScore = backupParams.mapScore;
    MainSave::WorldmapActor* actors = Save::mainSave.wmActors[Save::mainSave.currentWorld];
    for (s32 i = 0; i < 2; i++) {
        actors[i].node = backupParams.mapActorNodes[i];
        actors[i].type = backupParams.mapActorTypes[i];
    }
    checkpointNode = backupParams.checkpointNode;
    checkpointWorld = backupParams.checkpointWorld;
    checkpointCollected = backupParams.checkpointCollected;
    progressBarPosition = backupParams.progressBarPosition;
}

void saveBackupParams()
{
    backupParams.lives = getPlayerLives(0);
    backupParams.coins = getPlayerCoins(0);
    backupParams.score = getPlayerScore(0);
    backupParams.powerup = getPlayerPowerup(0);
    backupParams.inventoryPowerup = getPlayerInventoryPowerup(0);
    backupParams.mapScore = Save::mainSave.tempScore;
    const MainSave::WorldmapActor* actors = Save::mainSave.wmActors[Save::mainSave.currentWorld];
    for (s32 i = 0; i < 2; i++) {
        backupParams.mapActorNodes[i] = actors[i].node;
        backupParams.mapActorTypes[i] = actors[i].type;
    }
    backupParams.checkpointNode = checkpointNode;
    backupParams.checkpointWorld = checkpointWorld;
    backupParams.checkpointCollected = checkpointCollected;
    backupParams.progressBarPosition = progressBarPosition;
}

void setFrameLength(u8 frames)
{
    vblanksPerFrame = frames;
    App::frameLength = frames;
}

void setStageCompleted()
{
    u32 world = Save::mainSave.currentWorld;
    u8 done = MainSave::NODE_COMPLETED;
    if (world == 7 && Save::mainSave.currentWorldmapNode == 12)
        done |= MainSave::STANDARD_EXIT;
    Save::mainSave.nodeFlags[world][(u8)Save::mainSave.currentWorldmapNode] |= done;
    mapFlags |= MAP_STAGE_COMPLETED;
}

void resetStageCheckpoint()
{
    checkpointNode = 0xFF;
    checkpointWorld = 0xFF;
    progressBarPosition = 0;
    checkpointCollected = false;
}

void setStageCheckpoint()
{
    checkpointNode = Save::mainSave.currentWorldmapNode;
    checkpointWorld = Save::mainSave.currentWorld;
    Stage::checkpointStarCoins = Stage::starCoins;
}

bool getStageCheckpoint()
{
    return checkpointNode == (u8)Save::mainSave.currentWorldmapNode && checkpointWorld == (u8)Save::mainSave.currentWorld;
}

void setWrapType(u32 type)
{
    wrapFunction = wrapFunctions[type];
}

void wrapPositionScrolling(Vec3& position, bool wrapLeft)
{
    position.x &= wrapX;
    if (wrapLeft && position.x < scrollingWrapLeft)
        position.x += wrapX + 1;
}

void wrapPositionStatic(Vec3& position, bool)
{
    position.x &= wrapX;
}

void wrapPositionNone(Vec3&, bool)
{
}

s32 collectStarCoin(s32 index)
{
    // A second time it counts for the checkpoint, too.
    if (Stage::starCoins & (u8)(1 << index))
        Stage::checkpointStarCoins |= (u8)(1 << index);
    else
        Stage::starCoins |= (u8)(1 << index);
    Stage::newStarCoins |= (u8)(1 << index);
    s32 count = 0;
    for (s32 i = 0; i < 3; i++) {
        if (Stage::starCoins & 1 << i)
            count++;
    }
    return count;
}

void setExit(u32 goalSettings)
{
    secretExit = goalSettings >> 28 & 1;
    clearedBySetExit1 = 0;
    clearedBySetExit2 = 0;
    clearedBySetExit3 = 0;
}

void clearStageArray()
{
    for (s32 i = 0; i < 8; i++)
        clearedWithStageArray[i] = 0;
}

u32 getRandom()
{
    u32 value = random.update();
    randomCallCount++;
    return value;
}

void loadLevel(u16 scene, u32 vs, u8 group, u8 stage, u8 act, u8 playerID, u8 playerMask, u8 character1, u8 character2,
               s8 powerup, u8 entrance, u8 loadFlags, u8, u8, u8, u8, u32 seed)
{
#ifdef NSMB_PC
    if (PC_value(PC_TEST_WORLD) != 0) {
        group = PC_value(PC_TEST_WORLD) - 1;
        stage = PC_value(PC_TEST_LEVEL) - 1;
        if (PC_value(PC_TEST_AREA) != 0)
            act = PC_value(PC_TEST_AREA) - 1;
    }
#endif
    Input::virtualPlayerInputEnabled = 0;
    Stage::stageGroup = group;
    Stage::stageID = stage;
    Stage::actID = act;
    u16 areaID = Stage::getAreaID(group, stage, act);

    u8 count = 0;
    if (playerMask & 1)
        count++;
    if (playerMask & 2)
        count++;
    setPlayerCount(count);
    setPlayerSpawnMask(playerMask);
    setPlayerCharacter(0, character1);
    setPlayerCharacter(1, character2);
    setPlayerPowerup(0, powerup);
    setPlayerPowerup(1, powerup);

    if (loadFlags & LOAD_WITH_OBJECTS)
        flags &= ~FLAG_NO_OBJECTS;
    else
        flags |= FLAG_NO_OBJECTS;
    if (loadFlags & LOAD_ALL_OBJECTS)
        flags |= FLAG_ALL_OBJECTS;
    else
        flags &= ~FLAG_ALL_OBJECTS;
    Input::setPlayerMapping(controls[0], 0);
    Input::setPlayerMapping(controls[1], 1);
    localPlayerID = playerID;
    if (isVS())
        flags &= ~FLAG_SINGLE_PLAYER;
    else
        flags |= FLAG_SINGLE_PLAYER;
    Stage::status = Stage::STATUS_STARTED;
    vsMode = vs;
    Scene::switchScene(scene, Stage::makeSceneSettings(entrance, areaID));
    fader.enableSubScreenFading();
    randomSeed = seed;
    resetStageState();
    GX_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));
}

void resetStageState()
{
    Stage::levelStarting = true;
    clearedWithStage = 0;
    Stage::resetEvents();
    clearStageArray();
    for (s32 i = 0; i < PLAYER_MAX; i++) {
        setPlayerDeaths(i, 0);
        setPlayerBattleStars(i, 0);
        setPlayerStarCoins(i, 0);
        setStarmanTimer(i, 0);
        setMiniShockedTimer(i, 0);
        Entrance::transitionFlags[i] = 0;
        Entrance::overrideSpawnPosition(i, 0, 0);
        Entrance::subScreenSpawn[i] = false;
    }
    Stage::loadedAreaID = -1;
    new (&random) Random(RANDOM_SEED);
    randomCallCount = 0;
    megaMushroomExists = false;
}

void resetMapFlags()
{
    setExit(0);
    mapFlags = 0;
}

void reset()
{
    resetPlayerState();
    resetMapFlags();
    resetStageCheckpoint();
    Stage::starCoins = 0;
    Stage::checkpointStarCoins = 0;
    Stage::challengeModeEnabled = false;
    Stage::challengeMode = CHALLENGE_NONE;
}

void initialize()
{
    new (&random) Random(RANDOM_SEED);
    vblanksPerFrame = 1;
    controls[0] = OptionSave::JUMP_A_B;
    controls[1] = OptionSave::JUMP_A_B;
    Input::setPlayerMapping(controls[0], 0);
    Input::setPlayerMapping(controls[1], 1);
    wrapType = WRAP_NONE;
    scrollingWrapLeft = 0;
    localCameraX = 0;
    localPlayerID = 0;
    Stage::selectToggle = 0;
    vsMode = VS_OFF;
    Stage::loadedAreaID = 0;
    Stage::stageGroup = 0;
    Stage::stageID = 0;
    Stage::loadedArea = 0;
    Stage::actID = 0;
    clearedAtStart2 = 0;
    clearedAtStart3 = 0;
    clearedAtStart4 = 0;
    Stage::status = 0;
    clearedByVSMenu = 0;
    clearedAtStart1 = 0;
    wrapX = -1;
    Fader::activeFadeMasks = 0;
    scrollingWrapX = -1;
    SND::Internal::musicOverride = -1;
    flags = FLAG_SINGLE_PLAYER;
    holdKeyMode = HOLD_BY_RUN_KEYS;
    clearedAtStart5 = 0;
    randomCallCount = 0;
    GFX::sortMode = 0;
    GFX::bufferMode = 0;
    SceneOverlay::onInitialize();
    Fader::alphaBlendingPlane1 = GX_PLANE_BG0;
    Fader::alphaBlendingPlane2 = (GX_PLANE_ALL | GX_PLANE_BACKDROP) & ~GX_PLANE_BG0;
    Fader::alphaBlendingEVA = 16;
    Fader::alphaBlendingEVB = 16;
    setWrapType(WRAP_NONE);
}

}
