// ov129
#include "Minigame/Games/VersusPicturePoker.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_HAND_LIST_PALETTE 0xCD05           // the hands and what they pay, on the upper screen
#define FILE_HAND_LIST 0xCD06                   // screen data
#define FILE_HAND_LIST_TILES 0xCD13
#define FILE_DRAW_BUTTON_TILES 0xCD0A           // the first of four: "Hold" and "Draw"
#define FILE_FOLD_BUTTON_TILES 0xCD0E           // "Hold" and "Fold", in Japanese

#define BUTTON_FILE_COUNT 4
#define BUTTON_TILES (GXS_VRAM_OBJ + 0x3000)
#define BUTTON_TILES_SIZE 0x400                 // of each file

#define SCREEN_GAP 16
#define FIRST_COINS 30
#define CARDS_PER_PICTURE 5

#define DEAL_TIME 120                           // frames, like all that follow
#define SHOW_TIME 60                            // the open cards
#define RATING_TIME 120                         // the names of the hands
#define PAYING_TIME 120
#define END_TIME 64

s32 VersusPicturePoker::unk02121D98;
s32 VersusPicturePoker::turn;

s32 VersusPicturePoker::onDestroy()
{
    return 1;
}

s32 VersusPicturePoker::onRender()
{
    static const s32 firstRows[] = { 0, -64, -128 };            // for two to four players
    static const s32 rowHeights[] = { 0, 64, 64 };

    roulette.draw();
    if (roundVisible)
        drawRound(round, 237, 17, ON_BOTH, OWN_PRIORITY);
    CasinoLuigi::setupCamera(&camera);

    s32 row = firstRows[Net::connectedConsoleCount - 2];
    s32 rowHeight = rowHeights[Net::connectedConsoleCount - 2];
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED) || !gainVisible[i])
            continue;
        s32 gain = gains[i];
        const GXOamAttr* sign = pictures[YELLOW_PLUS];
        if (gain < 0) {
            gain = -gain;
            sign = pictures[YELLOW_MINUS];
        }
        s32 x;
        s32 y;
        s32 side;
        if (i == Net::localAid) {
            x = 144;
            y = 96;
            side = ON_LOWER;
        } else {
            purses[i].getCoinsPosition();       // not used
            x = 232;
            y = row + 160;
            side = ON_UPPER;
            row += rowHeight;
            if (gain < 10 && gain > -10)
                x += 16;
        }
        drawNumber(x, y, gain, side, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_DIGITS);
        drawSpriteOn(sign, x - 16, y, side, OWN_PRIORITY);
        drawCoin(x - 32, y, side, OWN_PRIORITY);
    }

    drawButton();
    flyingCoins.draw();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && (visiblePlanes & GX_PLANE_BG3 || purses[i].side != ON_UPPER))
            purses[i].draw();
    }

    // The first ones to be drawn are in front.
    u8 player = getTurnPlayer();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && player == i) {
            hands[i].draw();
            break;
        }
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && player != i)
            hands[i].draw();
    }
    luigi.draw();
    return 1;
}

// ---------------------------------------------------------------- the end of the game

inline bool VersusPicturePoker::hasMostCoins(s32 player)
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

inline void VersusPicturePoker::showLuigi()
{
    if (visiblePlanes & GX_PLANE_BG3) {
        visiblePlanes &= ~GX_PLANE_BG3;
        visiblePlanes |= GX_PLANE_BG0;
    }
}

inline void VersusPicturePoker::showTable()
{
    if (!(visiblePlanes & GX_PLANE_BG3)) {
        visiblePlanes |= GX_PLANE_BG3;
        visiblePlanes &= ~GX_PLANE_BG0;
    }
}

void VersusPicturePoker::updateEnd()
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

void VersusPicturePoker::startEnd()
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

    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        gainVisible[i] = false;
        gains[i] = 0;
    }
    timer = END_TIME;
    updateFunction = &VersusPicturePoker::updateEnd;
}

