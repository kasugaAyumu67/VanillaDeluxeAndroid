#pragma once

#include "Entity/Scene.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Effect.hpp"
#include "Game/Fireball.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/TextBox.hpp"

class BNCL;
struct ObjectProfile;

namespace Stage {

enum FreezeMask {                   // bits of actorFreezeFlag that are used together
    FREEZE_LOCK_PLAYER_0 = 0x0C,    // the players' have none in common: each can end theirs
    FREEZE_LOCK_PLAYER_1 = 0x60,
    FREEZE_ACTORS = 0x26,
    FREEZE_ALL = 0x2E,
    FREEZE_PAUSED = 0x80
};

extern s32 secondsLeftAtEnd;        // when the last two digits are the same, the map gets a Toad house
extern fx32 endingLift[2];          // how much the zoom at the end moved each player's picture

// While any of these is set the clock stands.
enum ClockStop {
    CLOCK_OPENING = 1,
    CLOCK_VS = 4,
    CLOCK_PLAYER_DIED = 8,
    CLOCK_BOSS = 0x10,
    CLOCK_NOT_USED = 0x20,          // some areas have none
    CLOCK_TRANSITION = 0x40         // of a player
};
extern u8 clockStops;               // ClockStop

extern bool inventoryLocked;        // the item on the bottom screen doesn't come
extern u8 openedWithAllObjects;     // FLAG_ALL_OBJECTS, when the area opened; nobody looks at these three
extern u8 clearedAtAreaOpen1;
extern u8 clearedAtAreaOpen2;
extern u8 closingPictures;          // a bit for each player whose picture closes
extern u32 megaGroundPoundRequestViews[2];      // what goes to megaGroundPoundViews
extern u32 megaInteractionRequestViews;
extern u32 selectToggle;            // Select changes it; nothing reads it
extern Vec3 spawnPositions[2];      // where the players come in when an area opens

// Objects that no area's file has but that can come up in any stage; 0x181 ends the lists.
extern const u16 commonObjects[];
extern const u16 singlePlayerObjects[];
extern const u16 vsObjects[];
extern const u32 backgroundPalettes[4];         // the files that go with each kind of background
extern const u32 objectPalettes[4];

void onPlayerCameIn();
void loadBackgroundPalettes(u8 viewID);
void loadAreaObjectResources();
void loadCommonObjectResources();
void restoreTextureState();
void loadCurrentArea();
void setupGraphics();

}

// A stage being played: everything in it that isn't an object of its own, the pause menu, the clock and the counters.
class StageScene : public Scene {
public:
    typedef void (StageScene::*Function)();

    enum State { STARTING, PLAYING, PAUSED, ENDING, STATE_COUNT };
    enum PauseStep { MENU_OPENING, MENU_OPEN, MENU_CLOSING };

    enum MenuPage {
        PAGE_PAUSED,
        PAGE_LEAVE,                 // to the map; in Mario vs. Luigi the whole game
        PAGE_OPTIONS,               // on the bottom screen
        PAGE_QUIT,                  // to the title screen
        PAGE_BUY_BG1,               // a picture for the bottom screen
        PAGE_BUY_BG2,
        PAGE_BUY_BG3,
        PAGE_BUY_BG4,
        PAGE_TOO_FEW_STAR_COINS,
        PAGE_STUCK,                 // in a secret challenge course
        PAGE_COUNT
    };

    enum MenuLine {                 // of PAGE_PAUSED
        LINE_CONTINUE,
        LINE_LEAVE,
        LINE_OPTIONS,
        LINE_QUIT
    };
    enum { VS_LINE_CONTINUE, VS_LINE_QUIT };

    enum Choice { CHOICE_YES, CHOICE_NO };

    // What a page has to choose with.
    struct PageLayout {
        enum Type {
            LINES = 1,              // its own lines
            YES_NO,
            A_BUTTON,               // nothing but going on
            NOTHING                 // the text isn't there either
        };

        s32 type;                   // Type
        BOOL usesChoice;            // menuChoice is what the arrows are at, else menuLine
    };

    struct PictureOffer {
        s32 page;                   // MenuPage
        s32 price;                  // star coins
    };

