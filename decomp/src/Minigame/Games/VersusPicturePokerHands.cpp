// ov129
#include "Minigame/Games/VersusPicturePoker.hpp"
#include "Math/Math.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

typedef VersusPicturePoker::Card Card;
typedef VersusPicturePoker::Hand Hand;
typedef VersusPicturePoker::Purse Purse;

#define SLIDE_X 112                     // pixels, like all that follow: how far the winners' coins move to the right
#define HAND_X 44
#define HAND_Y 128
#define CARD_SPACING 40
#define OTHER_CARD_SPACING 0xCCD        // 0.8 times as much
#define DECK_X 128
#define DECK_Y (-96)
#define CHOSEN_HEIGHT 16
#define CARD_LEFT 8                     // where a card can be touched, from its position
#define CARD_RIGHT 40
#define CARD_HEIGHT 48
#define CARD_MIDDLE 24
#define LEFT_EXIT_X (-80)

#define BUTTON_X 128
#define BUTTON_Y 48
#define BUTTON_WIDTH 72                 // half of it, like the height
#define BUTTON_HEIGHT 20
#define LIST_X 20                       // the pictures in the order of their value, the worst at the bottom
#define LIST_Y 176
#define LIST_SPACING 16

#define FACE_UP FX32(4)                 // Card::turned
#define TURN_STEPS 5
#define BLINK 8                         // of Math::frameCounter
#define NEXT_COIN_DELAY 92

s32 Card::deck[PICTURE_COUNT] = { 5, 5, 5, 5, 5, 5 };

static GXOamAttr** versusPokerIconPictures[VersusPicturePoker::PICTURE_COUNT] = {
    cloudIconPictures, mushroomIconPictures, flowerIconPictures, luigiIconPictures, marioIconPictures, starIconPictures
};

// Of versusPokerCardPictures: from the back to the front, first for a card that isn't known.
static u16 versusPokerTurnPictures[VersusPicturePoker::PICTURE_COUNT + 1][TURN_STEPS] = {
    { 0, 0, 0, 0, 0 },
    { 0, 1, 2, 4, 3 },
    { 0, 1, 2, 6, 5 },
    { 0, 1, 2, 8, 7 },
    { 0, 1, 2, 10, 9 },
    { 0, 1, 2, 12, 11 },
    { 0, 1, 2, 14, 13 }
};

s32 Card::discards[PICTURE_COUNT];

static GXOamAttr* versusPokerCardPictures[3 + 2 * VersusPicturePoker::PICTURE_COUNT] = {
    cardPictures[0], cardPictures[1], cardPictures[2],          // the back
    cardPictures[5], cardPictures[6],                           // the front and turned half
    cardPictures[13], cardPictures[14],
    cardPictures[11], cardPictures[12],
    cardPictures[7], cardPictures[8],
    cardPictures[9], cardPictures[10],
    cardPictures[3], cardPictures[4]
};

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
    Vec2 newOffset = place.sub(*handPosition).sub(namePosition);
    targetOffset.x = newOffset.x;
    targetOffset.y = newOffset.y;
    if (side == ON_UPPER) {
        offset.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
        side = ON_BOTH;
    }
    speed = offset.sub(targetOffset).length();
    speed /= 32;
}

// The winners' coins move to the right, then those of the bets fly to them one by one, and they move back.
bool Purse::payWinners(Purse* purses, s16& coinDelay, s16& slideDelay)
{
    if (!Math::step<s16>(slideDelay, 0, 1))
        return false;

    bool anyWinner = false;
    bool there = true;
    Vec2 place(FX32(SLIDE_X), 0);
    if (pot <= 0 && FlyingCoins::current->areAllThere()) {
        place.x = 0;
        place.y = 0;
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && winners[i]) {
            if (!Math::lerp(purses[i].offset, place, FX32(4)))
                there = false;
            anyWinner = true;
        }
    }
    if (!anyWinner)
        return true;
    if (!there || !Math::step<s16>(coinDelay, 0, 1))
        return false;
    if (pot <= 0 && FlyingCoins::current->areAllThere())
        return true;

    if (Math::frameCounter % 4 == 0) {
        bool paid = false;
        for (s32 winner = 0; winner < Touch::CONSOLE_COUNT; winner++) {
            if (!(Net::consoleStates[winner] & Net::CONSOLE_PAIRED) || !winners[winner])
                continue;
            for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
                if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && purses[i].getBet() != 0 && !winners[i]) {
                    purses[i].takeFromBet(1);
                    purses[i].takeCoins(1);
                    FlyingCoins::flyToPlayer(purses[i].getCoinsPosition(), winner, 1, purses[i].side);
                    paid = true;
                }
            }
        }
        if (paid) {
            Sound::playGameSFX(Sound::SFX_MGM_COIN_GET);
            if (pot == 0)
                slideDelay = NEXT_COIN_DELAY;
        }
    }
    return false;
}

