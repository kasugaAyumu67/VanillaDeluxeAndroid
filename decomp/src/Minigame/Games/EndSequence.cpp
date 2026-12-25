// ov128
#include "Minigame/EndSequence.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/CoinBet.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FADE_FRAMES 30
#define BANNER_FRAMES 180
#define SHORT_BANNER_FRAMES 120         // in the games with coins
#define BANNER_MIN_FRAMES 60            // then a touch ends it

// Where the texts and the buttons are.
s32 pointsX = 128;
s32 highScoreX = 128;
s32 drawY = 88;
s32 timeX = 128;
s32 winY = 96;
s32 EndSequence::recordY = -96;
s32 drawX = 128;
s32 quitX = 128;
s32 timeY = 128;
s32 gameOverAboveY = 40;
s32 loseX = 128;
s32 highScoreY = 96;
s32 EndSequence::clearX = 128;
s32 EndSequence::clearY = 96;
s32 EndSequence::recordX = 128;
s32 winX = 128;
s32 loseY = 96;
s32 gameOverAboveX = 128;
s32 playAgainY = 108;
s32 pointsY = 96;
s32 nextBanner = Banner::NO_KIND;
s32 quitY = 156;
s32 playAgainX = 128;
s32 clearAboveY = 96;                   // the upper screen's
s32 clearAboveX = 128;
s32 EndSequence::gameOverY = 64;
s32 EndSequence::gameOverX = 128;

static inline s32 takeNextBanner(s32 usualKind)
{
    s32 kind = usualKind;
    if (nextBanner != Banner::NO_KIND) {
        kind = nextBanner;
        nextBanner = Banner::NO_KIND;
    }
    return kind;
}

static inline void showText(s32 kind, s32 x, s32 y)
{
    showBanner(kind, x, y, ON_BOTH, OWN_PRIORITY, Banner::USUAL_MOTION);
}

inline bool EndSequence::isGameDone() const
{
    return OnePlayerGame::current != NULL && OnePlayerGame::current->isEndingDone(step);
}

inline void EndSequence::finish()
{
    OnePlayerGame::current->startOver(step);
    timer = 0;
    step = NONE;
    unk20 = 0;
    stopped = false;
}

// The next game, with its music.
inline void EndSequence::finishWithMusic()
{
    GameScene::stopJingle();
    GameScene::startMusicAgain();
    finish();
}

inline void EndSequence::fadeOut()
{
    if (!Scene::currentFader->isFading())
        Scene::currentFader->fadeOut(FADE_FRAMES, 0);
}

static inline void leaveTheGame()
{
    if (Scene::currentFader->isFading())
        return;
    Scene::setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::CIRCLE);
    GameScene::leaveGame();
    Sound::stopGameSounds(60);
}

inline void EndSequence::pollButtons()
{
    if (isButtonPressed(Banner::PLAY_AGAIN_BUTTON)) {
        Scene::currentFader->fadeOut(FADE_FRAMES, 0);
        updateFunction = &EndSequence::updatePlayAgain;
    } else if (isButtonPressed(Banner::QUIT_BUTTON_2) || isButtonPressed(Banner::QUIT_BUTTON)) {
        leaveTheGame();
    }
}

static inline void showButtons(s32 quitKind)
{
    showText(Banner::PLAY_AGAIN_BUTTON, playAgainX, playAgainY);
    showText(quitKind, quitX, quitY);
}

void EndSequence::setNextBanner(s32 kind)
{
    nextBanner = kind;
}

void EndSequence::setPerfect()
{
    setNextBanner(Banner::PERFECT);
}

void EndSequence::moveTextsUp()
{
    winY = -28 - getScreenGap();
    winX = 128;
    loseY = -28 - getScreenGap();
    loseX = 128;
    drawY = -28 - getScreenGap();
    drawX = 128;
    recordX = 128;
    recordY = -28;
    gameOverX = 128;
    gameOverY = 96;
}

// ---------------------------------------------------------------- the list

void EndSequence::drawScores()
{
    OnePlayerGame* game = OnePlayerGame::current;
    if (game == NULL)
        return;
    game->drawResults();
    if (timer <= 0)
        game->drawTouchHint(224, 160);
}