    struct EndingView {             // by PlayerHeight
        fx32 zoom;
        fx32 lift;                  // of the picture: half of it each frame
        u8 clearY;                  // of the messages, in pixels
        u8 loseY;
    };

    BottomScreen bottomScreen;
    Particle::Handler particles;
    AnimatedTiles animatedTiles;
    FireballHandler fireballs;
    EffectHandler effects;
    ProjectileHandler projectiles;
    Model unk6360;
    Vec2 starCoinScale;             // of the star coin next to its counter
    s32 state;                      // State
    s32 step;                       // PauseStep; frames of the zoom that are left while the stage ends
    s32 unk6404[2];
    BOOL created;                   // onCreate() only waits for the other console
    s32 oldBottomScreenTheme;       // when the stage began
    s32 counterY;                   // from their place: less than 0 where they are hidden
    s32 shownStarCoins;
    s32 starCoinTimer;              // until the next one is taken from the counter
    fx32 menuScale;
    u16 starCoinAngle;              // it grows and shrinks with its sine
    u8 unk6426;
    u8 menuListens;                 // to the keys
    u8 pausingConsole;
    bool pausePressed;
    bool dropsKeys[2];              // the players' next keys were for the menu
    bool clearsFiles;               // when it goes
    bool menuCloses;
    u8 unk642E[2];

    StageScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~StageScene();

    static void onCloseArea();      // empty

    void updateStarting();
    void updatePlaying();
    void updatePaused();
    void updateEnding();
    void renderNothing();
    void renderPaused();
    void renderPage(s32 type, u8 selected);
    bool updateVSPage();
    bool updatePage();
    void updateClock();
    void handleRequests();

    void updateCounters();
    void renderCounters();

    static Object* construct();
    static void loadPageText();
    static FontString* loadText(u32 text, bool hasChoice, void* bmg);
    static void offerPicture(s32 index, bool enoughStarCoins);

    static Function updateFunctions[STATE_COUNT];
    static Function renderFunctions[STATE_COUNT];
    static const ObjectProfile profile;

    static TextBox textBox;
    static BNCL* counterLayout;     // where the main screen's counters are
    static void* texts;             // the message file
    static s32 shownText;           // -1 for none
    static u8 menuPage;             // MenuPage
    static u8 menuLine;             // MenuLine
    static u8 menuChoice;           // Choice
    static bool canLeave;           // PAGE_PAUSED has LINE_LEAVE
    static bool menuForced;         // it opens without the player's doing
    static bool offerAccepted;
    static bool starCoinSwings;

    static const s32 vsPageTexts[2];
    static const PageLayout vsPageLayouts[2];
    static const s32 pageTexts[4][2];           // the second one when canLeave is set
    static const PageLayout pageLayouts[PAGE_COUNT];
    static const PictureOffer pictureOffers[4];
    static const EndingView endingViews[4];
    static GXOamAttr* const digits[10];         // of the star coin counter
};
CHECK_SIZEOF(StageScene, 0x6430);

// The main screen's counters for a single player (ov054)...
namespace CounterPictures {

// These change with the numbers.
extern GXOamAttr coins[];
extern GXOamAttr time[];
extern GXOamAttr starCoins2[];          // where the pictures for the lower screen are sold: two digits
extern GXOamAttr starCoins3[];          // three

extern GXOamAttr* all[53];              // as the file has them, with those of MegaMeter: first the digits of coins and time
inline GXOamAttr** digits() { return all; }

extern GXOamAttr zero[];                // of the star coins
extern GXOamAttr one[];
extern GXOamAttr two[];
extern GXOamAttr three[];
extern GXOamAttr four[];
extern GXOamAttr five[];
extern GXOamAttr six[];
extern GXOamAttr seven[];
extern GXOamAttr eight[];
extern GXOamAttr nine[];
extern GXOamAttr starCoin[];            // next to the counter: it swings
extern GXOamAttr starCoinsSpent[];      // instead of the counter

}

// ...and in Mario vs. Luigi (ov052).
namespace BattleCounterPictures {

extern GXOamAttr coins[];
extern GXOamAttr* all[25];              // as the file has them, with those of VSStatus: first the digits
inline GXOamAttr** digits() { return all; }

}