Vec2 Purse::getNamePosition()
{
    return namePosition.add(*handPosition).add(offset);
}

Vec2 Purse::getBetPosition()
{
    return betPosition.add(*handPosition);
}

Vec2 Purse::getRaisePosition()
{
    return Bettor::getRaisePosition();
}

Vec2 Purse::getCoinsPosition()
{
    return coinsPosition.add(*handPosition).add(offset);
}

void Purse::setup(s32 coins, s32 player)
{
    Bettor::setup(coins, player);
    raisePosition.x = FX32(128);
    raisePosition.y = FX32(20);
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

// ---------------------------------------------------------------- a hand

s32 Hand::getWinningPictures()
{
    s32 bits = 0;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (cards[i].blinks)
            bits |= 1 << cards[i].picture;
    }
    return bits;
}

s32 Hand::compare(const Hand& other)
{
    return Card::compare(cards, other.cards);
}

s32 Hand::rate()
{
    rank = Card::rate(cards, pictures);
    return rank;
}

void Hand::show()
{
    if (!shown)
        shown = true;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        cards[i].faceUp = true;
        cards[i].turned = 0;
    }
    Card::show(cards);
}

bool Hand::sort()
{
    return Card::sort(cards);
}

bool Hand::exchange(CasinoLuigi& luigi)
{
    if (decided && areAll(Card::DOWN) && isComplete())
        return true;

    if (luigi.isWaiting()) {
        s32 count = Card::count(cards, Card::GONE);
        if (count != 0) {
            dealtCards = 0;
            luigi.unk2EA = 0;
            luigi.deal(count, &dealtCards);
        }
    } else {
        s32 i = Card::find(cards, Card::GONE);
        if (i > -1 && dealtCards != 0) {
            cards[i].state = Card::REPLACED;
            dealtCards--;
        }
    }
    return false;
}

bool Hand::checkButton()
{
    if (decided || !isComplete())
        return false;
    const Touch::State& touch = Touch::consoles[player];
    if (!Touch::isPressed(touch))
        return false;
    s32 x = touch.x;
    s32 y = touch.y;
    bool holds = areAll(Card::DOWN);
    if (MATH_ABS(x - BUTTON_X) >= BUTTON_WIDTH || MATH_ABS(y - BUTTON_Y) >= BUTTON_HEIGHT)
        return false;

    exchanging = true;
    decided = true;
    Sound::playGameSFX(Sound::SFX_MGM_C_CHANGE);
    if (!holds) {
        s32 count = 0;
        for (s32 i = 0; i < HAND_SIZE; i++) {
            if (cards[i].state == Card::CHOSEN)
                count++;
        }
        if (player == Net::localAid)
            Sound::playGameSFX(count < 2 ? Sound::SFX_MGM_C_TURN_ONLY : Sound::SFX_MGM_C_TURN_ALL1);
    }
    return true;
}

void Hand::deal(s32 count)
{
    if (count == 0)
        return;
    Card& card = cards[count - 1];
    if (card.state == Card::NONE)
        card.state = Card::DEALT;
}

bool Hand::isComplete()
{
    return Card::areAllTurned(cards) && position.x == 0;
}

bool Hand::areAll(s32 state)
{
    return Card::areAll(cards, state);
}

void Hand::leave()
{
    for (s32 i = HAND_SIZE - 1; i >= 0; i--)
        cards[i].leave();
}

void Hand::draw()
{
    for (s32 i = HAND_SIZE - 1; i >= 0; i--)
        cards[i].draw(Vec2(position.x, position.y));
}

void Hand::update()
{
    for (s32 i = 0; i < HAND_SIZE; i++)
        cards[i].update();
    Math::lerp(position, target, FX32(8));
}

void Hand::reset()
{
    exchanging = false;
    decided = false;
    canChoose = false;
    shown = false;
    side = ON_LOWER;
    folded = false;
    for (s32 i = 0; i < HAND_SIZE; i++)
        cards[i].reset();
}

