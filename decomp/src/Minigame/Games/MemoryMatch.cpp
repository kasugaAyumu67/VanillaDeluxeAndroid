// ov128
#include "Minigame/Games/MemoryMatch.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/CoinBet.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define DECK_X FX32(128)
#define DECK_Y -FX32(128)
#define COIN_ROW_Y -44
#define SHOWN_CARD_FRAMES 80

// The cards of one kind are next to each other here, back first.
static GXOamAttr* cardFramePictures[] = {
    cardPictures[0], cardPictures[1], cardPictures[2],
    cardPictures[11], cardPictures[12],
    cardPictures[13], cardPictures[14],
    cardPictures[3], cardPictures[4],
    cardPictures[5], cardPictures[6],
    cardPictures[9], cardPictures[10],
    cardPictures[7], cardPictures[8],
    cardPictures[15], cardPictures[16],
    cardPictures[17], cardPictures[18],
    cardPictures[19], cardPictures[20],
    cardPictures[21], cardPictures[22],
};

static const u16 cardFrames[MemoryMatch::KIND_COUNT][MemoryMatch::FRAME_COUNT] = {
    { 0, 0, 0, 0, 0 },
    { 0, 1, 2, 4, 3 },
    { 0, 1, 2, 6, 5 },
    { 0, 1, 2, 8, 7 },
    { 0, 1, 2, 10, 9 },
    { 0, 1, 2, 12, 11 },
    { 0, 1, 2, 14, 13 },
    { 0, 1, 2, 16, 15 },
    { 0, 1, 2, 18, 17 },
    { 0, 1, 2, 20, 19 },
    { 0, 1, 2, 22, 21 }
};

static const u16 cardFrameTimes[MemoryMatch::FRAME_COUNT] = { 8, 6, 4, 6, 24 };

// Where the cards lie, by level. The last one is dealt first.
static const MemoryMatch::Place places0[8] = {
    { 224, 136 }, { 160, 136 }, { 96, 136 }, { 32, 136 },
    { 224, 64 }, { 160, 64 }, { 96, 64 }, { 32, 64 }
};

static const MemoryMatch::Place places1[12] = {
    { 209, 160 }, { 155, 160 }, { 101, 160 }, { 47, 160 },
    { 209, 104 }, { 155, 104 }, { 101, 104 }, { 47, 104 },
    { 209, 48 }, { 155, 48 }, { 101, 48 }, { 47, 48 }
};

static const MemoryMatch::Place places2[16] = {
    { 176, 168 }, { 144, 168 }, { 112, 168 }, { 80, 168 },
    { 176, 120 }, { 144, 120 }, { 112, 120 }, { 80, 120 },
    { 176, 72 }, { 144, 72 }, { 112, 72 }, { 80, 72 },
    { 176, 24 }, { 144, 24 }, { 112, 24 }, { 80, 24 }
};

static const MemoryMatch::Place places3[20] = {
    { 192, 168 }, { 160, 168 }, { 128, 168 }, { 96, 168 }, { 64, 168 },
    { 192, 120 }, { 160, 120 }, { 128, 120 }, { 96, 120 }, { 64, 120 },
    { 192, 72 }, { 160, 72 }, { 128, 72 }, { 96, 72 }, { 64, 72 },
    { 192, 24 }, { 160, 24 }, { 128, 24 }, { 96, 24 }, { 64, 24 }
};

static const MemoryMatch::Place* const places[MemoryMatch::LEVEL_COUNT] = { places0, places1, places2, places3 };

// By level.
static const s32 columnCounts[MemoryMatch::LEVEL_COUNT] = { 4, 4, 4, 5 };
static const s32 rowCounts[MemoryMatch::LEVEL_COUNT] = { 2, 3, 4, 4 };
static const s32 cardCounts[MemoryMatch::LEVEL_COUNT] = { 8, 12, 16, 20 };
static const s32 shownCardCounts[MemoryMatch::LEVEL_COUNT] = { 0, 4, 8, 12 };

