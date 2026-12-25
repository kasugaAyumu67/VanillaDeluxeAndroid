// ov129
#include "Minigame/Games/VersusLuigiJack.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "System/Touch.hpp"

// The course of a game, from the draw of the first player to the end sequence. In the order of the game's code: the last
// state comes first.
namespace Minigame {

#define FLY_FRAMES 64                           // of a coin
#define RESULT_FRAMES 180
#define BLINK_FRAMES 180                        // counted by twos
#define SHOW_FRAMES 76
#define SHOW_TOTALS_AT 60                       // once the cards have turned
#define BANNER_FRAMES 120
#define TURN_FRAMES 60                          // before the next turn
#define SLIDE_FRAMES 32                         // of the names at the end

#define NAME_X 16
#define NAME_Y 16
#define NAME_DISTANCE 64

static inline bool isPaired(s32 player) { return Net::consoleStates[player] & Net::CONSOLE_PAIRED; }

// Frames until a player with 21 or more stands.
static inline s32 getStandTime() { return getSharedRandomBelow(20) + 50; }

// ---------------------------------------------------------------- the end of the game

void VersusLuigiJack::updateNothing()
{
}

void VersusLuigiJack::showWinner()
{
    removeBanners(Banner::ALL_KINDS);
    bool allEqual = true;
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i) && i != Net::localAid && coins[i] != coins[Net::localAid])
            allEqual = false;
    }
    if (allEqual) {
        startEndSequence(VersusEndSequence::DRAW);
    } else {
        s32 place = VersusEndSequence::FIRST;
        for (s32 i = 0; i < 4; i++) {
            if (isPaired(i) && i != Net::localAid && coins[Net::localAid] < coins[i])
                place++;
        }
        startEndSequence(place);
        if (place == VersusEndSequence::FIRST)
            luigi.win();
        else
            luigi.lose();
    }
    updateFunction = &VersusLuigiJack::updateNothing;
}

void VersusLuigiJack::updateLastWait()
{
    gameEndTimer--;
    if (gameEndTimer <= 0)
        updateFunction = &VersusLuigiJack::showWinner;
}

void VersusLuigiJack::startLastWait()
{
    visiblePlanes |= GX_PLANE_BG0;              // luigi is back
    visiblePlanes &= ~GX_PLANE_BG3;
    gameEndTimer = 64;
    updateFunction = &VersusLuigiJack::updateLastWait;
}

// All names go to the lower screen, side by side.
void VersusLuigiJack::updateGameEnd()
{
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i))
            continue;
        playerPositions[i].x += (((NAME_X + i * NAME_DISTANCE) << 12) - FX32(NAME_X)) / SLIDE_FRAMES;
        if (i != Net::localAid)
            playerPositions[i].y += (FX32(NAME_Y) - (getRowY(i) - FX32(16))) / SLIDE_FRAMES;
    }
    gameEndTimer--;
    if (gameEndTimer > 0)
        return;
    updateFunction = &VersusLuigiJack::startLastWait;
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i)) {
            playerPositions[i].x = (NAME_X + i * NAME_DISTANCE) << 12;
            playerPositions[i].y = FX32(NAME_Y);
        }
    }
}

void VersusLuigiJack::startGameEnd()
{
    Sound::lowerMusic();
    for (s32 i = 0; i < 4; i++) {
        showsHand[i] = false;
        showsTotal[i] = false;
    }
    gameEndTimer = SLIDE_FRAMES;
    updateFunction = &VersusLuigiJack::updateGameEnd;
}

// ---------------------------------------------------------------- the end of a round

void VersusLuigiJack::updateRoundEnd()
{
    if (timer > 0) {
        timer--;
        if (timer <= 0)
            unk8344 = 0;
        return;
    }
    if (roundEndTimer > 0) {
        roundEndTimer--;
        return;
    }
    if (isAnotherRound()) {
        if (draw)
            restart(VersusEndSequence::ROUND_DRAW);
        else if (roundsWon[Net::localAid] == 1)
            restart(VersusEndSequence::ROUND_WON);
        else
            restart(VersusEndSequence::ROUND_LOST);
        round++;
    } else {
        updateFunction = &VersusLuigiJack::startGameEnd;
        showsRound = false;
    }
}

void VersusLuigiJack::startRoundEnd()
{
    resultFrames = 0;
    visiblePlanesSub &= ~GX_PLANE_BG2;
    roundEndTimer = 60;
    updateFunction = &VersusLuigiJack::updateRoundEnd;
    timer = 30;
}

void VersusLuigiJack::updateReturning()
{
    if (timer > 0) {
        timer--;
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i) && roundsWon[i] == 1) {
            playerPositions[i].x -= FX32(4);
            if (playerPositions[i].x <= FX32(NAME_X)) {
                playerPositions[i].x = FX32(NAME_X);
                updateFunction = &VersusLuigiJack::startRoundEnd;
            }
        }
    }
}

void VersusLuigiJack::startReturning()
{
    updateFunction = &VersusLuigiJack::updateReturning;
    timer = 60;
}