void Hand::setup(Card* cards, u8 player)
{
    this->cards = cards;
    this->player = player;
    for (s32 i = 0; i < HAND_SIZE; i++)
        this->cards[i].setup(Vec2(FX32(HAND_X + i * CARD_SPACING), FX32(HAND_Y)), this);
}

// ---------------------------------------------------------------- a card

void Card::leave()
{
    destination.x = FX32(LEFT_EXIT_X);
    destination.y = position.y;
    delay = (FX32(DECK_X) - position.x) / FX32(16);
    speed.x = FX32(16);
    speed.y = 0;
    state = LEAVING;
}

void Card::sortTo(s32 place)
{
    destination.x = FX32(HAND_X + place * CARD_SPACING);
    destination.y = FX32(HAND_Y);
    state = SORTING;
}

void VersusPicturePoker::drawButton()
{
    drawPictureList();
    if (getTurnPlayer() != Net::localAid)
        return;
    if (!hands[Net::localAid].isComplete() || hands[Net::localAid].decided || !isChoosing())
        return;
    if (!hands[Net::localAid].areAll(Card::DOWN))
        drawPictureOnLower(drawButtonPictures[0], BUTTON_X, BUTTON_Y, OWN_PALETTE, OWN_PRIORITY);
    else
        drawPictureOnLower(drawButtonPictures[1], BUTTON_X, BUTTON_Y, OWN_PALETTE, OWN_PRIORITY);
}

void VersusPicturePoker::drawPictureList()
{
    for (s32 i = 0; i < PICTURE_COUNT; i++) {
        bool lit = winningPictures & 1 << i && Math::frameCounter & BLINK;
        drawPictureOnLower(versusPokerIconPictures[i][lit], LIST_X, LIST_Y - i * LIST_SPACING, OWN_PALETTE, OWN_PRIORITY);
    }
}

fx32 Card::getDeckY()
{
    return FX32(DECK_Y);
}

void Card::draw(Vec2 offset)
{
    if (state == NONE || (blinks && Math::frameCounter & BLINK))
        return;

    Vec2 place;
    if (hand->player == Net::localAid) {
        place = position.add(offset);
    } else {
        place.x = FX_Mul(position.x - FX32(HAND_X), OTHER_CARD_SPACING) + FX32(HAND_X);
        place.y = position.y;
        place.x += offset.x;
        place.y += offset.y;
    }
    s32 x = (place.x >> 12) + CARD_MIDDLE;
    s32 y = (place.y >> 12) + CARD_MIDDLE;
    s32 step = 0;
    if (hand->player == Net::localAid || hand->shown)
        step = turned >> 12;
    const GXOamAttr* image = versusPokerCardPictures[versusPokerTurnPictures[picture + 1][step]];
    if (hand->side == ON_LOWER)
        drawPictureOnLower(image, x, y, OWN_PALETTE, 1);
    else
        drawPictureOnUpper(image, x, y, OWN_PALETTE, 1);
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
            if (hand->player == Net::localAid)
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
        Math::stepFx<fx32>(position.y, home.y - FX32(CHOSEN_HEIGHT), FX32(2));
    } else if (state == REPLACED) {
        if (moveHome()) {
            Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ONLY);
            state = DOWN;
            faceUp = true;
        }
    } else if (state == DOWN) {
        Math::stepFx<fx32>(position.y, home.y, FX32(4));
    } else if (state == THROWN && turned == 0) {
        if (Math::stepFx<fx32>(position.y, getDeckY(), FX32(8))) {
            position.x = FX32(DECK_X);
            state = GONE;
            discards[picture]++;
            picture = drawFromDeck();
        }
    } else if (state == SORTING) {
        if (Math::stepFx<fx32>(position.x, destination.x, FX32(6)))
            state = SORTED;
    } else if (state == SHOWN) {
        Math::stepFx<fx32>(position.y, FX32(HAND_Y), FX32(6));
    } else if (state == LEAVING) {
        if (Math::step<s16>(delay, 0, 1))
            Math::stepFx<fx32>(position.x, destination.x, speed.x);
    }

    if (hand->exchanging) {
        if (state == CHOSEN) {
            state = THROWN;
            faceUp = false;
        }
        return;
    }
    if (hand->decided || !hand->canChoose || !Touch::isPressed(Touch::consoles[hand->player]))
        return;
    if ((state != DOWN && state != CHOSEN) || turned != FACE_UP)
        return;
    s32 x = Touch::consoles[hand->player].x - (position.x >> 12);
    s32 y = Touch::consoles[hand->player].y - (position.y >> 12);
    if (x < CARD_LEFT || x > CARD_RIGHT || y < 0 || y > CARD_HEIGHT)
        return;
    if (state == DOWN) {
        Sound::playSFX(Sound::SFX_MGM_C_UP);
        state = CHOSEN;
    } else {
        Sound::playSFX(Sound::SFX_MGM_C_DOWN);
        state = DOWN;
    }
}