void EndSequence::drawTime()
{
    if (OnePlayerGame::current == NULL)
        return;
    OnePlayerGame::drawNumber(timeX + 4, timeY, OnePlayerGame::getPoints() / 100, ON_BOTH, OWN_PRIORITY,
                              OnePlayerGame::RIGHT_ALIGNED, OnePlayerGame::YELLOW_DIGITS);
    OnePlayerGame::drawNumber(timeX + 28, timeY, OnePlayerGame::getPoints() % 100 / 10, ON_BOTH, OWN_PRIORITY,
                              OnePlayerGame::RIGHT_ALIGNED, OnePlayerGame::YELLOW_DIGITS);
    OnePlayerGame::drawNumber(timeX + 44, timeY, OnePlayerGame::getPoints() % 10, ON_BOTH, OWN_PRIORITY,
                              OnePlayerGame::RIGHT_ALIGNED, OnePlayerGame::YELLOW_DIGITS);
    drawSpriteOnLower(OnePlayerGame::pictures[OnePlayerGame::TIME], timeX - 36, timeY, NULL);
    drawSpriteOnLower(OnePlayerGame::pictures[OnePlayerGame::SECOND], timeX + 16, timeY, NULL);
}

void EndSequence::drawPoints()
{
    if (OnePlayerGame::current == NULL)
        return;
    OnePlayerGame::drawNumber(pointsX, pointsY, OnePlayerGame::getPoints(), ON_BOTH, OWN_PRIORITY,
                              OnePlayerGame::CENTERED, OnePlayerGame::YELLOW_DIGITS);
}

inline void EndSequence::updateBeforeScores()
{
    OnePlayerGame* game = OnePlayerGame::current;
    if (timer >= BANNER_FRAMES - BANNER_MIN_FRAMES)
        return;
    if (timer != 0 && !Touch::getFirstConsolePressed(NULL))
        return;
    if (!game->isEndingDone(step))
        return;
    drawFunction = NULL;
    removeBanners(Banner::ALL_KINDS);
    if (OnePlayerGame::isNewRecord())
        startNewRecord();
    else
        startScores();
}

void EndSequence::updateClearAll()
{
    updateBeforeScores();
}

void EndSequence::startClearAll()
{
    timer = BANNER_FRAMES;
    showText(takeNextBanner(Banner::CLEAR), clearX, clearY);
    GameScene::playJingle(GameScene::CLEAR_JINGLE);
    updateFunction = &EndSequence::updateClearAll;
}

void EndSequence::updateGameOver()
{
    updateBeforeScores();
}

void EndSequence::startGameOver()
{
    timer = BANNER_FRAMES;
    showText(Banner::GAME_OVER, gameOverX, gameOverY);
    GameScene::playJingle(GameScene::GAME_OVER_JINGLE);
    updateFunction = &EndSequence::updateGameOver;
}

void EndSequence::updateNewRecord()
{
    if (timer == 0 && Touch::getFirstConsolePressed(NULL)) {
        removeBanners(Banner::SMALL_HIGH_SCORE);
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
        drawFunction = NULL;
        startButtons();
    }
    if (timer != 180)
        return;
    if (OnePlayerGame::current != NULL)
        OnePlayerGame::current->onHighScore();
    s32 kind = takeNextBanner(Banner::HIGH_SCORE);
    s32 y = recordY;
    if (y < 0)
        y -= getScreenGap();
    showText(kind, recordX, y);
    GameScene::playJingle(GameScene::HIGH_SCORE_JINGLE);
}

void EndSequence::startNewRecord()
{
    showText(Banner::SMALL_HIGH_SCORE, 128, 20);
    timer = 300;
    updateFunction = &EndSequence::updateNewRecord;
    drawFunction = &EndSequence::drawScores;
    OnePlayerGame::saveResult();
}

void EndSequence::updateScores()
{
    if (timer != 0 || !Touch::getFirstConsolePressed(NULL))
        return;
    Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    removeBanners(Banner::SMALL_HIGH_SCORE);
    drawFunction = NULL;
    startButtons();
}

