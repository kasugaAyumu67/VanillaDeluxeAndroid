#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/OptionsMenu.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

// GenreTab of Free Play again: this one can always be chosen, and the last is "Variety".
class SingleGenreTab {
public:
    Vec2 position;
    Vec2 target;
    fx32 speed;
    s32 genre;                          // Genre
    s32 delay;                          // frames

    SingleGenreTab();
    ~SingleGenreTab();
    void draw(bool selected);
    void update();
    void setup(s32 genre, bool slideIn);
};
CHECK_SIZEOF(SingleGenreTab, 0x24);

// Options that bring the screens back as they were.
class SavedScreenMenu : public OptionsMenu {
public:
    s32 savedPlanes;
    s32 savedSubPlanes;
    s32 savedBG2X, savedBG2Y;
    s32 savedBG3X, savedBG3Y;
    s32 savedSubBG2X, savedSubBG2Y;
    s32 savedSubBG3X, savedSubBG3Y;
    s16 savedMessageID;

    SavedScreenMenu();
    virtual ~SavedScreenMenu();
    virtual void onOpen(s32 page);
    virtual bool onClose(s32 page);
    virtual void showTopMessage(s16 messageID);
    virtual void showBottomMessage(s16 messageID);
    virtual void hideTopMessage();
    virtual void hideBottomMessage();
};
CHECK_SIZEOF(SavedScreenMenu, 0x23C);

// Also the palettes, since the icons have their own.
class SinglePlayerMenu : public SavedScreenMenu {
public:
    virtual ~SinglePlayerMenu();
    virtual void onOpen(s32 page);
    virtual bool onClose(s32 page);
};
CHECK_SIZEOF(SinglePlayerMenu, 0x23C);

// Does in the vertical blank what would be seen otherwise.
class SinglePlayerMenuHook : public FrameHook {
public:
    enum Request {
        NONE = -1,
        OPEN_WITH_PALETTES,             // SinglePlayerMenu
        OPEN,                           // SavedScreenMenu
        CLOSE_WITH_PALETTES,
        CLOSE
    };

    u8 savedPalette[0x200];
    u8 savedSubPalette[0x200];
    u16 savedBG2Control;                // of the lower screen
    void* menuPalette;                  // a file
    s32 request;                        // Request
    BOOL bigMaps;                       // change to the maps with all genres

    SinglePlayerMenuHook();
    ~SinglePlayerMenuHook();
    virtual bool commitFrame();
    virtual bool onVBlank();

    void setRequest(s32 request);
    void restorePalettes();
    void savePalettes();
    void unloadMenuPalette();
    void showMenuPalette();
};
CHECK_SIZEOF(SinglePlayerMenuHook, 0x414);

// The choice of a game for one player: a tab for each genre. It also saves the scores after a game.
class SinglePlayerMenuScene : public Scene {
public:
    enum Step { TABS_COMING, GAMES_COMING, MAPS_CHANGED, READY };

    s32 step;                           // Step
    SingleGenreTab tabs[4];
    Vec2 scroll;                        // of the games, while they come from the right
    Vec2 scrollTarget;
    s32 mapX;                           // the part of the maps with the genre
    s32 mapY;
    s32 unk118;
    s32 tabCursor;                      // where the stylus is
    s32 tabTimer;                       // until that tab opens
    u8 leaving;
    SinglePlayerMenu menu;
    u8 menuOpen;
    s32 messageTimer;
    s32 savingTimer;                    // how long "Saving" stays
    BackButton backButton;
    StartOptionsSign startOptions;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    SinglePlayerMenuScene();
    virtual ~SinglePlayerMenuScene();

    void saveScores();
    void updateBackButton();
    void updateGames();
    void updateTabs();
    void updateMenu();
    void loadTabPalettes();
    void drawTabMessage(s32 genre);
    void drawMenu();
    void drawTabs();
    void markIcon(s32 game);            // the chosen one: its second colors
    void showTab();
    void updateMapPosition();
    static void unusedLeave();                  // empty
    static void unusedUpdate();                 // empty
};
CHECK_SIZEOF(SinglePlayerMenuScene, 0x424);

Object* createSinglePlayerMenuScene();
extern ObjectProfile singlePlayerMenuSceneProfile;

}