void VersusPicturePoker::updatePursesUp()
{
    if (Purse::move(purses))
        startEnd();
}

void VersusPicturePoker::startPursesUp()
{
    static fx32 pokerEndX[] = { FX32(22), FX32(86), FX32(150), FX32(214) };

    roundVisible = false;
    removeBanners(Banner::ALL_KINDS);
    winningPictures = 0;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            purses[i].moveTo(Vec2(pokerEndX[i], FX32(8)));
    }
    Sound::lowerMusic();
    updateFunction = &VersusPicturePoker::updatePursesUp;
}

// ---------------------------------------------------------------- the end of a round

void VersusPicturePoker::updateNothing()
{
}

void VersusPicturePoker::endRound()
{
    updateFunction = &VersusPicturePoker::updateNothing;
}

void VersusPicturePoker::updatePaying()
{
    if (Math::step<s16>(timer, 0, 1)) {
        if (Purse::payWinners(purses, coinDelay, slideDelay))
            endRound();
    }
    if (timer == 1) {
        winningPictures = 0;
        for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
            if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
                hands[i].leave();
        }
    }
}

void VersusPicturePoker::startPaying()
{
    timer = PAYING_TIME;
    coinDelay = 30;
    slideDelay = 60;
    updateFunction = &VersusPicturePoker::updatePaying;
}

// Finds out who has won. A hand without a pair always loses; if nobody has one, the last player wins, but no coins.
void VersusPicturePoker::updateRating()
{
    static const s16 handValues[RANK_COUNT] = { 0, 2, 3, 4, 8, 10, 16 };        // coins from each loser

    if (!Math::step<s16>(timer, 0, 1))
        return;

    s32 won[Touch::CONSOLE_COUNT] = { true, true, true, true };
    s32 winnerCount = Net::connectedConsoleCount;
    s32 loserCount = 0;
    u8 winnerRank = JUNK;
    bool draw = true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            hands[i].lost = false;
    }
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (hands[i].folded) {
            draw = false;
            won[i] = false;
            winnerCount--;
            loserCount++;
            continue;
        }
        for (s32 j = 0; j < Touch::CONSOLE_COUNT; j++) {
            if (!(Net::consoleStates[j] & Net::CONSOLE_PAIRED) || i == j || hands[j].folded || hands[j].lost)
                continue;
            if (hands[i].compare(hands[j]) == -1 || hands[i].rank == JUNK) {
                won[i] = false;
                draw = false;
                winnerCount--;
                loserCount++;
                if (hands[j].rank > winnerRank)
                    winnerRank = hands[j].rank;
                hands[i].lost = true;
                break;
            }
        }
    }

    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && won[i]) {
            winningPictures = hands[i].getWinningPictures();
            break;
        }
    }
    if (draw) {
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_DRAW);
    } else if (won[Net::localAid]) {
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_WIN);
        luigi.win();
    } else {
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_BAD);
        luigi.lose();
    }
    startEndSequence(VersusEndSequence::NEXT_ROUND);

    s16 value = handValues[winnerRank];
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        Bettor::winners[i] = won[i];
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && !draw && !won[i]) {
            for (s32 j = 0; j < Touch::CONSOLE_COUNT; j++) {
                if (Net::consoleStates[j] & Net::CONSOLE_PAIRED && won[j])
                    purses[i].addToBet(value);
            }
        }
    }
    s16 loss = -(value * winnerCount);
    s16 gain = value * loserCount;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED) {
            gainVisible[i] = true;
            gains[i] = won[i] ? gain : loss;
        }
    }
    startPaying();
}

