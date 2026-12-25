#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Graphics/MenuText.hpp"
#include "Nitro/Pad.hpp"
#include "System/Save.hpp"
#include "Title/TitleDemo.hpp"
#include "Title/TitleMenus.hpp"

// The title screen, object 4: the demo on the upper screen, the menus with the file select on the lower one. The scene
// also shows the opening of a new game, with nothing on the lower screen.
// Every menu is a list of steps: things slide in, the player chooses, a button goes down and comes up again, things
// slide out. Menu and step together select the function that runs each frame.
class TitleScene : public Scene {
public:
    typedef void (TitleScene::*StateFunction)();

    enum Settings { SETTINGS_TITLE, SETTINGS_OPENING };

    enum Menu { MAIN_MENU, FILE_SELECT, COPY_MENU, ERASE_MENU, OPTIONS_MENU, MENU_COUNT };

    enum MainMenuItem { ITEM_MARIO_GAME, ITEM_MARIO_VS_LUIGI, ITEM_MINIGAMES, ITEM_OPTIONS, ITEM_COUNT };

    enum MainMenuState {
        MAIN_LOADING,
        MAIN_COMES,
        MAIN_CHOOSING,
        MAIN_BUTTON_DOWN,
        MAIN_BUTTON_UP,
        MAIN_WAITING,
        MAIN_LEAVES,
        MAIN_STATE_COUNT
    };

    enum OptionsState {
        OPTIONS_LOADING,
        OPTIONS_COME,
        OPTIONS_CHOOSING,
        OPTIONS_OK_DOWN,
        OPTIONS_OK_UP,
        OPTIONS_WAITING,
        OPTIONS_LEAVE,
        OPTIONS_STATE_COUNT
    };

    enum OptionsRow { ROW_SOUND, ROW_CONTROLS, ROW_OK };

    // The first three selections and buttons of all of these are the files.
    enum FileSelection { SELECT_COPY = SAVE_FILE_COUNT, SELECT_ERASE };

    enum FileSelectState {
        FILES_BEGIN,
        FILES_COME,
        FILES_CHOOSING,
        FILES_BUTTON_DOWN,
        FILES_BUTTON_UP,
        FILES_CHOSEN,
        FILES_LEAVE,                // to the main menu
        FILES_STAY,                 // for the menus below; only the rest leaves
        FILES_STATE_COUNT
    };

    enum CopyButton {
        COPY_BUTTON_TARGET = SAVE_FILE_COUNT,       // and the two after it
        COPY_BUTTON_BACK = COPY_BUTTON_TARGET + SAVE_FILE_COUNT,
        COPY_BUTTON_YES,
        COPY_BUTTON_NO
    };

    enum CopyState {
        COPY_BEGIN,
        COPY_SOURCE_COMES,          // the message that asks for it
        COPY_CHOOSING_SOURCE,
        COPY_SOURCE_LEAVES,
        COPY_TARGET_COMES,
        COPY_CHOOSING_TARGET,
        COPY_TARGET_COMES_BACK,
        COPY_QUESTION_COMES,        // about writing over the file
        COPY_ASKING,
        COPY_PROGRESS_COMES,
        COPY_WRITING,
        COPY_DONE,
        COPY_FILES_LEAVE,
        COPY_BUTTON_DOWN,
        COPY_BUTTON_UP,
        COPY_CHOSEN,
        COPY_LEAVES,                // to the file select
        COPY_BACK_TO_SOURCE,
        COPY_TARGET_CHOSEN,
        COPY_CONFIRMED,
        COPY_REFUSED,
        COPY_STATE_COUNT
    };

    enum EraseButton {
        ERASE_BUTTON_BACK = SAVE_FILE_COUNT,
        ERASE_BUTTON_YES,
        ERASE_BUTTON_NO
    };

    enum EraseState {
        ERASE_BEGIN,
        ERASE_COMES,
        ERASE_CHOOSING,
        ERASE_BUTTON_DOWN,
        ERASE_BUTTON_UP,
        ERASE_CHOSEN,
        ERASE_LEAVES,               // to the file select
        ERASE_FILE_CHOSEN,
        ERASE_QUESTION_COMES,
        ERASE_REFUSED,
        ERASE_COMES_BACK,
        ERASE_ASKING,
        ERASE_WRITING,
        ERASE_DONE,
        ERASE_STATE_COUNT
    };

    enum Answer { ANSWER_NONE = -1, ANSWER_YES, ANSWER_NO };

