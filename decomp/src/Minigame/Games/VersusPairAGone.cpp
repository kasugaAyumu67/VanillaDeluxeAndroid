// ov129
#include "Minigame/Games/VersusPairAGone.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define PLACE_WIDTH 32
#define PLACE_HEIGHT 48
#define TABLE_LEFT 48
#define PILE_X FX32(216)                // where the cards of this console's player come from
#define PILE_Y FX32(72)
#define PILE_X_ABOVE FX32(8)            // the other player's, upside down

#define FRONT_TURN FX32(4)
#define TURN_SPEED 0x300
#define MOVE_FRAMES 14
#define PAIR_FRAMES 16                  // how long a pair is seen before it goes
#define NO_PLACE (PAIR_PLACES + 1)

#define GAME_SECONDS 60
#define SECOND_FRAMES 60
#define FIRST_REFILL_SECONDS 6
#define REFILL_SECONDS 8

const u32 VersusPairAGone::archives[] = { 0x12, 0xE, 0xD, 0x2F };
GameProfile versusPairAGoneProfile = {
    VersusPairAGone::create, SCENE_VS_PAIR_A_GONE, SCENE_VS_PAIR_A_GONE, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    VersusPairAGone::archives
};

s32 VersusPairAGone::Board::cardsPerKind;
s32 VersusPairAGone::Board::kinds;

GXOamAttr* VersusPairAGone::Card::pictures[PAIR_PICTURE_COUNT * 2] = {
    cardPictures[0], cardPictures[1], cardPictures[2],
    cardPictures[11], cardPictures[12],
    cardPictures[13], cardPictures[14],
    cardPictures[3], cardPictures[4],
    cardPictures[5], cardPictures[6],
    cardPictures[9], cardPictures[10],
    cardPictures[7], cardPictures[8],
    cardPictures[15], cardPictures[16],
    cardPictures[17], cardPictures[18],

    cardPictures[23], cardPictures[24], cardPictures[25],
    cardPictures[34], cardPictures[35],
    cardPictures[36], cardPictures[37],
    cardPictures[26], cardPictures[27],
    cardPictures[28], cardPictures[29],
    cardPictures[32], cardPictures[33],
    cardPictures[30], cardPictures[31],
    cardPictures[38], cardPictures[39],
    cardPictures[40], cardPictures[41]
};

const u16 VersusPairAGone::Card::frames[PAIR_KINDS + 1][PAIR_FRAME_COUNT] = {
    { 0, 0, 0, 0, 0 },
    { 0, 1, 2, 4, 3 },
    { 0, 1, 2, 6, 5 },
    { 0, 1, 2, 8, 7 },
    { 0, 1, 2, 10, 9 },
    { 0, 1, 2, 12, 11 },
    { 0, 1, 2, 14, 13 },
    { 0, 1, 2, 16, 15 },
    { 0, 1, 2, 18, 17 }
};

VersusPairAGone::~VersusPairAGone()
{
}

VersusPairAGone::Card::~Card()
{
}

// ---------------------------------------------------------------- Board

bool VersusPairAGone::Board::removeLastCard()
{
    Card* card = lastCard;
    if (card == NULL)
        return true;
    card->unlink();
    Math::stepFx(cardCount, 0L, 1L);
    card->moveToPile(this, 16);
    Sound::playSFX(Sound::SFX_MGM_C_KUBARU);
    return false;
}

void VersusPairAGone::Board::drawArriving()
{
    for (Card* card = lastArriving; card != NULL; card = card->previous)
        card->draw();
}

void VersusPairAGone::Board::drawCards()
{
    Card* card = lastCard;              // those that change rows are over the others
    for (s32 i = 0; i < PAIR_PLACES && card != NULL; i++) {
        if (card->speed.y > 0)
            card->draw();
        card = card->previous;
    }
    card = lastCard;
    for (s32 i = 0; i < PAIR_PLACES && card != NULL; i++) {
        if (card->speed.y == 0)
            card->draw();
        card = card->previous;
    }
}

