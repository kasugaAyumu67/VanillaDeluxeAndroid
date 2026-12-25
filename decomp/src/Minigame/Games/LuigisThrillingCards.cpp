// ov129
#include "Minigame/Games/LuigisThrillingCards.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

typedef LuigisThrillingCards::Card Card;
typedef LuigisThrillingCards::Purse Purse;

#define FILE_BET_TEXT_PALETTE 0xCD05            // "See" in front of the highest bet, on the upper screen
#define FILE_BET_TEXT 0xCD12                    // screen data
#define FILE_BET_TEXT_TILES 0xCD13
#define FILE_PLAYING_CARD_PALETTE 0xE100
#define FILE_PLAYING_CARD_TILES 0xE101

#define SCREEN_GAP 16
#define FIRST_COINS 30

#define HOME_X 128                              // pixels, like all that follow
#define HOME_Y 128
#define DECK_Y (-96)
#define LEFT_EXIT_X (-40)
#define CARD_MIDDLE 24
#define CARD_UP_Y (-112)                        // this console's own card, before it is shown

#define FACE_UP FX32(4)                         // Card::turned
#define BLINK 8                                 // of Math::frameCounter

#define DEAL_TIME 120                           // frames, like all that follow
#define TURN_TIME 20                            // before the buttons come
#define SHOW_TIME 60
#define RATING_TIME 120
#define PAYING_TIME 120
#define END_TIME 60

s32 LuigisThrillingCards::turnCount;
s32 LuigisThrillingCards::turn;
u64 Card::discards;
u64 Card::deck;

static const GXOamAttr* const* thrillingCardPictures = PlayingCard::pictures;
s32 LuigisThrillingCards::turnBanner = Banner::ALL_KINDS;

// ---------------------------------------------------------------- the players' coins

bool Purse::move(Purse* purses)
{
    bool done = true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED) {
            if (!Math::lerp(purses[i].offset, purses[i].targetOffset, purses[i].speed))
                done = false;
        }
    }
    return done;
}

void Purse::moveTo(Vec2 place)
{
    if (side == ON_UPPER) {
        offset.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
        side = ON_BOTH;
    }
    Vec2 newOffset = place.sub(namePosition);
    targetOffset.x = newOffset.x;
    targetOffset.y = newOffset.y;
    speed = offset.sub(targetOffset).length();
    speed /= 32;
}

// The bets fly to the winner one coin at a time.
bool Purse::payWinners(Purse* purses, s16& endDelay)
{
    bool anyWinner = false;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && winners[i])
            anyWinner = true;
    }
    if (!anyWinner)
        return true;

    if (Net::getPacketTick(Net::localAid) % 4 == 0) {
        bool paid = false;
        for (s32 winner = 0; winner < Touch::CONSOLE_COUNT; winner++) {
            Purse* payer = NULL;
            for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
                if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && purses[i].getBet() != 0) {
                    payer = &purses[i];
                    break;
                }
            }
            if (payer == NULL)
                break;
            if (Net::consoleStates[winner] & Net::CONSOLE_PAIRED && winners[winner]) {
                payer->takeFromBet(1);
                FlyingCoins::flyToPlayer(payer->getBetPosition(), winner, 1, payer->side);
                paid = true;
            }
        }
        if (paid)
            Sound::playGameSFX(Sound::SFX_MGM_COIN_GET);
    }
    return pot <= 0 && FlyingCoins::current->areAllThere() && Math::step<s16>(endDelay, 0, 1);
}

void Purse::fold(s32 minimumBet)
{
    Bettor::fold(minimumBet);
}

Vec2 Purse::getNamePosition()
{
    return namePosition.add(offset);
}

Vec2 Purse::getBetPosition()
{
    return betPosition.add(offset);
}

Vec2 Purse::getRaisePosition()
{
    Vec2 position(raisePosition.x, raisePosition.y);
    position.y += slide;
    return position;
}

