// ov129
#include "Minigame/Games/VersusMemoryMatch.hpp"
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

#define DECK_X FX32(128)
#define DECK_Y -FX32(128)

const u32 VersusMemoryMatch::archives[] = { 0x12, 0xE, 0xD, 0x2F };
GameProfile versusMemoryMatchProfile = {
    VersusMemoryMatch::create, SCENE_VS_MEMORY_MATCH, SCENE_VS_MEMORY_MATCH, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    VersusMemoryMatch::archives
};

GXOamAttr* VersusMemoryMatch::cardFramePictures[] = {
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
    cardPictures[21], cardPictures[22]
};

const u16 VersusMemoryMatch::cardFrames[KIND_COUNT][FRAME_COUNT] = {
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

const u16 VersusMemoryMatch::cardFrameTimes[FRAME_COUNT + 1] = { 8, 6, 4, 6, 24, 24 };

const VersusMemoryMatch::Place VersusMemoryMatch::places0[16] = {
    { 80, 168 }, { 112, 168 }, { 144, 168 }, { 176, 168 },
    { 80, 120 }, { 112, 120 }, { 144, 120 }, { 176, 120 },
    { 80, 72 }, { 112, 72 }, { 144, 72 }, { 176, 72 },
    { 80, 24 }, { 112, 24 }, { 144, 24 }, { 176, 24 }
};

const VersusMemoryMatch::Place VersusMemoryMatch::places1[18] = {
    { 48, 144 }, { 80, 144 }, { 112, 144 }, { 144, 144 }, { 176, 144 }, { 208, 144 },
    { 48, 96 }, { 80, 96 }, { 112, 96 }, { 144, 96 }, { 176, 96 }, { 208, 96 },
    { 48, 48 }, { 80, 48 }, { 112, 48 }, { 144, 48 }, { 176, 48 }, { 208, 48 }
};

const VersusMemoryMatch::Place VersusMemoryMatch::places2[20] = {
    { 64, 168 }, { 96, 168 }, { 128, 168 }, { 160, 168 }, { 192, 168 },
    { 64, 120 }, { 96, 120 }, { 128, 120 }, { 160, 120 }, { 192, 120 },
    { 64, 72 }, { 96, 72 }, { 128, 72 }, { 160, 72 }, { 192, 72 },
    { 64, 24 }, { 96, 24 }, { 128, 24 }, { 160, 24 }, { 192, 24 }
};

const VersusMemoryMatch::Place* const VersusMemoryMatch::places[LEVEL_COUNT] = { places0, places1, places2 };

const s32 VersusMemoryMatch::cardsInRows3[LEVEL_COUNT] = { 12, 18, 15 };
const s32 VersusMemoryMatch::cardsInRows4[LEVEL_COUNT] = { 16, 18, 20 };
const s32 VersusMemoryMatch::columnCounts[LEVEL_COUNT] = { 4, 6, 5 };
const s32 VersusMemoryMatch::cardsInRow1[LEVEL_COUNT] = { 4, 6, 5 };
const s32 VersusMemoryMatch::cardsInRows2[LEVEL_COUNT] = { 8, 12, 10 };

const VersusMemoryMatch::StateFunction VersusMemoryMatch::endFunctions[END_STEP_COUNT] = {
    &VersusMemoryMatch::updateEndSequence, &VersusMemoryMatch::updateEndDone
};

const VersusMemoryMatch::StateFunction VersusMemoryMatch::stateFunctions[STATE_COUNT] = {
    &VersusMemoryMatch::updatePrepare, &VersusMemoryMatch::updateDeal, &VersusMemoryMatch::updatePlay,
    &VersusMemoryMatch::updateEnd, &VersusMemoryMatch::updateFinished
};

const VersusMemoryMatch::StateFunction VersusMemoryMatch::dealFunctions[DEAL_STEP_COUNT] = {
    &VersusMemoryMatch::updateShuffle, &VersusMemoryMatch::updateRow1, &VersusMemoryMatch::updateRow2,
    &VersusMemoryMatch::updateRow3, &VersusMemoryMatch::updateRow4, &VersusMemoryMatch::updateWaitForCards
};

const VersusMemoryMatch::IndexFunction VersusMemoryMatch::cardFunctions[CARD_STATE_COUNT] = {
    &VersusMemoryMatch::updateDealt, &VersusMemoryMatch::updateThere, &VersusMemoryMatch::updateHidden,
    &VersusMemoryMatch::updateTurnUp, &VersusMemoryMatch::updateOpen, &VersusMemoryMatch::updateTurnDown,
    &VersusMemoryMatch::updateSwept
};

VersusMemoryMatch::~VersusMemoryMatch()
{
}

// ---------------------------------------------------------------- the game

void VersusMemoryMatch::checkEnd()
{
    if (pairsFound < pairCount)
        return;
    endTimer = 64;
    state = END;
    step = END_SEQUENCE;
    removeBanners(Banner::ALL_KINDS);
    scoreboard.stopNameBlinking(ALL_PLAYERS);
    scoreboard.startFall(FX32(192));
    Sound::lowerMusic();
}

inline void VersusMemoryMatch::startTurn()
{
    scoreboard.startNameBlinking(currentPlayer);
    showBanner(Banner::TURN + currentPlayer, 128, 176, ON_UPPER, OWN_PRIORITY, Banner::FROM_RIGHT);
}

void VersusMemoryMatch::checkPair()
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
        VersusScoreboard::addPlayerScore(first.player, PAIR_POINTS);
        return;
    }
    chosenCount = 0;
    Sound::playSFX(Sound::SFX_SYS_BUZZER);
    Sound::playGameSFX(Sound::SFX_MGM_L_NOPAIR);
    first.state = CARD_TURNS_DOWN;
    second.state = CARD_TURNS_DOWN;
    scoreboard.stopNameBlinking(currentPlayer);
    removeBanners(Banner::TURN + currentPlayer);
    do {
        currentPlayer++;
        if (currentPlayer >= 4)
            currentPlayer = 0;
    } while (!(Net::consoleStates[currentPlayer] & Net::CONSOLE_PAIRED));
    startTurn();
}

