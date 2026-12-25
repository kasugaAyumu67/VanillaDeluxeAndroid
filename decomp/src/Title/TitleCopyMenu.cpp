// ov009
#include "Title/TitleScene.hpp"
#include "Graphics/UI.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "Title/TitleAnswers.hpp"
#include "Title/TitleSounds.hpp"

// The source moves to the top, the other files below it, and the target next to the source.
#define ROW_HEIGHT 40                       // pixels
#define ROW_SPEED 3
#define COPIED_FRAMES (TITLE_SLIDE_FRAMES + 2)      // the target leaves two frames after the source

const u8 TitleScene::copyTargets[SAVE_FILE_COUNT][2] = { { 1, 2 }, { 0, 2 }, { 0, 1 } };

inline void TitleScene::moveFile(s32 file, s32 y, s32 speed)
{
    fileY[file] = y;
    files[file].speed = speed;
}

void TitleScene::leaveCopyQuestion()
{
    if (slideMessageOut()) {
        buttonsY = messageY;
        return;
    }
    answersShown = false;
    messageY = TITLE_MESSAGE_DISTANCE;
    setMessage(MESSAGE_SELECT_TARGET, messageY);
    state = COPY_TARGET_COMES_BACK;
    backHidden = false;
    backY = messageY;
}

void TitleScene::leaveCopyQuestionToCopy()
{
    if (slideMessageOut()) {
        buttonsY = messageY;
        return;
    }
    answersShown = false;
    setMessage(MESSAGE_COPYING, messageY);
    state = COPY_PROGRESS_COMES;
}

void TitleScene::leaveCopyTarget()
{
    if (slideMessageOut()) {
        backY = messageY;
        files[copyOther].x = getFileDistance(slideTimer);
        return;
    }
    backHidden = true;
    slideTimer = TITLE_SLIDE_FRAMES;
    messageY = TITLE_MESSAGE_DISTANCE;
    if (copyOther > copyTarget)
        moveFile(copyTarget, fileY[copyTarget] + ROW_HEIGHT, ROW_SPEED);
    if (isFileSaved(copyTarget)) {
        setMessage(MESSAGE_OVERWRITE, messageY);
        state = COPY_QUESTION_COMES;
        answer = ANSWER_NO;
        answersShown = true;
        buttonsY = messageY;
    } else {
        setMessage(MESSAGE_COPYING, messageY);
        state = COPY_PROGRESS_COMES;
    }
}

void TitleScene::leaveCopyTargetToSource()
{
    if (slideMessageOut()) {
        buttonsY = messageY;
        return;
    }
    state = COPY_BEGIN;
    beginCopy();
}

void TitleScene::leaveCopyMenu()
{
    if (slideMessageOut()) {
        buttonsY = messageY;
        return;
    }
    menu = FILE_SELECT;
    state = FILES_BEGIN;
    filesStay = true;
    beginFileSelect();
}

void TitleScene::finishCopyButton()
{
    if (runButtonTimer())
        return;
    switch (copyButton) {
    case COPY_BUTTON_BACK:
        goingBack = false;
        backHighlighted = false;
        state = stateAfterButton;
        slideTimer = 0;
        if (state != COPY_BACK_TO_SOURCE)
            break;
        copySourceChosen = false;
        for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
            if (fileY[i] == 0)
                continue;
            moveFile(i, 0, fileY[i] / TITLE_SLIDE_FRAMES);
            if (files[i].speed < 0)
                files[i].speed = -files[i].speed;
        }
        break;
    case 0:
    case 1:
    case 2:
        state = COPY_SOURCE_LEAVES;
        slideTimer = 0;
        if (copyButton == 1) {
            moveFile(0, ROW_HEIGHT, ROW_SPEED);
            moveFile(1, -ROW_HEIGHT, ROW_SPEED);
        } else if (copyButton == 2) {
            moveFile(0, ROW_HEIGHT, ROW_SPEED);
            moveFile(1, ROW_HEIGHT, ROW_SPEED);
            moveFile(2, -2 * ROW_HEIGHT, 2 * ROW_SPEED);
        }
        break;
    case COPY_BUTTON_TARGET:
    case COPY_BUTTON_TARGET + 1:
    case COPY_BUTTON_TARGET + 2:
        state = COPY_TARGET_CHOSEN;
        slideTimer = 0;
        break;
    case COPY_BUTTON_YES:
        state = COPY_CONFIRMED;
        slideTimer = 0;
        break;
    case COPY_BUTTON_NO:
        state = COPY_REFUSED;
        slideTimer = 0;
        if (copyOther > copyTarget)
            moveFile(copyTarget, fileY[copyTarget] - ROW_HEIGHT, ROW_SPEED);
        break;
    }
}

