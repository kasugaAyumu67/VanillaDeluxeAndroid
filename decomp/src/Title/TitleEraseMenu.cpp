// ov009
#include "Title/TitleScene.hpp"
#include "Graphics/UI.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "Title/TitleAnswers.hpp"
#include "Title/TitleSounds.hpp"

void TitleScene::slideEraseBackIn()
{
    if (!slideMessageIn())
        state = ERASE_CHOOSING;
    backY = messageY;
}

void TitleScene::leaveEraseQuestion()
{
    if (slideMessageOut()) {
        buttonsY = messageY;
        return;
    }
    backHidden = false;
    state = ERASE_COMES_BACK;
    eraseFileChosen = false;
    answersShown = false;
    buttonsY = messageY;
    setMessage(MESSAGE_SELECT_ERASE, messageY);
}

void TitleScene::slideEraseQuestionIn()
{
    if (!slideMessageIn())
        state = ERASE_ASKING;
    buttonsY = messageY;
}

void TitleScene::leaveFileToErase()
{
    if (slideMessageOut()) {
        backY = messageY;
        buttonsY = messageY;
        return;
    }
    backHidden = true;
    state = ERASE_QUESTION_COMES;
    setMessage(MESSAGE_ERASE, messageY);
    slideTimer = TITLE_SLIDE_FRAMES;
    answersShown = true;
}

void TitleScene::leaveEraseMenu()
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

void TitleScene::finishEraseButton()
{
    if (runButtonTimer())
        return;
    switch (eraseButton) {
    case ERASE_BUTTON_BACK:
        goingBack = false;
        backHighlighted = false;
        state = ERASE_LEAVES;
        slideTimer = 0;
        break;
    case 0:
    case 1:
    case 2:
        state = ERASE_FILE_CHOSEN;
        slideTimer = 0;
        break;
    case ERASE_BUTTON_YES:
        state = ERASE_WRITING;
        buttonTimer = TITLE_WRITING_FRAMES;
        break;
    case ERASE_BUTTON_NO:
        state = ERASE_REFUSED;
        slideTimer = 0;
        break;
    }
}

void TitleScene::releaseEraseButton()
{
    if (runButtonTimer()) {
        setEraseButtonDepth(buttonTimer);
        return;
    }
    state = ERASE_CHOSEN;
    buttonTimer = TITLE_WAIT_FRAMES;
    backHighlighted = false;
}

void TitleScene::pressEraseButton()
{
    if (runButtonTimer()) {
        setEraseButtonDepth(TITLE_BUTTON_FRAMES - buttonTimer);
        return;
    }
    state = ERASE_BUTTON_UP;
    buttonTimer = TITLE_BUTTON_FRAMES;
}

void TitleScene::showErased()
{
    if (changeMessage(MESSAGE_ERASED))
        return;
    if (!(Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) && !Touch::isPlayerPressed(0))
        return;
    state = ERASE_LEAVES;
    slideTimer = 0;
    fileSelection = 0;
    SND::playSFX(SFX_ACCEPT, NULL);
}

void TitleScene::eraseFile()
{
    if (buttonTimer != 0) {
        showErasing();
        buttonTimer--;
        return;
    }
    if (!Save::createMainSave(fileToErase, &Save::mainSave))
        stopForError(ERROR_ERASING_FILE);
    if (nextSceneID != SCENE_FILE_CORRUPTED) {
        state = ERASE_DONE;
        readFiles();
        if (nextSceneID == SCENE_FILE_CORRUPTED)
            stopForError(ERROR_ERASING_FILE);
    }
    messageTimer = 2 * TITLE_SLIDE_FRAMES;
    endWriting();
    SND::playSFX(SFX_FILE_DELETE_END, NULL);
}

void TitleScene::showErasing()
{
    if (changeMessage(MESSAGE_ERASING)) {
        if (messageTimer > TITLE_SLIDE_FRAMES)
            buttonsY = messageY;                // Yes and No leave with the question
        else if (messageTimer == TITLE_SLIDE_FRAMES)
            answersShown = false;
    }
    SND::playSFXContinuous(SFX_FILE_DELETING, NULL);
}

void TitleScene::setEraseButtonDepth(s32 depth)
{
    switch (eraseButton) {
    case 0:
    case 1:
    case 2:
        placeFile(eraseButton, depth, depth);
        break;
    case ERASE_BUTTON_BACK:
        backDepth = depth;
        break;
    case ERASE_BUTTON_YES:
        leftButtonDepth = depth;
        break;
    case ERASE_BUTTON_NO:
        rightButtonDepth = depth;
        break;
    }
}