// One coin after the other flies from the losers to the winners.
void VersusLuigiJack::updatePaying()
{
    if (timer > 0) {
        timer--;
        return;
    }
    if (coin.active)
        return;
    if (payer >= 0) {
        coins[payer]--;
        coins[payee]++;
    }
    for (s32 winner = 0; winner < 4; winner++) {
        for (s32 loser = 0; loser < 4; loser++) {
            if (payments[winner][loser] > 0) {
                coin.start(Vec2(FX32(8), playerPositions[loser].y + FX32(24)),
                           Vec2(FX32(112), playerPositions[winner].y + FX32(24)), FLY_FRAMES);
                payments[winner][loser]--;
                payee = winner;
                payer = loser;
                Sound::playSFX(Sound::SFX_MGM_COIN_GET);
                return;
            }
        }
    }
    updateFunction = &VersusLuigiJack::startReturning;
}

void VersusLuigiJack::startPaying()
{
    updateFunction = &VersusLuigiJack::updatePaying;
    payer = -1;
    payee = -1;
    timer = 30;
}

// The winners' names and coins go to the middle.
void VersusLuigiJack::updateMeeting()
{
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i) && roundsWon[i] == 1) {
            playerPositions[i].x += FX32(4);
            if (playerPositions[i].x >= FX32(128)) {
                playerPositions[i].x = FX32(128);
                updateFunction = &VersusLuigiJack::startPaying;
            }
        }
    }
}

void VersusLuigiJack::startMeeting()
{
    updateFunction = &VersusLuigiJack::updateMeeting;
}

void VersusLuigiJack::updateResults()
{
    resultFrames++;
    if (resultFrames < RESULT_FRAMES)
        return;
    for (s32 i = 0; i < 4; i++) {
        showsHand[i] = false;
        showsTotal[i] = false;
    }
    if (draw)
        updateFunction = &VersusLuigiJack::startRoundEnd;
    else
        updateFunction = &VersusLuigiJack::startMeeting;
}

void VersusLuigiJack::startResults()
{
    resultFrames = 0;
    visiblePlanesSub |= GX_PLANE_BG2;
    updateFunction = &VersusLuigiJack::updateResults;
}

void VersusLuigiJack::updateBlinking()
{
    blinkTimer--;
    if (blinkTimer <= 0) {
        updateFunction = &VersusLuigiJack::startResults;
        for (s32 i = 0; i < 4; i++)
            showsHand[i] = true;
        return;
    }
    blinkTimer--;
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i)) {
            if (roundsWon[i] == 1)
                showsHand[i] = blinkTimer % 60 < 30;
            else
                showsHand[i] = true;
        }
    }
}

void VersusLuigiJack::startBlinking()
{
    blinkTimer = BLINK_FRAMES;
    updateFunction = &VersusLuigiJack::updateBlinking;
}

void VersusLuigiJack::playResult()
{
    updateFunction = &VersusLuigiJack::startBlinking;
    if (roundsWon[Net::localAid] == 1)
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_WIN);
    else
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_BAD);
}

void VersusLuigiJack::findWinners()
{
    roundCount++;
    s32 best = 0;
    s32 bestIsJack = 0;
    draw = true;
    for (s32 i = 0; i < 4; i++) {
        roundsWon[i] = 0;
        if (isPaired(i)) {
            s32 total = getTotal(i);
            if (total <= JACK_LIMIT && total >= best) {
                best = total;
                if (total == JACK_LIMIT && isLuigiJack(i))
                    bestIsJack = 1;
            }
        }
    }
    if (best != 0) {                            // else all are bust
        for (s32 i = 0; i < 4; i++) {
            if (isPaired(i) && (best != getTotal(i) || bestIsJack != isLuigiJack(i))) {
                draw = false;
                break;
            }
        }
    }
    removeBanners(Banner::ALL_KINDS);
    updateFunction = &VersusLuigiJack::playResult;
    for (s32 i = 0; i < 4; i++) {
        for (s32 k = 0; k < 4; k++)
            payments[i][k] = 0;
    }
    if (draw) {
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_DRAW);
        return;
    }

    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i))
            continue;
        if (getTotal(i) == JACK_LIMIT) {
            if (!bestIsJack || isLuigiJack(i))
                roundsWon[i] = 1;
        } else if (getTotal(i) < JACK_LIMIT && getTotal(i) >= best) {
            roundsWon[i] = 1;
        }
    }
    for (s32 winner = 0; winner < 4; winner++) {
        if (!isPaired(winner))
            continue;
        for (s32 loser = 0; loser < 4; loser++) {
            if (!isPaired(loser) || winner == loser || roundsWon[winner] != 1 || roundsWon[loser] != 0)
                continue;
            if (getTotal(loser) > JACK_LIMIT)
                payments[winner][loser] = JACK_BUST_COINS;
            else
                payments[winner][loser] = getTotal(winner) - getTotal(loser);
            if (isLuigiJack(winner))
                payments[winner][loser] *= 3;
            else if (getTotal(winner) == JACK_LIMIT)
                payments[winner][loser] *= 2;
        }
    }

    s32 sum = 0;
    if (roundsWon[Net::localAid] == 1) {
        for (s32 i = 0; i < 4; i++) {
            if (isPaired(i) && i != Net::localAid && roundsWon[i] == 0)
                sum += payments[Net::localAid][i];
        }
        unk8344 = 1;
        earnings = sum;
    } else {
        for (s32 i = 0; i < 4; i++) {
            if (isPaired(i) && i != Net::localAid && roundsWon[i] == 1)
                sum += payments[i][Net::localAid];
        }
        unk8344 = 1;
        earnings = -sum;
    }
}

