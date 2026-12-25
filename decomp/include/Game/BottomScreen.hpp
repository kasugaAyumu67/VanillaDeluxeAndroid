#pragma once

#include "Game/OptionsMenu.hpp"
#include "Game/StageHUD.hpp"

// The lower screen of a stage: what there is to know of the stage, or while the game is paused also the options. And the
// graphics of every lower screen that has the options: the stage's and the world map's.
class BottomScreen {
public:
    typedef void (BottomScreen::*Function)(s32 playerID);

    enum Page {                         // what each player's lower screen does: the steps of the options
        PAGE_STAGE = OptionsMenu::CLOSED,
        PAGE_OPTIONS = OptionsMenu::HUD_LEAVES,
        PAGE_COUNT = OptionsMenu::STEP_COUNT
    };

    StageHUD hud;

    BottomScreen();
    virtual ~BottomScreen();

    // The pages' functions.
    void renderOptions(s32 playerID);
    void restoreHUD(s32 playerID);
    void updateOptions(s32 playerID);
    void loadOptions(s32 playerID);
    void slideIn(s32 playerID);         // the options or, when they are over, the rest
    void slideOut(s32 playerID);
    void renderHUD(s32 playerID);
    void updateHUD(s32 playerID);
    void createHUD(s32 playerID);

    void render();
    void update();
    void create();

    // From the cache to the lower screen.
    static void showMapGraphics();
    static void showOptionsGraphics();
    static void showStageGraphics();

    // Into the cache.
    static void loadMapGraphics();
    static void loadOptionsGraphics();
    static void loadStageGraphics();
    static void loadForMap();
    static void loadForStage();
    static void loadSwappedPalettes();

    // What the menus of the title screen and of Mario vs. Luigi have in common.
    static void loadMenuPictures();
    static void loadMenuBackground();

    static s32 pages[2];                // of each player: Page

    static void* tiles;                 // of the stage or the map
    static u32 tilesSize;
    static void* palettes;
    static u32 palettesSize;
    static void* swappedPalettes;       // for a stage while its action is on the lower screen
    static u32 swappedPalettesSize;
    static void* optionsTiles;
    static u32 optionsTilesSize;
    static void* optionsPalettes;
    static u32 optionsPalettesSize;
};
CHECK_SIZEOF(BottomScreen, 0xFC);