Vec2 Purse::getCoinsPosition()
{
    return coinsPosition.add(offset);
}

void Purse::setup(s32 coins, s32 player)
{
    Bettor::setup(coins, player);
    raisePosition.x = FX32(128);
    raisePosition.y = FX32(18);
    if (player == Net::localAid) {
        betPosition.x = FX32(208);
        betPosition.y = FX32(16);
        namePosition.x = FX32(16);
        namePosition.y = FX32(16);
        coinsPosition.x = FX32(8);
        coinsPosition.y = FX32(40);
    } else {
        betPosition.x = FX32(208);
        betPosition.y = FX32(128);
        namePosition.x = FX32(16);
        namePosition.y = FX32(136);
        coinsPosition.x = FX32(8);
        coinsPosition.y = FX32(160);
    }
}

// ---------------------------------------------------------------- the cards

void Card::leave()
{
    destination.x = FX32(LEFT_EXIT_X);
    destination.y = position.y;
    delay = (FX32(HOME_X) - position.x) / FX32(16);
    speed.x = FX32(16);
    speed.y = 0;
    state = LEAVING;
}

// "P2 BET!" in another player's turn. It never comes up: this console's player is only active in their own.
void LuigisThrillingCards::drawTurnHint()
{
    if (!purses[Net::localAid].active)
        return;
    u8 player = getTurnPlayer();
    if (player == Net::localAid || !(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
        return;
    drawPlayerName(player, 120, 80, ON_LOWER, OWN_PRIORITY);
    if (Math::frameCounter & 0x10)
        drawPictureOnLower(raiseButtonPictures[0], 156, 80, OWN_PALETTE, OWN_PRIORITY);
    else
        drawPictureOnLower(raiseButtonPictures[1], 156, 80, OWN_PALETTE, OWN_PRIORITY);
}

fx32 Card::getDeckY()
{
    return FX32(DECK_Y);
}

void Card::draw(const Vec2& offset)
{
    if (state == NONE || (blinks && Math::frameCounter & BLINK))
        return;

    Vec2 place = position.add(offset);
    s32 x = place.x >> 12;
    s32 y = (place.y >> 12) + CARD_MIDDLE;
    s32 picture = 0;                            // see PlayingCard::pictures
    if (player != Net::localAid || shown)
        picture = turned >> 12;
    if (picture > 2)
        picture = (picture == 3 ? 4 : 3) + card * 2;
    if (player == Net::localAid)
        drawPictureOnLower(thrillingCardPictures[picture], x, y, OWN_PALETTE, OWN_PRIORITY);
    else
        drawPictureOnUpper(thrillingCardPictures[picture], x, y, OWN_PALETTE, OWN_PRIORITY);
}

inline bool Card::moveHome()
{
    bool there = Math::stepFx<fx32>(position.y, home.y, speed.y);
    return Math::stepFx<fx32>(position.x, home.x, speed.x) && there;
}

void Card::update()
{
    if (state == NONE)
        return;
    if (state == DEALT) {
        if (delay != 0) {
            Math::step<s16>(delay, 0, 1);
            return;
        }
        if (moveHome()) {
            if (player != Net::localAid)
                Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ONLY);
            state = DOWN;
            faceUp = true;
        }
    }
    if (faceUp)
        Math::stepFx<fx32>(turned, FACE_UP, FX32(0.125));
    else
        Math::stepFx<fx32>(turned, 0, FX32(0.125));

    if (state == CHOSEN) {
        Math::stepFx<fx32>(position.y, home.y - FX32(16), FX32(2));
    } else if (state == REPLACED) {
        if (moveHome()) {
            Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ONLY);
            state = DOWN;
            faceUp = true;
        }
    } else if (state == DOWN) {
        Math::stepFx<fx32>(position.y, home.y, FX32(4));
    } else if (state == SHOWN) {
        Math::stepFx<fx32>(position.y, FX32(HOME_Y), FX32(6));
    } else if (state == LEAVING) {
        if (Math::step<s16>(delay, 0, 1))
            Math::stepFx<fx32>(position.x, destination.x, speed.x);
    }
}