// How many cards there are after each row.
static const s32 cardsInRow1[MemoryMatch::LEVEL_COUNT] = { 4, 4, 4, 5 };
static const s32 cardsInRows2[MemoryMatch::LEVEL_COUNT] = { 8, 8, 8, 10 };
static const s32 cardsInRows3[MemoryMatch::LEVEL_COUNT] = { 0, 12, 12, 15 };
static const s32 cardsInRows4[MemoryMatch::LEVEL_COUNT] = { 0, 0, 16, 20 };

static const u32 memoryMatchArchives[] = {
    FS::Archive::ARCHIVE_CARD, FS::Archive::ARCHIVE_MG_LUIGI_MODEL, FS::Archive::ARCHIVE_END
};

GameProfile memoryMatchProfile = {
    MemoryMatch::create, SCENE_MEMORY_MATCH, SCENE_MEMORY_MATCH, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    memoryMatchArchives
};

const MemoryMatch::IndexFunction MemoryMatch::coinFunctions[COIN_STATE_COUNT] = {
    &MemoryMatch::updateCoinWaiting, &MemoryMatch::updateCoinFlying, &MemoryMatch::updateCoinThere
};

const MemoryMatch::StateFunction MemoryMatch::endFunctions[END_STEP_COUNT] = {
    &MemoryMatch::updateEndSequence, &MemoryMatch::updatePay, &MemoryMatch::updateTurnAll,
    &MemoryMatch::updateWaitForTouch
};

const MemoryMatch::StateFunction MemoryMatch::stateFunctions[STATE_COUNT] = {
    &MemoryMatch::updatePrepare, &MemoryMatch::updateDeal, &MemoryMatch::updatePlay, &MemoryMatch::updateEnd,
    &MemoryMatch::updateFinished
};

const MemoryMatch::IndexFunction MemoryMatch::cardFunctions[CARD_STATE_COUNT] = {
    &MemoryMatch::updateDealt, &MemoryMatch::updateThere, &MemoryMatch::updateHidden, &MemoryMatch::updateTurnUp,
    &MemoryMatch::updateOpen, &MemoryMatch::updateTurnDown, &MemoryMatch::updateSwept
};

const MemoryMatch::StateFunction MemoryMatch::dealFunctions[DEAL_STEP_COUNT] = {
    &MemoryMatch::updateShuffle, &MemoryMatch::updateRow1, &MemoryMatch::updateRow2, &MemoryMatch::updateRow3,
    &MemoryMatch::updateRow4, &MemoryMatch::updateShowCards, &MemoryMatch::updateHideCards,
    &MemoryMatch::updateWaitForHidden, &MemoryMatch::updateWaitForCards, &MemoryMatch::updateBringCoins
};

MemoryMatch::~MemoryMatch()
{
}

void MemoryMatch::drawTheStars()
{
    if (starsVisible)
        drawStars();
}

void MemoryMatch::drawHint()
{
    if (hint.visible)
        drawTouchHint(224, 160);
}

void MemoryMatch::updateHint()
{
    if (!hint.active)
        return;
    if (++hint.timer >= 20) {
        hint.timer = 0;
        hint.frame++;
        hint.frame &= 1;
    }
}

void MemoryMatch::showHint()
{
    hint.active = true;
    hint.visible = true;
    hint.x = FX32(236);
    hint.y = FX32(168);
    hint.timer = 0;
    hint.frame = 0;
}

void MemoryMatch::hideHint()
{
    hint.active = false;
    hint.visible = false;
}

// ---------------------------------------------------------------- coins

// These bring the player's coins from the counter to a row on the upper screen; nothing uses them.

void MemoryMatch::updateCoinThere(s32 index)
{
}

