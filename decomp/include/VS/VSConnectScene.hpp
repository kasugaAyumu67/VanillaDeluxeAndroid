#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Game/LoadingAnimation.hpp"
#include "Game/MultiBootScene.hpp"
#include "Graphics/MenuText.hpp"
#include "Math/Vec.hpp"
#include "Net/Net.hpp"

// Connects two consoles for Mario vs. Luigi: a row of small menus, from the way to play (each with the game or by
// download play) over the character to the search for the other player. Then it loads the mode's files.
class VSConnectScene : public Scene {
public:
    class Button {
    public:
        enum AnimType {
            Static,
            Lerp,                   // on the way to its place
            SlightMove              // clicked: a little way down and back
        };

        Vec2 position;              // from the place in the layout
        Vec2 endPosition;
        s32 bnclRectID;
        s32 oamAttrID;              // in buttonOamAttrs
        s8 animFrame;
        u8 palette;                 // ButtonPalette
        u8 animType;                // AnimType

        Button();
        ~Button();
        virtual void update();
        virtual void render();

        void create(s32 bnclRectID, s32 x, s32 y, s32 oamAttrID);
        void setup(s32 x, s32 y);   // where it moves to
        void move(s32 x, s32 y);
        void click();

        bool isStill() const { return animType == Static; }
    };
    CHECK_SIZEOF(Button, 0x28);

    // With a text of the scene on it that moves along.
    class TextButton : public Button {
    public:
        VSConnectScene* owner;

        TextButton();
        ~TextButton();
        virtual void update();
        virtual void render();

        void setup(s32 x, s32 y, VSConnectScene* owner);
    };
    CHECK_SIZEOF(TextButton, 0x2C);

    typedef void (VSConnectScene::*Function)();

    struct SubMenu {
        Function create;
        Function update;
        Function render;
        u32 unused;

        SubMenu() : create(NULL), update(NULL), render(NULL), unused(0) {}
        SubMenu(Function create_, Function update_, Function render_) :
            create(create_), update(update_), render(render_), unused(0) {}
    };
    CHECK_SIZEOF(SubMenu, 0x1C);

    enum Mode { MODE_WITH_GAMES, MODE_DOWNLOAD_PLAY };
    enum Connection { DOWNLOAD_PLAY_PARENT, PARENT, CHILD, NOT_CONNECTED };
    enum ButtonPalette { PALETTE_SELECTED, PALETTE_CLICKED, PALETTE_NOT_SELECTED };

    enum { BUTTON_BACK = 2 };       // after the two that a menu has
    enum { SHOWN_BUTTON_COUNT = 3 };
    enum { BSSID_SIZE = 6 };

    Button buttons[3];
    TextButton textButtons[2];
    Button* shownButtons[SHOWN_BUTTON_COUNT];
    SubMenu subMenu;
    SubMenu* nextSubMenu;           // NULL: back to the title screen
    s32 subMenuDelay;               // frames until it comes, 0: none does
    s32 parentTimer;                // frames until the same parent is offered again
    s32 connection;                 // Connection
    s32 step;                       // of the menu
    s32 timer;
    u8 parentBssid[BSSID_SIZE];     // of the parent that was offered last
    u8 parentIndex;
    u8 mode;                        // Mode: the selected button
    u8 character;                   // Character, the same
    u8 answer;                      // the same: 0 is yes
    u8 receivedMask;                // the consoles whose options are here, bits
    bool goesBack;
    bool parentKnown;               // parentBssid is set
    LoadingAnimation animation;
    Net::PacketBuffer optionsBuffer;
    MultiBootScene::Options options;
    MenuText text;
    MenuText errorText;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VSConnectScene();

    // Each menu has three functions.
    void createSelectModeSM();
    void updateSelectModeSM();
    void renderSelectModeSM();
    void createCharSelectSM();
    void updateCharSelectSM();
    void renderCharSelectSM();
    void createSearchSM();
    void updateSearchSM();
    void renderSearchSM();
    void createConfirmSM();         // Play with this player?
    void updateConfirmSM();
    void renderConfirmSM();
    void createWaitHostConfirmSM();
    void updateWaitHostConfirmSM();
    void renderWaitHostConfirmSM();
    void createPlayerLeftSM();
    void updatePlayerLeftSM();
    void renderPlayerLeftSM();
    void createLoadGameSM();
    void updateLoadGameSM();
    void renderLoadGameSM();
    void createConnectionInterruptedSM();
    void updateConnectionInterruptedSM();
    void renderConnectionInterruptedSM();

    void changeSubMenu(SubMenu* subMenu);
    void scheduleSubMenuChange(SubMenu* subMenu, s32 delay, bool playSound);

    void selectButton(int id);
    void loadSelectModeText();
    void updateTextButtonText();
    BOOL startConsoleSearch();
    MBUserInfo* getOpponentNickname();      // NULL: nobody is there
    void syncInputScheme(int aid);

    static void syncInputSchemeWrapper(u16 aid, void* scene);
    static void loadMvsLFilesThread(void* unused);          // a task
    static Object* construct();
    static ObjectProfile profile;

    static SubMenu selectModeSM;
    static SubMenu charSelectSM;
    static SubMenu searchSM;
    static SubMenu confirmSM;
    static SubMenu waitHostConfirmSM;
    static SubMenu playerLeftSM;
    static SubMenu loadGameSM;
    static SubMenu connectionInterruptedSM;

    static const s32 searchTexts[3];        // by Connection

    static GXOamAttr* buttonOamAttrs[7];
    static GXOamAttr backPicture[];
    static GXOamAttr marioPicture[];
    static GXOamAttr luigiPicture[];
    static GXOamAttr yesPicture[];
    static GXOamAttr noPicture[];
    static GXOamAttr modePicture[];         // without text
    static GXOamAttr dotPicture[];          // of a loading icon; no button has it
};
CHECK_SIZEOF(VSConnectScene, 0x380);

inline bool isSet(const VSConnectScene::Function& function) { return *(const u32*)&function != 0; }