void VersusMemoryMatch::drawCards()
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        const Card& card = cards[i];
        if (card.visible) {
            u16 picture = cardFrames[card.kind][card.frame];
            drawPictureOnLower(cardFramePictures[picture], card.x >> 12, card.y >> 12, -1, state != PLAY ? 1 : 0);
        }
    }
}

void VersusMemoryMatch::updateCards()
{
    touched[0] = touched[1] = touched[2] = touched[3] = false;
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay)
            (this->*cardFunctions[cards[i].state])(i);
    }
}

void VersusMemoryMatch::updateSwept(s32 index)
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

void VersusMemoryMatch::updateTurnDown(s32 index)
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

void VersusMemoryMatch::updateOpen(s32 index)
{
}

void VersusMemoryMatch::updateTurnUp(s32 index)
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
        if (state != END)
            cursors.disable(currentPlayer);
    }
}

void VersusMemoryMatch::updateHidden(s32 index)
{
    if (chosenCount >= 2)
        return;
    for (s32 i = 0; i < 4; i++) {
        if (i != currentPlayer)
            continue;
        const Touch::State& touch = Touch::consoles[i];
        if (!Touch::isPressed(touch) || touched[i])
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
        card.player = i;
        Sound::playSFXAt(Sound::SFX_MGM_C_TURN, card.x);
        cursors.setPosition(i, touch.x, touch.y);
        touched[i]++;
        return;
    }
}

void VersusMemoryMatch::updateThere(s32 index)
{
}

void VersusMemoryMatch::updateDealt(s32 index)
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

void VersusMemoryMatch::updateEndDone()
{
}

void VersusMemoryMatch::updateEndSequence()
{
    if (endTimer != 0) {
        endTimer--;
        if ((s16)endTimer > 0)
            return;
        endTimer = 0;
        s32 player = Net::localAid;
        if (scoreboard.isDraw()) {
            startEndSequence(VersusEndSequence::DRAW);
            luigi.win();
            return;
        }
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(player));
        if (VersusScoreboard::getPlayerPlace(player) != 0)
            luigi.lose();
        else
            luigi.win();
        return;
    }
    step++;
}

// ---------------------------------------------------------------- before the game

inline bool VersusMemoryMatch::areAllCardsThere() const
{
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (cards[i].inPlay && cards[i].state != CARD_THERE)
            return false;
    }
    return true;
}

void VersusMemoryMatch::updateWaitForCards()
{
    if (!areAllCardsThere())
        return;
    for (s32 i = 0; i < MAX_CARDS; i++)
        cards[i].state = CARD_HIDDEN;
    step = 0;
    state = PLAY;
    startTurn();
}

inline void VersusMemoryMatch::dealNextCard()
{
    cards[pairCount * 2 - 1 - cardsInPlay].inPlay = true;
    cardsInPlay++;
}

// Each time Luigi has dealt a card on the upper screen, a row of them comes flying, one every frame.

void VersusMemoryMatch::updateRow4()
{
    if (dealtCards < 4)
        return;
    dealNextCard();
    if (cardsInPlay >= cardsInRows4[level])
        step = WAIT_FOR_CARDS;
}

