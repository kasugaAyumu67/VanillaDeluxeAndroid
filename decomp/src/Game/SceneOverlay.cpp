#include "Game/SceneOverlay.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Minigame/Program.hpp"
#include "Net/Net.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

#define NO_OVERLAY -1
#define OVERLAY_LOADED 2
#define COMMON_BOSS_SLOT 15

const u8 Game::objectBankOrder[OBJECT_BANK_SLOTS] = { 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };

const Game::BossBankOverlay Game::bossBankOverlays[OBJECT_BANK_CHOICES] = {
    { false, NO_OVERLAY, NULL },
    { true, OVERLAY_COMMON_BOSS, setupBossFileDest },
    { true, NO_OVERLAY, NULL },
    { true, OVERLAY_COMMON_BOSS, setupBossFileDest },
    { true, OVERLAY_COMMON_BOSS, setupBossFileDest },
    { true, NO_OVERLAY, NULL },
    { true, NO_OVERLAY, NULL },
    { true, NO_OVERLAY, NULL },
    { false, NO_OVERLAY, NULL },
    { true, OVERLAY_COMMON_BOSS, setupBossFileDest }
};

#define NONE NO_OVERLAY
const s32 Game::objectBankOverlays[OBJECT_BANK_SLOTS][OBJECT_BANK_CHOICES] = {
    { 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
    { 32, 33, 34, 35, 36, 37, 38, 39, 40, 41 },
    { 56, 57, 58, 59, 60, 61, 62, 63, 64, 65 },
    { 66, 67, 68, 69, 70, 71, 72, 73, 74, 75 },
    { 42, 43, 44, 45, 46, 47, 48, 49, 50, 51 },
    { 76, 77, 78, 79, 80, 81, 82, 83, 84, 85 },
    { 86, 87, 88, 89, 90, 91, 92, 93, 94, 95 },
    { 96, 97, 98, 99, 100, 101, 102, 103, 104, 105 },
    { 106, 107, 108, 109, 110, 111, 112, 113, 114, 115 },
    { 116, 117, 118, 119, 120, 121, 122, 123, 124, 125 },
    { NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE },
    { NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE },
    { NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE },
    { NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE },
    { NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE },
    { 12, 13, 14, 15, 16, 17, 18, 19, 20, 21 }
};
#undef NONE

void Game::stageObjectBankOverlayProc(void* banks, bool load)
{
    FS::Cache::overlayFileDest = NULL;
    FS::Cache::overlayFileSize = 0;
    flags &= ~FLAG_COMMON_BOSS_CODE;
    if (banks == NULL)
        return;

    const BossBankOverlay* boss = NULL;
    for (s32 i = 0; i < OBJECT_BANK_SLOTS; i++) {
        u8 slot = objectBankOrder[i];
        s32 choice = ((u8*)banks)[slot] - 1;
        if (choice < 0 || choice >= OBJECT_BANK_CHOICES)
            continue;
        s32 overlayID = objectBankOverlays[slot][choice];
        if (overlayID != NO_OVERLAY) {
            if (load)
                SceneOverlay::track(overlayID);
            else
                SceneOverlay::untrack(overlayID);
        }
        if (slot == COMMON_BOSS_SLOT && bossBankOverlays[choice].used) {
            boss = &bossBankOverlays[choice];
            flags |= FLAG_COMMON_BOSS_CODE;
        }
    }
    if (boss == NULL || boss->overlayID == NO_OVERLAY)
        return;
    if (load) {
        SceneOverlay::track(boss->overlayID);
        if (boss->init != NULL)
            boss->init();
    } else
        SceneOverlay::untrack(boss->overlayID);
}

namespace SceneOverlay {

void setup()
{
    if (App::getBootTarget() == App::BOOT_GAME) {
        Base::loadOverlay = load;
        Base::unloadOverlay = unload;
    } else {
        Base::loadOverlay = loadMinigames;
        Base::unloadOverlay = unloadMinigames;
    }
}

// The overlays of scenes with players: stages, the title's demo, the map and the message about a broken save.
static inline bool needsPlayer(s32 overlayID)
{
    return overlayID == 10 || overlayID == 9 || overlayID == 5 || overlayID == 8;
}

static inline bool needsMinigames(s32 overlayID)
{
    return overlayID == 128 || overlayID == 129;
}

void unloadMinigames(u16 objectID)
{
    s32 overlayID = getMinigames(objectID);
    if (overlayID == NO_OVERLAY)
        return;
    untrack(overlayID);
    if (needsMinigames(overlayID))
        untrack(OVERLAY_MINIGAMES);
}

u32 loadMinigames(u16 objectID)
{
    s32 overlayID = getMinigames(objectID);
    if (overlayID != NO_OVERLAY) {
        if (needsMinigames(overlayID))
            track(OVERLAY_MINIGAMES);
        track(overlayID);
        if (Net::isWirelessBroken())
            return OVERLAY_LOAD_FAILED;
    }
    return OVERLAY_LOADED;
}

void unload(u16 sceneID)
{
    s32 overlayID = get(sceneID);
    if (overlayID == NO_OVERLAY)
        return;
    untrack(overlayID);
    if (needsPlayer(overlayID)) {
        untrack(Game::isVS() ? OVERLAY_STAGE_VS : OVERLAY_STAGE);
        untrack(OVERLAY_PLAYER);
    }
}

u32 load(u16 sceneID)
{
    s32 overlayID = get(sceneID);
    if (overlayID != NO_OVERLAY) {
        if (needsPlayer(overlayID)) {
            track(OVERLAY_PLAYER);
            track(Game::isVS() ? OVERLAY_STAGE_VS : OVERLAY_STAGE);
        }
        track(overlayID);
        if (Net::isWirelessBroken())
            return OVERLAY_LOAD_FAILED;
    }
    return OVERLAY_LOADED;
}

void untrack(s32 overlayID)
{
    if (overlayID != NO_OVERLAY)
        FS::Overlay::untrack(overlayID);
}

bool track(s32 overlayID)
{
    if (overlayID == NO_OVERLAY)
        return false;
    return FS::Overlay::trackAndLoad(overlayID);
}

s32 get(u16 sceneID)
{
    switch (sceneID) {
    case SCENE_BOOT:
        return 1;
    case SCENE_TITLE:
        return 9;
    case 14:
        return 4;
    case SCENE_FILE_CORRUPTED:
        return 5;
    case 16:
        return 6;
    case 17:
        return 7;
    case 7:
    case 8:
    case 9:
    case 12:
        return 8;
    case 2:
        return 2;
    case SCENE_STAGE:
    case 13:
        return OVERLAY_STAGE_COMMON;
    case 6:
        return OVERLAY_STAGE_VS;
    }
    return NO_OVERLAY;
}

s32 getMinigames(u16 objectID)
{
    if (Minigame::isActionObject(objectID))
        return 128;
    if (Minigame::isPuzzleObject(objectID))
        return NO_OVERLAY;
    switch (objectID) {
    case SCENE_MINIGAMES + 13:
        return 126;
    case SCENE_MINIGAMES + 4:
    case SCENE_MINIGAMES + 5:
    case SCENE_MINIGAMES + 8:
    case SCENE_MINIGAMES + 9:
    case SCENE_MINIGAMES + 10:
    case SCENE_MINIGAMES + 11:
    case SCENE_MINIGAMES + 12:
        return 129;
    case SCENE_MINIGAMES:
        return 1;
    }
    return NO_OVERLAY;
}

}

void SceneOverlay::onGameInit()
{
}

void SceneOverlay::onInitialize()
{
}