void VersusPicturePoker::startRating()
{
    unk1F10 = true;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        s32 x = (hands[i].position.x >> 12) + 128;
        s32 y = (hands[i].position.y >> 12) + 120;
        if (i != Net::localAid)
            y += 64;
        showBanner(Banner::JUNK + hands[i].rate(), x, y, hands[i].side, OWN_PRIORITY, Banner::FROM_RIGHT);
    }
    timer = RATING_TIME;
    updateFunction = &VersusPicturePoker::updateRating;
}

void VersusPicturePoker::updateShowing()
{
    if (Math::step<s16>(timer, 0, 1))
        startRating();
}

void VersusPicturePoker::startShowing()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && i != Net::localAid)
            hands[i].show();
    }
    Sound::playGameSFX(Sound::SFX_MGM_C_TURN_POKER);
    timer = SHOW_TIME;
    updateFunction = &VersusPicturePoker::updateShowing;
}

void VersusPicturePoker::updateSorting()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && !hands[i].areAll(Card::SORTED))
            return;
    }
    startShowing();
}

void VersusPicturePoker::startSorting()
{
    bool moving = false;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && hands[i].sort())
            moving = true;
    }
    if (moving)
        Sound::playGameSFX(Sound::SFX_MGM_C_SORT);
    updateFunction = &VersusPicturePoker::updateSorting;
}

void VersusPicturePoker::updateShowdown()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (hands[i].position != hands[i].target)
            return;
    }
    startSorting();
}

void VersusPicturePoker::startShowdown()
{
    playedRounds++;
    updateFunction = &VersusPicturePoker::updateShowdown;
}

// ---------------------------------------------------------------- the turns

void VersusPicturePoker::updateTurnsOver()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && hands[i].target != hands[i].position)
            return;
    }
    turn = 0;
    startShowdown();
}

void VersusPicturePoker::startTurnsOver()
{
    unk1F10 = false;
    visiblePlanes &= ~GX_PLANE_BG2;
    updateFunction = &VersusPicturePoker::updateTurnsOver;
}

void VersusPicturePoker::updateExchange()
{
    u8 player = getTurnPlayer();
    if (Net::consoleStates[player] & Net::CONSOLE_PAIRED && hands[player].exchange(luigi)) {
        purses[player].nameBlinks = false;
        turn++;
        startTurn();
    }
}

void VersusPicturePoker::startExchange()
{
    updateFunction = &VersusPicturePoker::updateExchange;
}

void VersusPicturePoker::updateTurn()
{
    if (!isChoosing())
        return;
    while (turn < Touch::CONSOLE_COUNT) {
        u8 player = getTurnPlayer();
        if (Net::consoleStates[player] & Net::CONSOLE_PAIRED) {
            if (!hands[player].canChoose) {
                hands[player].canChoose = true;
                purses[player].nameBlinks = true;
            }
            if (hands[player].checkButton())
                startExchange();
            return;
        }
        turn++;
        if (Net::consoleStates[getTurnPlayer()] & Net::CONSOLE_PAIRED) {
            startTurn();
            return;
        }
    }

    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && hands[i].target != hands[i].position)
            return;
    }
    loadFoldButton();
    turn = -1;
    startTurnsOver();
}