inline s16 VersusPairAGone::Board::getTableCount() const
{
    s16 count = cardCount;
    if (count > PAIR_PLACES)
        count = PAIR_PLACES;
    return count;
}

void VersusPairAGone::Board::update()
{
    Card* card = firstCard;
    if (isPairSelected()) {
        if (--timer == 0) {
            s16 place = selectedCard->place;
            s16 place2 = selectedCard2->place;
            shownCards = (place > place2 ? place2 : place) << 12;       // the cards behind it move up one after the other
            selectedCard->unlink();
            selectedCard->moveToPile(other, 24);
            selectedCard2->unlink();
            selectedCard2->moveToPile(other, 24);
            selectedCard = selectedCard2 = NULL;
            Math::stepFx(cardCount, 0L, 2L);
        }
        for (s16 i = 0; i < shownCards >> 12 && card != NULL; i++) {
            if (card->state == Card::DRAWN)
                card->update(i);
            card = card->next;
        }
    } else {
        Math::stepFx(shownCards, (fx32)getTableCount() << 12, dealSpeed);
        for (s16 i = 0; i < shownCards >> 12 && card != NULL; i++) {
            card->update(i);
            card = card->next;
        }
    }
    for (card = firstArriving; card != NULL; card = card->next)
        card->update(NO_PLACE);
}

void VersusPairAGone::Board::refill()
{
    Card* card = firstPileCard;
    if (card == NULL)
        return;
    Card* last = lastCard;
    s32 place;
    if (last != NULL) {
        place = last->place;
    } else {
        place = 0;
        card->unlink();
        firstCard = lastCard = card;
        last = lastCard;
        card->kind = drawKind();
    }
    bool drawn = false;
    for (s32 count = PAIR_PLACES - (place + 1); count != 0; count--) {
        card = firstPileCard;
        if (card == NULL)
            break;
        drawn = true;
        card->unlink();
        card->kind = drawKind();
        last->append(card);
        last = card;
    }
    if (drawn)
        Sound::playSFX(Sound::SFX_MGM_C_KUBARU);
}

void VersusPairAGone::Board::putIntoPile(Card* card)
{
    kindCounts[card->kind]++;
    cardCount++;
    pileCount++;
    card->reset(NO_PLACE);
    card->board = this;
    if (firstPileCard == NULL) {
        firstPileCard = card;
        return;
    }
    Card* last = firstPileCard;
    while (last->next != NULL)
        last = last->next;
    last->append(card);
}

void VersusPairAGone::Board::addArriving(Card* card)
{
    card->board = this;
    if (firstArriving == NULL) {
        firstArriving = card;
        lastArriving = card;
    } else {
        lastArriving->append(card);
    }
}

u8 VersusPairAGone::Board::drawKind()
{
    u8 kind = 0;
    s32 count = 0;
    for (s32 i = 0; i < PAIR_KINDS; i++)
        count += kindCounts[i];
    s32 number = count * (s32)((Net::getRandom() & 0x7FFFFFFF) >> 19) >> 12;
    for (s32 i = 0; i < PAIR_KINDS; i++) {
        number -= kindCounts[i];
        if (number < 0) {
            kind = i;
            kindCounts[i]--;
            break;
        }
    }
    return kind;
}

// The first places of the array are the cards on the table, the others the pile.
inline void VersusPairAGone::Board::clearLists(Card* cards)
{
    selectedCard = NULL;
    selectedCard2 = NULL;
    timer = 0;
    movingCards = 0;
    shownCards = 0;
    firstCard = cards;
    lastCard = cards;
}

inline void VersusPairAGone::Board::linkCards(Card* cards)
{
    for (s16 i = 0; i < PAIR_PLACES - 1; i++)
        cards[i].append(&cards[i + 1]);
    firstPileCard = cardCount > PAIR_PLACES ? &cards[PAIR_PLACES] : NULL;
    firstArriving = NULL;
    for (s16 i = PAIR_PLACES; i < cardCount - 1; i++)
        cards[i].append(&cards[i + 1]);
}