void EndSequence::startScores()
{
    if (OnePlayerGame::isNewRecord()) {
        startNewRecord();
        return;
    }
    showText(Banner::SMALL_HIGH_SCORE, 128, 20);
    timer = 120;
    updateFunction = &EndSequence::updateScores;
    drawFunction = &EndSequence::drawScores;
    OnePlayerGame::saveResult();
}

// ---------------------------------------------------------------- a text, then the screens fade out

void EndSequence::startTimesUp()
{
    timer = 60;
    showText(Banner::TIMES_UP, gameOverX, gameOverY);
    GameScene::playJingle(GameScene::GAME_OVER_JINGLE);
    updateFunction = &EndSequence::updateFadeOut;
}

void EndSequence::updateFadeOut()
{
    if (Scene::currentFader->isFadedOut()) {
        if (!isGameDone())
            return;
        Scene::currentFader->fadeIn(FADE_FRAMES, 0);
        finishWithMusic();
        removeBanners(Banner::ALL_KINDS);
    } else if (timer == 0) {
        fadeOut();
    }
}

void EndSequence::startHighScoreTime()
{
    timer = BANNER_FRAMES;
    showText(Banner::HIGH_SCORE, highScoreX, highScoreY);
    GameScene::playJingle(GameScene::HIGH_SCORE_JINGLE);
    updateFunction = &EndSequence::updateFadeOut;
    drawFunction = &EndSequence::drawTime;
}

void EndSequence::updateButtons()
{
    if (timer == 0) {
        pollButtons();
        return;
    }
    showButtons(Banner::QUIT_BUTTON_2);
    timer = 0;
}

void EndSequence::startButtons2()
{
    timer = 10;
    updateFunction = &EndSequence::updateButtons;
}

void EndSequence::startButtons()
{
    startButtons2();
}

void EndSequence::updateShowPoints()
{
    if (Scene::currentFader->isFadedOut()) {
        if (!isGameDone())
            return;
        Scene::currentFader->fadeIn(FADE_FRAMES, 0);
        removeBanners(Banner::ALL_KINDS);
        finishWithMusic();
    } else if (timer == 0) {
        fadeOut();
    }
}

void EndSequence::startShowPoints()
{
    timer = BANNER_FRAMES;
    GameScene::playJingle(GameScene::HIGH_SCORE_JINGLE);
    updateFunction = &EndSequence::updateShowPoints;
    drawFunction = &EndSequence::drawPoints;
}

// ---------------------------------------------------------------- on the upper screen

void EndSequence::updateGameOverAboveButtons()
{
    pollButtons();
}

void EndSequence::updateGameOverAbove()
{
    if (timer != 0)
        return;
    showButtons(Banner::QUIT_BUTTON);
    updateFunction = &EndSequence::updateGameOverAboveButtons;
}

void EndSequence::startGameOverAbove()
{
    timer = BANNER_FRAMES;
    GameScene::playJingle(GameScene::GAME_OVER_JINGLE);
    showBanner(Banner::GAME_OVER, gameOverAboveX, gameOverAboveY, ON_BOTH, OWN_PRIORITY, Banner::DROP_ROCK);
    updateFunction = &EndSequence::updateGameOverAbove;
}

void EndSequence::updateClearAbove()
{
    if (timer != 0 || !isGameDone())
        return;
    removeBanners(Banner::ALL_KINDS);
    finishWithMusic();
}

void EndSequence::startClearAbove()
{
    timer = BANNER_FRAMES;
    GameScene::playJingle(GameScene::CLEAR_JINGLE);
    showBanner(takeNextBanner(Banner::CLEAR), clearAboveX, clearAboveY - (screenGap + GX_LCD_HEIGHT), ON_BOTH,
               OWN_PRIORITY, Banner::SPREAD_SPARKLE);
    updateFunction = &EndSequence::updateClearAbove;
}

// ---------------------------------------------------------------- the games with coins

void EndSequence::updateNextGame()
{
    if (timer != 0 || !isGameDone())
        return;
    removeBanners(Banner::ALL_KINDS);
    finish();
}

