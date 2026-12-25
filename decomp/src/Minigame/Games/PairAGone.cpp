// ov128
#include "Minigame/Games/PairAGone.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/CoinBet.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define CARD_WIDTH 32
#define CARD_HEIGHT 48
#define TABLE_X 48
#define OUTSIDE -FX32(48)
#define VANISH_FRAMES 32

static GXOamAttr deckSprites[] = { LAST_SPRITE(-8, -16, SPRITE_16X32, 256, 0) };
static GXOamAttr* deckPicture = deckSprites;

// The cards of one kind are next to each other here, back first.
GXOamAttr* PairAGone::Card::pictures[] = {
    cardPictures[0], cardPictures[1], cardPictures[2],
    cardPictures[11], cardPictures[12],
    cardPictures[13], cardPictures[14],
    cardPictures[3], cardPictures[4],
    cardPictures[5], cardPictures[6],
    cardPictures[9], cardPictures[10],
    cardPictures[7], cardPictures[8],
    cardPictures[15], cardPictures[16],
    cardPictures[17], cardPictures[18]
};

const u16 PairAGone::Card::frames[KIND_COUNT + 1][FRAME_COUNT] = {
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

static const u32 pairAGoneArchives[] = {
    FS::Archive::ARCHIVE_CARD, FS::Archive::ARCHIVE_MG_LUIGI_MODEL, FS::Archive::ARCHIVE_END
};

GameProfile pairAGoneProfile = {
    PairAGone::create, SCENE_PAIR_A_GONE, SCENE_PAIR_A_GONE, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    pairAGoneArchives
};

s32 PairAGone::Card::touchable = true;
s32 PairAGone::Card::reward = 5;
fx32 PairAGone::Card::shownCards = FX32(TABLE_CARDS);
s32 PairAGone::Card::deckCards = MAX_CARDS;
s32 PairAGone::Card::cardsLeft = MAX_CARDS;
s32 PairAGone::Card::kindsLeft[KIND_COUNT] = { 10, 10, 10, 10, 10, 10, 10, 10 };
s16 PairAGone::Card::vanishTimer;
PairAGone::Card* PairAGone::Card::lastCard;
s32 PairAGone::Card::kindCount;
PairAGone::Card* PairAGone::Card::secondCard;
PairAGone::Card* PairAGone::Card::firstCard;
s32 PairAGone::Card::cardsPerKind;
PairAGone::Card* PairAGone::Card::cards;
s32 PairAGone::Card::movingCards;

PairAGone::~PairAGone()
{
}

// ---------------------------------------------------------------- Card

PairAGone::Card::~Card()
{
}

inline void PairAGone::Card::append(Card* list)
{
    Card* rest = next;
    next = list;
    list->prev = this;
    while (list->next != NULL)
        list = list->next;
    list->next = rest;
}

inline void PairAGone::Card::remove()
{
    if (cards == this)
        cards = next;
    if (lastCard == this)
        lastCard = prev;
    if (prev != NULL)
        prev->next = next;
    if (next != NULL)
        next->prev = prev;
    next = NULL;
    prev = next;
}

inline s16 getTableCards(s16 cardsLeft)
{
    return cardsLeft > PairAGone::TABLE_CARDS ? (s16)PairAGone::TABLE_CARDS : cardsLeft;
}

void PairAGone::Card::updateAll()
{
    Card* card = cards;
    if (firstCard != NULL && secondCard != NULL) {
        if (Math::step<s16>(vanishTimer, 0, 1)) {
            // Those before the pair stay; the others follow one after the other.
            shownCards = MATH_MIN(firstCard->index, secondCard->index) << 12;
            firstCard->remove();
            secondCard->remove();
            secondCard = NULL;
            firstCard = NULL;
            Math::stepFx<s32>(cardsLeft, 0, 2);
        }
        for (s16 i = 0; i < shownCards >> 12; i++) {
            if (card == NULL)
                return;
            if (card->state == COMES)
                card->update(i);
            card = card->next;
        }
        return;
    }
    Math::stepFx<s32>(shownCards, getTableCards(cardsLeft) << 12, FX32(0.5));
    for (s16 i = 0; i < shownCards >> 12; i++) {
        if (card == NULL)
            return;
        card->update(i);
        card = card->next;
    }
}

void PairAGone::Card::clearTable()
{
    Card* card = cards;
    for (s16 i = 0; i < shownCards >> 12; i++) {
        if (card == NULL)
            return;
        card->leave(i);
        card = card->next;
    }
}

u8 PairAGone::Card::drawKind()
{
    s32 count = 0;
    for (s32 i = 0; i < KIND_COUNT; i++)
        count += kindsLeft[i];
    s32 card = (s32)(((Net::getRandom() & 0x7FFFFFFF) >> 19) * count) >> 12;
    for (s32 i = 0; i < KIND_COUNT; i++) {
        card -= kindsLeft[i];
        if (card < 0) {
            kindsLeft[i]--;
            return i;
        }
    }
    return 0;
}

bool PairAGone::Card::isReady()
{
    return (s16)(shownCards >> 12) == getTableCards(cardsLeft) && movingCards == 0 &&
           (firstCard == NULL || secondCard == NULL);
}

bool PairAGone::Card::isBusy()
{
    return (s16)(shownCards >> 12) != getTableCards(cardsLeft) || movingCards != 0 ||
           (firstCard != NULL && secondCard != NULL);
}

bool PairAGone::Card::hasPair()
{
    for (Card* card = cards; card != NULL && card->index < TABLE_CARDS; card = card->next) {
        for (Card* other = card->next; other != NULL && other->index < TABLE_CARDS; other = other->next) {
            if (card->isPair(other))
                return true;
        }
    }
    return false;
}

void PairAGone::Card::deal(Card* cards)
{
    s32 stars = OnePlayerGame::getStars();
    if (stars < 5) {
        cardsPerKind = 6;
        kindCount = 6;
        reward = 5;
    } else if (stars < 10) {
        cardsPerKind = 8;
        kindCount = 7;
        reward = 8;
    } else {
        cardsPerKind = 10;
        kindCount = 8;
        reward = 10;
    }
    deckCards = kindCount * cardsPerKind;
    cardsLeft = deckCards;
    do {
        for (s16 i = 0; i < KIND_COUNT; i++)
            kindsLeft[i] = i < kindCount ? cardsPerKind : 0;
        for (s16 i = 0; i < MAX_CARDS; i++) {
            cards[i].setup(i);
            if (i < cardsLeft)
                cards[i].kind = drawKind();
        }
        firstCard = NULL;
        secondCard = NULL;
        vanishTimer = 0;
        movingCards = 0;
        shownCards = 0;
        Card::cards = cards;
        for (s16 i = 0; i < cardsLeft - 1; i++)
            cards[i].append(&cards[i + 1]);
    } while (!hasPair());
}

void PairAGone::Card::draw()
{
    if (!visible || state == IN_DECK)
        return;
    if (state == CHOSEN) {
        if (Math::frameCounter & 8)
            return;
        if (firstCard != NULL && secondCard != NULL && vanishTimer < 8)
            return;
    }
    drawPictureOnLower(pictures[frames[kind + 1][frame >> 12]], (position.x >> 12) + 24,
                       (position.y >> 12) + 24, -1, -1);
}

void PairAGone::Card::update(s32 index)
{
    switch (state) {
    case IN_DECK:
        delay--;
        if (delay == 0) {
            deckCards--;
            moveTo(index);
        }
        break;
    case LIES:
        if (this->index != index) {
            moveTo(index);
            break;
        }
        if (!isTouched())
            break;
        if (firstCard == NULL) {
            firstCard = this;
            state = CHOSEN;
            Sound::playGameSFX(Sound::SFX_MGM_C_TOUCH);
        } else if (isPair(firstCard)) {
            secondCard = this;
            vanishTimer = VANISH_FRAMES;
            state = CHOSEN;
            Sound::playGameSFX(Sound::SFX_MGM_C_SOROU);
            if (!CoinBet::locked)
                CoinBet::locked = true;
        } else {
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
            firstCard->state = LIES;
            firstCard = NULL;
        }
        break;
    case CHOSEN:
        if (!isTouched())
            break;
        state = LIES;
        if (firstCard == this && secondCard == NULL) {
            Sound::playGameSFX(Sound::SFX_MGM_C_CANCEL);
            firstCard = NULL;
        }
        break;
    case COMES:
    case MOVES:
        Math::stepFx<fx32>(position.x, target.x, speed.x);
        Math::stepFx<fx32>(position.y, target.y, speed.y);
        Math::stepFx<fx32>(frame, FX32(FRAME_COUNT - 1), FX32(0.1875));
        if (position.distance(target) == 0 && frame == FX32(FRAME_COUNT - 1)) {
            state = LIES;
            Math::stepFx<s32>(movingCards, 0, 1);
            speed.x = 0;
            speed.y = 0;
        }
        break;
    case LEAVES:
        if (Math::step<s16>(delay, 0, 1))
            Math::stepFx<fx32>(position.x, OUTSIDE, FX32(16));
        break;
    }
}

bool PairAGone::Card::isTouched() const
{
    if (!touchable || isBusy())
        return false;
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch))
        return false;
    s32 x = touch.x - (position.x >> 12);
    s32 y = touch.y - (position.y >> 12);
    return x > 7 && x < 40 && y > 0 && y < 49;
}