void TitleScene::refuseErase()
{
    answer = ANSWER_NO;
    state = ERASE_BUTTON_DOWN;
    buttonTimer = TITLE_BUTTON_FRAMES;
    eraseButton = ERASE_BUTTON_NO;
    SND::playSFX(SFX_BACK, NULL);
}

void TitleScene::confirmErase()
{
    answer = ANSWER_YES;
    beginWriting();
    state = ERASE_BUTTON_DOWN;
    buttonTimer = TITLE_BUTTON_FRAMES;
    eraseButton = ERASE_BUTTON_YES;
    messageTimer = 2 * TITLE_SLIDE_FRAMES;
    SND::playSFX(SFX_ACCEPT, NULL);
}

void TitleScene::chooseEraseAnswer()
{
    u8 oldState = state;
    u8 oldAnswer = answer;
    if (Touch::isPlayerPressed(0)) {
        switch (getTouchedAnswer()) {
        case ANSWER_YES:
            confirmErase();
            break;
        case ANSWER_NO:
            refuseErase();
            break;
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        if (oldAnswer == ANSWER_YES)
            confirmErase();
        else
            refuseErase();
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_B) {
        answer = ANSWER_NO;
        refuseErase();
        return;
    } else {
        u16 keys = Input::getPressedKeys(Input::localConsoleID);
        if (keys & PAD_KEY_RIGHT && oldAnswer == ANSWER_YES)
            answer++;
        else if (keys & PAD_KEY_LEFT && oldAnswer == ANSWER_NO)
            answer--;
    }
    if (state == oldState)
        playSounds(oldState, oldState, oldAnswer, answer, TITLE_WRITING_FRAMES);
}

void TitleScene::leaveErase()
{
    state = ERASE_BUTTON_DOWN;
    eraseButton = ERASE_BUTTON_BACK;
    buttonTimer = TITLE_BUTTON_FRAMES;
    goingBack = true;
    backHighlighted = true;
}

void TitleScene::chooseFileToErase()
{
    eraseFileChosen = true;
    state = ERASE_BUTTON_DOWN;
    buttonTimer = TITLE_BUTTON_FRAMES;
    eraseButton = fileToErase;
    answer = ANSWER_NO;
}

void TitleScene::selectFileToErase()
{
    u8 oldState = state;
    u8 oldFile = fileToErase;
    if (Touch::isPlayerPressed(0)) {
        if (isBackTouched() == true) {
            leaveErase();
        } else {
            s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
            if (box >= 0 && box < SAVE_FILE_COUNT && isFileSaved(box)) {
                fileToErase = box;
                chooseFileToErase();
            }
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        chooseFileToErase();
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_B) {
        leaveErase();
    } else {
        fileToErase = getOtherSavedFile(oldFile, Input::getPressedKeys(Input::localConsoleID));
    }
    playSounds(oldState, state, oldFile, fileToErase, TITLE_BUTTON_FRAMES);
}

void TitleScene::slideEraseIn()
{
    if (!slideMessageIn())
        state = ERASE_CHOOSING;
}

void TitleScene::beginErase()
{
    messageY = TITLE_MESSAGE_DISTANCE;
    buttonsY = TITLE_MESSAGE_DISTANCE;
    rightButtonDepth = 0;
    leftButtonDepth = 0;
    backHidden = false;
    eraseFileChosen = false;
    answersShown = false;
    setMessage(MESSAGE_SELECT_ERASE, messageY);
    fileToErase = getFirstSavedFile();
    state = ERASE_COMES;
    slideTimer = TITLE_SLIDE_FRAMES;
}

void TitleScene::updateEraseMenu()
{
    static StateFunction functions[ERASE_STATE_COUNT] = {
        &TitleScene::beginErase,
        &TitleScene::slideEraseIn,
        &TitleScene::selectFileToErase,
        &TitleScene::pressEraseButton,
        &TitleScene::releaseEraseButton,
        &TitleScene::finishEraseButton,
        &TitleScene::leaveEraseMenu,
        &TitleScene::leaveFileToErase,
        &TitleScene::slideEraseQuestionIn,
        &TitleScene::leaveEraseQuestion,
        &TitleScene::slideEraseBackIn,
        &TitleScene::chooseEraseAnswer,
        &TitleScene::eraseFile,
        &TitleScene::showErased
    };
    (this->*functions[state])();
}