void EndSequence::startNextGame()
{
    timer = 0;
    updateFunction = &EndSequence::updateNextGame;
}

void EndSequence::startDraw()
{
    timer = SHORT_BANNER_FRAMES;
    showText(Banner::DRAW, drawX, drawY);
    updateFunction = &EndSequence::updateNextGame;
}

void EndSequence::updateLost()
{
    if (!OnePlayerGame::getCoins()) {
        if (!isGameDone())
            return;
        GameScene::stopJingle();
        timer = BANNER_FRAMES;
        updateFunction = &EndSequence::updateNoCoins;
    } else if (isGameDone()) {
        finishWithMusic();
    }
}

void EndSequence::updateLoseAndWait()
{
    if (timer > 100 || timer != 0)
        return;
    removeBanners(Banner::ALL_KINDS);
    updateFunction = &EndSequence::updateLost;
    stopped = true;
    CoinBet::showsChange = false;
    CoinBet::changeVisible = false;
}

void EndSequence::startLoseAndWait()
{
    timer = SHORT_BANNER_FRAMES;
    showText(Banner::TOO_BAD, loseX, loseY);
    Sound::playGameSFX(Sound::SFX_MGM_CASINO_BAD);
    updateFunction = &EndSequence::updateLoseAndWait;
}

void EndSequence::updateNoCoins()
{
    if (timer == BANNER_FRAMES - 1) {
        showText(Banner::GAME_OVER, gameOverX, gameOverY);
        GameScene::playJingle(GameScene::GAME_OVER_JINGLE);
    } else if (timer == 0) {
        leaveTheGame();
    }
}

void EndSequence::updateLose()
{
    if (timer > 100)
        return;
    if (!OnePlayerGame::getCoins()) {
        if (timer != 0 || !isGameDone())
            return;
        CoinBet::showsChange = false;
        CoinBet::changeVisible = false;
        GameScene::stopJingle();
        removeBanners(Banner::ALL_KINDS);
        timer = BANNER_FRAMES;
        updateFunction = &EndSequence::updateNoCoins;
    } else if (timer == 0 && isGameDone()) {
        removeBanners(Banner::ALL_KINDS);
        finishWithMusic();
    }
}

void EndSequence::startLose()
{
    timer = SHORT_BANNER_FRAMES;
    showText(Banner::TOO_BAD, loseX, loseY);
    Sound::playGameSFX(Sound::SFX_MGM_CASINO_BAD);
    updateFunction = &EndSequence::updateLose;
}

void EndSequence::updateWin()
{
    if (timer > 100 || timer != 0 || !isGameDone())
        return;
    removeBanners(Banner::ALL_KINDS);
    finishWithMusic();
}

void EndSequence::startWin()
{
    timer = SHORT_BANNER_FRAMES;
    showText(takeNextBanner(Banner::YOU_WIN), winX, winY);
    Sound::playGameSFX(Sound::SFX_MGM_CASINO_WIN);
    updateFunction = &EndSequence::updateWin;
}

// ---------------------------------------------------------------- the others

void EndSequence::updatePlayAgain()
{
    if (!Scene::currentFader->isFadedOut() || OnePlayerGame::current == NULL)
        return;
    Scene::currentFader->fadeIn(FADE_FRAMES, 0);
    removeBanners(Banner::ALL_KINDS);
    finishWithMusic();
}

void EndSequence::updateShortGameOver()
{
    if (timer != 0)
        return;
    showButtons(Banner::QUIT_BUTTON_2);
    updateFunction = &EndSequence::updateShortGameOverButtons;
}

void EndSequence::updateShortGameOverButtons()
{
    pollButtons();
}

void EndSequence::startShortGameOver()
{
    timer = 60;
    showText(takeNextBanner(Banner::GAME_OVER), gameOverX, gameOverY);
    GameScene::playJingle(GameScene::GAME_OVER_JINGLE);
    updateFunction = &EndSequence::updateShortGameOver;
}