void TitleScene::releaseCopyButton()
{
    if (runButtonTimer()) {
        setCopyButtonDepth(buttonTimer);
        return;
    }
    state = COPY_CHOSEN;
    buttonTimer = TITLE_WAIT_FRAMES;
    backHighlighted = false;
}

void TitleScene::pressCopyButton()
{
    if (runButtonTimer()) {
        setCopyButtonDepth(TITLE_BUTTON_FRAMES - buttonTimer);
        return;
    }
    state = COPY_BUTTON_UP;
    buttonTimer = TITLE_BUTTON_FRAMES;
}

void TitleScene::setCopyButtonDepth(s32 depth)
{
    s32 file;
    switch (copyButton) {
    case 0:
    case 1:
    case 2:
        placeFile(copyButton, depth, depth + fileY[copyButton]);
        break;
    case COPY_BUTTON_TARGET:
    case COPY_BUTTON_TARGET + 1:
    case COPY_BUTTON_TARGET + 2:
        file = copyButton - COPY_BUTTON_TARGET;
        placeFile(file, depth, depth + fileY[file]);
        break;
    case COPY_BUTTON_BACK:
        backDepth = depth;
        break;
    case COPY_BUTTON_YES:
        leftButtonDepth = depth;
        break;
    case COPY_BUTTON_NO:
        rightButtonDepth = depth;
        break;
    }
}

void TitleScene::slideCopiedOut()
{
    if (slideTimer < COPIED_FRAMES) {
        slideTimer++;
        files[copySource].x = getFileDistance(slideTimer);
        if (slideTimer > COPIED_FRAMES - TITLE_SLIDE_FRAMES)
            files[copyTarget].x = getFileDistance(slideTimer - (COPIED_FRAMES - TITLE_SLIDE_FRAMES));
        messageY = getMessageDistance(slideTimer);
        buttonsY = messageY;
        placeMessage();
        return;
    }
    answersShown = false;
    menu = FILE_SELECT;
    state = FILES_BEGIN;
    fileSelection = 0;
    beginFileSelect();
}

void TitleScene::showCopied()
{
    if (changeMessage(MESSAGE_COPIED)) {
        if (messageTimer == TITLE_SLIDE_FRAMES)
            copyDone = true;
        return;
    }
    if (!(Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) && !Touch::isPlayerPressed(0))
        return;
    state = COPY_FILES_LEAVE;
    arrowShown = false;
    slideTimer = 0;
    SND::playSFX(SFX_ACCEPT, NULL);
}

void TitleScene::copyFile()
{
    if (buttonTimer != 0) {
        SND::playSFXContinuous(SFX_FILE_COPYING, NULL);
        buttonTimer--;
        return;
    }
    if (!Save::loadMainSave(copySource, 0, &Save::mainSave))
        stopForError(ERROR_COPYING_FILE);
    if (Save::writeSave(copyTarget, &Save::mainSave) != true)
        stopForError(ERROR_COPYING_FILE);
    if (nextSceneID != SCENE_FILE_CORRUPTED) {
        state = COPY_DONE;
        readFiles();
        if (nextSceneID == SCENE_FILE_CORRUPTED)
            stopForError(ERROR_COPYING_FILE);
    }
    messageTimer = 2 * TITLE_SLIDE_FRAMES;
    endWriting();
    SND::playSFX(SFX_FILE_COPY_END, NULL);
}