void VersusPairAGone::Board::setup(Card* cards)
{
    stopped = false;
    cardsPerKind = 6;
    kinds = 5;
    cardCount = pileCount = 30;
    do {
        for (s16 i = 0; i < PAIR_KINDS; i++)
            kindCounts[i] = i < kinds ? cardsPerKind : 0;
        for (s16 i = 0; i < PAIR_CARDS_PER_PLAYER; i++) {
            cards[i].board = this;
            cards[i].reset(i);
        }
        clearLists(cards);
        for (s16 i = 0; i < PAIR_PLACES; i++)
            cards[i].kind = drawKind();
        linkCards(cards);
    } while (!hasPair());
}

void VersusPairAGone::Board::setupLike(const Card* otherCards, Card* cards)
{
    stopped = false;
    cardsPerKind = 6;
    kinds = 5;
    cardCount = pileCount = 30;
    for (s16 i = 0; i < PAIR_KINDS; i++)
        kindCounts[i] = i < kinds ? cardsPerKind : 0;
    for (s16 i = 0; i < PAIR_CARDS_PER_PLAYER; i++) {
        cards[i].board = this;
        cards[i].reset(i);
    }
    clearLists(cards);
    for (s16 i = 0; i < PAIR_PLACES; i++) {
        cards[i].kind = otherCards[i].kind;
        kindCounts[cards[i].kind]--;
    }
    linkCards(cards);
}

bool VersusPairAGone::Board::hasPair() const
{
    for (const Card* card = firstCard; card != NULL && card->place < PAIR_PLACES; card = card->next) {
        for (const Card* card2 = card->next; card2 != NULL && card2->place < PAIR_PLACES; card2 = card2->next) {
            if (card->matches(card2))
                return true;
        }
    }
    return false;
}

bool VersusPairAGone::Board::isStill() const
{
    return (s16)(shownCards >> 12) == getTableCount() && movingCards == 0 && !isPairSelected();
}

bool VersusPairAGone::Board::isBusy() const
{
    return !((s16)(shownCards >> 12) == getTableCount() && movingCards == 0 && !isPairSelected());
}

// ---------------------------------------------------------------- Card

void VersusPairAGone::Card::draw()
{
    if (!visible || state == IN_PILE)
        return;
    if (state == SELECTED && (Math::frameCounter & 8))
        return;
    const GXOamAttr* picture;
    if (!upsideDown)
        picture = pictures[frames[kind + 1][turn >> 12]];
    else
        picture = pictures[frames[kind + 1][turn >> 12] + PAIR_PICTURE_COUNT];
    s32 x = (position.x >> 12) + PLACE_WIDTH / 2;
    s32 y = (position.y >> 12) + PLACE_HEIGHT / 2;
    if (state == TO_PILE)
        drawPictureOnBoth(picture, x, y, OWN_PALETTE, OWN_PRIORITY);
    else if (board->player == Net::localAid)
        drawPictureOnLower(picture, x, y, OWN_PALETTE, OWN_PRIORITY);
    else
        drawPictureOnUpper(picture, 256 - x, 192 - y, OWN_PALETTE, OWN_PRIORITY);
}