inline void Card::startFromDeck()
{
    position.y = getDeckY();
    position.x = FX32(HOME_X);
    Vec2 step = home.sub(position).mul(FX32(1.0 / 16));
    speed.x = step.x;
    speed.y = step.y;
    if (speed.x < 0)
        speed.x = -speed.x;
}

inline void Card::pick()
{
    static const u8 suitValues[CARD_SUIT_COUNT] = { 0, 3, 2, 1 };

    card = drawFromDeck();
    number = card % CARD_NUMBER_COUNT;
    suitValue = suitValues[card / CARD_NUMBER_COUNT];
}

void Card::reset()
{
    position.x = home.x;
    position.y = home.y;
    startFromDeck();
    blinks = false;
    state = NONE;
    turned = 0;
    faceUp = false;
    shown = false;
    delay = 0;
    unk51 = 0;
    pick();
}

void Card::setup(const Vec2& home, s32 player)
{
    position.x = home.x;
    position.y = home.y;
    this->home.x = position.x;
    this->home.y = position.y;
    this->player = player;
    startFromDeck();
    turned = 0;
    faceUp = false;
    pick();
}

u8 Card::drawFromDeck()
{
    s32 count = 0;
    for (s32 i = 0; i < LuigisThrillingCards::CARD_COUNT; i++) {
        if (deck & 1ULL << i)
            count++;
    }
    if (count == 0) {
        deck = discards;
        discards = 0;
        for (s32 i = 0; i < LuigisThrillingCards::CARD_COUNT; i++) {
            if (deck & 1ULL << i)
                count++;
        }
    }

    s32 left = count * (s32)(Net::getRandom() >> 19 & 0xFFF) >> 12;
    for (s32 i = 0; i < LuigisThrillingCards::CARD_COUNT; i++) {
        if (deck & 1ULL << i)
            left--;
        if (left < 0) {
            deck &= ~(1ULL << i);
            return i;
        }
    }
    return 0;
}

void Card::resetDeck(s32 unused)
{
    for (s32 i = 0; i < LuigisThrillingCards::CARD_COUNT; i++) {
        deck |= 1ULL << i;
        discards &= ~(1ULL << i);
    }
}

// ---------------------------------------------------------------- drawing

s32 LuigisThrillingCards::onDestroy()
{
    return 1;
}

s32 LuigisThrillingCards::onRender()
{
    roulette.draw();
    if (roundVisible)
        drawRound(round, 237, 39, ON_BOTH, OWN_PRIORITY);
    CasinoLuigi::setupCamera(&camera);
    if (visiblePlanes & GX_PLANE_BG2) {
        drawNumber(192, 184, Bettor::highestBet, ON_UPPER, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_DIGITS);
        drawCoin(176, 184, ON_UPPER, OWN_PRIORITY);
    }
    if (gainVisible) {
        s32 count = gain;
        const GXOamAttr* sign = pictures[YELLOW_PLUS];
        if (count < 0) {
            count = -count;
            sign = pictures[YELLOW_MINUS];
        }
        drawNumber(144, 96, count, ON_LOWER, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_DIGITS);
        drawSpriteOnLower(sign, 128, 96, NULL);
        drawCoin(112, 96, ON_LOWER, OWN_PRIORITY);
    }
    drawTurnHint();
    flyingCoins.draw();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && (visiblePlanes & GX_PLANE_BG3 || purses[i].side != ON_UPPER))
            purses[i].draw();
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (i == Net::localAid)
            cards[i].draw(ownOffset);
        else
            cards[i].draw(cards[i].offset);
    }
    luigi.draw();
    return 1;
}

