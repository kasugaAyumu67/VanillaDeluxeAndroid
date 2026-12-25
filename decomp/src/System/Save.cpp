#include "System/Save.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Nitro/Mi.hpp"

MainSave Save::mainSave;
MinigameSave Save::minigameSave;
OptionSave Save::optionSave;

#define SCENE_ID_WORLDMAP 9

#define SLOT_MINIGAMES 0
#define SLOT_MAIN(file) ((file) * 5 + 2)
#define SLOT_OPTIONS 17

#define FLAG_WRITTEN 1                      // by a game that was played, not when it was created
#define FLAG_MINIGAMES_CREATED 0x80000000

#define SCORE_BITS 20
#define START_LIVES 5
#define NODE_TOWER 13                       // of the world map
#define NODE_FORTRESS 14
#define NODE_TOWER2 21
#define NODE_CASTLE 22

namespace Save {

// A score begins in the middle of a byte when its rank is odd.
void writeMGScore(u32 minigameID, u32 rank, u32 score)
{
    s32 bit = rank * SCORE_BITS;
    u8* bytes = minigameSave.minigameHighscores[minigameID].scores + bit / 8;
    if (bit % 8 != 0) {
        bytes[0] = (bytes[0] & 0x0F) | (score & 0xF) << 4;
        bytes[1] = (score & 0xFF0) >> 4;
        bytes[2] = (score & 0xFF000) >> 12;
    } else {
        bytes[0] = score;
        bytes[1] = (score & 0xFF00) >> 8;
        bytes[2] = (bytes[2] & 0xF0) | (score & 0xF0000) >> 16;
    }
}

u32 readMGScore(u32 minigameID, u32 rank)
{
    s32 bit = rank * SCORE_BITS;
    const u8* bytes = minigameSave.minigameHighscores[minigameID].scores + bit / 8;
    if (bit % 8 != 0)
        return (bytes[0] >> 4) + (bytes[1] << 4) + (bytes[2] << 12);
    return bytes[0] + (bytes[1] << 8) + ((bytes[2] & 0xF) << 16);
}

bool writeMGSave(MinigameSave* save)
{
    return writeBackup(save, sizeof(MinigameSave), SLOT_MINIGAMES) == SUCCESS;
}

ReturnCode readMGSave(MinigameSave* save)
{
    return readBackup(save, sizeof(MinigameSave), SLOT_MINIGAMES);
}

void clearMGSave(MinigameSave* save)
{
    MI_CpuClear8(save, sizeof(MinigameSave));
    save->magic = SAVE_MAGIC_MINIGAMES;
}

bool createMGSave()
{
    clearMGSave(&minigameSave);
    minigameSave.flags |= FLAG_MINIGAMES_CREATED;
    return writeMGSave(&minigameSave);
}

u16 getWorldmapSceneID()
{
    return SCENE_ID_WORLDMAP;
}

void disableCurrentWorldmapActor(MainSave::WorldmapActor::Type type)
{
    u32 world = mainSave.currentWorld;
    u8 node = mainSave.currentWorldmapNode;
    for (s32 i = 0; i < 2; i++) {
        MainSave::WorldmapActor& actor = mainSave.wmActors[world][i];
        if (actor.node == node && actor.type == type) {
            actor.node = MainSave::WorldmapActor::NONE;
            return;
        }
    }
}

bool animationPlayed()
{
    u16 flag = 0;
    switch (Game::currentWorldNode) {
    case NODE_TOWER:
        flag = MainSave::BOWSER_JR_TOWER;
        break;
    case NODE_FORTRESS:
        flag = MainSave::BOWSER_JR_FORTRESS;
        break;
    case NODE_TOWER2:
        flag = MainSave::BOWSER_JR_TOWER2;
        break;
    case NODE_CASTLE:
        flag = MainSave::MARIO_EXIT;
        break;
    }
    return (mainSave.worldFlags[mainSave.currentWorld] & flag) != 0;
}

u32 getStarCoinAmount()
{
    s32 count = mainSave.starCoinsCollected - mainSave.starCoinsSpent;
    return count < 0 ? 0 : count;
}

bool isStarCoinCollected(u32 starCoinID)
{
    return (getCurrentLevelStarCoins() & 1 << starCoinID) != 0;
}

u8 getCurrentLevelStarCoins()
{
    return getLevelStarCoins(mainSave.currentWorld, mainSave.currentWorldmapNode);
}

u8 getLevelStarCoins(u32 world, u8 nodeID)
{
    return mainSave.nodeFlags[world][nodeID] & MainSave::STAR_COIN_MASK;
}

void setLevelStarCoins(u32 world, u8 nodeID, u8 starCoins)
{
    mainSave.nodeFlags[world][nodeID] |= starCoins & MainSave::STAR_COIN_MASK;
}

void readFileSummaries(FileSummary summaries[SAVE_FILE_COUNT])
{
    const u32 everything = MainSave::TRIGGER_ALL_STAR_COINS_SPENT | MainSave::ALL_PATHS_UNLOCKED |
                           MainSave::ALL_LEVELS_COMPLETED | MainSave::UNLOCKED_BG1 | MainSave::UNLOCKED_BG2 |
                           MainSave::UNLOCKED_BG3 | MainSave::UNLOCKED_BG4;
    MainSave current = mainSave;
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        FileSummary& summary = summaries[i];
        if (loadMainSave(i, 0, &mainSave)) {
            summary.flags = 0;
            if (mainSave.flags & FLAG_WRITTEN)
                summary.flags |= FileSummary::SAVED;
            if (mainSave.completion & MainSave::STORY_COMPLETED)
                summary.flags |= FileSummary::STORY_COMPLETED;
            if (mainSave.completion & MainSave::STANDARD_LEVELS_COMPLETED)
                summary.flags |= FileSummary::LEVELS_COMPLETED;
            if ((mainSave.completion & everything) == everything)
                summary.flags |= FileSummary::EVERYTHING_COMPLETED;
            summary.lives = mainSave.lives;
            summary.coins = mainSave.coins;
            summary.score = mainSave.score;
            summary.starCoins = getStarCoinAmount();
            summary.world = mainSave.currentWorld;
        } else {
            summary.flags = FileSummary::EMPTY;
            summary.lives = 0;
            summary.coins = 0;
            summary.score = 0;
            summary.starCoins = 0;
        }
    }
    mainSave = current;
}