void VersusPicturePoker::startTurn()
{
    removeBanners(Banner::ALL_KINDS);
    u8 player = getTurnPlayer();
    if (turn < Touch::CONSOLE_COUNT && Net::consoleStates[player] & Net::CONSOLE_PAIRED) {
        if (player == Net::localAid) {
            visiblePlanes |= GX_PLANE_BG2;
            unk1F10 = true;
        } else {
            visiblePlanes &= ~GX_PLANE_BG2;
            unk1F10 = false;
        }
        showBanner(Banner::TURN + player, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
    }
    updateFunction = &VersusPicturePoker::updateTurn;
}

// ---------------------------------------------------------------- the beginning of a round

void VersusPicturePoker::updateDealing()
{
    if (!Math::step<s16>(timer, 0, 1)) {
        if (timer == 1)
            removeBanners(Banner::ROUND + playedRounds);
        else if (timer == DEAL_TIME - 1)
            showBanner(Banner::ROUND + playedRounds, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
    }
    if (luigi.isWaiting()) {
        timer = 16;
        startTurn();
        return;
    }
    if (dealtCards > 0) {
        showTable();
        for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
            hands[i].deal(dealtCards);
    }
}

void VersusPicturePoker::startDealing()
{
    visiblePlanes &= ~GX_PLANE_BG2;
    showLuigi();
    dealtCards = 0;
    luigi.shuffle(4, HAND_SIZE, &dealtCards);
    luigi.unk2EA = 1;
    luigi.afterDeal = CasinoLuigi::INVITE_2;
    timer = DEAL_TIME;
    unk1F10 = false;
    winningPictures = 0;
    updateFunction = &VersusPicturePoker::updateDealing;
}

void VersusPicturePoker::updateRoulette()
{
    if (timer == 1) {
        roulette.start(firstPlayer);
        timer = 0;
        return;
    }
    if (roulette.isDone())
        startDealing();
}

void VersusPicturePoker::startRoulette()
{
    visiblePlanes &= ~GX_PLANE_BG2;
    showLuigi();
    unk1F10 = false;
    winningPictures = 0;
    timer = 1;
    updateFunction = &VersusPicturePoker::updateRoulette;
}

// ---------------------------------------------------------------- the game

static inline void loadButton(const s32* files)
{
    for (s32 i = 0; i < BUTTON_FILE_COUNT; i++) {
        void* tiles = FS::loadExtFile(files[i]);
        MI_UncompressLZ16(tiles, (void*)(BUTTON_TILES + i * BUTTON_TILES_SIZE));
        FS::unloadFile(tiles);
    }
}

void VersusPicturePoker::loadFoldButton()
{
    static const s32 foldButtonFiles[BUTTON_FILE_COUNT] = {
        FILE_FOLD_BUTTON_TILES, FILE_FOLD_BUTTON_TILES + 1, FILE_FOLD_BUTTON_TILES + 2, FILE_FOLD_BUTTON_TILES + 3
    };
    loadButton(foldButtonFiles);
}

void VersusPicturePoker::loadDrawButton()
{
    static const s32 drawButtonFiles[BUTTON_FILE_COUNT] = {
        FILE_DRAW_BUTTON_TILES, FILE_DRAW_BUTTON_TILES + 1, FILE_DRAW_BUTTON_TILES + 2, FILE_DRAW_BUTTON_TILES + 3
    };
    loadButton(drawButtonFiles);
}

bool VersusPicturePoker::isChoosing()
{
    if (!isInState(&VersusPicturePoker::updateTurn))
        return false;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (hands[i].position != hands[i].target)
            return false;
    }
    return true;
}

s32 VersusPicturePoker::onUpdate()
{
    frames++;
    roulette.update();
    luigi.update();
    flyingCoins.update();
    (this->*updateFunction)();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        hands[i].update();
        purses[i].update();
    }
    return 1;
}

void VersusPicturePoker::onShuffle()
{
}

bool VersusPicturePoker::isEndingDone(s32 step)
{
    if (Math::inRange(step, VersusEndSequence::FIRST, VersusEndSequence::LAST) || step == VersusEndSequence::DRAW)
        return true;
    if (isInState(&VersusPicturePoker::updateNothing)) {
        if (hasNextRound()) {
            removeBanners(Banner::ALL_KINDS);
            return true;
        }
        startPursesUp();
    }
    return false;
}

bool VersusPicturePoker::hasNextRound()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && purses[i].getCoins() <= 0)
            return false;
    }
    return playedRounds < roundCount;
}