void MemoryMatch::updateCoinFlying(s32 index)
{
    FlyingCoin& coin = flyingCoins[index];
    s32 targetX = index * 16 + 12;
    coin.angle = Math::atan2(COIN_ROW_Y - (coin.y >> 12), targetX - (coin.x >> 12));
    coin.speed += FX32(0.125);
    coin.x += FX_Mul(FX_Cos(coin.angle), coin.speed);
    coin.y += FX_Mul(FX_Sin(coin.angle), coin.speed);
    s32 distanceX = targetX - (coin.x >> 12);
    s32 distanceY = COIN_ROW_Y - (coin.y >> 12);
    if (distanceX >= -3 && distanceX <= 3 && distanceY >= -3 && distanceY <= 3) {
        coin.x = targetX << 12;
        coin.y = COIN_ROW_Y << 12;
        coin.state = COIN_THERE;
    }
}

void MemoryMatch::updateCoinWaiting(s32 index)
{
    FlyingCoin& coin = flyingCoins[index];
    if (coin.delay != 0) {
        coin.delay--;
        if ((s16)coin.delay < 0)
            coin.delay = 0;
        return;
    }
    coin.x = FX32(12);
    coin.y = FX32(12);
    coin.visible = true;
    coin.state = COIN_FLIES;
    coin.speed = FX32(0.75);
}

void MemoryMatch::bringCoins()
{
    s32 count = getCoins();
    if (count >= 5)
        count = 5;                      // there is only room for three
    maxFalsePairs = count;
    for (s32 i = 0; i < count; i++) {
        flyingCoins[i].active = true;
        flyingCoins[i].state = COIN_WAITS;
        flyingCoins[i].delay = i * 16;
    }
}

// ---------------------------------------------------------------- the game

void MemoryMatch::checkEnd()
{
    if (pairsFound >= pairCount) {
        endTimer = 64;
        state = END;
        step = END_SEQUENCE;
        saveCoins(coins + REWARD, stars + 1);
    }
    if (falsePairs >= maxFalsePairs) {
        endTimer = 64;
        state = END;
        step = END_SEQUENCE;
        saveCoins(coins, stars - 1);
    }
}

void MemoryMatch::checkPair()
{
    if (chosenCount < 2)
        return;
    Card& first = cards[chosenCards[0]];
    Card& second = cards[chosenCards[1]];
    if (first.state != CARD_OPEN || second.state != CARD_OPEN)
        return;
    if (first.kind == second.kind) {
        first.inPlay = false;
        first.visible = false;
        second.inPlay = false;
        second.visible = false;
        Sound::playSFX(Sound::SFX_SYS_CORRECT_CHIME);
        Sound::playGameSFX(Sound::SFX_MGM_L_PAIR);
        pairsFound++;
        chosenCount = 0;
        return;
    }
    Sound::playSFX(Sound::SFX_SYS_BUZZER);
    Sound::playGameSFX(Sound::SFX_MGM_L_NOPAIR);
    falsePairs++;
    CoinBet::loseOne();
    if (falsePairs < maxFalsePairs) {
        first.state = CARD_TURNS_DOWN;
        second.state = CARD_TURNS_DOWN;
        chosenCount = 0;
    }
}

void MemoryMatch::drawCards()
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        const Card& card = cards[i];
        if (card.visible) {
            u16 picture = cardFrames[card.kind][card.frame];
            drawPictureOnLower(cardFramePictures[picture], card.x >> 12, card.y >> 12, -1, state != PLAY ? 1 : 0);
        }
    }
}

void MemoryMatch::updateCards()
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay)
            (this->*cardFunctions[cards[i].state])(i);
    }
}