void VersusPairAGone::Card::update(s32 place)
{
    switch (state) {
    case IN_PILE:
        if (--timer == 0) {
            board->pileCount--;
            moveTo(place);
        }
        break;
    case LYING:
        if (this->place != place) {
            moveTo(place);
            break;
        }
        if (!isTouched())
            break;
        if (board->selectedCard == NULL) {
            board->selectedCard = this;
            state = SELECTED;
            Sound::playGameSFX(Sound::SFX_MGM_C_TOUCH);
        } else if (matches(board->selectedCard)) {
            board->selectedCard2 = this;
            board->timer = PAIR_FRAMES;
            state = SELECTED;
            Sound::playGameSFX(Sound::SFX_MGM_C_SOROU);
        } else {
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
            board->selectedCard->state = LYING;
            board->selectedCard = NULL;
        }
        break;
    case SELECTED:
        if (isTouched()) {
            state = LYING;
            if (board->selectedCard == this && board->selectedCard2 == NULL) {
                Sound::playGameSFX(Sound::SFX_MGM_C_CANCEL);
                board->selectedCard = NULL;
            }
        } else if (board->selectedCard2 == NULL && board->stopped) {
            state = LYING;
        }
        break;
    case DRAWN:
    case MOVING:
        Math::stepFx(position.x, target.x, speed.x);
        Math::stepFx(position.y, target.y, speed.y);
        Math::stepFx(turn, (fx32)FRONT_TURN, (fx32)TURN_SPEED);
        if (position.distance(target) == 0 && turn == FRONT_TURN) {
            state = LYING;
            if (board->movingCards > 0)
                board->movingCards--;
            speed.x = 0;
            speed.y = 0;
        }
        break;
    case UNUSED_STATE:
        if (Math::step(timer, (s16)0, (s16)1))
            Math::stepFx(position.x, -FX32(48), FX32(16));
        break;
    case TO_PILE:
        Math::stepFx(position.x, target.x, speed.x);
        Math::stepFx(position.y, target.y, speed.y);
        Math::stepFx(turn, 0L, (fx32)TURN_SPEED);
        if (Math::step(timer, (s16)0, (s16)1) && turn == 0) {
            state = LYING;
            speed.x = 0;
            speed.y = 0;
            unlink();
            board->putIntoPile(this);
        }
        break;
    }
}

void VersusPairAGone::Card::append(Card* card)
{
    next = card;
    card->previous = this;
    if (board->lastCard == this)
        board->lastCard = card;
    if (board->lastArriving == this)
        board->lastArriving = card;
    while (card->next != NULL)
        card = card->next;
    card->next = NULL;
}

void VersusPairAGone::Card::unlink()
{
    if (board->firstCard == this)
        board->firstCard = next;
    if (board->lastCard == this)
        board->lastCard = previous;
    if (board->firstPileCard == this)
        board->firstPileCard = next;
    if (board->firstArriving == this)
        board->firstArriving = next;
    if (board->lastArriving == this)
        board->lastArriving = previous;
    if (previous != NULL)
        previous->next = next;
    if (next != NULL)
        next->previous = previous;
    previous = next = NULL;
}

bool VersusPairAGone::Card::isTouched() const
{
    if (board->stopped || !board->playable)
        return false;
    s32 player = board->player;
    if (board->isBusy())
        return false;
    const Touch::State& touch = Touch::consoles[player];
    if (!Touch::isPressed(touch))
        return false;
    s32 x = touch.x - (position.x >> 12);
    s32 y = touch.y - (position.y >> 12);
    return x > 7 && x < 40 && y > 0 && y < 49;
}

bool VersusPairAGone::Card::matches(const Card* other) const
{
    if (other->kind != kind)
        return false;
    s32 columns = place % PAIR_PLACES_PER_ROW - other->place % PAIR_PLACES_PER_ROW;
    s32 rows = place / PAIR_PLACES_PER_ROW - other->place / PAIR_PLACES_PER_ROW;
    return MATH_ABS(columns) < 2 && MATH_ABS(rows) < 2;
}

// part: of the way, in each frame.
inline void VersusPairAGone::Card::startMoving(fx32 part)
{
    speed = target.sub(position);
    speed *= part;
    if (speed.x < 0)
        speed.x = -speed.x;
    if (speed.y < 0)
        speed.y = -speed.y;
}

