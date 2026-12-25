// ov002
#include "Game/StageSelectScene.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageData.hpp"
#include "Graphics/Fader.hpp"
#include "Nitro/Gx.hpp"
#include "Player/PlayerBase.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"

enum { STAGE_GROUP_COUNT = 10, HOLD_KEY_MODE_COUNT = 5, POWERUP_COUNT = 6, LIVES_MAX = 999, LIVES_DEFAULT = 3 };
enum { MUSIC_FIRST = -2, MUSIC_COUNT = 0x70, MUSIC_VARIANT = 0x80 };
enum { BIG_STEP = 10 };                     // with L or R
enum { MUSIC_FADE_FRAMES = 30 };

#define NEXT_KEY PAD_KEY_RIGHT
#define PREVIOUS_KEY PAD_KEY_LEFT
#define BIG_STEP_KEYS (PAD_BUTTON_L | PAD_BUTTON_R)
#define START_KEYS (PAD_BUTTON_A | PAD_BUTTON_START)

s32 StageSelectScene::powerup;
s32 StageSelectScene::players;

const StageSelectScene::PageFunction StageSelectScene::pageFunctions[PAGE_COUNT] = {
    &StageSelectScene::updateStagePage, &StageSelectScene::updateScenePage
};

const u8 StageSelectScene::loadFlagSets[3] = {
    0, Game::LOAD_WITH_OBJECTS, Game::LOAD_WITH_OBJECTS | Game::LOAD_ALL_OBJECTS
};
const StageSelectScene::SceneEntry StageSelectScene::sceneEntries[SCENE_ENTRY_COUNT] = {
    { "KINOK", SCENE_WORLD_MAP, SCENE_WORLD_MAP, 0xA000 },
    { "KINO2", SCENE_WORLD_MAP, SCENE_WORLD_MAP, 0xC000 },
    { "KINO3", SCENE_WORLD_MAP, SCENE_WORLD_MAP, 0xA001 },
    { "WORLD", 8, 8, 0 },
    { "SAVE", 7, 7, 0 },
    { "TITLE", SCENE_TITLE, SCENE_TITLE, 0 },
    { "ENDIN", SCENE_ENDING, SCENE_ENDING, 0 },
    { "CRSIN", SCENE_STAGE_INTRO, SCENE_STAGE_INTRO, 0 },
    { "GOVER", SCENE_GAME_OVER, SCENE_GAME_OVER, 0 },
    { "KEY", SCENE_KEY_CONFIG, SCENE_KEY_CONFIG, 0 },
    { "SOUND", SCENE_SOUND_TEST, SCENE_SOUND_TEST, 0 },
    { "ENTRY", SCENE_VS_CONNECT, SCENE_VS_CONNECT, 0 },
    { "ERROR", SCENE_FILE_CORRUPTED, SCENE_FILE_CORRUPTED, 0 },
    { "MGVS", SCENE_MINIGAMES, SCENE_MINIGAMES, 0 }
};

const u8 StageSelectScene::playerMasks[PLAYERS_COUNT - 1] = { 1, 1, 3 };
const u8 StageSelectScene::playerCharacters[PLAYERS_COUNT - 1][2] = {
    { MARIO, MARIO }, { LUIGI, MARIO }, { MARIO, LUIGI }
};
const ObjectProfile StageSelectScene::profile = { StageSelectScene::construct, SCENE_STAGE_SELECT, 9 };

static inline u16 getRepeatedKeys() { return Input::getRepeatedKeys(0); }

// Goes around from the last value to the first.
static inline void stepValue(s32& value, s32 count)
{
    if (getRepeatedKeys() & NEXT_KEY) {
        value++;
        if (value >= count)
            value = 0;
    } else if (getRepeatedKeys() & PREVIOUS_KEY) {
        value--;
        if (value < 0)
            value = count - 1;
    }
}

static inline void toggleValue(s32& value)
{
    if (getRepeatedKeys() & (NEXT_KEY | PREVIOUS_KEY))
        value ^= 1;
}

static inline s32 getStepSize()
{
    return Input::getHeldKeys(Input::localConsoleID) & BIG_STEP_KEYS ? BIG_STEP : 1;
}