void MemoryMatch::updateSwept(s32 index)
{
    Card& card = cards[index];
    card.x -= FX32(16);
    if (!card.pushing) {
        s32 columns = columnCounts[level];
        s32 column = index;
        while (column >= columns)
            column -= columns;
        if (column == 0) {              // there is none before it
            card.pushing = true;
            return;
        }
        for (s32 i = 1; i < column + 1; i++) {
            Card& next = cards[index - i];
            if (next.inPlay && (card.x - next.x) >> 12 <= 4) {
                card.pushing = true;
                next.state = CARD_SWEPT;
            }
        }
    }
    if (card.x >> 12 <= -24) {
        cards[index].inPlay = false;
        cards[index].visible = false;
    }
}

void MemoryMatch::updateTurnDown(s32 index)
{
    Card& card = cards[index];
    card.timer++;
    if (card.timer < (u8)cardFrameTimes[card.frame])
        return;
    card.timer = 0;
    card.frame--;
    if (card.frame == BACK)
        card.state = CARD_HIDDEN;
}

void MemoryMatch::updateOpen(s32 index)
{
}

void MemoryMatch::updateTurnUp(s32 index)
{
    Card& card = cards[index];
    card.timer++;
    if (card.timer < (u8)cardFrameTimes[card.frame])
        return;
    card.timer = 0;
    card.frame++;
    if (card.frame > FRONT) {
        card.frame = FRONT;
        card.state = CARD_OPEN;
    }
}

void MemoryMatch::updateHidden(s32 index)
{
    if (chosenCount >= 2)
        return;
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch))
        return;
    Card& card = cards[index];
    s32 distanceX = touch.x - (card.x >> 12);
    s32 distanceY = touch.y - (card.y >> 12);
    if (distanceX < -16 || distanceX > 16 || distanceY < -22 || distanceY > 22)
        return;
    chosenKinds[chosenCount] = card.kind;
    chosenCards[chosenCount] = index;
    chosenCount++;
    card.state = CARD_TURNS_UP;
    Sound::playSFXAt(Sound::SFX_MGM_C_TURN, card.x);
    if (coinsSaved == 0) {
        coinsSaved++;
        saveCoins(coins, stars);
    }
}

void MemoryMatch::updateThere(s32 index)
{
}

void MemoryMatch::updateDealt(s32 index)
{
    Card& card = cards[index];
    const Place& place = places[level][index];
    s32 distanceX = place.x - (card.x >> 12);
    s32 distanceY = place.y - (card.y >> 12);
    card.angle = Math::atan2(distanceY, distanceX);
    card.x += FX_Mul(FX_Cos(card.angle), card.speed);
    card.y += FX_Mul(FX_Sin(card.angle), card.speed);
    if (distanceX >= -6 && distanceX <= 6 && distanceY >= -6 && distanceY <= 6) {
        card.x = place.x << 12;
        card.y = place.y << 12;
        card.state = CARD_THERE;
    }
}

// ---------------------------------------------------------------- after the game

void MemoryMatch::updateWaitForTouch()
{
    updateCards();
    updateHint();
    if (timer != 0) {
        timer--;
        return;
    }
    if (!Touch::isPressed(Touch::consoles[Touch::localConsoleID]))
        return;
    Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    if (coins == 0) {
        for (s32 row = 0; row < rowCounts[level]; row++) {
            s32 last = NO_CARD;
            for (s32 column = 0; column < columnCounts[level]; column++) {
                if (cards[row * columnCounts[level] + column].inPlay)
                    last = row * columnCounts[level] + column;
            }
            if (last != NO_CARD)
                cards[last].state = CARD_SWEPT;
        }
        starsVisible = false;
    }
    hideHint();
    state = FINISHED;
}

void MemoryMatch::updateTurnAll()
{
    if (timer != 0) {
        timer--;
        return;
    }
    if (pairsFound >= pairCount) {
        state = FINISHED;
        timer = 0;
        return;
    }
    s32 count = 0;
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay && cards[i].state == CARD_HIDDEN) {
            cards[i].state = CARD_TURNS_UP;
            count++;
        }
    }
    if (count <= 2)
        Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ALL1);
    else
        Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ALL2);
    step = WAIT_FOR_TOUCH;
    showHint();
    timer = 32;
}

