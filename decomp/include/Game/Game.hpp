#pragma once

#include "Math/Random.hpp"
#include "Math/Vec.hpp"
#include "System/Save.hpp"

class Fader;
class Player;
struct NNSG3dRS_;

enum Character { MARIO, LUIGI };

// The game being played: what lasts from one stage or scene to the next.
namespace Game {

enum { PLAYER_MAX = 2, PLAYER_LIVES_MAX = 99, MEGA_DESTRUCTION_SCORE_MAX = 1000 };

enum VSMode {                       // Mario vs. Luigi
    VS_OFF,
    VS_TWO_CARDS,
    VS_ONE_CARD                     // the other console got the game from this one
};

enum VSPipeState {                  // of the pipe Luigi comes in from
    PIPE_NONE,
    PIPE_RISING,
    PIPE_RISEN,
    PIPE_PLAYER_OUT
};

enum WrapType {                     // stages can go around: their left and right end are joined
    WRAP_NONE,
    WRAP_STATIC,                    // the whole stage is one round
    WRAP_SCROLLING                  // the picture can show both ends at once
};

enum Flag {                         // bits
    FLAG_NO_OBJECTS = 1,            // the stage is empty
    FLAG_ALL_OBJECTS = 2,           // its objects are all there from the start and stay
    FLAG_FLOATING = 8,              // in water players rise by themselves; nothing sets it
    FLAG_SINGLE_PLAYER = 0x10,
    FLAG_COMMON_BOSS_CODE = 0x40    // the last object bank brought a second overlay
};

enum MapFlag {                      // what the world map has to know of the stage, bits
    MAP_MUSHROOM_HOUSE = 2,
    MAP_STAGE_COMPLETED = 4,
    MAP_STAGE_LEFT = 8,             // the player gave up: everything is as before
    MAP_OFFERS_SAVE = 0x10,         // it asks whether to save
    MAP_TOAD_HOUSE = 0x20           // the stage is one: no clock, no checkpoint
};

typedef void (*WrapFunction)(Vec3& position, bool wrapLeft);

struct BackupParams {               // what a player had when the stage began
    s32 lives;
    s32 coins;
    s32 score;
    u32 mapScore;                   // MainSave::tempScore
    s32 progressBarPosition;
    s8 powerup;
    u8 inventoryPowerup;
    u8 checkpointNode;
    u8 checkpointWorld;
    bool checkpointCollected;
    u8 mapActorNodes[2];            // of the world's MainSave::wmActors
    u8 mapActorTypes[2];
};
CHECK_SIZEOF(BackupParams, 0x20);

extern Fader fader;
extern Fader* activeFader;          // updated every frame

extern u32 localPlayerID;           // 0 without other consoles
extern s32 vsMode;                  // VSMode
extern bool luigiMode;
extern u32 controls[PLAYER_MAX];    // OptionSave::Controls
extern u32 flags;                   // Flag

enum HoldKeyMode {                  // the keys a player holds and throws things with: other ways were tried
    HOLD_BY_RUN_KEYS,
    HOLD_PLAYER_BY_R,               // the other player
    HOLD_ALL_BY_R,                  // fireballs too
    HOLD_MODE_3,
    HOLD_MODE_4
};
extern u8 holdKeyMode;              // HoldKeyMode; only a debug menu changes it

extern u32 mapFlags;                // MapFlag
extern u8 secretExit;               // the stage was left by its other exit
void setExit(u32 goalSettings);     // the settings of the flagpole or key that ended the stage

extern u32 sceneTimer;              // frames since the scene began
extern u32 actorTimer;              // the same, without the frames in which actors stand still
void resetTimers();

extern MtxFx43 viewMatrix;
extern MtxFx43 inverseViewMatrix;
extern MtxFx43 modelMatrix;
extern u32 visiblePlaneMain;        // what the main screen shows, GXPlaneMask
extern u32 visiblePlaneSub;         // the other one; nothing reads it
extern u16 backdropColor;

// Numbers that come out the same on both consoles.
extern Random random;
extern u8 randomCallCount;
extern u32 randomSeed;              // from the other console

// Positions in a stage that goes around are x & wrapX.
extern u32 wrapType;                // WrapType
extern fx32 wrapX;                  // -1 when it doesn't
extern fx32 scrollingWrapX;
extern fx32 scrollingWrapLeft;      // left of it things show on the right, one round further
extern fx32 localCameraX;           // where the local player's picture begins
extern WrapFunction wrapFunction;
extern const WrapFunction wrapFunctions[3];     // by WrapType

// Where the stage goes on after losing a life.
extern u8 checkpointNode;           // of the world map; 0xFF for none
extern u8 checkpointWorld;
extern bool checkpointCollected;
extern s32 progressBarPosition;

extern BackupParams backupParams;

extern u32 currentWorldNode;        // the node of the world map that the player stands on
extern u16 currentNodeSettings;     // what the map's file says of it
extern u32 worldMapSettings;        // what the map's scene got last; the world in the lowest four bits

// Nobody looks at these.
extern u8 clearedAtStart1;          // by initialize()
extern u8 clearedAtStart2;
extern u8 clearedAtStart3;
extern u8 clearedAtStart4;
extern u32 clearedAtStart5;
extern u8 clearedByVSMenu;          // and by initialize()
extern u8 clearedWithStage;         // by resetStageState()
extern u8 clearedWithStageArray[8];
extern u8 clearedBySetExit1;
extern u8 clearedBySetExit2;
extern u8 clearedBySetExit3;
void clearStageArray();

// The players, by number: Mario has 0 and Luigi 1 in Mario vs. Luigi, a single player always 0.
extern Player* players[PLAYER_MAX];
extern s32 playerCount;
extern bool megaMushroomExists;     // in Mario vs. Luigi there is only one at a time
extern u32 playerSpawnMask;
extern u8 playerCharacter[PLAYER_MAX];          // Character
extern const u16 playerObjectIDs[2];            // by Character
extern u8 playerPowerup[PLAYER_MAX];            // PowerupState
extern u8 playerInventoryPowerup[PLAYER_MAX];   // on the bottom screen
extern bool playerDead[PLAYER_MAX];
extern s16 playerMegaTimer[PLAYER_MAX];
extern s16 playerMegaDestructionScore[PLAYER_MAX];
extern s16 playerMiniShockedTimer[PLAYER_MAX];
extern s16 playerStarmanTimer[PLAYER_MAX];
extern s32 playerInCutscene;
extern s32 playerLookingAtTarget;
extern VecFx32 playerLookAtPosition;
extern VecFx32 bossSwitchPosition;
extern VSPipeState playerVSPipeState[PLAYER_MAX];
extern s32 playerLives[PLAYER_MAX];
extern s32 playerBattleStars[PLAYER_MAX];
extern s32 playerStarCoins[PLAYER_MAX];
extern s32 playerCoins[PLAYER_MAX];
extern s32 playerScore[PLAYER_MAX];
extern s32 playerDisplayedStars[PLAYER_MAX];
extern s32 playerDeaths[PLAYER_MAX];
extern s32 playerCollectedStars[PLAYER_MAX];

// The keys of the last frames, one bit per frame.
extern u32 playerJumpPressedRingBuffer[PLAYER_MAX][4];
extern u32 playerJumpHeldRingBuffer[PLAYER_MAX][4];

// Where the graphics card has the players' textures and palettes: the material of each kind for every suit.
enum { PLAYER_TEXTURE_SLOTS = 32, PLAYER_PALETTE_SLOTS = 12 };
extern u32 playerTextureParams[PLAYER_TEXTURE_SLOTS];
extern u16 playerPaletteParams[PLAYER_PALETTE_SLOTS];

void initialize();                  // when the program starts
void reset();                       // a new game or another file
void resetMapFlags();

void setSoundMode(OptionSave::Sound mode);
void loadBackupParams();            // what the player had when the stage began
void saveBackupParams();

void waitVBlankIntr();              // sleeps until the next picture
void clearVBlankCallback();
void setVBlankCallback(void (*callback)());         // called by waitVBlankIntr
extern void (*vblankCallback)();
void disableVRAMBanks();
void setFrameLength(u8 frames);     // 1: 60 pictures a second, 2: 30

enum LoadFlag {                     // bits of loadLevel's flags
    LOAD_WITH_OBJECTS = 1,
    LOAD_ALL_OBJECTS = 2
};

// Chooses a stage and what the players are like, and goes to its scene. powerup is a PowerupState, entrance 0xFF for the
// stage's own.
void loadLevel(u16 scene, u32 vs, u8 group, u8 stage, u8 act, u8 playerID, u8 playerMask, u8 character1, u8 character2,
               s8 powerup, u8 entrance, u8 loadFlags, u8 unused1, u8 controlOptions, u8 unused2, u8 challengeMode, u32 seed);
void resetStageState();             // what a stage starts without, for both players
void setStageCompleted();
void resetStageCheckpoint();
void setStageCheckpoint();
bool getStageCheckpoint();
s32 collectStarCoin(s32 index);     // returns how many of the stage's were found

u32 getRandom();

void setWrapType(u32 type);         // chooses wrapFunction
void wrapPositionNone(Vec3& position, bool wrapLeft);
void wrapPositionStatic(Vec3& position, bool wrapLeft);
void wrapPositionScrolling(Vec3& position, bool wrapLeft);

void storeDataCache(const void* ptr, u32 size);
void flushDataCache(const void* ptr, u32 size);

// The overlays with the code of an area's objects: banks has the choice for each slot, from 1.
void stageObjectBankOverlayProc(void* banks, bool load);

void setPlayerInCutscene(bool enable);
BOOL isPlayerInCutscene();
void setPlayerLookingAtTarget(bool enable);
BOOL isPlayerLookingAtTarget();
void setPlayerLookAtPosition(const Vec3& position);
void setPlayerLookAtPosition(fx32 x, fx32 y, fx32 z);
void setBossSwitchPosition(const Vec3& position);
void setBossSwitchPosition(fx32 x, fx32 y, fx32 z);
VSPipeState getPlayerVSPipeState(s32 playerID);
void setPlayerVSPipeState(s32 playerID, VSPipeState state);
void addMegaDestructionScore(s8 playerID, s16 score);
s16 getMegaDestructionScore(s8 playerID);
void setMegaDestructionScore(s8 playerID, s16 score);
s16 getMegaTimer(s8 playerID);
void setMegaTimer(s8 playerID, s16 timer);
void setMiniShockedTimer(s8 playerID, s16 timer);
s16 getStarmanTimer(s8 playerID);
void setStarmanTimer(s8 playerID, s16 timer);
void updatePlayerCameraFocus(s32 playerID);
s8 getPlayerPowerup(s32 playerID);
void setPlayerPowerup(s32 playerID, s32 powerup);
u32 getPlayerTextureParams(s32 slot);
void setPlayerTextureParams(s32 slot, u32 params);
u16 getPlayerPaletteParams(s32 slot);
void setPlayerPaletteParams(s32 slot, u16 params);
bool getPlayerDead(s32 playerID);
void setPlayerDead(s32 playerID, bool dead);
u8 getPlayerInventoryPowerup(s32 playerID);
void setPlayerInventoryPowerup(s32 playerID, u8 powerup);
u8 getPlayerCharacter(s32 playerID);
void setPlayerCharacter(s32 playerID, u8 character);
u32 getPlayerSpawnMask();
void setPlayerSpawnMask(u32 mask);
s32 getPlayerCount();
void setPlayerCount(s32 count);
s32 getPlayerCollectedStars(s32 playerID);
void setPlayerCollectedStars(s32 playerID, s32 count);
s32 getPlayerDisplayedStars(s32 playerID);
void setPlayerDisplayedStars(s32 playerID, s32 count);
void addPlayerScore(s32 playerID, s32 count);
s32 getPlayerScore(s32 playerID);
void setPlayerScore(s32 playerID, s32 count);
bool addPlayerCoin(s32 playerID);               // true when it was the last one for a life or a star
s32 getPlayerCoins(s32 playerID);
void setPlayerCoins(s32 playerID, s32 count);
void addPlayerStarCoin(s32 playerID);
void setPlayerStarCoins(s32 playerID, s32 count);
void addPlayerBattleStar(s32 playerID);
s32 getPlayerBattleStars(s32 playerID);
void setPlayerBattleStars(s32 playerID, s32 count);
void addPlayerDeath(s32 playerID);
s32 getPlayerDeaths(s32 playerID);
void setPlayerDeaths(s32 playerID, s32 count);
s32 losePlayerLife(s32 playerID);               // returns how many are left
void gainPlayerLife(s32 playerID);
s32 getPlayerLives(s32 playerID);
void setPlayerLives(s32 playerID, s32 count);

void spawnPlayer(s32 playerID, u8 character, u32 settings, const Vec3* position, const Vec3s* rotation);
Player* getLocalPlayer();
Player* getPlayer(s32 playerID);
void setPlayer(Player* player, s32 playerID);
void resetPlayerState();
bool loadPlayerResources();
bool setupLuigiResources();
bool setupMarioResources();
void playTransitionMusic(s32 seqID);
void playerModelCallback(NNSG3dRS_* rs);

inline bool isVS() { return vsMode != VS_OFF; }

}
