// ov128
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Games/PicturePoker.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

typedef PicturePoker::Card Card;
typedef PicturePoker::LuigiCard LuigiCard;

#define HAND_X 44                       // pixels, like all that follow
#define HAND_Y 128
#define LUIGI_HAND_Y 16
#define CARD_SPACING 40
#define DECK_X 128
#define DECK_Y (-96)
#define CHOSEN_HEIGHT 16
#define CARD_LEFT 8                     // where a card can be touched, from its position
#define CARD_RIGHT 40
#define CARD_HEIGHT 48
#define CARD_MIDDLE 24
#define LEFT_EXIT_X (-40)

#define FACE_UP FX32(4)                 // Card::turned
#define TURN_STEPS 5

s32 Card::deck[PICTURE_COUNT] = { 5, 5, 5, 5, 5, 5 };

// Of pokerCardPictures: from the back to the front, first for a card that isn't known.
static const u16 pokerTurnPictures[PicturePoker::PICTURE_COUNT + 1][TURN_STEPS] = {
    { 0, 0, 0, 0, 0 },
    { 0, 1, 2, 4, 3 },
    { 0, 1, 2, 6, 5 },
    { 0, 1, 2, 8, 7 },
    { 0, 1, 2, 10, 9 },
    { 0, 1, 2, 12, 11 },
    { 0, 1, 2, 14, 13 }
};

static GXOamAttr* pokerCardPictures[3 + 2 * PicturePoker::PICTURE_COUNT] = {
    cardPictures[0], cardPictures[1], cardPictures[2],          // the back
    cardPictures[5], cardPictures[6],                           // the front and turned half
    cardPictures[13], cardPictures[14],
    cardPictures[11], cardPictures[12],
    cardPictures[7], cardPictures[8],
    cardPictures[9], cardPictures[10],
    cardPictures[3], cardPictures[4]
};

// ---------------------------------------------------------------- a card of Luigi's

void LuigiCard::draw()
{
    if (state == NONE)
        return;
    s32 x = (position.x >> 12) + CARD_MIDDLE;
    s32 y = (position.y >> 12) + CARD_MIDDLE;
    drawPictureOnLower(pokerCardPictures[pokerTurnPictures[picture + 1][turned >> 12]], x, y, OWN_PALETTE, OWN_PRIORITY);
}

inline bool Card::moveHome()
{
    bool there = Math::stepFx<fx32>(position.y, home.y, speed.y);
    return Math::stepFx<fx32>(position.x, home.x, speed.x) && there;
}

void LuigiCard::update()
{
    if (state == NONE)
        return;
    if (faceUp)
        Math::stepFx<fx32>(turned, FACE_UP, FX32(0.125));
    else
        Math::stepFx<fx32>(turned, 0, FX32(0.125));

    if (state == REPLACED) {
        if (moveHome())
            state = DEALT;
    } else if (state == THROWN && turned == 0) {
        if (Math::stepFx<fx32>(position.y, getDeckY(), FX32(8))) {
            position.x = FX32(DECK_X);
            state = GONE;
            picture = drawFromDeck();
        }
    } else if (state == SORTING) {
        if (Math::stepFx<fx32>(position.x, destination.x, FX32(6)))
            state = SORTED;
    } else if (state == SHOWN) {
        Math::stepFx<fx32>(position.y, FX32(LUIGI_HAND_Y), FX32(6));
    } else if (state == DEALT) {
        if (delay != 0) {
            Math::step<s16>(delay, 0, 1);
            return;
        }
        moveHome();
    } else if (state == LEAVING) {
        if (Math::step<s16>(delay, 0, 1))
            Math::stepFx<fx32>(position.x, destination.x, speed.x);
    }
}