// The first bet of everybody, then until all have paid as much as the highest one, have dropped out or have no coins left.
bool LuigisThrillingCards::isBettingOpen()
{
    if (turnCount < Net::connectedConsoleCount)
        return true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && !purses[i].folded) {
            if (purses[i].getBet() != Bettor::highestBet && purses[i].getCoins() != 0)
                return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- the end of the game

inline bool LuigisThrillingCards::hasMostCoins(s32 player)
{
    bool most = true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && i != player) {
            s32 count = purses[player].getCoins();
            if (count < purses[i].getCoins())
                most = false;
        }
    }
    return most;
}

inline void LuigisThrillingCards::showLuigi()
{
    if (visiblePlanes & GX_PLANE_BG3) {
        visiblePlanes &= ~(GX_PLANE_BG2 | GX_PLANE_BG3);
        visiblePlanes |= GX_PLANE_BG0;
    }
}

inline void LuigisThrillingCards::showTable()
{
    if (!(visiblePlanes & GX_PLANE_BG3)) {
        visiblePlanes |= GX_PLANE_BG2 | GX_PLANE_BG3;
        visiblePlanes &= ~GX_PLANE_BG0;
    }
}

void LuigisThrillingCards::updateEnd()
{
    if (!Math::step<s16>(timer, 0, 1))
        return;

    bool richest[Touch::CONSOLE_COUNT] = { true, true, true, true };
    bool allEqual = true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (i != Net::localAid) {
            s32 count = purses[Net::localAid].getCoins();
            if (count != purses[i].getCoins())
                allEqual = false;
        }
        richest[i] = hasMostCoins(i);
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && richest[i])
            purses[i].coinsBlink = true;
    }

    if (allEqual) {
        startEndSequence(VersusEndSequence::DRAW);
    } else {
        s32 place = VersusEndSequence::FIRST;
        for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
            if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && i != Net::localAid) {
                s32 count = purses[Net::localAid].getCoins();
                if (count < purses[i].getCoins())
                    place++;
            }
        }
        if (place == VersusEndSequence::FIRST)
            luigi.win();
        else
            luigi.lose();
        startEndSequence(place);
    }
    endRound();
}

void LuigisThrillingCards::startEnd()
{
    removeBanners(Banner::ALL_KINDS);
    showLuigi();

    bool richest[Touch::CONSOLE_COUNT] = { true, true, true, true };
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (i != Net::localAid) {
            purses[i].getCoins();               // not used, updateEnd() compares them
            purses[Net::localAid].getCoins();
        }
        richest[i] = hasMostCoins(i);
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && richest[i])
            purses[i].coinsBlink = true;
    }

    timer = END_TIME;
    gainVisible = false;
    updateFunction = &LuigisThrillingCards::updateEnd;
}

void LuigisThrillingCards::updatePursesUp()
{
    if (Purse::move(purses))
        startEnd();
}

void LuigisThrillingCards::startPursesUp()
{
    static fx32 thrillingCardsEndX[] = { FX32(24), FX32(88), FX32(152), FX32(216) };

    roundVisible = false;
    removeBanners(Banner::ALL_KINDS);
    gainVisible = false;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED) {
            purses[i].moveTo(Vec2(thrillingCardsEndX[i], FX32(8)));
            purses[i].showsBet = false;
            cards[i].leave();
        }
    }
    Sound::lowerMusic();
    updateFunction = &LuigisThrillingCards::updatePursesUp;
}

// ---------------------------------------------------------------- the end of a round

void LuigisThrillingCards::updateNothing()
{
}

void LuigisThrillingCards::endRound()
{
    updateFunction = &LuigisThrillingCards::updateNothing;
}

void LuigisThrillingCards::updatePaying()
{
    if (!Math::step<s16>(timer, 0, 1))
        return;
    if (Purse::payWinners(purses, endDelay))
        endRound();
}

void LuigisThrillingCards::startPaying()
{
    timer = PAYING_TIME;
    endDelay = 60;
    unk1A1E = 0;
    updateFunction = &LuigisThrillingCards::updatePaying;
}