inline void Card::startFromDeck()
{
    position.y = getDeckY();
    position.x = FX32(DECK_X);
    Vec2 step = home.sub(position).mul(FX32(1.0 / 16));
    speed.x = step.x;
    speed.y = step.y;
    if (speed.x < 0)
        speed.x = -speed.x;
}

void Card::reset()
{
    position.x = home.x;
    position.y = home.y;
    startFromDeck();
    state = NONE;
    turned = 0;
    faceUp = false;
    delay = 0;
    matched = false;
    picture = drawFromDeck();
    blinks = false;
}

void Card::setup(const Vec2& home, Hand* hand)
{
    this->hand = hand;
    position.x = home.x;
    position.y = home.y;
    this->home.x = position.x;
    this->home.y = position.y;
    startFromDeck();
    turned = 0;
    faceUp = false;
    picture = drawFromDeck();
}

void Card::show(Card* cards)
{
    for (s32 i = 0; i < HAND_SIZE; i++)
        cards[i].state = SHOWN;
}

// The two pictures that a hand has most often. PICTURE_COUNT: none.
struct PictureGroups {
    s32 first;
    s32 second;
    s32 firstCount;
    s32 secondCount;

    PictureGroups(const Card* cards);
    void putBetterFirst();              // when there are as many of both
    s32 getOrder(s32 picture) const;    // the lower ones come first in the hand
};

inline PictureGroups::PictureGroups(const Card* cards)
{
    s16 counts[VersusPicturePoker::PICTURE_COUNT] = { 0, 0, 0, 0, 0, 0 };
    for (s32 i = 0; i < VersusPicturePoker::HAND_SIZE; i++)
        counts[cards[i].picture]++;

    first = VersusPicturePoker::PICTURE_COUNT;
    second = VersusPicturePoker::PICTURE_COUNT;
    firstCount = 0;
    secondCount = 0;
    for (s32 i = 0; i < VersusPicturePoker::PICTURE_COUNT; i++) {
        if (counts[i] >= firstCount) {
            second = first;
            secondCount = firstCount;
            first = i;
            firstCount = counts[i];
        } else if (counts[i] >= secondCount) {
            second = i;
            secondCount = counts[i];
        }
    }
}

inline void PictureGroups::putBetterFirst()
{
    if (firstCount == secondCount && first < second) {
        s32 better = second;
        second = first;
        first = better;
    }
}

inline s32 PictureGroups::getOrder(s32 picture) const
{
    if (picture == first && firstCount > 1)
        return -2;
    if (picture == second && secondCount > 1)
        return -1;
    return 0;
}

bool Card::sort(Card* cards)
{
    PictureGroups groups(cards);
    if (groups.firstCount == groups.secondCount && groups.firstCount > 1) {
        // Two pairs: the one that already has the first card.
        for (s32 i = 0; i < HAND_SIZE; i++) {
            if (cards[i].picture == groups.first)
                break;
            if (cards[i].picture == groups.second) {
                groups.second = groups.first;
                groups.first = cards[i].picture;
                break;
            }
        }
    }

    s32 order[HAND_SIZE] = { 0, 1, 2, 3, 4 };
    for (s32 last = HAND_SIZE - 1; last > 0; last--) {
        for (s32 i = 0; i < last; i++) {
            if (groups.getOrder(cards[order[i]].picture) > groups.getOrder(cards[order[i + 1]].picture)) {
                s32 card = order[i];
                order[i] = order[i + 1];
                order[i + 1] = card;
            }
        }
    }

    for (s32 i = 0; i < HAND_SIZE; i++)
        cards[i].matched = groups.getOrder(cards[i].picture) != 0;
    for (s32 i = 0; i < HAND_SIZE; i++)
        cards[order[i]].sortTo(i);
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (order[i] != i)
            return true;
    }
    return false;
}