void EndSequence::updateHighScore()
{
    if (Scene::currentFader->isFadedOut()) {
        if (!isGameDone())
            return;
        Scene::currentFader->fadeIn(FADE_FRAMES, 0);
        removeBanners(Banner::ALL_KINDS);
        finishWithMusic();
    } else if (timer == 0) {
        fadeOut();
    }
}

void EndSequence::startHighScore()
{
    timer = BANNER_FRAMES;
    showText(Banner::HIGH_SCORE, highScoreX, highScoreY);
    GameScene::playJingle(GameScene::HIGH_SCORE_JINGLE);
    updateFunction = &EndSequence::updateHighScore;
}

void EndSequence::updateNextLevel()
{
    if (Scene::currentFader->isFadedOut()) {
        if (!isGameDone())
            return;
        Scene::currentFader->fadeIn(FADE_FRAMES, 0);
        removeBanners(Banner::ALL_KINDS);
        finish();
    } else if (timer == 0) {
        fadeOut();
    }
}

void EndSequence::startNextLevel()
{
    timer = 15;
    updateFunction = &EndSequence::updateNextLevel;
}

void EndSequence::updateClear()
{
    if (Scene::currentFader->isFadedOut()) {
        Scene::currentFader->fadeIn(FADE_FRAMES, 0);
        removeBanners(Banner::ALL_KINDS);
        finishWithMusic();
    } else if (timer == 0) {
        if (!Scene::currentFader->isFading() && isGameDone())
            Scene::currentFader->fadeOut(FADE_FRAMES, 0);
    }
}

void EndSequence::startClear()
{
    timer = BANNER_FRAMES;
    showText(takeNextBanner(Banner::CLEAR), clearX, clearY);
    GameScene::playJingle(GameScene::CLEAR_JINGLE);
    updateFunction = &EndSequence::updateClear;
}

// ---------------------------------------------------------------- every frame

void EndSequence::draw()
{
    if (step != NONE && isSet(drawFunction))
        (this->*drawFunction)();
}

void EndSequence::update()
{
    if (step == NONE)
        return;
    Math::stepFx<s32>(timer, 0, 1);
    if (isSet(updateFunction))
        (this->*updateFunction)();
}

void EndSequence::start(s32 step)
{
    static const Function startFunctions[STEP_COUNT] = {
        &EndSequence::startClear,
        &EndSequence::startNextLevel,
        &EndSequence::startHighScore,
        &EndSequence::startShortGameOver,
        &EndSequence::startWin,
        &EndSequence::startLose,
        &EndSequence::startLoseAndWait,
        &EndSequence::startDraw,
        &EndSequence::startNextGame,
        &EndSequence::startClearAbove,
        &EndSequence::startGameOverAbove,
        &EndSequence::startShowPoints,
        &EndSequence::startButtons,
        &EndSequence::startButtons2,
        &EndSequence::startHighScoreTime,
        &EndSequence::startTimesUp,
        &EndSequence::startScores,
        &EndSequence::startNewRecord,
        &EndSequence::startGameOver,
        &EndSequence::startClearAll
    };

    this->step = step;
    startFunction = startFunctions[this->step];
    drawFunction = NULL;
    if (isSet(startFunction))
        (this->*startFunction)();
}

EndSequence::EndSequence()
{
    step = NONE;
    timer = 0;
    unk20 = 0;
    stopped = false;
}

void EndSequence::resetPositions()
{
    clearX = 128;
    clearY = 96;
    highScoreX = 128;
    highScoreY = 96;
    recordX = 128;
    recordY = -96;
    gameOverX = 128;
    gameOverY = 64;
    winX = 128;
    winY = 96;
    loseX = 128;
    loseY = 96;
    drawX = 128;
    drawY = 88;
    gameOverAboveX = 128;
    gameOverAboveY = 40;
    clearAboveX = 128;
    clearAboveY = 96;
    playAgainX = 128;
    playAgainY = 108;
    quitX = 128;
    quitY = 156;
    pointsX = 128;
    pointsY = 96;
    timeX = 128;
    timeY = 128;
    nextBanner = Banner::NO_KIND;
    buttonsEnabled = true;
}

}