void LuigisThrillingCards::updateRating()
{
    if (!Math::step<s16>(timer, 0, 1))
        return;

    s32 won[Touch::CONSOLE_COUNT] = { true, true, true, true };
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (purses[i].folded) {
            won[i] = false;
            continue;
        }
        for (s32 j = 0; j < Touch::CONSOLE_COUNT; j++) {
            if (!(Net::consoleStates[j] & Net::CONSOLE_PAIRED) || i == j || purses[j].folded)
                continue;
            if (cards[i].getValue() < cards[j].getValue()) {
                won[i] = false;
                break;
            }
            if (cards[i].getValue() == cards[j].getValue() && cards[i].suitValue < cards[j].suitValue) {
                won[i] = false;
                break;
            }
        }
    }

    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && won[i])
            cards[i].blinks = true;
    }
    s32 count;
    if (won[Net::localAid]) {
        s32 pot = Bettor::pot;
        count = pot - purses[Net::localAid].getBet();
        luigi.win();
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_WIN);
    } else {
        count = -purses[Net::localAid].getBet();
        luigi.lose();
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_BAD);
    }
    gainVisible = true;
    gain = count;
    startEndSequence(VersusEndSequence::NEXT_ROUND);
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
        Bettor::winners[i] = won[i];
    startPaying();
}

void LuigisThrillingCards::startRating()
{
    timer = RATING_TIME;
    updateFunction = &LuigisThrillingCards::updateRating;
}

void LuigisThrillingCards::updateShowing()
{
    if (Math::step<s16>(timer, 0, 1))
        startRating();
}

void LuigisThrillingCards::startShowing()
{
    timer = SHOW_TIME;
    cards[Net::localAid].faceUp = true;
    cards[Net::localAid].turned = 0;
    cards[Net::localAid].shown = true;
    Sound::playGameSFX(Sound::SFX_MGM_C_TURN_POKER);
    cards[Net::localAid].state = Card::SHOWN;
    updateFunction = &LuigisThrillingCards::updateShowing;
}

void LuigisThrillingCards::updateShowdown()
{
    startShowing();
}

void LuigisThrillingCards::startShowdown()
{
    playedRounds++;
    updateFunction = &LuigisThrillingCards::updateShowdown;
}

void LuigisThrillingCards::updateCardUp()
{
    if (Math::stepFx<fx32>(ownOffset.y, FX32(CARD_UP_Y), FX32(6)))
        startShowdown();
}

void LuigisThrillingCards::startCardUp()
{
    updateFunction = &LuigisThrillingCards::updateCardUp;
}

// ---------------------------------------------------------------- the bets

void LuigisThrillingCards::updateTurn()
{
    if (!Math::step<s16>(timer, 0, 1))
        return;
    while (turn < Touch::CONSOLE_COUNT) {
        u8 player = getTurnPlayer();
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED)) {
            startNextTurn();
            continue;
        }

        Purse& purse = purses[player];
        if (!purse.active) {
            if (purse.getCoins() == 0 && FlyingCoins::current->areAllThere()) {
                purse.done = false;
                purse.nameBlinks = false;
                startNextTurn();
                return;
            }
            purse.nameBlinks = true;
            purse.active = true;
            purse.raises = 0;
            purse.foldTimer = 0;
            purse.slide = -FX32(GX_LCD_HEIGHT);
            s32 highestBet = Bettor::highestBet;
            purse.canFold = purse.getBet() < highestBet;
        }
        if (!purse.done)
            return;
        purse.active = false;
        if (!FlyingCoins::current->areAllThere())
            return;
        purse.done = false;
        purse.nameBlinks = false;
        if (startNextTurn() && !purse.folded)
            Sound::playGameSFX(Sound::SFX_MGM_C_CHANGE);
        return;
    }

    if (isBettingOpen()) {
        turn = -1;
        startNextTurn();
    } else {
        turn = 0;
        startCardUp();
    }
}