fx32 LuigiCard::getDeckY()
{
    return FX32(DECK_Y);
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

void PicturePoker::drawPictureList()
{
    static GXOamAttr** const iconPictures[PICTURE_COUNT] = {
        cloudIconPictures, mushroomIconPictures, flowerIconPictures, luigiIconPictures, marioIconPictures,
        starIconPictures
    };

    if (step > WAIT_FOR_CARDS && step < LEAVE) {
        for (s32 i = 0; i < PICTURE_COUNT; i++) {
            // Those that decide the game blink: red for the player's, green for Luigi's.
            s32 color = 0;
            if ((i == luigiPictures[0] && i == pictures[0]) || (i == luigiPictures[1] && i == pictures[1]))
                color = frames & 16 ? 1 : 2;
            else if (i == luigiPictures[0] || i == luigiPictures[1])
                color = frames & 16 ? 2 : 0;
            else if (i == pictures[0] || i == pictures[1])
                color = frames & 16 ? 1 : 0;
            drawPictureOnLower(iconPictures[i][color], 20, 176 - i * 16, OWN_PALETTE, OWN_PRIORITY);
        }
    }
    if (step == CHOOSE && Card::areAllTurned(cards)) {
        if (!Card::areAll(cards, Card::DOWN))
            drawPictureOnLower(drawButtonPictures[0], 128, 88, OWN_PALETTE, OWN_PRIORITY);
        else
            drawPictureOnLower(drawButtonPictures[1], 128, 88, OWN_PALETTE, OWN_PRIORITY);
    }
}

fx32 Card::getDeckY()
{
    return FX32(DECK_Y);
}

void Card::draw()
{
    if (state == NONE)
        return;
    s32 x = (position.x >> 12) + CARD_MIDDLE;
    s32 y = (position.y >> 12) + CARD_MIDDLE;
    drawPictureOnLower(pokerCardPictures[pokerTurnPictures[picture + 1][turned >> 12]], x, y, OWN_PALETTE, OWN_PRIORITY);
}

inline void Card::choose()
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch) || (state != DOWN && state != CHOSEN) || turned != FACE_UP)
        return;
    s32 x = touch.x - (position.x >> 12);
    s32 y = touch.y - (position.y >> 12);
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

    if (PicturePoker::exchanging) {
        if (state == CHOSEN) {
            state = THROWN;
            faceUp = false;
        }
        return;
    }
    if (!PicturePoker::decided)
        choose();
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
}

void Card::setup(const Vec2& home)
{
    position.x = home.x;
    position.y = home.y;
    this->home.x = position.x;
    this->home.y = position.y;
    startFromDeck();
    turned = 0;
    faceUp = false;
    picture = drawFromDeck();
}

// ---------------------------------------------------------------- a hand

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

static inline void countPictures(const Card* cards, s16* counts)
{
    for (s32 i = 0; i < PicturePoker::HAND_SIZE; i++)
        counts[cards[i].picture]++;
}

inline PictureGroups::PictureGroups(const Card* cards)
{
    s16 counts[PicturePoker::PICTURE_COUNT] = { 0, 0, 0, 0, 0, 0 };
    countPictures(cards, counts);

    first = PicturePoker::PICTURE_COUNT;
    second = PicturePoker::PICTURE_COUNT;
    firstCount = 0;
    secondCount = 0;
    for (s32 i = 0; i < PicturePoker::PICTURE_COUNT; i++) {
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

void Card::throwSingles(Card* cards)
{
    s16 counts[PICTURE_COUNT] = { 0, 0, 0, 0, 0, 0 };
    countPictures(cards, counts);
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (counts[cards[i].picture] == 1)
            cards[i].state = THROWN;
    }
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

s32 Card::compare(const Card* cards, const Card* others)
{
    PictureGroups own(cards);
    PictureGroups other(others);
    own.putBetterFirst();
    other.putBetterFirst();

    if (own.firstCount != other.firstCount)
        return own.firstCount > other.firstCount ? 1 : -1;
    if (own.secondCount != other.secondCount)
        return own.secondCount > other.secondCount ? 1 : -1;
    if (own.firstCount == 1 && other.firstCount == 1)
        return 0;
    if (own.first != other.first)
        return own.first > other.first ? 1 : -1;
    if (own.secondCount == 1 && other.secondCount == 1)
        return 0;
    if (own.second != other.second)
        return own.second > other.second ? 1 : -1;
    return 0;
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
    for (s32 i = 0; i < PICTURE_COUNT; i++)
        deck[i] = count;
}

}