void VersusPicturePoker::restart(s32 step)
{
    static const fx32 firstHandY[] = { 0, FX32(-64), FX32(-128) };              // for two to four players
    static const fx32 handHeights[] = { 0, FX32(64), FX32(64) };

    if (step == VersusEndSequence::NEXT_ROUND)
        round++;
    Card::resetDeck(CARDS_PER_PICTURE);
    Bettor::pot = 0;
    Bettor::highestBet = 0;
    Bettor::doneCount = 0;
    flyingCoins.clear();

    Vec2 otherPosition(0, firstHandY[Net::connectedConsoleCount - 2]);
    fx32 handHeight = handHeights[Net::connectedConsoleCount - 2];
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        hands[i].reset();
        purses[i].reset();
        if (i == Net::localAid) {
            hands[i].position.x = 0;
            hands[i].position.y = 0;
            hands[i].target.x = 0;
            hands[i].target.y = 0;
        } else {
            hands[i].position.x = otherPosition.x;
            hands[i].position.y = otherPosition.y;
            hands[i].target.x = otherPosition.x;
            hands[i].target.y = otherPosition.y;
            hands[i].side = ON_UPPER;
            purses[i].side = ON_UPPER;
            otherPosition.y += handHeight;
        }
        purses[i].handPosition = &hands[i].position;

        Vec2 betPosition = purses[i].getBetPosition();          // these two aren't used
        Vec2 coinsPosition = purses[i].getCoinsPosition();
        if (i != Net::localAid) {
            betPosition.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
            coinsPosition.y -= FX32(getScreenGap() + GX_LCD_HEIGHT);
        }
    }
    turn = 0;
    unk02121D98 = 0;
    loadDrawButton();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        gainVisible[i] = false;
        gains[i] = 0;
    }
    if (step == VersusEndSequence::NEXT_ROUND)
        startDealing();
    else
        startRoulette();
}

s32 VersusPicturePoker::onCreate()
{
    setScreenGap(SCREEN_GAP);
    loadCasinoBackgroundAbove();
    void* listTiles = FS::loadExtFile(FILE_HAND_LIST_TILES);
    void* listPalette = FS::loadExtFile(FILE_HAND_LIST_PALETTE);
    void* list = FS::loadExtFile(FILE_HAND_LIST);
    G2_SetBG2Control(GX_BGCNT(0, 0, 4, 4, 0));
    MI_UncompressLZ16(listTiles, G2_GetBG2CharPtr());
    GX_LoadBGPltt(listPalette, 0x1C0, 0x40);
    GX_LoadBG2Scr(list, 0, 0x800);
    FS::unloadFile(listTiles);
    FS::unloadFile(listPalette);
    FS::unloadFile(list);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(0);
    G2_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG3 | GX_PLANE_OBJ, 14, 4);

    loadCasinoBackground();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    void* tiles = FS::loadExtFile(FILE_CARD_TILES);
    void* palette = FS::loadExtFile(FILE_CARD_PALETTE);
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
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        hands[i].setup(&cards[i * HAND_SIZE], i);
        purses[i].setup(FIRST_COINS, i);
        purses[i].showsBet = false;
    }
    timer = 0;
    unk1F36 = 0;
    bannerSpeed = 8;
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
    VersusEndSequence::setSide(ON_LOWER);
    playedRounds = 0;
    round = 0;
    roundVisible = true;
    roundCount = gameLevel == 1 ? 5 : gameLevel == 2 ? 7 : 3;
    restart(VersusEndSequence::NONE);
    return 1;
}

Object* VersusPicturePoker::create()
{
    return new VersusPicturePoker;
}

static const u32 versusPokerArchives[] = {
    FS::Archive::ARCHIVE_MG_LUIGI_MODEL, FS::Archive::ARCHIVE_CASINO, FS::Archive::ARCHIVE_CARD, FS::Archive::ARCHIVE_END
};
GameProfile versusPicturePokerProfile = {
    VersusPicturePoker::create, SCENE_VS_PICTURE_POKER, SCENE_VS_PICTURE_POKER, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    versusPokerArchives
};

}