void VersusMemoryMatch::updateRow3()
{
    if (dealtCards < 3)
        return;
    dealNextCard();
    if (cardsInPlay < cardsInRows3[level])
        return;
    if (level == 1)
        step = WAIT_FOR_CARDS;
    else
        step = DEAL_ROW_4;
}

void VersusMemoryMatch::updateRow2()
{
    if (dealtCards < 2)
        return;
    dealNextCard();
    if (cardsInPlay >= cardsInRows2[level])
        step = DEAL_ROW_3;
}

void VersusMemoryMatch::updateRow1()
{
    if (dealtCards < 1)
        return;
    dealNextCard();
    if (cardsInPlay >= cardsInRow1[level])
        step = DEAL_ROW_2;
}

void VersusMemoryMatch::updateShuffle()
{
    if (!starterRoulette.isDone())
        return;
    dealtCards = 0;
    cardsInPlay = 0;
    if (level == 1)
        luigi.shuffle(4, 3, &dealtCards);
    else
        luigi.shuffle(4, 4, &dealtCards);
    luigi.unk2EA = 1;
    step = DEAL_ROW_1;
}

// Two of each kind, the first ones of CardKind.
inline void VersusMemoryMatch::chooseKinds(s32 count, s32 kinds)
{
    for (s32 i = 0; i < count; i++) {
        u32 kind;
        do {
            kind = getSharedRandomBelow(kinds) + 1;
        } while (kindCounts[kind] >= 2);
        cards[i].kind = kind;
        kindCounts[kind]++;
    }
}

inline void VersusMemoryMatch::placeCards(s32 count)
{
    for (s32 i = 0; i < count; i++) {
        cards[i].x = DECK_X;
        cards[i].y = DECK_Y;
        cards[i].speed = FX32(8);
        cards[i].visible = true;
        cards[i].state = CARD_DEALT;
    }
}

void VersusMemoryMatch::prepareCards()
{
    for (s32 i = 0; i < KIND_COUNT; i++)
        kindCounts[i] = 0;
    for (s32 i = 0; i < (s32)sizeof(shownCards); i++)
        shownCards[i] = NO_CARD;
    switch (level) {
    case 0:
        chooseKinds(16, 8);
        placeCards(16);
        break;
    case 1:
        chooseKinds(18, 9);
        placeCards(18);
        break;
    default:
        chooseKinds(20, 10);
        placeCards(20);
        break;
    }
}

void VersusMemoryMatch::reset()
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
        flyingCoins[i].state = 0;
    }
    hint.active = false;
    hint.visible = false;
    hint.frame = 0;
    state = PREPARE;
    step = 0;
    unk1074 = 0;
    timer = 0;
    endTimer = 0;
    pairsFound = 0;
    chosenCount = 0;
    unk109F = 0;
    for (s32 i = 0; i < 2; i++) {
        chosenKinds[i] = NO_KIND;
        chosenCards[i] = 0;
    }
    for (s32 i = 0; i < KIND_COUNT; i++)
        kindCounts[i] = 0;
    currentPlayer = firstPlayer;
}

// ---------------------------------------------------------------- states

void VersusMemoryMatch::updateFinished()
{
    updateCards();
    if (timer != 0)
        timer--;
}

void VersusMemoryMatch::updateEnd()
{
    (this->*endFunctions[step])();
}

void VersusMemoryMatch::updatePlay()
{
    updateCards();
    checkPair();
    checkEnd();
}

void VersusMemoryMatch::updateDeal()
{
    (this->*dealFunctions[step])();
    updateCards();
}

void VersusMemoryMatch::updatePrepare()
{
    chooseLevel();
    prepareCards();
    removeBanners(Banner::ALL_KINDS);
    luigi.wait();
    state = DEAL;
    starterRoulette.start(firstPlayer);
}

void VersusMemoryMatch::chooseLevel()
{
    level = 2;
    pairCount = 10;
}

void VersusMemoryMatch::restart(s32)
{
    reset();
    scoreboard.resetScores();
    state = PREPARE;
}

s32 VersusMemoryMatch::onRender()
{
    starterRoulette.draw();
    CasinoLuigi::setupCamera(&camera);
    scoreboard.draw();
    cursors.draw();
    drawCards();
    luigi.draw();
    return 1;
}

s32 VersusMemoryMatch::onUpdate()
{
    starterRoulette.update();
    (this->*stateFunctions[state])();
    scoreboard.update();
    cursors.update();
    luigi.update();
    return 1;
}

s32 VersusMemoryMatch::onCreate()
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
    scoreboard.setup();
    cursors.init();
    CasinoLuigi::setupCamera(&camera);
    if (!luigi.create())
        return 0;
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
    bannerSpeed = 8;
    return 1;
}

Object* VersusMemoryMatch::create()
{
    return new VersusMemoryMatch;
}

}