void VersusLuigiJack::updateShowing()
{
    if (showTimer > 0) {
        showTimer--;
        if (showTimer == SHOW_TOTALS_AT) {
            for (s32 i = 0; i < 4; i++) {
                if (isPaired(i))
                    showsTotal[i] = true;
            }
        }
        return;
    }
    updateFunction = &VersusLuigiJack::findWinners;
}

void VersusLuigiJack::startShowing()
{
    showTimer = SHOW_FRAMES;
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i))
            continue;
        for (s32 k = 0; k < JACK_CARD_COUNT; k++) {
            if (hands[k][i] != NULL)
                hands[k][i]->turnUp();
        }
    }
    updateFunction = &VersusLuigiJack::updateShowing;
}

// ---------------------------------------------------------------- the players' turns

inline bool VersusLuigiJack::isEveryoneDone()
{
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (getTotal(i) < JACK_LIMIT && !stands[i])
            return false;
    }
    return true;
}

inline void VersusLuigiJack::stand()
{
    stands[turn] = true;
    Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
    turnTimer = TURN_FRAMES;
}

void VersusLuigiJack::updatePlaying()
{
    if (turnTimer > 0) {
        turnTimer--;
        if (turnTimer != 0)
            return;
        s32 lastTurn = turn;
        bool done = isEveryoneDone();
        if (!done) {
            do {
                turn++;
                if (turn >= Net::connectedConsoleCount)
                    turn = 0;
            } while (stands[turn] && lastTurn != turn);
        }
        if (done || (lastTurn == turn && stands[turn]))
            updateFunction = &VersusLuigiJack::startShowing;
        else
            showTurn(turn);
        return;
    }
    if (givenCards < dealtCards) {
        giveCard(turn);
        if (getTotal(turn) >= JACK_LIMIT)
            standTimers[turn] = getStandTime();
        turnTimer = TURN_FRAMES;
        return;
    }
    if (!luigi.isWaiting())
        return;
    if (standTimers[turn] > 0) {
        standTimers[turn]--;
        if (standTimers[turn] > 0 && !Touch::isPressed(Touch::consoles[turn]))
            return;
        standTimers[turn] = 0;
        stand();
    } else if (isHitPressed(turn)) {
        luigi.unk2EA = 0;
        luigi.deal(1, &dealtCards);
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    } else if (isStandPressed(turn)) {
        stand();
    }
}

void VersusLuigiJack::startPlaying()
{
    updateFunction = &VersusLuigiJack::updatePlaying;
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i)) {
            if (getTotal(i) >= JACK_LIMIT)
                standTimers[i] = getStandTime();
            else
                standTimers[i] = 0;
            stands[i] = false;
        }
    }
    givenCards = 0;
    dealtCards = 0;
    turnTimer = 0;
    showTurn(turn);
    showsTotal[Net::localAid] = true;
}

// ---------------------------------------------------------------- the beginning of a round

void VersusLuigiJack::updateDealing()
{
    if (dealtCards > 0 && !showsOthers) {       // he has shuffled: the table takes his place
        visiblePlanes &= ~GX_PLANE_BG0;
        visiblePlanes |= GX_PLANE_BG3;
        showsOthers = true;
    }
    if (!Math::stepFx<s32>(bannerTimer, 0, 1)) {
        if (bannerTimer == 1)
            removeBanners(Banner::ALL_KINDS);
        else if (bannerTimer == BANNER_FRAMES - 1)
            showBanner(Banner::ROUND + roundCount, 128, 96, ON_LOWER, -1, Banner::FROM_RIGHT);
    }
    s32 player = givenCards % Net::connectedConsoleCount;
    if (givenCards != dealtCards)
        giveCard(player);
    else if (luigi.isWaiting() && bannerTimer <= 0)
        updateFunction = &VersusLuigiJack::startPlaying;
}

void VersusLuigiJack::startDealing()
{
    luigi.shuffle(4, Net::connectedConsoleCount * 2, &dealtCards);
    luigi.unk2EA = 1;
    luigi.afterDeal = CasinoLuigi::INVITE_2;
    updateFunction = &VersusLuigiJack::updateDealing;
    bannerTimer = BANNER_FRAMES;
    givenCards = 0;
    visiblePlanes |= GX_PLANE_BG0;
    visiblePlanes &= ~GX_PLANE_BG3;
    showsOthers = false;
}

void VersusLuigiJack::updateStarter()
{
    if (starterRoulette.isDone())
        updateFunction = &VersusLuigiJack::startDealing;
}

void VersusLuigiJack::startStarter()
{
    updateFunction = &VersusLuigiJack::updateStarter;
}

}