void TitleScene::slideCopyingIn()
{
    if (slideMessageIn())
        return;
    state = COPY_WRITING;
    buttonTimer = TITLE_WRITING_FRAMES;
    arrowShown = true;
    copyDone = false;
}

void TitleScene::refuseCopy()
{
    answer = ANSWER_NO;
    state = COPY_BUTTON_DOWN;
    copyButton = COPY_BUTTON_NO;
    buttonTimer = TITLE_BUTTON_FRAMES;
    SND::playSFX(SFX_BACK, NULL);
}

void TitleScene::confirmCopy()
{
    beginWriting();
    answer = ANSWER_YES;
    state = COPY_BUTTON_DOWN;
    copyButton = COPY_BUTTON_YES;
    buttonTimer = TITLE_BUTTON_FRAMES;
    SND::playSFX(SFX_ACCEPT, NULL);
}

void TitleScene::chooseCopyAnswer()
{
    u8 oldState = state;
    u8 oldAnswer = answer;
    if (Touch::isPlayerPressed(0)) {
        switch (getTouchedAnswer()) {
        case ANSWER_YES:
            confirmCopy();
            break;
        case ANSWER_NO:
            refuseCopy();
            break;
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        if (oldAnswer == ANSWER_YES)
            confirmCopy();
        else
            refuseCopy();
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_B) {
        refuseCopy();
    } else {
        u16 keys = Input::getPressedKeys(Input::localConsoleID);
        if (keys & PAD_KEY_RIGHT && oldAnswer == ANSWER_YES)
            answer++;
        else if (keys & PAD_KEY_LEFT && oldAnswer == ANSWER_NO)
            answer--;
    }
    buttonTimer = TITLE_BUTTON_FRAMES;
    if (state == oldState)
        playSounds(oldState, oldState, oldAnswer, answer, TITLE_BUTTON_FRAMES);
}

void TitleScene::slideCopyQuestionIn()
{
    if (!slideMessageIn())
        state = COPY_ASKING;
    buttonsY = messageY;
}

void TitleScene::goBackFromTarget()
{
    state = COPY_BUTTON_DOWN;
    copyButton = COPY_BUTTON_BACK;
    stateAfterButton = COPY_BACK_TO_SOURCE;
    buttonTimer = TITLE_BUTTON_FRAMES;
    goingBack = true;
    backHighlighted = true;
}

void TitleScene::chooseCopyTarget()
{
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        if (i != copySource && i != copyTarget)
            copyOther = i;
    }
    if (!isFileSaved(copyTarget))
        beginWriting();
    copyButton = COPY_BUTTON_TARGET + copyTarget;
    buttonTimer = TITLE_BUTTON_FRAMES;
    state = COPY_BUTTON_DOWN;
}

void TitleScene::slideCopyTargetBackIn()
{
    if (!slideMessageIn())
        state = COPY_CHOOSING_TARGET;
    files[copyOther].x = getFileDistance(slideTimer);
    backY = messageY;
}

void TitleScene::selectCopyTarget()
{
    u8 oldState = state;
    u8 oldTarget = copyTarget;
    if (Touch::isPlayerPressed(0)) {
        if (isBackTouched() == true) {
            goBackFromTarget();
        } else {
            s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
            if (box == 1 || box == 2) {                 // the source is in the first one
                copyTarget = copyTargets[copySource][box - 1];
                chooseCopyTarget();
            }
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        chooseCopyTarget();
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_B) {
        goBackFromTarget();
    } else {
        u16 keys = Input::getPressedKeys(Input::localConsoleID);
        const u8* targets = copyTargets[copySource];
        if (keys & PAD_KEY_DOWN && oldTarget == targets[0])
            copyTarget = targets[1];
        else if (keys & PAD_KEY_UP && oldTarget == targets[1])
            copyTarget = targets[0];
    }
    playSounds(oldState, state, oldTarget, copyTarget, TITLE_BUTTON_FRAMES);
}

void TitleScene::slideCopyTargetIn()
{
    if (slideMessageIn())
        return;
    state = COPY_CHOOSING_TARGET;
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        if (i != copySource) {
            copyTarget = i;
            break;
        }
    }
}