s32 Card::rate(const Card* cards, s16* pictures)
{
    PictureGroups groups(cards);
    groups.putBetterFirst();

    s32 rank = JUNK;
    switch (groups.firstCount) {
    case 2:
        rank = groups.secondCount == 2 ? TWO_PAIRS : ONE_PAIR;
        break;
    case 3:
        rank = groups.secondCount == 2 ? FULL_HOUSE : THREE_OF_A_KIND;
        break;
    case 4:
        rank = FOUR_OF_A_KIND;
        break;
    case 5:
        rank = FIVE_OF_A_KIND;
        break;
    }
    if (pictures != NULL) {
        if (groups.firstCount > 1)
            pictures[0] = groups.first;
        if (groups.secondCount > 1)
            pictures[1] = groups.second;
    }
    return rank;
}

static inline void startBlinking(Card* cards, s32 picture)
{
    for (s32 i = 0; i < VersusPicturePoker::HAND_SIZE; i++) {
        if (cards[i].picture == picture)
            cards[i].blinks = true;
    }
}

static inline void startBlinking(Card* cards, s32 picture, s32 otherPicture)
{
    for (s32 i = 0; i < VersusPicturePoker::HAND_SIZE; i++) {
        if (cards[i].picture == picture || cards[i].picture == otherPicture)
            cards[i].blinks = true;
    }
}

s32 Card::compare(Card* cards, Card* others)
{
    PictureGroups own(cards);
    PictureGroups other(others);
    own.putBetterFirst();
    other.putBetterFirst();

    s32 result;
    if (own.firstCount > other.firstCount) {
        result = 1;
    } else if (own.firstCount < other.firstCount) {
        result = -1;
    } else if (own.secondCount > other.secondCount) {
        result = 1;
    } else if (own.secondCount < other.secondCount) {
        result = -1;
    } else if (own.firstCount == 1 && other.firstCount == 1) {
        result = 0;
    } else if (own.first > other.first) {
        startBlinking(cards, own.first);
        result = 1;
    } else if (own.first < other.first) {
        startBlinking(others, other.first);
        result = -1;
    } else if (own.secondCount == 1 && other.secondCount == 1) {
        startBlinking(cards, own.first);
        startBlinking(others, other.first);
        result = 0;
    } else if (own.second > other.second) {
        startBlinking(cards, own.first, own.second);
        result = 1;
    } else if (own.second < other.second) {
        startBlinking(others, other.first, other.second);
        result = -1;
    } else {
        startBlinking(others, other.first, other.second);
        startBlinking(cards, own.first, own.second);
        result = 0;
    }

    Card* loser = NULL;
    if (result == -1)
        loser = cards;
    else if (result == 1)
        loser = others;
    if (loser != NULL) {
        for (s32 i = 0; i < HAND_SIZE; i++)
            loser[i].blinks = false;
    }
    return result;
}

bool Card::areAllTurned(const Card* cards)
{
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (cards[i].turned < FACE_UP)
            return false;
    }
    return true;
}

bool Card::areAll(const Card* cards, s32 state)
{
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (cards[i].state != state)
            return false;
    }
    return true;
}

s32 Card::count(const Card* cards, s32 state)
{
    s32 count = 0;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (cards[i].state == state)
            count++;
    }
    return count;
}

s32 Card::find(const Card* cards, s32 state)
{
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (cards[i].state == state)
            return i;
    }
    return -1;
}

u8 Card::drawFromDeck()
{
    s32 count = 0;
    for (s32 i = 0; i < PICTURE_COUNT; i++)
        count += deck[i];
    if (count == 0) {
        for (s32 i = 0; i < PICTURE_COUNT; i++) {
            deck[i] = discards[i];
            discards[i] = 0;
            count += deck[i];
        }
    }

    s32 number = count * (s32)(Net::getRandom() >> 19 & 0xFFF) >> 12;
    for (s32 i = 0; i < PICTURE_COUNT; i++) {
        number -= deck[i];
        if (number < 0) {
            deck[i]--;
            return i;
        }
    }
    return 0;
}

void Card::resetDeck(s32 count)
{
    for (s32 i = 0; i < PICTURE_COUNT; i++) {
        deck[i] = count;
        discards[i] = 0;
    }
}

}