bool PairAGone::Card::isPair(const Card* other) const
{
    if (other->kind != kind)
        return false;
    s32 columns = index % COLUMNS - other->index % COLUMNS;
    s32 rows = index / COLUMNS - other->index / COLUMNS;
    return MATH_ABS(columns) < 2 && MATH_ABS(rows) < 2;
}

void PairAGone::Card::leave(s32 index)
{
    delay = (4 - index % COLUMNS) * 2;
    state = LEAVES;
}

void PairAGone::Card::moveTo(s32 index)
{
    if (index >= TABLE_CARDS)
        return;
    if (this->index >= TABLE_CARDS) {
        position.x = (112 - (deckCards >> 2) * 2) << 12;
        position.y = OUTSIDE;
        lastCard = this;
        state = COMES;
    } else if (state == IN_DECK) {
        position.x = (112 - (deckCards >> 2) * 2) << 12;
        position.y = OUTSIDE;
        state = MOVES;
        movingCards++;
    } else {
        state = MOVES;
        movingCards++;
    }
    target.x = (index % COLUMNS * CARD_WIDTH + TABLE_X) << 12;
    target.y = (index / COLUMNS * CARD_HEIGHT) << 12;
    this->index = index;
    Vec2 distance = target.sub(position);
    speed.x = distance.x;
    speed.y = distance.y;
    speed *= FX32(1.0 / 14);
    if (speed.x < 0)
        speed.x = -speed.x;
    if (speed.y < 0)
        speed.y = -speed.y;
}