void MemoryMatch::updatePay()
{
    if (timer != 0) {
        timer--;
        if (timer == 0 && pairsFound >= pairCount)
            CoinBet::win(REWARD);
        return;
    }
    if (CoinBet::state == CoinBet::DONE) {
        timer = 0;
        step = TURN_ALL;
    }
}

void MemoryMatch::updateEndSequence()
{
    if (endTimer != 0) {
        endTimer--;
        if ((s16)endTimer > 0)
            return;
        endTimer = 0;
        if (pairsFound >= pairCount) {
            if (falsePairs == 0)
                EndSequence::setPerfect();
            startEndSequence(EndSequence::WIN);
            addStar();
            setPoints(getStars());
            luigi.win();
            return;
        }
        startEndSequence(EndSequence::LOSE);
        removeStar();
        luigi.lose();
        return;
    }
    hidePauseHint();                    // and waits for Luigi: isEndingDone()
    timer = 16;
}

// ---------------------------------------------------------------- before the game

void MemoryMatch::updateBringCoins()
{
    if (timer != 0) {
        timer--;
        if ((s16)timer <= 0)
            bringCoins();
        return;
    }
    for (s32 i = 0; i < MAX_CARDS; i++)
        cards[i].state = CARD_HIDDEN;
    step = 0;
    state = PLAY;
}

inline bool MemoryMatch::areAllCardsThere() const
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay && cards[i].state != CARD_THERE)
            return false;
    }
    return true;
}

void MemoryMatch::updateWaitForCards()
{
    if (!areAllCardsThere())
        return;
    for (s32 i = 0; i < MAX_CARDS; i++)
        cards[i].state = CARD_HIDDEN;
    step = 0;
    state = PLAY;
}

void MemoryMatch::updateWaitForHidden()
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay && cards[i].state == CARD_HIDDEN)
            cards[i].state = CARD_THERE;
    }
    if (areAllCardsThere())
        step = WAIT_FOR_CARDS;
}

void MemoryMatch::updateHideCards()
{
    if (showTimer != 0) {
        showTimer--;
        return;
    }
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay && cards[i].state == CARD_OPEN)
            cards[i].state = CARD_TURNS_DOWN;
    }
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay && cards[i].state != CARD_THERE && cards[i].state != CARD_TURNS_DOWN)
            return;
    }
    step = WAIT_FOR_HIDDEN;
}

void MemoryMatch::updateShowCards()
{
    s32 left = 0;
    s32 turned = 0;
    s32 count = 4;
    if (level == 0) {
        step = WAIT_FOR_CARDS;
        return;
    }
    if (level == 2)
        count = 8;
    else if (level == 3)
        count = 12;
    for (s32 i = 0; i < count; i++) {
        if (shownCards[i] == NO_CARD)
            continue;
        Card& card = cards[shownCards[i]];
        if (!card.inPlay) {
            shownCards[i] = NO_CARD;
        } else if (card.state == CARD_THERE) {
            card.state = CARD_TURNS_UP;
            shownCards[i] = NO_CARD;
            turned++;
        }
        left++;
    }
    if (turned == 1)
        Sound::playGameSFX(Sound::SFX_MGM_C_TURN_LS);
    else if (turned == 2)
        Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ALL1);
    else if (turned >= 3)
        Sound::playGameSFX(Sound::SFX_MGM_C_TURN_ALL2);
    if (left == 0) {
        step = HIDE_CARDS;
        showTimer = level * 20 + SHOWN_CARD_FRAMES;
    }
}

inline void MemoryMatch::dealNextCard()
{
    cards[pairCount * 2 - 1 - cardsInPlay].inPlay = true;
    cardsInPlay++;
}

// Each time Luigi has dealt a card on the upper screen, a row of them comes flying, one every frame.

