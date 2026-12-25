#pragma once

#include "Types.hpp"

#define OVERLAY_STAGE_VS 52             // the stage's scene in Mario vs. Luigi, and that mode's menus
#define OVERLAY_STAGE 54
#define OVERLAY_STAGE_COMMON 10         // Player and the objects that any stage can have
#define OVERLAY_PLAYER 11               // what Player is made of: PlayerBase, PlayerModel
#define OVERLAY_COMMON_BOSS 55          // what several bosses share
#define OVERLAY_MINIGAMES 127

// Which overlay the code of a scene is in, and what else the scene needs.
namespace SceneOverlay {

void onGameInit();                  // empty, as the next one
void onInitialize();
void setup();                       // gives Base the functions of the program that runs: the game or the minigames

u32 load(u16 sceneID);              // OVERLAY_LOAD_FAILED when the connection is lost
void unload(u16 sceneID);
s32 get(u16 sceneID);               // NO_OVERLAY for objects that aren't scenes

u32 loadMinigames(u16 objectID);
void unloadMinigames(u16 objectID);
s32 getMinigames(u16 objectID);

bool track(s32 overlayID);          // both do nothing for NO_OVERLAY
void untrack(s32 overlayID);

}

namespace Game {

// The overlay in a common boss's slot can bring another one, with code that starts it.
struct BossBankOverlay {
    BOOL used;
    s32 overlayID;
    void (*init)();
};

// What the common bosses' overlay (ov055) is for: it has room for files that FS::Cache takes.
void setupBossFileDest();
extern u8 bossFileDest[0x19000];

extern const u8 objectBankOrder[16];            // the slots in the order in which they are filled
extern const BossBankOverlay bossBankOverlays[10];      // of the last slot
extern const s32 objectBankOverlays[16][10];    // by slot and choice

}