void TitleScene::leaveCopySource()
{
    if (slideMessageOut())
        return;
    state = COPY_TARGET_COMES;
    setMessage(MESSAGE_SELECT_TARGET, messageY);
    slideTimer = TITLE_SLIDE_FRAMES;
}

void TitleScene::goBackFromSource()
{
    state = COPY_BUTTON_DOWN;
    copyButton = COPY_BUTTON_BACK;
    stateAfterButton = COPY_LEAVES;
    buttonTimer = TITLE_BUTTON_FRAMES;
    goingBack = true;
    backHighlighted = true;
}

void TitleScene::chooseCopySource()
{
    state = COPY_BUTTON_DOWN;
    copyButton = copySource;
    buttonTimer = TITLE_BUTTON_FRAMES;
    copySourceChosen = true;
    copyTarget = SAVE_FILE_COUNT;                       // none yet
}

void TitleScene::selectCopySource()
{
    u8 oldState = state;
    u8 oldSource = copySource;
    if (Touch::isPlayerPressed(0)) {
        if (isBackTouched() == true) {
            goBackFromSource();
        } else {
            s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
            if (box >= 0 && box < SAVE_FILE_COUNT && isFileSaved(box)) {
                copySource = box;
                chooseCopySource();
            }
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        chooseCopySource();
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_B) {
        goBackFromSource();
    } else {
        copySource = getOtherSavedFile(oldSource, Input::getPressedKeys(Input::localConsoleID));
    }
    playSounds(oldState, state, oldSource, copySource, TITLE_BUTTON_FRAMES);
}

void TitleScene::slideCopySourceIn()
{
    if (!slideMessageIn())
        state = COPY_CHOOSING_SOURCE;
}

void TitleScene::beginCopy()
{
    messageY = TITLE_MESSAGE_DISTANCE;
    buttonsY = TITLE_MESSAGE_DISTANCE;
    rightButtonDepth = 0;
    leftButtonDepth = 0;
    backHidden = false;
    copySourceChosen = false;
    answersShown = false;
    slideTimer = TITLE_SLIDE_FRAMES;
    arrowShown = false;
    setMessage(MESSAGE_SELECT_SOURCE, messageY);
    copySource = getFirstSavedFile();
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++)
        fileY[i] = 0;
    state = COPY_SOURCE_COMES;
    slideTimer = TITLE_SLIDE_FRAMES;
}

void TitleScene::updateCopyMenu()
{
    static StateFunction functions[COPY_STATE_COUNT] = {
        &TitleScene::beginCopy,
        &TitleScene::slideCopySourceIn,
        &TitleScene::selectCopySource,
        &TitleScene::leaveCopySource,
        &TitleScene::slideCopyTargetIn,
        &TitleScene::selectCopyTarget,
        &TitleScene::slideCopyTargetBackIn,
        &TitleScene::slideCopyQuestionIn,
        &TitleScene::chooseCopyAnswer,
        &TitleScene::slideCopyingIn,
        &TitleScene::copyFile,
        &TitleScene::showCopied,
        &TitleScene::slideCopiedOut,
        &TitleScene::pressCopyButton,
        &TitleScene::releaseCopyButton,
        &TitleScene::finishCopyButton,
        &TitleScene::leaveCopyMenu,
        &TitleScene::leaveCopyTargetToSource,
        &TitleScene::leaveCopyTarget,
        &TitleScene::leaveCopyQuestionToCopy,
        &TitleScene::leaveCopyQuestion
    };
    (this->*functions[state])();
}