// From here on the position is that of drawPictureOnBoth().
void VersusPairAGone::Card::moveToPile(Board* to, s32 frames)
{
    timer = frames;
    target.x = PILE_X;
    target.y = PILE_Y;
    s32 player = to->player;
    if (upsideDown) {
        position.x = FX32(232) - position.x;
        position.y = FX32(168) - position.y;
        position.y -= (getScreenGap() + 192) << 12;
    }
    if (player != Net::localAid)
        target.y -= (getScreenGap() + 192) << 12;
    startMoving(FX32(1) / frames);
    previous = NULL;
    next = NULL;
    state = TO_PILE;
    to->addArriving(this);
}

inline void VersusPairAGone::Card::leavePile()
{
    if (!upsideDown) {
        position.x = PILE_X;
        position.y = PILE_Y;
    } else {
        position.x = PILE_X_ABOVE;
        position.y = PILE_Y;
    }
}

void VersusPairAGone::Card::moveTo(s32 place)
{
    if (place >= PAIR_PLACES)
        return;
    if (this->place >= PAIR_PLACES) {
        leavePile();
        board->lastCard = this;
        state = DRAWN;
    } else {
        if (state == IN_PILE)
            leavePile();
        state = MOVING;
        board->movingCards++;
    }
    target.x = (place % PAIR_PLACES_PER_ROW * PLACE_WIDTH + TABLE_LEFT) << 12;
    target.y = place / PAIR_PLACES_PER_ROW * FX32(PLACE_HEIGHT);
    this->place = place;
    startMoving(FX32(1) / MOVE_FRAMES);
}

void VersusPairAGone::Card::reset(s32 place)
{
    this->place = place;
    if (place >= PAIR_PLACES)
        timer = 1;
    else
        timer = place % PAIR_PLACES_PER_ROW * 2 + 1;
    turn = 0;
    upsideDown = board->player != Net::localAid;
    visible = true;
    speed.x = 0;
    speed.y = 0;
    state = IN_PILE;
    previous = next = NULL;
}

// ---------------------------------------------------------------- VersusPairAGone

void VersusPairAGone::drawPileCounts()
{
    if (!(visiblePlanes & GX_PLANE_BG3))
        return;
    for (s32 i = 0; i < 2; i++) {
        s32 count = boards[i].pileCount;
        s16 x = pilePosition.x >> 12;
        s16 y = pilePosition.y >> 12;
        if (i == Net::localAid) {
            drawPlayerName(i, x, y - 24, ON_LOWER, OWN_PRIORITY);
            drawNumber(x, y, count, ON_LOWER, OWN_PRIORITY, CENTERED, WHITE_DIGITS);
        } else {
            y = 192 - y;
            drawPlayerName(i, x, y - 24, ON_UPPER, OWN_PRIORITY);
            drawNumber(x, y, count, ON_UPPER, OWN_PRIORITY, CENTERED, WHITE_DIGITS);
        }
    }
}

void VersusPairAGone::drawPiles()
{
    if (!(visiblePlanes & GX_PLANE_BG3))
        return;
    for (s32 i = 0; i < 2; i++) {
        s16 x = pilePosition.x >> 12;
        s16 y = pilePosition.y >> 12;
        if (i == Net::localAid)
            drawPictureOnLower(cardPictures[0], x, y, OWN_PALETTE, OWN_PRIORITY);
        else
            drawPictureOnUpper(cardPictures[0], x, (s16)(192 - y), OWN_PALETTE, OWN_PRIORITY);
    }
}