void PairAGone::Card::setup(s32 index)
{
    this->index = index;
    delay = index < TABLE_CARDS ? index % COLUMNS * 2 + 1 : 1;
    if (index == TABLE_CARDS - 1)
        lastCard = this;
    frame = 0;
    visible = true;
    speed.x = 0;
    speed.y = 0;
    state = IN_DECK;
    next = NULL;
    prev = next;
}

void PairAGone::Card::drawDeck()
{
    if (deckCards == 0)
        return;
    drawSmallNumber(232, 40, deckCards, ON_BOTH, -1, CENTERED, YELLOW_DIGITS);
    drawPictureOnLower(deckPicture, 232, 24, -1, -1);
}

// ---------------------------------------------------------------- the game

s32 PairAGone::onRender()
{
    CasinoLuigi::setupCamera(&camera);
    drawCoins(12, 12, ON_LOWER);
    CoinBet::draw();
    drawStars();
    // The falling ones on top.
    Card* card = Card::lastCard;
    for (s32 i = 0; i < TABLE_CARDS && card != NULL; i++) {
        if (card->speed.y > 0)
            card->draw();
        card = card->prev;
    }
    card = Card::lastCard;
    for (s32 i = 0; i < TABLE_CARDS && card != NULL; i++) {
        if (card->speed.y == 0)
            card->draw();
        card = card->prev;
    }
    Card::drawDeck();
    luigi.draw();
    return 1;
}

