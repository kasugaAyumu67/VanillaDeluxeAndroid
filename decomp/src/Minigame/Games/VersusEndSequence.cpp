// ov129
#include "Minigame/VersusEndSequence.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FADE_FRAMES 30
#define TEXT_DELAY 6
#define TEXT_FRAMES 120
#define ROUND_DELAY 15
#define ALL_READY_MARKER 0

s32 VersusEndSequence::jinglePlaying;
s32 VersusEndSequence::drawX = 128;
s32 VersusEndSequence::drawY = 88;
s32 VersusEndSequence::nextBanner = Banner::NO_KIND;
s32 VersusEndSequence::winY = 96;
s32 VersusEndSequence::side = ON_BOTH;
s32 VersusEndSequence::loseX = 128;
s32 VersusEndSequence::winnersX = 128;
s32 VersusEndSequence::loseY = 96;
s32 VersusEndSequence::winX = 128;
s32 VersusEndSequence::winnersY = 96;

static inline bool isTakingPart(s32 player)
{
    return Net::consoleStates[player] & Net::CONSOLE_PAIRED;
}

static inline void playJingle(s32 musicID)
{
    VersusEndSequence::jinglePlaying = true;
    GameScene::playJingle(musicID);
}

static inline void startNextGame(VersusEndSequence* sequence, VersusGame* game)
{
    removeBanners(Banner::ALL_KINDS);
    game->startOver(sequence->step);
    sequence->timer = 0;
    sequence->step = VersusEndSequence::NONE;
    sequence->stopped = false;
}

// The players in the first place, bits.
static inline u32 findWinners(VersusEndSequence* sequence)
{
    u32 winners = 0;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (isTakingPart(i) && sequence->place.read(i) == VersusEndSequence::FIRST_PLACE)
            winners |= 1 << i;
    }
    return winners;
}

void VersusEndSequence::setSide(s32 side)
{
    VersusEndSequence::side = side;
}

// ---------------------------------------------------------------- the end of a step

void VersusEndSequence::drawTouch()
{
    if (VersusGame::current != NULL && !ready)
        VersusGame::current->drawTouchHint(224, 160);
}

bool VersusEndSequence::isGameDone()
{
    if (!gameDone) {
        if (VersusGame::current == NULL || !VersusGame::current->isEndingDone(step))
            return false;
        gameDone = true;
    }
    return true;
}

void VersusEndSequence::updateRoundEnd()
{
    VersusGame* game = VersusGame::current;
    if (areAllReady() || (timer == 0 && isGameDone() && becomeReady())) {
        startNextGame(this, game);
        clearPlace();
        clearReady();
    }
}

static inline void finish(VersusEndSequence* sequence, VersusGame* game)
{
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (isTakingPart(i))
            Minigame::setPlace(i, sequence->place.read(i) & ~VersusEndSequence::HAS_PLACE);
    }
    game->showResults();
    Sound::stopGameSounds(60);
    sequence->timer = 0;
    sequence->step = VersusEndSequence::NONE;
    sequence->stopped = false;
    sequence->clearPlace();
    sequence->clearReady();
}

void VersusEndSequence::updateTouch()
{
    VersusGame* game = VersusGame::current;
    if (areAllReady()) {
        finish(this, game);
        return;
    }
    if (timer != 0 || game == NULL || !isGameDone())
        return;
    if (!isSet(drawFunction))
        drawFunction = &VersusEndSequence::drawTouch;
    if (Touch::getFirstConsolePressed(NULL) && isGameDone()) {
        if (!ready)
            Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
        if (becomeReady())
            finish(this, game);
    }
}

// ---------------------------------------------------------------- the texts

void VersusEndSequence::updateRoundText()
{
    if (timer == 0) {
        timer = TEXT_FRAMES;
        updateFunction = &VersusEndSequence::updateRoundEnd;
    }
}

void VersusEndSequence::updateRoundWinners()
{
    if (!areAllPlacesKnown())
        return;
    u32 winners = findWinners(this);
    timer = TEXT_DELAY;
    bannerWinners = winners;
    showBanner(Banner::WINNERS, winnersX, winnersY, side, OWN_PRIORITY, Banner::STILL);
    if (place.read(Net::localAid) == FIRST_PLACE)
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_WIN);
    else
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_BAD);
    updateFunction = &VersusEndSequence::updateRoundText;
}

void VersusEndSequence::updateText()
{
    if (timer == 0) {
        timer = TEXT_FRAMES;
        updateFunction = &VersusEndSequence::updateTouch;
    }
}