    // How far something is from its place, in pixels.
    struct Offset {
        s32 x;
        s32 y;
        s32 unk8;                   // set to 0 and never read
        s32 speed;                  // to fileY; only used for files
    };

    enum { UNKNOWN_COUNT = 2 };

    u8 menu;                        // Menu
    u8 state;                       // of the menu
    u8 stateAfterButton;            // CopyState, for the back button
    s8 buttonTimer;
    u8 fileSelection;               // file or FileSelection
    u8 copySource;
    u8 copyTarget;
    u8 copyOther;                   // the file that is neither
    u8 fileToErase;
    u8 eraseButton;                 // file or EraseButton
    u8 optionsRow;                  // OptionsRow
    u8 answer;                      // Answer
    bool goingBack;
    bool backHighlighted;
    bool backHidden;
    bool answersShown;
    bool arrowShown;                // from the copied file to the other
    bool copyDone;                  // the arrow stops
    u8 arrowPalette;
    u8 slideTimer;
    bool filesStay;                 // where they are: back from the copy menu or the erase menu
    bool eraseFileChosen;
    u8 messageTimer;                // while one message takes another one's place
    u8 copyButton;                  // file or CopyButton
    bool copySourceChosen;
    bool stopped;                   // the console's memory failed: another scene comes
    union {
        s32 menuButtonDepth;        // main menu
        s32 buttonsY;               // file select: of the two buttons below the files, pixels down
    };
    union {
        s32 optionsX;               // options, pixels to the right
        s32 leftButtonDepth;        // file select: Copy or Yes
    };
    union {
        s32 controlsX;              // options: more of it for the second row
        s32 rightButtonDepth;       // file select: Erase or No
    };
    s32 okY;                        // options
    s32 okDepth;
    s32 messageY;                   // pixels up
    s32 backY;                      // pixels down
    s32 backDepth;
    s32 soundMode;                  // OptionSave::Sound
    s32 controls;                   // OptionSave::Controls
    s32 fileY[SAVE_FILE_COUNT];     // copy menu: where the files move to
    Offset menuButtons[ITEM_COUNT];
    Offset files[SAVE_FILE_COUNT];
    Offset unk124[UNKNOWN_COUNT];
    Offset unk144[UNKNOWN_COUNT];
    Save::FileSummary summaries[SAVE_FILE_COUNT];
    TitleDemo demo;
    MenuText text;

    TitleScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~TitleScene();

    static Object* construct();
    static const ObjectProfile profile;

    static bool menuChosen;         // something in the main menu, for the demo as well
    static u8 menuSelection;        // MainMenuItem

private:
    bool isFileSaved(s32 file) const { return (summaries[file].flags & Save::FileSummary::SAVED) != 0; }
    bool isAnyFileSaved();
    static bool isBackTouched();
    void resetOffsets();
    void readFiles();
    static s32 getTouchedAnswer();          // Answer
    void playSounds(u8 oldState, u8 newState, u8 oldSelection, u8 newSelection, s8 buttonFrames);

    u8 getAnswerPalette(s32 which);        // Answer
    u8 getEraseButtonPalette();
    u8 getCopyButtonPalette();
    u8 getFilePalette(s32 file);
    void renderMessageBar(u8 palette);
    void renderBackButton();
    void renderFile(s32 file, u8 palette);
    void renderAnswers();
    void renderOptions();
    void renderEraseMenu();
    void renderCopyMenu();
    void renderFileSelect();
    void renderMainMenu();

    void slideOptionsOut();
    void waitAfterOK();
    void releaseOK();
    void pressOK();
    void selectOK();
    void choosePreviousSound();
    void chooseNextSound();
    void chooseOptions();
    void slideOptionsIn();
    void loadOptions();
    void updateOptions();

    void slideEraseBackIn();
    void leaveEraseQuestion();
    void slideEraseQuestionIn();
    void leaveFileToErase();
    void leaveEraseMenu();
    void finishEraseButton();
    void releaseEraseButton();
    void pressEraseButton();
    void showErased();
    void eraseFile();
    void showErasing();
    void setEraseButtonDepth(s32 depth);
    void refuseErase();
    void confirmErase();
    void chooseEraseAnswer();
    void leaveErase();
    void chooseFileToErase();
    void selectFileToErase();
    void slideEraseIn();
    void beginErase();
    void updateEraseMenu();