void MemoryMatch::updateRow4()
{
    if (dealtCards < 4)
        return;
    dealNextCard();
    if (cardsInPlay >= cardsInRows4[level])
        step = SHOW_CARDS;
}

void MemoryMatch::updateRow3()
{
    if (dealtCards < 3)
        return;
    dealNextCard();
    if (cardsInPlay < cardsInRows3[level])
        return;
    if (level == 1)
        step = SHOW_CARDS;
    else
        step = DEAL_ROW_4;
}

void MemoryMatch::updateRow2()
{
    if (dealtCards < 2)
        return;
    dealNextCard();
    if (cardsInPlay < cardsInRows2[level])
        return;
    step = DEAL_ROW_3;
    if (level == 0)
        step = SHOW_CARDS;
}

void MemoryMatch::updateRow1()
{
    if (dealtCards < 1)
        return;
    dealNextCard();
    if (cardsInPlay >= cardsInRow1[level])
        step = DEAL_ROW_2;
}

void MemoryMatch::updateShuffle()
{
    dealtCards = 0;
    cardsInPlay = 0;
    if (level == 0)
        luigi.shuffle(4, 2, &dealtCards);
    else if (level == 1)
        luigi.shuffle(4, 3, &dealtCards);
    else
        luigi.shuffle(4, 4, &dealtCards);
    luigi.unk2EA = 1;
    step = DEAL_ROW_1;
    showPauseHint();
}

// Two of each kind, the first ones of CardKind.
inline void MemoryMatch::chooseKinds(s32 count, s32 kinds)
{
    for (s32 i = 0; i < count; i++) {
        u32 kind;
        do {
            kind = getRandomBelow(kinds) + FLOWER;
        } while (kindCounts[kind] >= 2);
        cards[i].kind = kind;
        kindCounts[kind]++;
    }
}

inline void MemoryMatch::placeCards(s32 count)
{
    for (s32 i = 0; i < count; i++) {
        cards[i].x = DECK_X;
        cards[i].y = DECK_Y;
        cards[i].speed = FX32(8);
        cards[i].visible = true;
        cards[i].state = CARD_DEALT;
    }
}

void MemoryMatch::prepareCards()
{
    for (s32 i = 0; i < KIND_COUNT; i++)
        kindCounts[i] = 0;
    for (s32 i = 0; i < MAX_SHOWN_CARDS; i++)
        shownCards[i] = NO_CARD;
    switch (level) {
    case 0:
        chooseKinds(8, 4);
        placeCards(8);
        break;
    case 1:
        chooseKinds(12, 6);
        placeCards(12);
        chooseShownCards();
        break;
    case 2:
        chooseKinds(16, 8);
        placeCards(16);
        chooseShownCards();
        break;
    default:
        chooseKinds(20, 10);
        placeCards(20);
        chooseShownCards();
        break;
    }
}

void MemoryMatch::chooseShownCards()
{
    s32 count = shownCardCounts[level];
    s32 cardCount = cardCounts[level];
    for (s32 i = 0; i < count; i++) {
        u32 card = getRandomBelow(cardCount);
        while (i != 0) {
            s32 same = 0;
            for (s32 j = 0; j < i; j++) {
                if (card == shownCards[j]) {
                    same++;
                    break;
                }
            }
            if (same == 0)
                break;
            card = getRandomBelow(cardCount);
        }
        shownCards[i] = card;
    }
}