void VersusEndSequence::updatePlacesAbove()
{
    if (!areAllPlacesKnown())
        return;
    u32 winners = findWinners(this);
    timer = TEXT_DELAY;
    bannerWinners = winners;
    if (place.read(Net::localAid) == FIRST_PLACE)
        playJingle(Sound::BGM_VS_WIN);
    else
        playJingle(Sound::BGM_VS_LOSE);
    showBanner(Banner::WINNERS, winX, winY, ON_UPPER, OWN_PRIORITY, Banner::STILL);
    updateFunction = &VersusEndSequence::updateText;
}

static inline void showPlaces(VersusEndSequence* sequence)
{
    u32 winners = findWinners(sequence);
    sequence->timer = TEXT_DELAY;
    bannerWinners = winners;
    if (sequence->place.read(Net::localAid) == VersusEndSequence::FIRST_PLACE) {
        playJingle(Sound::BGM_VS_WIN);
        showBanner(Banner::YOU_WIN, VersusEndSequence::winX, VersusEndSequence::winY, ON_LOWER, OWN_PRIORITY,
                   Banner::BOUNCE_IN);
    } else {
        playJingle(Sound::BGM_VS_LOSE);
        showBanner(Banner::WINNERS, VersusEndSequence::winnersX, VersusEndSequence::winnersY, ON_UPPER, OWN_PRIORITY,
                   Banner::STILL);
        showBanner(Banner::YOU_LOSE, VersusEndSequence::loseX, VersusEndSequence::loseY, ON_LOWER, OWN_PRIORITY,
                   Banner::BOUNCE_IN);
    }
}

void VersusEndSequence::updatePlaces()
{
    if (areAllPlacesKnown()) {
        showPlaces(this);
        updateFunction = &VersusEndSequence::updateText;
    }
}

void VersusEndSequence::updatePlaces2()
{
    if (areAllPlacesKnown()) {
        showPlaces(this);
        updateFunction = &VersusEndSequence::updateText;
    }
}

// ---------------------------------------------------------------- the steps at the end of the game

void VersusEndSequence::startLose2()
{
    setPlace(LAST_PLACE);
    updateFunction = &VersusEndSequence::updatePlaces2;
}

void VersusEndSequence::startPlaceAbove()
{
    setPlace(step - FIRST_ABOVE + FIRST_PLACE);
    updateFunction = &VersusEndSequence::updatePlacesAbove;
}

void VersusEndSequence::startPlace2()
{
    setPlace(step - FIRST_2 + FIRST_PLACE);
    updateFunction = &VersusEndSequence::updatePlaces2;
}

void VersusEndSequence::startPlace()
{
    setPlace(step - FIRST + FIRST_PLACE);
    updateFunction = &VersusEndSequence::updatePlaces;
}

void VersusEndSequence::startDraw()
{
    timer = TEXT_FRAMES;
    showBanner(Banner::DRAW, drawX, drawY, side, OWN_PRIORITY, Banner::STILL);
    playJingle(Sound::BGM_VS_TIE);
    place.write(LAST_PLACE);
    updateFunction = &VersusEndSequence::updateTouch;
}

void VersusEndSequence::startLose()
{
    setPlace(LAST_PLACE);
    updateFunction = &VersusEndSequence::updatePlaces;
}

void VersusEndSequence::startWin()
{
    setPlace(FIRST_PLACE);
    updateFunction = &VersusEndSequence::updatePlaces;
}

void VersusEndSequence::updateAtOnce()
{
    if (areAllPlacesKnown()) {
        timer = TEXT_DELAY;
        updateFunction = &VersusEndSequence::updateText;
    }
}

void VersusEndSequence::startOtherAtOnce()
{
    setPlace(step - FIRST_AT_ONCE + FIRST_PLACE);
    playJingle(Sound::BGM_VS_LOSE);
    showBanner(Banner::YOU_LOSE, loseX, loseY, side, OWN_PRIORITY, Banner::BOUNCE_IN);
    updateFunction = &VersusEndSequence::updateAtOnce;
}

void VersusEndSequence::startFirstAtOnce()
{
    setPlace(FIRST_PLACE);
    playJingle(Sound::BGM_VS_WIN);
    showBanner(Banner::YOU_WIN, winX, winY, side, OWN_PRIORITY, Banner::BOUNCE_IN);
    updateFunction = &VersusEndSequence::updateAtOnce;
}

// ---------------------------------------------------------------- the steps between two rounds

void VersusEndSequence::updateFadeToNextRound()
{
    VersusGame* game = VersusGame::current;
    if (Scene::currentFader->isFadedOut()) {
        if (isGameDone()) {
            Scene::currentFader->fadeIn(FADE_FRAMES, 0);
            startNextGame(this, game);
            clearReady();
        }
    } else if (areAllReady() || (timer == 0 && isGameDone() && becomeReady())) {
        if (!Scene::currentFader->isFading())
            Scene::currentFader->fadeOut(FADE_FRAMES, 0);
    }
}