bool LuigisThrillingCards::startNextTurn()
{
    if (isBettingOpen()) {
        turn++;
        u8 player = getTurnPlayer();
        if (turn < Touch::CONSOLE_COUNT && Net::consoleStates[player] & Net::CONSOLE_PAIRED) {
            removeBanners(turnBanner);
            turnCount++;
            showBanner(Banner::TURN + player, 128, 119, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
            turnBanner = Banner::TURN + player;
            timer = TURN_TIME;
            // Everybody has already paid a coin when the first one begins.
            if (isInState(&LuigisThrillingCards::updateDealing))
                purses[player].maxRaises = MAX_RAISES - 1;
            else
                purses[player].maxRaises = MAX_RAISES;
        }
        updateFunction = &LuigisThrillingCards::updateTurn;
        return false;
    }

    turn = 0;
    removeBanners(turnBanner);
    startCardUp();
    return true;
}

// ---------------------------------------------------------------- the beginning of a round

void LuigisThrillingCards::updateDealing()
{
    if (!Math::step<s16>(timer, 0, 1)) {
        if (timer == 1)
            removeBanners(Banner::ALL_KINDS);
        else if (timer == DEAL_TIME - 1)
            showBanner(Banner::ROUND + playedRounds, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
    }
    if (luigi.isWaiting()) {
        for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
            if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
                purses[i].pay(1);
        }
        turn = -1;
        turnBanner = Banner::ALL_KINDS;
        startNextTurn();
        return;
    }
    if (dealtCards > 0) {
        showTable();
        for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
            if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
                cards[i].state = Card::DEALT;
        }
        dealtCards--;
    }
}

void LuigisThrillingCards::startDealing()
{
    dealtCards = 0;
    luigi.shuffle(4, 1, &dealtCards);
    luigi.unk2EA = 1;
    luigi.afterDeal = CasinoLuigi::INVITE_2;
    timer = DEAL_TIME;
    showLuigi();
    updateFunction = &LuigisThrillingCards::updateDealing;
}

void LuigisThrillingCards::updateRoulette()
{
    if (timer == 1) {
        roulette.start(firstPlayer);
        timer = 0;
        return;
    }
    if (roulette.isDone())
        startDealing();
}

void LuigisThrillingCards::startRoulette()
{
    visiblePlanes &= ~GX_PLANE_BG2;
    if (visiblePlanes & GX_PLANE_BG3) {
        visiblePlanes &= ~GX_PLANE_BG3;
        visiblePlanes |= GX_PLANE_BG0;
    }
    timer = 1;
    updateFunction = &LuigisThrillingCards::updateRoulette;
}

// ---------------------------------------------------------------- the game

s32 LuigisThrillingCards::onUpdate()
{
    roulette.update();
    frames++;
    luigi.update();
    flyingCoins.update();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            cards[i].update();
    }
    (this->*updateFunction)();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
        purses[i].update();
    return 1;
}

void LuigisThrillingCards::onShuffle()
{
}

bool LuigisThrillingCards::isEndingDone(s32 step)
{
    if (Math::inRange(step, VersusEndSequence::FIRST, VersusEndSequence::LAST) || step == VersusEndSequence::DRAW)
        return true;
    if (isInState(&LuigisThrillingCards::updateNothing)) {
        if (hasNextRound())
            return true;
        startPursesUp();
    }
    return false;
}

bool LuigisThrillingCards::hasNextRound()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && purses[i].getCoins() == 0)
            return false;
    }
    return playedRounds < roundCount;
}