void MemoryMatch::reset()
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        cards[i].x = 0;
        cards[i].y = 0;
        cards[i].speed = 0;
        cards[i].angle = 0;
        cards[i].timer = 0;
        cards[i].kind = NO_KIND;
        cards[i].unk11 = 0;
        cards[i].visible = false;
        cards[i].inPlay = false;
        cards[i].state = CARD_DEALT;
        cards[i].frame = BACK;
        cards[i].pushing = false;
    }
    for (s32 i = 0; i < 3; i++) {
        flyingCoins[i].x = 0;
        flyingCoins[i].y = 0;
        flyingCoins[i].speed = 0;
        flyingCoins[i].delay = 0;
        flyingCoins[i].angle = 0;
        flyingCoins[i].active = false;
        flyingCoins[i].visible = false;
        flyingCoins[i].state = COIN_WAITS;
    }
    hint.active = false;
    hint.visible = false;
    hint.frame = 0;
    state = PREPARE;
    step = 0;
    unk3384 = 0;
    timer = 0;
    endTimer = 0;
    pairsFound = 0;
    chosenCount = 0;
    unk33AF = 0;
    falsePairs = 0;
    for (s32 i = 0; i < 2; i++) {
        chosenKinds[i] = NO_KIND;
        chosenCards[i] = 0;
    }
    for (s32 i = 0; i < KIND_COUNT; i++)
        kindCounts[i] = 0;
    starsVisible = true;
    coinsSaved = 0;
}

// ---------------------------------------------------------------- states

void MemoryMatch::updateFinished()
{
    updateCards();
    if (timer != 0)
        timer--;
}

void MemoryMatch::updateEnd()
{
    (this->*endFunctions[step])();
}

void MemoryMatch::updatePlay()
{
    updateCards();
    checkPair();
    checkEnd();
}

void MemoryMatch::updateDeal()
{
    (this->*dealFunctions[step])();
    updateCards();
}

void MemoryMatch::updatePrepare()
{
    chooseLevel();
    prepareCards();
    removeBanners(Banner::ALL_KINDS);
    luigi.wait();
    state = DEAL;
}

void MemoryMatch::chooseLevel()
{
    if (stars >= 15)
        level = 3;
    else if (stars >= 10)
        level = 2;
    else
        level = stars >= 5;
    switch (level) {
    case 0:
        pairCount = 4;
        break;
    case 1:
        pairCount = 6;
        break;
    case 2:
        pairCount = 8;
        break;
    case 3:
        pairCount = 10;
        break;
    }
}

void MemoryMatch::onShuffle()
{
    CoinBet::raise(maxFalsePairs);
}

bool MemoryMatch::isEndingDone(s32)
{
    if (state == END && step == END_SEQUENCE) {
        if (!luigi.isWaiting())
            return false;
        step = PAY;
        removeBanners(Banner::ALL_KINDS);
    }
    return state == FINISHED;
}

void MemoryMatch::restart(s32)
{
    reset();
    state = PREPARE;
    s32 count = getCoins();
    if (count >= MAX_FALSE_PAIRS)
        count = MAX_FALSE_PAIRS;
    CoinBet::reset();
    CoinBet::showsChange = true;
    maxFalsePairs = count;
}

s32 MemoryMatch::onRender()
{
    CasinoLuigi::setupCamera(&camera);
    drawCoins(12, 12, ON_LOWER);
    CoinBet::draw();
    drawTheStars();
    drawHint();
    drawCards();
    luigi.draw();
    return 1;
}

s32 MemoryMatch::onUpdate()
{
    (this->*stateFunctions[state])();
    CoinBet::update();
    luigi.update();
    return 1;
}

s32 MemoryMatch::onCreate()
{
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    loadCasinoBackground();
    void* tiles = FS::loadExtFile(FILE_CARD_TILES);
    u16* palette = (u16*)FS::loadExtFile(FILE_CARD_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, 0x100);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, 0x100);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    reset();
    CasinoLuigi::setupCamera(&camera);
    if (!luigi.create())
        return 0;
    coins = getSavedCoins();
    shownCoins = coins;
    stars = getSavedStars();
    CoinBet::reset();
    CoinBet::showsChange = true;
    maxFalsePairs = MAX_FALSE_PAIRS;
    setScreenGap(32);
    EndSequence::moveTextsUp();
    return 1;
}

Object* MemoryMatch::create()
{
    return new MemoryMatch;
}

}