s32 PairAGone::onUpdate()
{
    switch (step) {
    case BEGIN:
        step++;
        showPauseHint();
        // fall through
    case DEAL:
        Card::shownCards = dealtCards * (s16)COLUMNS << 12;
        if (dealtCards == 4 && !Card::isBusy()) {
            dealtCards = 0;
            step++;
        }
        break;
    case PLAY:
        if (!Card::isReady()) {
            if (Card::touchable == true)
                Card::touchable = false;
            s32 shown = Card::shownCards >> 12;
            if (Card::deckCards != 0 && shown > 10 && shown <= 18 && luigi.isWaiting()) {
                dealtCards = 0;
                luigi.unk2EA = 0;
                luigi.dealMore(2, &dealtCards);
                if (Card::deckCards == 2)
                    luigi.afterDeal = CasinoLuigi::INVITE;
                break;
            }
            // The last two cards have to wait for Luigi.
            s32 limit = dealtCards + 18;
            if (shown >= limit && (Card::firstCard == NULL || Card::secondCard == NULL))
                Card::shownCards = limit << 12;
            break;
        }
        if (Card::touchable)
            break;
        if (Card::hasPair()) {
            Card::touchable = true;
            break;
        }
        if (Card::cardsLeft != 0) {
            if (luigi.afterDeal == CasinoLuigi::WAIT_FOR_PLAYER) {
                luigi.afterDeal = CasinoLuigi::INVITE;
            } else if (luigi.isWaitingAfterDeal()) {
                removeStar();
                luigi.lose();
                startEndSequence(EndSequence::LOSE);
                saveCoins(getCoins() - Card::cardsLeft, getStars());
                hidePauseHint();
                step++;
            }
        } else {
            addStar();
            setPoints(stars);
            luigi.win();
            startEndSequence(EndSequence::WIN);
            saveCoins(Card::reward + getCoins(), getStars());
            hidePauseHint();
            step++;
        }
        Card::touchable = false;
        break;
    }
    CoinBet::update();
    luigi.update();
    Card::updateAll();
    return 1;
}

bool PairAGone::isEndingDone(s32)
{
    switch (step) {
    case OVER:
        removeBanners(Banner::ALL_KINDS);
        step++;
        break;
    case PAY:
        if (!luigi.isWaiting())
            break;
        if (Card::cardsLeft != 0) {
            CoinBet::lose(Card::cardsLeft);
            timer = -1;
        } else {
            CoinBet::win(Card::reward);
        }
        dealtCards = 0;
        step++;
        break;
    case COUNT_CARDS:
        if (Card::cards != NULL && Card::cards->visible) {
            if (!Math::step<s16>(timer, 0, 1))
                break;
            timer = 16;
            Card* card = Card::lastCard;
            for (s32 i = 0; i < dealtCards && card != NULL; i++)
                card = card->prev;
            if (card != NULL)
                card->visible = false;
            dealtCards++;
        } else if (CoinBet::state <= CoinBet::DONE) {
            step++;
        }
        break;
    case CLEAR_TABLE:
        if (getCoins() != 0)
            return true;
        Card::clearTable();
        timer = 30;
        step++;
        break;
    case CLEARED:
        return Math::step<s16>(timer, 0, 1);
    }
    return false;
}

void PairAGone::restart(s32)
{
    Card::deal(cards);
    Card::touchable = false;
    dealtCards = 0;
    luigi.unk2EA = 1;
    luigi.shuffle(4, 4, &dealtCards);
    luigi.afterDeal = CasinoLuigi::WAIT_FOR_PLAYER;
    timer = 0;
    step = BEGIN;
    CoinBet::reset();
    CoinBet::showsChange = true;
}

s32 PairAGone::onCreate()
{
    setScreenGap(32);
    loadCasinoBackground();
    void* tiles = FS::loadExtFile(FILE_CARD_TILES);
    u16* palette = (u16*)FS::loadExtFile(FILE_CARD_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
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
    EndSequence::moveTextsUp();
    coins = getSavedCoins();
    shownCoins = coins;
    setStars(getSavedStars());
    restart(EndSequence::NONE);
    timer = 0;
    return 1;
}

Object* PairAGone::create()
{
    return new PairAGone;
}

PairAGone::Card::Card()
{
    prev = NULL;
    next = NULL;
}

}
