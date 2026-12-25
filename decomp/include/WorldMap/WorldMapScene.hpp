#pragma once

#include "Entity/Scene.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/TextBox.hpp"
#include "Graphics/UI.hpp"
#include "Math/Vec.hpp"
#include "WorldMap/WorldMap.hpp"

struct ObjectProfile;

// Scene 9: the world map with its menus and its lower screen. The map itself is WorldMap::mapActor's.
class WorldMapScene : public Scene {
public:
    typedef void (WorldMapScene::*Function)();

    enum Setting {                  // bits of the scene's settings
        SETTING_WORLD_MASK = 0xF,
        SETTING_FROM_STAGE = 0x100,
        SETTING_RESET_HOUSES = 0x200,       // all Toad houses are open again
        SETTING_CHOSEN = 0x800,     // on the lower screen of another world's map
        SETTING_OFFERS_SAVE = 0x1000,
        SETTING_NEXT_WORLD = 0x2000,        // the player goes on to it after a castle or with a cannon
        SETTING_SAME_WORLD = 0x4000         // as before the stage
    };

    enum MenuPage {
        PAGE_MENU,
        PAGE_SAVE,
        PAGE_OPTIONS,               // on the lower screen
        PAGE_QUIT,                  // to the title screen
        PAGE_CHALLENGE_MODE         // it was turned on
    };
    enum MenuLine { LINE_CONTINUE, LINE_SAVE, LINE_OPTIONS, LINE_QUIT, LINE_COUNT };
    enum MenuStep { MENU_OPENING, MENU_OPEN, MENU_CLOSES, MENU_CLOSING };
    enum DialogStep { DIALOG_OPENING, DIALOG_ASKING, DIALOG_WRITING, DIALOG_DONE, DIALOG_CLOSING };
    enum SaveStep { SAVE_ASKING, SAVE_WRITING, SAVE_DONE };
    enum Choice { CHOICE_YES, CHOICE_NO };
    enum TextKind { TEXT_ONLY, TEXT_LINES, TEXT_YES_NO, TEXT_A_BUTTON };

    // The buttons that turn the secret challenge courses on and off: L R L R X X Y Y in the pause menu.
    struct ChallengeCode {
        struct Key {
            u32 (*isPressed)();
            const char* name;
        };
        enum { LENGTH = 8 };

        u32 entered;

        ChallengeCode() { reset(); }
        ~ChallengeCode();

        bool update();              // true once all were pressed
        void reset();

        static u32 isLPressed();
        static u32 isRPressed();
        static u32 isXPressed();
        static u32 isYPressed();

        static const Key keys[LENGTH];
    };

    // The picture of a world on the lower screen, when it is touched and when its map has just begun.
    struct ChosenWorld {
        enum Type {
            OTHER_WORLD,            // the scene goes there
            SAME_WORLD,
            ARRIVED
        };

        fx32 scale;
        fx32 amplitude;             // of scale
        u32 angle;
        s32 timer;
        s32 settling;               // frames
        s32 type;                   // Type

        ChosenWorld() { start(OTHER_WORLD); }
        ~ChosenWorld();

        void update();
        void start(s32 type);
        fx32 getShift() const { return (FX32(1) - scale) << 4; }        // pixels, that it stays in the middle
    };

    struct WorldWay {               // between two worlds
        s32 from;
        s32 to;
        u32 completionFlag;         // MainSave::WORLD_PATH_...
    };

    Particle::Handler particles;
    Vec2 starCoinScale;             // of the counter, then of the star coin next to it
    s32 menuCloses;
    s32 saveTimer;
    s32 shownStarCoins;
    s32 starCoinTimer;              // until the next one is taken from the counter
    s32 unk874;
    u16 unk878;
    s16 starCoinAngle;              // it grows and shrinks with its sine
    u8 menuLine;
    u8 lastMenuLine;
    bool started;                   // the picture is there
    u8 saveStep;                    // DialogStep, or SaveStep in the menu
    u8 menuStep;                    // MenuStep
    u16 lowerScreenTimer;
    BNCL::Object* layout;           // of the lower screen

    WorldMapScene() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~WorldMapScene();

    void updateEnter();
    void updateMap();
    void updatePause();
    void updateSaveDialog();
    void updateLeaving();

    // By OptionsMenu::Step.
    void chooseWorld();
    void moveOptions();
    void loadOptions();
    void slideOptionsIn();
    void updateOptions();
    void restoreLowerScreen();
    void updateLowerScreen();
    void renderWorlds();
    void renderOptions();
    void renderLowerScreen();

    static Object* construct();
    static void renderText(s32 kind, u8 choice);
    static void loadPageText();
    static s32 getMenuLine(s32 line);           // where it is in the menu; 0xFF: nowhere
    static bool updateChallengeCode();
    static void resetChallengeCode();

    static Function updateFunctions[5];         // by WorldMap::SceneState
    static const ObjectProfile profile;

    static TextBox textBox;
    static u8 menuPage;             // MenuPage
    static bool saveDialogDue;
    static bool stateChanged;       // the new state hasn't begun
    static bool canSave;            // the menu has LINE_SAVE: the story is over
    static ChallengeCode challengeCode;
    static ChosenWorld chosenWorld;

    static const u8 lastMenuLines[2];           // by canSave, like the next two
    static const u8 menuLines[LINE_COUNT][2];
    static const s32 pageTexts[4][2];
    static const WorldWay worldWays[9];
    static const s32 startAreas[4];             // Toad houses, by the first node's flags
    static const u32 themeFiles[5];             // the lower screen's picture
    static const u8 fogTable[32];
    static const GXOamAttr* const nodePictures[24];             // the number or letter, by WorldmapNodeType
    static const GXOamAttr* const inventoryPictures[6];         // by inventory powerup, as StageHUD::itemPictures
    static const u32 starCoinObjects[3];
    static const u32 livesObjects[2];
    static const s32 headOffsets[7];
    static const u32 wayFlags[9];
    static const s16 arrowOffsets[22];
};
CHECK_SIZEOF(WorldMapScene, 0x888);
