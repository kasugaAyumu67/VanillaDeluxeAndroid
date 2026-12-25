#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Graphics/MenuText.hpp"
#include "Math/Vec.hpp"

// The end of a match of Mario vs. Luigi: who won and with how many wins on the upper screen, and two buttons on the
// lower one, to choose settings for another match or to quit.
class VSResultScene : public Scene {
public:
    typedef void (VSResultScene::*Function)();

    enum State {
        STARTING,
        BUTTONS_ENTERING,
        CHOOSING,
        BUTTON_GOES_DOWN,
        BUTTON_COMES_UP,
        LEAVING,
        STATE_COUNT
    };

    enum Button { BUTTON_CONTINUE, BUTTON_QUIT, BUTTON_COUNT };
    enum { WINNER_PALETTE_COUNT = 14 };

    Function musicFunction;         // each frame, until the players can choose
    BOOL canChoose;
    u8 state;                       // State
    u8 button;                      // Button
    s8 timer;                       // frames until it leaves
    u8 lettersStep;                 // the colors of the large word
    s16 lettersTimer;
    u8 colorsStep;                  // the winner's: which of winnerPalettes
    s16 colorsTimer;
    u8* winnerPalettes;
    Vec2 buttonPositions[BUTTON_COUNT];
    s16 frameTimer;
    u8 buttonPalette;               // of the selected one
    u8 player;                      // of this console
    MenuText text;

    VSResultScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~VSResultScene();

    void updateStarting();
    void updateButtonsEntering();
    void updateChoosing();
    void updateButtonGoesDown();
    void updateButtonComesUp();
    void updateLeaving();

    void renderStarting();
    void renderButtonsEntering();
    void renderChoosing();
    void renderButtonGoesDown();
    void renderButtonComesUp();
    void renderLeaving();

    void awaitFanfare();
    void awaitOther();              // the other console's fanfare

    void updateLoserColors();
    void updateWinnerColors();
    void colorBackground(s32 button);               // of the lower screen, by the button

    static Object* construct();
    static ObjectProfile profile;

    static s32 winner;              // player

    static const u8 backgroundPalettes[BUTTON_COUNT * 2];       // places in the palettes; the last two when chosen
    static const u8 loserLetterPalettes[6];

    // Objects of the layouts and pictures, by the number of wins. The own coins are the large ones.
    static s32 winnerOwnObjects[3];
    static s32 winnerOtherObjects[2];
    static s32 loserOtherObjects[3];
    static s32 loserOwnObjects[2];
    static GXOamAttr* largeMarioCoins[3];
    static GXOamAttr* largeLuigiCoins[3];
    static GXOamAttr* smallMarioCoins[3];
    static GXOamAttr* smallLuigiCoins[3];

    static GXOamAttr largeMarioCoin1[];
    static GXOamAttr largeMarioCoin2[];
    static GXOamAttr largeMarioCoin3[];
    static GXOamAttr largeLuigiCoin1[];
    static GXOamAttr largeLuigiCoin2[];
    static GXOamAttr largeLuigiCoin3[];
    static GXOamAttr smallMarioCoin1[];
    static GXOamAttr smallMarioCoin2[];
    static GXOamAttr smallMarioCoin3[];
    static GXOamAttr smallLuigiCoin1[];
    static GXOamAttr smallLuigiCoin2[];
    static GXOamAttr smallLuigiCoin3[];
    static GXOamAttr continueButton[];
    static GXOamAttr quitButton[];
};
CHECK_SIZEOF(VSResultScene, 0x14C);

inline bool isSet(const VSResultScene::Function& function) { return *(const u32*)&function != 0; }