s32 VersusPairAGone::onRender()
{
    CasinoLuigi::setupCamera(&camera);
    if (Math::inRange(countdown, 1, 3))
        drawLargeNumber(128, 96, countdown, ON_UPPER, OWN_PRIORITY, FX32(0.5), 0, WHITE_DIGITS);
    drawSpriteOnLower(pictures[TIME], 24, 16, NULL);
    drawNumber(24, 32, timeLeft, ON_LOWER, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
    drawPileCounts();
    for (s32 i = 0; i < 2; i++)
        boards[i].drawArriving();
    for (s32 i = 0; i < 2; i++)
        boards[i].drawCards();
    drawPiles();
    luigi.draw();
    return 1;
}

s32 VersusPairAGone::onUpdate()
{
    (this->*updateFunction)();
    luigi.update();
    for (s32 i = 0; i < 2; i++)
        boards[i].update();
    return 1;
}

void VersusPairAGone::updateNothing()
{
}

void VersusPairAGone::finish()
{
    updateFunction = &VersusPairAGone::updateNothing;
}

void VersusPairAGone::updateResult()
{
    static const Vec2 middle(FX32(128), FX32(32));
    if (!Math::lerp(pilePosition, middle, FX32(4)))
        return;
    if (!Math::step(timer, (s16)0, (s16)1))
        return;
    s32 winner = -1;
    if (boards[0].cardCount < boards[1].cardCount)
        winner = 0;
    else if (boards[1].cardCount < boards[0].cardCount)
        winner = 1;
    if (winner == -1) {
        startEndSequence(VersusEndSequence::DRAW);
    } else if (winner == Net::localAid) {
        luigi.win();
        startEndSequence(VersusEndSequence::WIN);
    } else {
        luigi.lose();
        startEndSequence(VersusEndSequence::LOSE_2);
    }
    finish();
}

void VersusPairAGone::startResult()
{
    timer = 60;
    updateFunction = &VersusPairAGone::updateResult;
}

// The cards on the tables go back into the piles, so that the piles' numbers are the result.
void VersusPairAGone::updateClearing()
{
    BOOL done[2] = { false, false };
    if (Math::step(timer, (s16)0, (s16)1)) {
        for (s32 i = 0; i < 2; i++) {
            done[i] = boards[i].removeLastCard();
            if (done[i] && boards[i].firstArriving != NULL)
                done[i] = false;
        }
        timer = 4;
    }
    if (!done[0] || !done[1])
        return;
    removeBanners(Banner::ALL_KINDS);
    startResult();
}

void VersusPairAGone::startClearing()
{
    timer = 4;
    updateFunction = &VersusPairAGone::updateClearing;
}

void VersusPairAGone::updateLastCards()
{
    // The second player's table is asked twice, the first one's not at all.
    if (boards[0].firstArriving != NULL || boards[1].isBusy())
        return;
    if (boards[1].firstArriving != NULL || boards[1].isBusy())
        return;
    startClearing();
}

void VersusPairAGone::stopPlaying()
{
    boards[0].playable = false;
    boards[1].playable = false;
    boards[0].stopped = true;
    boards[1].stopped = true;
    Sound::lowerMusic();
    updateFunction = &VersusPairAGone::updateLastCards;
}

void VersusPairAGone::updatePlaying()
{
    if (Math::stepFx(frames, 0L, 1L)) {
        frames = SECOND_FRAMES;
        if (Math::stepFx(timeLeft, 0L, 1L)) {
            Sound::playGameSFX(Sound::SFX_VS_TIMEUP_A);
            stopPlaying();
            return;
        }
        if (timeLeft == GAME_SECONDS - 1)
            removeBanners(Banner::ALL_KINDS);
        else if (timeLeft <= 3)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A0);
        else if (timeLeft <= 6)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A1);
        else if (timeLeft <= 10)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A2);
        if (Math::stepFx(refillTime, 0L, 1L)) {
            refillTime = REFILL_SECONDS;
            boards[0].full = false;
            boards[1].full = false;
        }
    }
    for (s32 i = 0; i < 2; i++) {
        Board& board = boards[i];
        if (!board.isStill()) {
            if (board.playable)
                board.playable = false;
            s32 shown = board.shownCards >> 12;
            if (board.pileCount == 0 || shown <= 10 || shown > 18) {
                if (shown >= PAIR_PLACES && !board.isPairSelected())
                    board.shownCards = FX32(PAIR_PLACES);
            }
        } else if (!board.playable) {
            if (board.hasPair()) {
                board.playable = true;
            } else {
                if (board.cardCount == 0 && board.firstArriving == NULL && !board.other->isPairSelected()) {
                    showBanner(Banner::FINISH, 128, 96, i == Net::localAid ? ON_LOWER : ON_UPPER, OWN_PRIORITY,
                               Banner::GROW_SPARKLE_2);
                    Sound::playGameSFX(Sound::SFX_VS_FINISH);
                    stopPlaying();
                    return;
                }
                board.playable = false;
            }
        }
        if (!board.isBusy() && !board.full) {
            board.refill();
            board.full = true;
        }
    }
}