void StageSelectScene::updateScenePage()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_BUTTON_SELECT) {
        page = PAGE_STAGE;
        return;
    }
    s32 y = sceneEntry / SCENE_COLUMNS;
    s32 x = sceneEntry % SCENE_COLUMNS;
    s32 columns = y == SCENE_ROWS - 1 ? SCENE_ENTRY_COUNT % SCENE_COLUMNS : SCENE_COLUMNS;
    s32 rows = x >= SCENE_ENTRY_COUNT % SCENE_COLUMNS ? SCENE_ROWS - 1 : SCENE_ROWS;
    u16 repeated = getRepeatedKeys();
    if (repeated & PAD_KEY_RIGHT) {
        x++;
        if (x >= columns)
            x = 0;
    } else if (repeated & PAD_KEY_LEFT) {
        x--;
        if (x < 0)
            x = columns - 1;
    } else if (repeated & PAD_KEY_DOWN) {
        y++;
        if (y >= rows) {
            y = 0;
            firstSceneRow = 0;
        } else if (y >= firstSceneRow + VISIBLE_ROWS) {
            firstSceneRow++;
        }
    } else if (repeated & PAD_KEY_UP) {
        y--;
        if (y < 0) {
            firstSceneRow = rows - VISIBLE_ROWS;
            y = rows - 1;
            if (firstSceneRow < 0)
                firstSceneRow = 0;
        } else if (y < firstSceneRow) {
            firstSceneRow--;
        }
    }
    sceneEntry = y * SCENE_COLUMNS + x;

    if (!(keys & START_KEYS))
        return;
    Stage::stageGroup = stageGroup;
    Stage::stageID = stageID;
    Stage::actID = actID;
    const SceneEntry& entry = sceneEntries[sceneEntry];
    switchScene(keys & PAD_BUTTON_A ? entry.sceneID : entry.startSceneID, entry.settings);
    Game::fader.enableSubScreenFading();
}

inline u8 StageSelectScene::getEntranceCount() const
{
    return entranceCounts[Stage::getAreaID(stageGroup, stageID, actID)];
}

// What the choice above no longer has.
inline void StageSelectScene::limitStage()
{
    if (stageID >= Stage::getStageCount(stageGroup))
        stageID = 0;
}

inline void StageSelectScene::limitAct()
{
    if (actID >= Stage::getAreaCount(stageGroup, stageID))
        actID = 0;
}

inline void StageSelectScene::limitEntrance()
{
    if (entrance >= getEntranceCount())
        entrance = ENTRANCE_DEFAULT;
}

inline void StageSelectScene::updateGroup()
{
    stepValue(stageGroup, STAGE_GROUP_COUNT);
    if (getRepeatedKeys() & NEXT_KEY) {
        while (Stage::getStageCount(stageGroup) == 0)
            stageGroup++;
    } else if (getRepeatedKeys() & PREVIOUS_KEY) {
        while (Stage::getStageCount(stageGroup) == 0) {
            stageGroup--;
            if (stageGroup < 0)
                stageGroup = STAGE_GROUP_COUNT - 1;
        }
    }
    limitStage();
    limitAct();
    limitEntrance();
}

inline void StageSelectScene::moveStage(s32 step)
{
    stageID += step;
    if (step > 0)
        limitStage();
    else if (stageID < 0)
        stageID = Stage::getStageCount(stageGroup) - 1;
}

inline void StageSelectScene::updateStage()
{
    u16 keys = getRepeatedKeys();
    if (keys & NEXT_KEY)
        moveStage(1);
    else if (keys & PREVIOUS_KEY)
        moveStage(-1);
    else if (keys & PAD_BUTTON_R)
        moveStage(BIG_STEP);
    else if (keys & PAD_BUTTON_L)
        moveStage(-BIG_STEP);
    limitAct();
    limitEntrance();
}

inline void StageSelectScene::updateAct()
{
    u16 keys = getRepeatedKeys();
    if (keys & NEXT_KEY) {
        actID += getStepSize();
        limitAct();
    } else if (keys & PREVIOUS_KEY) {
        actID -= getStepSize();
        if (actID < 0)
            actID = Stage::getAreaCount(stageGroup, stageID) - 1;
    }
    limitEntrance();
}

inline void StageSelectScene::updateEntrance()
{
    s32 count = getEntranceCount();
    u16 keys = getRepeatedKeys();
    if (keys & NEXT_KEY) {
        entrance++;
        if (entrance >= count)
            entrance = ENTRANCE_CHECKPOINT;
    } else if (keys & PREVIOUS_KEY) {
        entrance--;
        if (entrance < ENTRANCE_CHECKPOINT)
            entrance = count - 1;
    }
}

inline void StageSelectScene::updateMusic()
{
    u16 keys = getRepeatedKeys();
    if (keys & NEXT_KEY) {
        music++;
        if (music >= MUSIC_COUNT)
            music = MUSIC_FIRST;
    } else if (keys & PREVIOUS_KEY) {
        music--;
        if (music < MUSIC_FIRST)
            music = MUSIC_COUNT - 1;
    }
    if (keys & PAD_BUTTON_R)
        music += MUSIC_VARIANT;
    else if (keys & PAD_BUTTON_L)
        music -= MUSIC_VARIANT;
    SND::Internal::musicOverride = music;
}

inline void StageSelectScene::updateLives()
{
    u16 keys = getRepeatedKeys();
    if (keys & NEXT_KEY) {
        lives += getStepSize();
        if (lives > LIVES_MAX)
            lives = 0;
    } else if (keys & PREVIOUS_KEY) {
        lives -= getStepSize();
        if (lives < 0)
            lives = LIVES_MAX;
    }
    s32 count = lives != 0 ? lives : LIVES_DEFAULT;
    Game::setPlayerLives(0, count);
    Game::setPlayerLives(1, count);
}