    void moveFile(s32 file, s32 y, s32 speed);
    void leaveCopyQuestion();
    void leaveCopyQuestionToCopy();
    void leaveCopyTarget();
    void leaveCopyTargetToSource();
    void leaveCopyMenu();
    void finishCopyButton();
    void releaseCopyButton();
    void pressCopyButton();
    void setCopyButtonDepth(s32 depth);
    void slideCopiedOut();
    void showCopied();
    void copyFile();
    void slideCopyingIn();
    void refuseCopy();
    void confirmCopy();
    void chooseCopyAnswer();
    void slideCopyQuestionIn();
    void goBackFromTarget();
    void chooseCopyTarget();
    void slideCopyTargetBackIn();
    void selectCopyTarget();
    void slideCopyTargetIn();
    void leaveCopySource();
    void goBackFromSource();
    void chooseCopySource();
    void selectCopySource();
    void slideCopySourceIn();
    void beginCopy();
    void updateCopyMenu();

    void leaveFileSelect();
    void slideFilesOut();
    void finishFileButton();
    void releaseFileButton();
    void pressFileButton();
    void setFileButtonDepth(s32 depth);
    static void chooseCharacter();
    void selectFile();
    void slideFilesIn();
    void beginFileSelect();
    static void loadFileSelect();
    void updateFileSelect();

    void leaveMainMenu();
    void waitInMainMenu();
    void releaseMenuButton();
    void pressMenuButton();
    void selectMenuButton();
    void slideMainMenuIn();
    void beginMainMenu();
    void updateMainMenu();
    static void loadMainMenu();

    // How far the message and what goes with it are away after some frames of a slide.
    static s32 getMessageDistance(s32 frames) { return frames * TITLE_MESSAGE_DISTANCE / TITLE_SLIDE_FRAMES; }
    static s32 getFileDistance(s32 frames) { return frames * TITLE_FILE_DISTANCE / TITLE_SLIDE_FRAMES; }

    void setMessage(u32 message, s32 distance) { text.setSelectFileText(message, 0, -distance); }       // TitleMessage

    void placeMessage()
    {
        text.x = 0;
        text.y = -messageY;
    }

    // One frame of the message's way out. False when it is over.
    bool slideMessageOut()
    {
        if (slideTimer >= TITLE_SLIDE_FRAMES)
            return false;
        slideTimer++;
        messageY = getMessageDistance(slideTimer);
        placeMessage();
        return true;
    }

    bool slideMessageIn()
    {
        bool moving = slideTimer != 0;
        if (moving) {
            slideTimer--;
            messageY = getMessageDistance(slideTimer);
        } else {
            messageY = 0;
        }
        placeMessage();
        return moving;
    }

    // One message goes up and another one comes down. False when it is over.
    bool changeMessage(u32 message)
    {
        if (messageTimer == 0)
            return false;
        messageTimer--;
        if (messageTimer > TITLE_SLIDE_FRAMES)
            messageY = getMessageDistance(2 * TITLE_SLIDE_FRAMES - messageTimer);
        else
            messageY = getMessageDistance(messageTimer);
        if (messageTimer == TITLE_SLIDE_FRAMES)
            setMessage(message, 0);
        placeMessage();
        return true;
    }

    // A button that was chosen: frames until it is down or up again. False when it is.
    bool runButtonTimer()
    {
        if (buttonTimer == 0)
            return false;
        buttonTimer--;
        return true;
    }

    void placeFile(s32 file, s32 x, s32 y)
    {
        files[file].x = x;
        files[file].y = y;
    }

    // Up and down among the files that there are; empty ones are passed over.
    s32 getOtherSavedFile(s32 file, u16 keys) const
    {
        if (keys & PAD_KEY_DOWN && file < SAVE_FILE_COUNT - 1) {
            if (isFileSaved(file + 1))
                return file + 1;
            if (file + 1 < SAVE_FILE_COUNT - 1 && isFileSaved(file + 2))
                return file + 2;
        } else if (keys & PAD_KEY_UP && file != 0) {
            if (isFileSaved(file - 1))
                return file - 1;
            if (file - 1 > 0 && isFileSaved(file - 2))
                return file - 2;
        }
        return file;
    }

    s32 getFirstSavedFile() const           // 0 without any
    {
        for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
            if (isFileSaved(i))
                return i;
        }
        return 0;
    }

    void stopForError(u32 error)            // TitleError
    {
        switchToFileCorruptedScene(error);
        stopped = true;
    }

    static const u8 copyTargets[SAVE_FILE_COUNT][2];        // for each file the other two
    static const s32 soundGroups[2];
    static const s32 music[3];
};
CHECK_SIZEOF(TitleScene, 0xB64);