void VersusEndSequence::startFadeToNextRound()
{
    timer = ROUND_DELAY;
    updateFunction = &VersusEndSequence::updateFadeToNextRound;
}

void VersusEndSequence::updateRoundDraw()
{
    VersusGame* game = VersusGame::current;
    if (areAllReady() || (timer == 0 && isGameDone() && becomeReady())) {
        startNextGame(this, game);
        clearReady();
    }
}

void VersusEndSequence::startRoundDraw()
{
    timer = TEXT_FRAMES;
    showBanner(Banner::DRAW, drawX, drawY, side, OWN_PRIORITY, Banner::STILL);
    updateFunction = &VersusEndSequence::updateRoundDraw;
}

void VersusEndSequence::startRoundLost()
{
    setPlace(LAST_PLACE);
    updateFunction = &VersusEndSequence::updateRoundWinners;
}

void VersusEndSequence::startRoundWon()
{
    setPlace(FIRST_PLACE);
    updateFunction = &VersusEndSequence::updateRoundWinners;
}

void VersusEndSequence::updateNextRound()
{
    VersusGame* game = VersusGame::current;
    if (areAllReady() || (timer == 0 && isGameDone() && becomeReady())) {
        Scene::currentFader->fadeIn(FADE_FRAMES, 0);
        startNextGame(this, game);
        clearReady();
    }
}

void VersusEndSequence::startNextRound()
{
    timer = ROUND_DELAY;
    updateFunction = &VersusEndSequence::updateNextRound;
}

// ---------------------------------------------------------------- what the consoles tell each other

void VersusEndSequence::clearPlace()
{
    place.write(0);
}

void VersusEndSequence::setPlace(s8 place)
{
    this->place.write(place);
}

bool VersusEndSequence::areAllPlacesKnown()
{
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (isTakingPart(i) && !(place.read(i) & HAS_PLACE))
            return false;
    }
    return true;
}

void VersusEndSequence::clearReady()
{
    ready = false;
    Net::clearMarker(ALL_READY_MARKER);
}

bool VersusEndSequence::becomeReady()
{
    ready = true;
    Net::setMarker(ALL_READY_MARKER);
    return areAllReady();
}

bool VersusEndSequence::areAllReady()
{
    return Net::checkMarker(ALL_READY_MARKER);
}

// ---------------------------------------------------------------- for the game

void VersusEndSequence::draw()
{
    if (step != NONE && isSet(drawFunction))
        (this->*drawFunction)();
}

void VersusEndSequence::update()
{
    if (step == NONE)
        return;
    Math::stepFx<s32>(timer, 0, 1);
    if (isSet(updateFunction))
        (this->*updateFunction)();
}

void VersusEndSequence::start(s32 step)
{
    static const Function startFunctions[STEP_COUNT] = {
        &VersusEndSequence::startNextRound,
        &VersusEndSequence::startRoundWon,
        &VersusEndSequence::startRoundLost,
        &VersusEndSequence::startRoundDraw,
        &VersusEndSequence::startFadeToNextRound,
        &VersusEndSequence::startFirstAtOnce,
        &VersusEndSequence::startOtherAtOnce,
        &VersusEndSequence::startOtherAtOnce,
        &VersusEndSequence::startOtherAtOnce,
        &VersusEndSequence::startWin,
        &VersusEndSequence::startLose,
        &VersusEndSequence::startLose2,
        &VersusEndSequence::startDraw,
        &VersusEndSequence::startPlace,
        &VersusEndSequence::startPlace,
        &VersusEndSequence::startPlace,
        &VersusEndSequence::startPlace,
        &VersusEndSequence::startPlace2,
        &VersusEndSequence::startPlace2,
        &VersusEndSequence::startPlace2,
        &VersusEndSequence::startPlace2,
        &VersusEndSequence::startPlaceAbove,
        &VersusEndSequence::startPlaceAbove,
        &VersusEndSequence::startPlaceAbove,
        &VersusEndSequence::startPlaceAbove
    };
    this->step = step;
    startFunction = startFunctions[this->step];
    ready = false;
    gameDone = false;
    drawFunction = NULL;
    if (isSet(startFunction))
        (this->*startFunction)();
}

VersusEndSequence::VersusEndSequence()
{
    step = NONE;
    timer = 0;
    stopped = false;
    ready = false;
}

void VersusEndSequence::resetPositions()
{
    drawX = 128;
    drawY = 88;
    nextBanner = Banner::NO_KIND;
    winX = 128;
    winY = 96;
    loseX = 128;
    loseY = 96;
    winnersX = 128;
    winnersY = 96;
    side = ON_BOTH;
    buttonsEnabled = true;
}

}
