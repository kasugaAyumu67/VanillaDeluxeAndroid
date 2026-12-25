#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/OptionsMenu.hpp"
#include "Minigame/PlayerIcon.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

// The four on the left. They come in one after the other.
class GenreTab {
public:
    Vec2 position;
    Vec2 target;
    fx32 speed;
    s32 genre;                          // Genre
    s32 delay;                          // frames

    GenreTab();
    ~GenreTab();
    void draw(bool selected);           // gray if it can't be chosen
    void update();
    void setup(s32 genre, bool slideIn);
};
CHECK_SIZEOF(GenreTab, 0x24);

class FreePlayMenu : public OptionsMenu {
public:
    u16 savedBG2Control;                // of the lower screen
    s32 savedBG2X;
    s32 savedBG2Y;
    s16 savedMessageID;

    FreePlayMenu();
    virtual ~FreePlayMenu();
    virtual void onOpen(s32 page);
    virtual bool onClose(s32 page);
    virtual void showTopMessage(s16 messageID);
    virtual void showBottomMessage(s16 messageID);
    virtual void hideTopMessage();
    virtual void hideBottomMessage();
    virtual void onAnswer(s32 answer);

    void askToExit();
};
CHECK_SIZEOF(FreePlayMenu, 0x220);

// One player at a time chooses the next game: a tab for each genre, and up to nine games on it.
class FreePlayScene : public Scene {
public:
    enum Step { TABS_COMING, GAMES_COMING, MAPS_CHANGED, READY };

    s32 step;                           // Step
    GenreTab tabs[4];
    Vec2 scroll;                        // of the games, while they come from the right
    Vec2 scrollTarget;
    s32 mapX;                           // the part of the maps with the genre
    s32 mapY;
    u8 savedPalette[0x200];             // while the options are open
    u8 savedSubPalette[0x200];
    s32 tabCursor;                      // where the stylus is
    s32 tabTimer;                       // until that tab opens
    u8 leaving;
    FreePlayMenu menu;
    u8 menuOpen;
    u8 tabTouched;
    u8 wrongTouch;                      // a game that can't be played by so many
    s32 messageTimer;
    ScorePlate plates[4];
    BackButton backButton;
    StartOptionsSign startOptions;
    u8 exiting;                         // the question is on the screen

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~FreePlayScene();

    void updateBackButton();
    void updateGames();
    void updateTabs();
    void updateExit();
    void updateMenu();
    void restorePalettes();
    void savePalettes();
    void loadMenuPalette();
    void loadTabPalettes();
    void drawTabMessage(s32 genre);
    void drawMenu();
    void drawTabs();
    void drawExit();
    void markIcon(s32 game);            // the chosen one: its second colors
    void showTab();
    void updateMapPosition();
    static void unusedUpdate();                 // empty
};
CHECK_SIZEOF(FreePlayScene, 0x944);

Object* createFreePlayScene();
extern ObjectProfile freePlaySceneProfile;

}