void LuigisThrillingCards::restart(s32 step)
{
    static const fx32 firstY[] = { FX32(-1), FX32(-72), FX32(-112) };           // for two to four players
    static const fx32 heights[] = { 0, FX32(56), FX32(56) };

    if (step == VersusEndSequence::NEXT_ROUND)
        round++;
    Card::resetDeck(5);
    Bettor::pot = 0;
    Bettor::highestBet = 0;
    Bettor::doneCount = 0;
    flyingCoins.clear();

    Vec2 otherOffset(0, firstY[Net::connectedConsoleCount - 2]);
    fx32 height = heights[Net::connectedConsoleCount - 2];
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        purses[i].reset();
        if (i == Net::localAid) {
            purses[i].side = ON_LOWER;
            purses[i].offset.x = 0;
            purses[i].offset.y = 0;
            cards[i].offset.x = 0;
            cards[i].offset.y = FX32(8);
        } else {
            purses[i].side = ON_UPPER;
            purses[i].offset.x = otherOffset.x;
            purses[i].offset.y = otherOffset.y;
            cards[i].offset.x = otherOffset.x;
            cards[i].offset.y = otherOffset.y;
            otherOffset.y += height;
        }

        Vec2 betPosition = purses[i].getBetPosition();          // these two aren't used
        Vec2 coinsPosition = purses[i].getCoinsPosition();
        if (i != Net::localAid) {
            betPosition.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
            coinsPosition.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
        }
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            cards[i].reset();
    }
    ownOffset.x = 0;
    ownOffset.y = 0;
    turnCount = 0;
    turn = 0;
    gainVisible = false;
    if (step == VersusEndSequence::NEXT_ROUND)
        startDealing();
    else
        startRoulette();
}

s32 LuigisThrillingCards::onCreate()
{
    setScreenGap(SCREEN_GAP);
    loadCasinoBackgroundAbove();
    void* textTiles = FS::loadExtFile(FILE_BET_TEXT_TILES);
    void* textPalette = FS::loadExtFile(FILE_BET_TEXT_PALETTE);
    void* text = FS::loadExtFile(FILE_BET_TEXT);
    G2_SetBG2Control(GX_BGCNT(0, 0, 4, 4, 0));
    MI_UncompressLZ16(textTiles, G2_GetBG2CharPtr());
    GX_LoadBGPltt(textPalette, 0x1C0, 0x40);
    GX_LoadBG2Scr(text, 0, 0x800);
    FS::unloadFile(textTiles);
    FS::unloadFile(textPalette);
    FS::unloadFile(text);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(0);
    G2_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG3 | GX_PLANE_OBJ, 14, 7);

    loadCasinoBackground();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    void* tiles = FS::loadExtFile(FILE_PLAYING_CARD_TILES);
    void* palette = FS::loadExtFile(FILE_PLAYING_CARD_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    G2_SetBG0Priority(1);
    CasinoLuigi::setupCamera(&camera);
    if (!luigi.create())
        return 0;
    flyingCoins.setup(coins, sizeof(FlyingCoin), MAX_FLYING_COINS);
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
        purses[i].setup(FIRST_COINS, i);
    timer = 0;
    unk1A2E = 0;
    bannerSpeed = 8;
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
    VersusEndSequence::setSide(ON_LOWER);
    playedRounds = 0;
    round = 0;
    roundVisible = true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            cards[i].setup(Vec2(FX32(HOME_X), FX32(HOME_Y)), i);
    }
    roundCount = gameLevel == 1 ? 5 : gameLevel == 2 ? 7 : 3;
    restart(VersusEndSequence::NONE);
    return 1;
}

Object* LuigisThrillingCards::create()
{
    return new LuigisThrillingCards;
}

static const u32 thrillingCardsArchives[] = {
    FS::Archive::ARCHIVE_MG_LUIGI_MODEL, FS::Archive::ARCHIVE_CASINO, FS::Archive::ARCHIVE_CARD, FS::Archive::ARCHIVE_TRANPU,
    FS::Archive::ARCHIVE_END
};
GameProfile luigisThrillingCardsProfile = {
    LuigisThrillingCards::create, SCENE_VS_LUIGIS_THRILLING_CARDS, SCENE_VS_LUIGIS_THRILLING_CARDS, GameScene::MUSIC_GOES_ON,
    Sound::BGM_CASINO, thrillingCardsArchives
};

}