inline void StageSelectScene::updateRow()
{
    switch (row) {
    case ROW_GROUP:
        updateGroup();
        break;
    case ROW_STAGE:
        updateStage();
        break;
    case ROW_ACT:
        updateAct();
        break;
    case ROW_ENTRANCE:
        updateEntrance();
        break;
    case ROW_LOAD_FLAGS:
        stepValue(loadFlags, 3);
        break;
    case ROW_PLAYERS:
        stepValue(players, PLAYERS_COUNT);
        break;
    case ROW_POWERUP:
        stepValue(powerup, POWERUP_COUNT);
        break;
    case ROW_HOLD_KEY_MODE:
        stepValue(holdKeyMode, HOLD_KEY_MODE_COUNT);
        Game::holdKeyMode = holdKeyMode;
        break;
    case ROW_UNK210:
        toggleValue(unk210);
        break;
    case ROW_MUSIC:
        updateMusic();
        break;
    case ROW_CONTROLS:
        toggleValue(controls);
        Game::controls[0] = controls;
        break;
    case ROW_LIVES:
        updateLives();
        break;
    case ROW_CHALLENGE_MODE:
        stepValue(challengeMode, 3);
        break;
    case ROW_UNK224:
        toggleValue(unk224);
        break;
    case ROW_UNK228:
        stepValue(unk228, 3);
        break;
    case ROW_MAP_ACTOR:
        stepValue(mapActor, MAP_ACTOR_COUNT);
        break;
    }
}

inline void StageSelectScene::startStage()
{
    u8 playerMask = 1;
    u8 character1 = MARIO;
    u8 character2 = LUIGI;
    if (players != PLAYERS_DEFAULT) {
        playerMask = playerMasks[players - 1];
        character1 = playerCharacters[players - 1][0];
        character2 = playerCharacters[players - 1][1];
    }
    if (entrance == ENTRANCE_CHECKPOINT) {
        entrance = ENTRANCE_DEFAULT;
        Game::setStageCheckpoint();
        Game::checkpointCollected = true;
    } else {
        Game::resetStageCheckpoint();
        Game::checkpointCollected = false;
    }
    Stage::challengeModeEnabled = challengeMode;
    Game::loadLevel(SCENE_STAGE_INTRO, 0, stageGroup, stageID, actID, 0, playerMask, character1, character2, powerup,
                    entrance, loadFlagSets[loadFlags], startsByTouch, controls, unk210, challengeMode, -1);

    MainSave::WorldmapActor* actors = Save::mainSave.wmActors[0];
    switch (mapActor) {
    case MAP_ACTOR_NONE:
        actors[0].node = MainSave::WorldmapActor::NONE;
        actors[1].node = MainSave::WorldmapActor::NONE;
        break;
    case MAP_ACTOR_HAMMER_BRO:
        Save::mainSave.currentWorld = 0;
        Save::mainSave.currentWorldmapNode = 0;
        actors[0].node = 0;
        actors[1].node = MainSave::WorldmapActor::NONE;
        actors[0].type = MainSave::WorldmapActor::HAMMER_BRO;
        break;
    case MAP_ACTOR_FLYING_BLOCK:
        Save::mainSave.currentWorld = 0;
        Save::mainSave.currentWorldmapNode = 0;
        actors[0].node = MainSave::WorldmapActor::NONE;
        actors[1].node = 0;
        actors[1].type = MainSave::WorldmapActor::FLYING_BLOCK;
        break;
    }
    SND::stopBGM(MUSIC_FADE_FRAMES);
}

void StageSelectScene::updateStagePage()
{
    if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_SELECT) {
        page = PAGE_SCENE;
        return;
    }
    if (getRepeatedKeys() & PAD_KEY_DOWN) {
        row++;
        if (row >= ROW_COUNT)
            row = 0;
    } else if (getRepeatedKeys() & PAD_KEY_UP) {
        row--;
        if (row < 0)
            row = ROW_COUNT - 1;
    }
    if (row >= firstRow + VISIBLE_ROWS)
        firstRow = row - (VISIBLE_ROWS - 1);
    else if (row < firstRow)
        firstRow = row;
    updateRow();
    if (Input::getPressedKeys(Input::localConsoleID) & START_KEYS || (startsByTouch && Touch::playerDown[0]))
        startStage();
}

s32 StageSelectScene::onUpdate()
{
    return 1;
}

s32 StageSelectScene::onRender()
{
    return 1;
}

void StageSelectScene::onCleanupResources()
{
}

s32 StageSelectScene::onDestroy()
{
    FS::Cache::clear();
    u16 black = 0;
    GX_LoadBGPltt(&black, 0, sizeof(black));
    return 1;
}

bool StageSelectScene::onPrepareResources()
{
    return true;
}

s32 StageSelectScene::onCreate()
{
    return 1;
}

Object* StageSelectScene::construct()
{
    return new StageSelectScene;
}
