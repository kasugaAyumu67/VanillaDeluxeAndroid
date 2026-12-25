#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"

// The first scene: shows Nintendo's name while the program gets ready, and reads the save files. Broken ones are for
// the scene after it to tell, else the title screen comes. After a reset nothing is shown.
class BootScene : public Scene {
public:
    // Only WAIT is ever used. The others ask on the bottom screen, twice, whether to erase all save files, for which the
    // pictures are still there.
    enum Step {
        WAIT,
        ASK,
        BEGIN_ASKING_AGAIN,
        ASK_AGAIN,
        BEGIN_MESSAGE,
        SHOW_MESSAGE,
        ANSWERED_NO,
        WAIT_ERASED,
        ERASE,
        FAILED
    };

    enum Choice {
        CHOICE_YES,
        CHOICE_NO,
        CHOICE_COUNT
    };

    // What reading the saves came to: masks of CorruptedSaveScene::SaveBit.
    u32 goodSaves;
    u32 unreadableSaves;
    u32 brokenSaves;                        // one of the two copies was
    u32 unwritableSaves;
    u32 unk74;
    u16 timer;
    u8 step;                                // Step
    u8 choice;                              // Choice
    u8 blinkTimer;                          // the choice isn't lit for a moment
    u8 delay;                               // before the next step
    u8 messageTimer;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~BootScene() {}

    void readSaves();
    void drawChoices();

    static Object* construct();

    static bool loaded;
    static const ObjectProfile profile;

    // Made with the program, compressed but for the colors.
    static const u8 logoTiles[];
    static const u16 logoPalette[256];
    static const u8 logoScreen[];
    static const u8 questionTiles[];
    static const u16 questionPalette[16];
    static const u8 questionScreen[];

private:
    void noteResult(u32 result, u32 save);
    void switchToNextScene();
    void choose(u8 newChoice);
    void acceptYes();
    void updateQuestion();
};
CHECK_SIZEOF(BootScene, 0x80);
