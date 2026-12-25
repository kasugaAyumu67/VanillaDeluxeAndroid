#pragma once

#include "Nitro/Card.hpp"

#define SAVE_MAGIC_MAIN 0x30303037          // the format's version as text: '0007'
#define SAVE_MAGIC_MINIGAMES 0x30303039     // '0009'
#define SAVE_MAGIC_OPTIONS 0x30303033       // '0003'

#define SAVE_FILE_COUNT 3
#define SAVE_WORLD_COUNT 8
#define SAVE_WORLD_NODE_COUNT 25
#define SAVE_WORLD_PATH_COUNT 30

// A save file. "flags" of all three kinds: bit 0 is set once the game itself has written it.
struct MainSave {
    enum CompletionFlags {
        STANDARD_LEVELS_COMPLETED = 1,
        ALL_PATHS_UNLOCKED = 2,
        ALL_STAR_SIGNS_REMOVED = 4,
        ALL_STAR_COINS_COLLECTED = 8,
        TRIGGER_ALL_STAR_COINS_SPENT = 0x10,
        STORY_COMPLETED = 0x20,
        ALL_STAR_COINS_SPENT = 0x80,
        ALL_LEVELS_COMPLETED = 0x100,
        UNLOCKED_BG1 = 0x80000,             // pictures for the bottom screen
        UNLOCKED_BG2 = 0x100000,
        UNLOCKED_BG3 = 0x200000,
        UNLOCKED_BG4 = 0x400000,
        WORLD_PATH_12 = 0x800000,           // ways from world to world
        WORLD_PATH_23 = 0x1000000,
        WORLD_PATH_24 = 0x2000000,
        WORLD_PATH_35 = 0x4000000,
        WORLD_PATH_45 = 0x8000000,
        WORLD_PATH_56 = 0x10000000,
        WORLD_PATH_57 = 0x20000000,
        WORLD_PATH_68 = 0x40000000,
        WORLD_PATH_78 = 0x80000000
    };
    enum WorldFlags {
        WORLD_STARTED = 1,
        BOWSER_JR_START = 2,                // which of Bowser Jr.'s scenes were seen
        BOWSER_JR_TOWER = 4,
        BOWSER_JR_FORTRESS = 8,
        BOWSER_JR_TOWER2 = 0x10,
        MARIO_EXIT = 0x20,
        WORLD_UNLOCKED = 0x40,
        WORLD_FINISHED = 0x80,
        TOWER_FINISHED = 0x100,
        FORTRESS_FINISHED = 0x200,
        TOWER2_FINISHED = 0x400,
        FINAL_CASTLE_FINISHED = 0x800,
        TOAD_HOUSE = 0x1000
    };
    enum NodeFlags {
        STAR_COIN_1 = 1,
        STAR_COIN_2 = 2,
        STAR_COIN_3 = 4,
        STAR_COIN_MASK = 7,
        STANDARD_EXIT = 0x10,
        TOAD_HOUSE_DONE = 0x20,
        LEVEL_DONE = 0x40,
        NODE_COMPLETED = 0x80
    };
    enum PathFlags {
        PATH_START = 0x10,
        PATH_UNLOCKING = 0x20,
        PATH_UNLOCKED = 0x40,
        PATH_ACTIVATED = 0x80
    };
    // The Hammer Bros. and flying blocks that walk about on the map.
    struct WorldmapActor {
        enum Type { HAMMER_BRO, FLYING_BLOCK };
        enum { NONE = 0xFF };

        u8 node;
        u8 type;
    };

    u32 magic;
    u32 flags;
    u32 completion;                 // CompletionFlags
    u32 lives;
    u32 coins;
    u32 score;
    u32 starCoinsCollected;
    u32 starCoinsSpent;
    u32 currentWorld;
    u32 savedWorld;
    u32 currentWorldmapNode;
    u32 savedWorldmapNode;
    u32 powerup;
    u32 tempScore;
    u32 bottomScreenTheme;
    BOOL miniMushroomUnlocked;
    u32 actorRespawnWorld;
    u32 seenLevelImages[6];
    u8 inventoryPowerup;
    u8 reserved[3];
    u16 worldFlags[SAVE_WORLD_COUNT];                               // WorldFlags
    u8 nodeFlags[SAVE_WORLD_COUNT][SAVE_WORLD_NODE_COUNT];          // NodeFlags
    u8 pathFlags[SAVE_WORLD_COUNT][SAVE_WORLD_PATH_COUNT];          // PathFlags
    WorldmapActor wmActors[SAVE_WORLD_COUNT][2];
};
CHECK_SIZEOF(MainSave, 0x248);