void onGameOver(u32, MainSave*)
{
}

// The game goes on from the first world.
bool onStoryFinished(u32 slot, MainSave* save)
{
    mainSave.currentWorld = 0;
    mainSave.savedWorld = 0;
    mainSave.currentWorldmapNode = 0;
    mainSave.savedWorldmapNode = 0;
    return writeSave(slot, save);
}

bool writeSave(u32 slot, MainSave* save)
{
    return writeMainSave(slot, save);
}

void loadPlayerData()
{
    mainSave.lives = Game::getPlayerLives(0);
    mainSave.coins = Game::getPlayerCoins(0);
    mainSave.score = Game::getPlayerScore(0);
    mainSave.powerup = Game::getPlayerPowerup(0);
    mainSave.inventoryPowerup = Game::getPlayerInventoryPowerup(0);
}

bool loadMainSave(u32 slot, u32 liveCount, MainSave* save)
{
    ReturnCode result = readMainSave(slot, save);
    if (result != SUCCESS) {
        if (result == BACKUP_BROKEN || result == BOTH_BROKEN)
            Scene::switchToFileCorruptedScene(0x100 << slot | 5);
        else
            Scene::switchToFileCorruptedScene(6);
        return false;
    }
    optionSave.activeSlot = slot;
    if (liveCount != 0) {
        mainSave.lives = liveCount;
        mainSave.powerup = 0;
    }
    Game::reset();
    Game::setPlayerLives(0, mainSave.lives);
    Game::setPlayerCoins(0, mainSave.coins);
    Game::setPlayerScore(0, mainSave.score);
    Game::setPlayerPowerup(0, (s8)mainSave.powerup);
    Game::setPlayerInventoryPowerup(0, mainSave.inventoryPowerup);
    return true;
}

bool createMainSave(u32 slot, MainSave* save)
{
    clearMainSave(save);
    return writeBackup(save, sizeof(MainSave), SLOT_MAIN(slot)) == SUCCESS;
}

bool writeMainSave(u32 slot, MainSave* save)
{
    save->flags |= FLAG_WRITTEN;
    return writeBackup(save, sizeof(MainSave), SLOT_MAIN(slot)) == SUCCESS;
}

ReturnCode readMainSave(u32 slot, MainSave* save)
{
    optionSave.activeSlot = slot;
    return readBackup(save, sizeof(MainSave), SLOT_MAIN(slot));
}

void clearMainSave(MainSave* save)
{
    MI_CpuClear8(save, sizeof(MainSave));
    save->magic = SAVE_MAGIC_MAIN;
    save->lives = START_LIVES;
    // Every world's first node is only where the way begins.
    for (s32 i = 0; i < SAVE_WORLD_COUNT; i++) {
        save->nodeFlags[i][0] = MainSave::NODE_COMPLETED | MainSave::LEVEL_DONE | MainSave::STANDARD_EXIT;
        save->pathFlags[i][0] = MainSave::PATH_ACTIVATED | MainSave::PATH_UNLOCKED | MainSave::PATH_START;
    }
}

bool createOptionSave(OptionSave* save)
{
    clearOptionSave(save);
    return writeBackup(save, sizeof(OptionSave), SLOT_OPTIONS) == SUCCESS;
}

bool writeOptionSave(OptionSave* save)
{
    save->flags |= FLAG_WRITTEN;
    return writeBackup(save, sizeof(OptionSave), SLOT_OPTIONS) == SUCCESS;
}

ReturnCode readOptionSave(OptionSave* save)
{
    return readBackup(save, sizeof(OptionSave), SLOT_OPTIONS);
}

void clearOptionSave(OptionSave* save)
{
    MI_CpuClear8(save, sizeof(OptionSave));
    save->magic = SAVE_MAGIC_OPTIONS;
    save->controls = OptionSave::JUMP_A_B;
}

bool generateOptionSave()
{
    clearOptionSave(&optionSave);
    return writeOptionSave(&optionSave);
}

bool resetSaves()
{
    bool written = false;
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++)
        written |= createMainSave(i, &mainSave);
    clearMGSave(&minigameSave);
    return written | writeMGSave(&minigameSave);
}

void clearLoadedSave()
{
    MI_CpuClear8(&mainSave, sizeof(MainSave) + sizeof(MinigameSave) + sizeof(OptionSave));      // one after the other
}

}