void VersusPairAGone::startPlaying()
{
    dealtRows = 0;
    updateFunction = &VersusPairAGone::updatePlaying;
}

void VersusPairAGone::updateDealing()
{
    static const Vec2 edge(FX32(232), FX32(96));
    if (dealtRows < 1)
        return;
    if (!(visiblePlanes & GX_PLANE_BG3)) {      // instead of Luigi
        visiblePlanes &= ~GX_PLANE_BG0;
        visiblePlanes |= GX_PLANE_BG3;
    }
    if (!Math::lerp(pilePosition, edge, FX32(16)))
        return;
    if (!Math::step(timer, (s16)0, (s16)1))
        return;
    boards[0].shownCards = (dealtRows - 1) * FX32(PAIR_PLACES_PER_ROW);
    boards[1].shownCards = (dealtRows - 1) * FX32(PAIR_PLACES_PER_ROW);
    if (dealtRows != 5)
        return;
    if (boards[0].isBusy() || boards[1].isBusy())
        return;
    if (!Math::stepFx(frames, 0L, 1L))
        return;
    frames = SECOND_FRAMES;
    if (Math::stepFx(countdown, 0L, 1L)) {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
        boards[0].dealSpeed = FX32(1);
        boards[1].dealSpeed = FX32(1);
        showBanner(Banner::START, 128, 96, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
        startPlaying();
    } else {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    }
}

void VersusPairAGone::startDealing()
{
    timeLeft = GAME_SECONDS;
    refillTime = FIRST_REFILL_SECONDS;
    frames = 20;
    countdown = 4;
    timer = 30;
    pilePosition.x = FX32(112);
    pilePosition.y = -FX32(48);
    updateFunction = &VersusPairAGone::updateDealing;
}

bool VersusPairAGone::isEndingDone(s32)
{
    return true;
}

void VersusPairAGone::restart(s32)
{
    boards[0].other = &boards[1];
    boards[1].other = &boards[0];
    boards[0].player = 0;
    boards[0].setup(cards);
    boards[0].playable = false;
    boards[0].full = true;
    boards[0].dealSpeed = 0;
    boards[1].player = 1;
    boards[1].setupLike(cards, cards2);
    boards[1].playable = false;
    boards[1].full = true;
    boards[1].dealSpeed = 0;
    dealtRows = 0;
    luigi.unk2EA = 1;
    luigi.shuffle(4, 5, &dealtRows);
    luigi.afterDeal = CasinoLuigi::WAIT_FOR_PLAYER;
    timer = 0;
    startDealing();
}

s32 VersusPairAGone::onCreate()
{
    setScreenGap(32);
    loadCasinoBackgroundAbove();
    loadCasinoBackground();
    void* tiles = FS::loadExtFile(FILE_CARD_TILES);
    u16* palette = (u16*)FS::loadExtFile(FILE_CARD_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, 0x100);
    GXS_LoadOBJPltt(palette, 0, 0x100);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    G2_SetBG0Priority(1);
    G2S_SetBG1Priority(0);
    CasinoLuigi::setupCamera(&camera);
    if (!luigi.create())
        return 0;
    restart(VersusEndSequence::NONE);
    timer = 0;
    return 1;
}

Object* VersusPairAGone::create()
{
    return new VersusPairAGone;
}

VersusPairAGone::Card::Card()
{
    previous = NULL;
    next = NULL;
}

}
