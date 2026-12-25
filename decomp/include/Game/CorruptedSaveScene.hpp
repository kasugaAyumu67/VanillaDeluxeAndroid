#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Graphics/TextBox.hpp"

// Tells about broken save files and makes new ones, or asks whether to erase all of them. Its settings are the Message
// and the saves that are broken.
class CorruptedSaveScene : public Scene {
public:
    enum Message {                          // the number of the text
        MESSAGE_SOME_BROKEN = 0,            // which ones are written into it
        MESSAGE_BROKEN = 5,
        MESSAGE_READ_ERROR = 6,
        MESSAGE_OPTIONS_BROKEN = 7,
        MESSAGE_WRITE_ERROR = 8,
        MESSAGE_ERASING = 9,
        MESSAGE_ERASED = 10,
        MESSAGE_ERASE_ALL = 11,             // a question
        MESSAGE_ERASE_ALL_SURE = 14         // another one
    };

    enum SaveBit {
        SAVE_FILE_1 = 0x100,
        SAVE_MINIGAMES = 0x800,
        SAVE_OPTIONS = 0x1000,
        SAVE_PLAYED = 0xF00,                // all but the options
        SAVE_ALL = 0x1F00
    };

    enum Step {
        STEP_ERROR,                         // the console stops, unless the scene fades out
        STEP_TERMINATE,
        STEP_BROKEN,                        // for a while
        STEP_BROKEN_PROMPT,                 // until A is pressed
        STEP_ERASING,
        STEP_ERASE,
        STEP_ASK,
        STEP_ASK_AGAIN,
        STEP_ERASED,
        STEP_ERASED_PROMPT,
        STEP_OPTIONS_ERASED,                // other saves are broken, too
        STEP_OPTIONS_ERASED_PROMPT
    };

    enum Selection {
        SELECTION_YES,
        SELECTION_NO
    };

    enum { SPECIFIC_SAVE_COUNT = 4 };

    TextBox textBox;
    void* textFile;
    s32 messageID;                          // Message
    Step updateStep;
    s32 delayTimer;
    u32 specificSave;                       // SaveBit
    s32 lineCount;                          // of names of saves in the text
    Selection dialogSelection;

    CorruptedSaveScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~CorruptedSaveScene();

    void centerText();
    void appendSpecificSaveName();
    void setMessage(u32 messageID);
    bool eraseSaveData();
    void dialogState();
    void eraseState();
    void promptState();
    void delayState();
    void terminateState();

    static Object* construct();

    static const u32 specificSaveMasks[SPECIFIC_SAVE_COUNT];
    static const u32 specificSaveStringIDs[SPECIFIC_SAVE_COUNT];
    static const ObjectProfile profile;

private:
    void startErasing();
};
CHECK_SIZEOF(CorruptedSaveScene, 0xF8);