struct OptionSave {
    enum Sound { SURROUND, HEADPHONES, STEREO };
    enum Controls { JUMP_A_X, JUMP_A_B };

    u32 magic;
    u32 flags;
    u32 soundMode;                  // Sound
    u32 controls;                   // Controls
    u32 activeSlot;
};
CHECK_SIZEOF(OptionSave, 0x14);

// Five scores of 20 bits for each minigame.
struct MinigameHighscore {
    u8 scores[13];
};

struct MinigameSave {
    u32 magic;
    u32 flags;
    MinigameHighscore minigameHighscores[18];
};
CHECK_SIZEOF(MinigameSave, 0xF4);

// Everything is on the card twice, with a checksum: a broken copy is replaced by the other.
namespace Save {

enum ReturnCode {
    SUCCESS,
    FAILURE,
    BACKUP_BROKEN,
    BOTH_BROKEN
};

// What the file select shows of a file.
struct FileSummary {
    enum Flag {
        EMPTY = 1,                  // or unreadable
        SAVED = 2,
        STORY_COMPLETED = 4,
        LEVELS_COMPLETED = 8,
        EVERYTHING_COMPLETED = 0x10
    };

    u32 flags;
    u32 lives;
    u32 coins;
    u32 score;
    u32 starCoins;
    u32 world;
};
CHECK_SIZEOF(FileSummary, 0x18);

extern MainSave mainSave;           // the file that is being played
extern MinigameSave minigameSave;
extern OptionSave optionSave;

// The card's backup memory. A slot is 128 bytes; data takes as many as it needs.
ReturnCode setupBackup(CARDBackupType type, const char* signature);
ReturnCode readBackup(void* data, u32 size, u32 slot);
ReturnCode writeBackup(void* data, u32 size, u32 slot);

void clearLoadedSave();
bool resetSaves();                  // false when nothing could be written

void clearOptionSave(OptionSave* save);
bool generateOptionSave();
bool createOptionSave(OptionSave* save);
bool writeOptionSave(OptionSave* save);
ReturnCode readOptionSave(OptionSave* save);

void clearMainSave(MainSave* save);
bool createMainSave(u32 slot, MainSave* save);
bool writeMainSave(u32 slot, MainSave* save);
bool writeSave(u32 slot, MainSave* save);
ReturnCode readMainSave(u32 slot, MainSave* save);
bool loadMainSave(u32 slot, u32 liveCount, MainSave* save);     // and start playing with it; with liveCount, after a game over
void loadPlayerData();              // from the player to mainSave
bool onStoryFinished(u32 slot, MainSave* save);
void onGameOver(u32 slot, MainSave* save);
void readFileSummaries(FileSummary summaries[SAVE_FILE_COUNT]);

void setLevelStarCoins(u32 world, u8 nodeID, u8 starCoins);
u8 getLevelStarCoins(u32 world, u8 nodeID);
u8 getCurrentLevelStarCoins();
bool isStarCoinCollected(u32 starCoinID);
u32 getStarCoinAmount();            // to spend
bool animationPlayed();             // Bowser Jr.'s scene at the current tower or castle
void disableCurrentWorldmapActor(MainSave::WorldmapActor::Type type);
u16 getWorldmapSceneID();

bool createMGSave();
void clearMGSave(MinigameSave* save);
ReturnCode readMGSave(MinigameSave* save);
bool writeMGSave(MinigameSave* save);
u32 readMGScore(u32 minigameID, u32 rank);
void writeMGScore(u32 minigameID, u32 rank, u32 score);

}
