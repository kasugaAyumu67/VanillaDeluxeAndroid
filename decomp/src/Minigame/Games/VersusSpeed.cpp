// ov129
#include "Minigame/Games/VersusSpeed.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_PLAYING_CARD_PALETTE 0xE100
#define FILE_PLAYING_CARD_TILES 0xE101

#define MOVE_FRAMES 16
#define CARD_SPACING 48                 // pixels, like all that follow
#define HAND_X 56
#define HAND_Y 104
#define OTHER_HAND_X 176                // the other players' cards lie the other way round,
#define OTHER_DECK_X 224
#define OTHER_ROW_HEIGHT 64             // each player in a row on the upper screen
#define OTHER_ROW_Y 32
#define PILE_Y 40
#define PILE_RANGE_X 32                 // how far a card can be off
#define PILE_RANGE_Y 48
#define RAISED_HEIGHT 8                 // of a chosen card

#define COUNTDOWN_FRAMES 240            // 3, 2, 1 and "Start!"
#define START_FRAMES 60
#define SECOND_FRAMES 60
#define PASS_TIME 90
#define STUCK_BANNER_TIME 30
#define STUCK_TIME 180
#define HINT_TIME 180

VersusSpeed::~VersusSpeed()
{
}

VersusSpeed::Card::~Card()
{
}

bool VersusSpeed::canAnybodyPlay()
{
    for (s32 player = 0; player < 4; player++) {
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
            continue;
        for (s32 i = 0; i < HAND_SIZE; i++) {
            if (hands[player][i] == NULL)
                continue;
            for (s32 pile = 0; pile < Net::connectedConsoleCount; pile++) {
                if (fits(hands[player][i], piles[pile]) == true)
                    return true;
            }
        }
    }
    return false;
}

bool VersusSpeed::canPlay(s32 player)
{
    if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
        return false;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (hands[player][i] == NULL)
            continue;
        for (s32 pile = 0; pile < Net::connectedConsoleCount; pile++) {
            if (fits(hands[player][i], piles[pile]) == true)
                return true;
        }
    }
    return false;
}

bool VersusSpeed::hasNoCards(s32 player)
{
    if (countDeck(player) > 0)
        return false;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (hands[player][i] != NULL)
            return false;
    }
    return true;
}

void VersusSpeed::shuffle(Card** cards, s32 count)
{
    for (s32 i = 0; i < count; i++) {
        u32 a = getSharedRandomBelow(count);
        u32 b = getSharedRandomBelow(count);
        Card* card = cards[a];
        cards[a] = cards[b];
        cards[b] = card;
    }
}

// The king and the ace are neighbors as well.
bool VersusSpeed::fits(const Card* card, const Card* pile)
{
    if (card->number == 1)
        return pile->number == 2 || pile->number == CARD_NUMBER_COUNT;
    if (card->number == CARD_NUMBER_COUNT)
        return pile->number == 1 || pile->number == CARD_NUMBER_COUNT - 1;
    return pile->number == card->number - 1 || pile->number == card->number + 1;
}

s32 VersusSpeed::countHand(s32 player)
{
    s32 count = 0;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        if (hands[player][i] != NULL)
            count++;
    }
    return count;
}

s32 VersusSpeed::countDeck(s32 player)
{
    s32 count = 0;
    for (s32 i = 0; i < MAX_CARDS; i++) {
        if (decks[player][i] == NULL)
            break;
        count++;
    }
    return count;
}

Vec2 VersusSpeed::getPilePosition(s32 player)
{
    if (Net::connectedConsoleCount <= 2)
        return Vec2(FX32(player * 96 + 80), FX32(PILE_Y));
    if (Net::connectedConsoleCount == 3)
        return Vec2(FX32(player * 80 + 48), FX32(PILE_Y));
    return Vec2(FX32(player * 64 + 32), FX32(PILE_Y));
}

Vec2 VersusSpeed::getOtherHandPosition(s32 player, s32 number)
{
    if (player == Net::localAid)
        return Vec2(FX32(number * CARD_SPACING + HAND_X), FX32(HAND_Y));
    if (player < Net::localAid) {
        return Vec2(FX32(OTHER_HAND_X - number * CARD_SPACING),
                    FX32(-((Net::connectedConsoleCount - 1) * OTHER_ROW_HEIGHT) + OTHER_ROW_Y + player * OTHER_ROW_HEIGHT));
    }
    return Vec2(FX32(OTHER_HAND_X - number * CARD_SPACING),
                FX32(-(Net::connectedConsoleCount * OTHER_ROW_HEIGHT) + OTHER_ROW_Y + player * OTHER_ROW_HEIGHT));
}

Vec2 VersusSpeed::getHandPosition(s32 player, s32 number)
{
    return Vec2(FX32(number * CARD_SPACING + HAND_X), FX32(HAND_Y));
}

Vec2 VersusSpeed::getDeckPosition(s32 player)
{
    if (player == Net::localAid)
        return Vec2(FX32(128), FX32(160));
    if (player < Net::localAid) {
        return Vec2(FX32(OTHER_DECK_X),
                    FX32(-((Net::connectedConsoleCount - 1) * OTHER_ROW_HEIGHT) + OTHER_ROW_Y + player * OTHER_ROW_HEIGHT));
    }
    return Vec2(FX32(OTHER_DECK_X),
                FX32(-(Net::connectedConsoleCount * OTHER_ROW_HEIGHT) + OTHER_ROW_Y + player * OTHER_ROW_HEIGHT));
}

void VersusSpeed::updateNothing()
{
}

void VersusSpeed::endGame()
{
    updateFunction = &VersusSpeed::updateNothing;
    bool draw = true;
    for (s32 i = 0; i < 4; i++) {
        if ((Net::consoleStates[i] & Net::CONSOLE_PAIRED) && places[i] > 0) {
            draw = false;
            break;
        }
    }
    VersusEndSequence::setSide(ON_UPPER);
    if (draw == true)
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(VersusEndSequence::FIRST_ABOVE + places[Net::localAid]);
}

void VersusSpeed::updateRanking()
{
    if (ranking.done)
        updateFunction = &VersusSpeed::endGame;
}

void VersusSpeed::startRanking()
{
    removeBanners(Banner::FINISH);
    for (s32 i = 0; i < 4; i++)
        namesVisible[i] = false;
    updateFunction = &VersusSpeed::updateRanking;
    ranking.start();
}

void VersusSpeed::updateFinish()
{
    if (--finishTimer <= 0)
        updateFunction = &VersusSpeed::startRanking;
}

void VersusSpeed::finish()
{
    finishTimer = 120;
    removeBanners(Banner::NO_PLAYABLE_CARDS);
    updateFunction = &VersusSpeed::updateFinish;
}

// The card goes back into the hand.
inline void VersusSpeed::letGo(s32 player)
{
    heldCards[player]->goBack();
    heldCards[player] = NULL;
    heldNumbers[player] = -1;
}

// The stylus is up again: the card goes onto the pile below it, if it fits, and a new one comes into the hand.
inline void VersusSpeed::dropHeldCard(s32 player)
{
    Vec2 position = heldCards[player]->position;
    for (s32 pile = 0; pile < Net::connectedConsoleCount; pile++) {
        if (position.x >= getPilePosition(pile).x - FX32(PILE_RANGE_X)
            && position.x <= getPilePosition(pile).x + FX32(PILE_RANGE_X)
            && position.y >= getPilePosition(pile).y - FX32(PILE_RANGE_Y)
            && position.y <= getPilePosition(pile).y + FX32(PILE_RANGE_Y)
            && fits(heldCards[player], piles[pile])) {
            heldCards[player]->moveTo(getPilePosition(pile), MOVE_FRAMES);
            heldCards[player]->moveOtherTo(getPilePosition(pile), MOVE_FRAMES);
            heldCards[player]->state = CARD_TO_PILE;
            heldCards[player]->below = piles[pile];
            piles[pile] = heldCards[player];
            heldCards[player] = NULL;
            hands[player][heldNumbers[player]] = NULL;
            Sound::playGameSFX(Sound::SFX_MGM_C_KUBARU);
            for (s32 i = 0; i < 4; i++)
                idleTimers[i] = 0;

            hands[player][heldNumbers[player]] = takeCard(player);
            if (hands[player][heldNumbers[player]] == NULL)
                break;
            hands[player][heldNumbers[player]]->moveTo(getHandPosition(player, heldNumbers[player]), MOVE_FRAMES);
            hands[player][heldNumbers[player]]->moveOtherTo(getOtherHandPosition(player, heldNumbers[player]), MOVE_FRAMES);
            hands[player][heldNumbers[player]]->state = CARD_IN_HAND;
            hands[player][heldNumbers[player]]->turnUp();
            heldNumbers[player] = -1;
            break;
        }
    }
    if (heldCards[player] != NULL)
        letGo(player);
}

void VersusSpeed::updatePlaying()
{
    s32 place = finishedCount;          // the same for all who finish in this frame
    for (s32 player = 0; player < 4; player++) {
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
            continue;
        if (!hasNoCards(player)) {
            if (Touch::consoles[player].down)
                idleTimers[player] = 0;
            else if (idleTimers[player] < HINT_TIME)
                idleTimers[player]++;

            if (heldCards[player] == NULL) {
                for (s32 i = 0; i < HAND_SIZE; i++) {
                    if (hands[player][i] != NULL && hands[player][i]->isTouched()) {
                        heldCards[player] = hands[player][i];
                        heldCards[player]->pickUp();
                        heldCards[player]->state = CARD_HELD;
                        heldNumbers[player] = i;
                        Sound::playSFX(Sound::SFX_MGM_C_UP);
                        break;
                    }
                }
            } else if (Touch::consoles[player].down) {
                heldCards[player]->drag();
            } else {
                dropHeldCard(player);
            }
        }

        if (!finished[player])
            times[player]++;
        if (!finished[player] && hasNoCards(player)) {
            finished[player] = true;
            if (player == Net::localAid) {
                showBanner(Banner::FINISH, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::GROW_SPARKLE_2);
                Sound::lowerMusic();
                Sound::playGameSFX(Sound::SFX_VS_FINISH);
            }
            ranking.setScore(player, times[player]);
            places[player] = place;
            finishedCount++;
        }
    }

    if (finishedCount >= Net::connectedConsoleCount - 1) {
        updateFunction = &VersusSpeed::finish;
        if (!finished[Net::localAid])
            Sound::lowerMusic();
        for (s32 i = 0; i < 4; i++) {
            if (!finished[i]) {
                places[i] = Net::connectedConsoleCount - 1;
                ranking.setScore(i, VersusRanking::NO_TIME);
            }
        }
    }

    if (updateFunction == &VersusSpeed::updatePlaying && !canAnybodyPlay()) {
        stuckTimer++;
        if (stuckTimer == STUCK_BANNER_TIME) {
            if (!finished[Net::localAid])
                showBanner(Banner::NO_PLAYABLE_CARDS, 128, 72, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        } else if (stuckTimer == STUCK_TIME) {
            updateFunction = &VersusSpeed::startChoosing;
            for (s32 i = 0; i < 4; i++) {
                if ((Net::consoleStates[i] & Net::CONSOLE_PAIRED) && heldCards[i] != NULL)
                    letGo(i);
            }
        }
        return;
    }

    stuckTimer = 0;
    if (finished[Net::localAid] == true || canPlay(Net::localAid)) {
        removeBanners(Banner::NO_PLAYABLE_CARDS);
        passTimer = 0;
        return;
    }
    passTimer++;
    if (passTimer == PASS_TIME)
        showBanner(Banner::NO_PLAYABLE_CARDS, 128, 72, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
    else if (passTimer > PASS_TIME)
        passTimer = PASS_TIME;
}

void VersusSpeed::startPlaying()
{
    updateFunction = &VersusSpeed::updatePlaying;
    for (s32 i = 0; i < 4; i++)
        idleTimers[i] = 0;
    passTimer = 0;
    stuckTimer = 0;
}

inline void VersusSpeed::putOnPile(s32 player, Card* card)
{
    if (card != NULL)
        card->below = piles[player];
    piles[player] = card;
}

void VersusSpeed::updateCountdown()
{
    countdown--;
    if (countdown == START_FRAMES) {
        if (!finished[Net::localAid])
            showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
        return;
    }
    if (countdown == 2 * SECOND_FRAMES || countdown == 3 * SECOND_FRAMES || countdown == 4 * SECOND_FRAMES) {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
        return;
    }
    if (countdown > 0)
        return;

    removeBanners(Banner::START);
    for (s32 player = 0; player < 4; player++) {
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED) || hasNoCards(player))
            continue;
        if (countDeck(player) > 0) {
            putOnPile(player, takeCard(player));
        } else {
            putOnPile(player, hands[player][chosenCards[player]]);
            hands[player][chosenCards[player]] = NULL;
        }
        if (piles[player] != NULL) {
            piles[player]->moveTo(getPilePosition(player), MOVE_FRAMES);
            piles[player]->moveOtherTo(getPilePosition(player), MOVE_FRAMES);
            piles[player]->state = CARD_TO_PILE;
            piles[player]->turnUp();
        }
    }
    updateFunction = &VersusSpeed::startPlaying;
}

void VersusSpeed::startCountdown()
{
    removeBanners(Banner::NO_PLAYABLE_CARDS);
    updateFunction = &VersusSpeed::updateCountdown;
}

// Shows that the card is the chosen one.
inline void VersusSpeed::raiseCard(s32 player, s32 number)
{
    hands[player][number]->moveTo(Vec2(getHandPosition(player, number).x,
                                       getHandPosition(player, number).y - FX32(RAISED_HEIGHT)), MOVE_FRAMES);
    hands[player][number]->moveOtherTo(Vec2(getOtherHandPosition(player, number).x,
                                            getOtherHandPosition(player, number).y - FX32(RAISED_HEIGHT)), MOVE_FRAMES);
}

void VersusSpeed::updateChoosing()
{
    for (s32 player = 0; player < 4; player++) {
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED) || hasNoCards(player) || cardChosen[player])
            continue;
        for (s32 i = 0; i < HAND_SIZE; i++) {
            if (hands[player][i] != NULL && hands[player][i]->isTouched()) {
                chosenCards[player] = i;
                raiseCard(player, i);
                if (player == Net::localAid) {
                    Sound::playSFX(Sound::SFX_MGM_C_UP);
                    removeBanners(Banner::WHICH_CARD);
                }
                cardChosen[player] = true;
                break;
            }
        }
    }
    for (s32 player = 0; player < 4; player++) {
        if ((Net::consoleStates[player] & Net::CONSOLE_PAIRED) && !hasNoCards(player) && !cardChosen[player])
            return;
    }
    countdown = COUNTDOWN_FRAMES + 31;
    updateFunction = &VersusSpeed::startCountdown;
}

// Everybody needs a card for a new pile: from the deck, or one of the hand that the player chooses.
void VersusSpeed::startChoosing()
{
    removeBanners(Banner::NO_PLAYABLE_CARDS);
    for (s32 player = 0; player < 4; player++) {
        chosenCards[player] = -1;
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED)) {
            cardChosen[player] = false;
        } else if (hasNoCards(player)) {
            cardChosen[player] = false;
        } else if (countDeck(player) > 0) {
            if (player == Net::localAid)
                showBanner(Banner::NO_PLAYABLE_CARDS, 128, 72, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
            cardChosen[player] = true;
        } else if (countHand(player) >= 2) {
            if (player == Net::localAid)
                showBanner(Banner::WHICH_CARD, 128, 72, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
            cardChosen[player] = false;
        } else {
            for (s32 i = 0; i < HAND_SIZE; i++) {
                if (hands[player][i] != NULL) {
                    chosenCards[player] = i;
                    raiseCard(player, i);
                    cardChosen[player] = true;
                    break;
                }
            }
        }
    }
    updateFunction = &VersusSpeed::updateChoosing;
}

void VersusSpeed::updateDealing()
{
    if (dealtCount > 0 && !tableShown) {
        visiblePlanes &= ~GX_PLANE_BG0;
        visiblePlanes |= GX_PLANE_BG3;
        tableShown = true;
    }
    if (decksShown != dealtCount) {
        if (Net::consoleStates[decksShown] & Net::CONSOLE_PAIRED) {
            namesVisible[decksShown] = true;
            for (s32 i = 0; i < MAX_CARDS; i++) {
                if (decks[decksShown][i] != NULL) {
                    decks[decksShown][i]->moveTo(getDeckPosition(decksShown), MOVE_FRAMES);
                    decks[decksShown][i]->moveOtherTo(getDeckPosition(decksShown), MOVE_FRAMES);
                    decks[decksShown][i]->state = CARD_TO_DECK;
                }
            }
        }
        decksShown++;
        return;
    }
    if (!luigi.isWaiting())
        return;
    for (s32 player = 0; player < 4; player++) {
        if (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
            continue;
        for (s32 i = 0; i < HAND_SIZE; i++) {
            if (hands[player][i] == NULL) {
                hands[player][i] = takeCard(player);
                hands[player][i]->moveTo(getHandPosition(player, i), MOVE_FRAMES);
                hands[player][i]->moveOtherTo(getOtherHandPosition(player, i), MOVE_FRAMES);
                hands[player][i]->state = CARD_TO_HAND;
                hands[player][i]->turnUp();
            }
        }
    }
    updateFunction = &VersusSpeed::startCountdown;
    countdown = COUNTDOWN_FRAMES + 1;
}

void VersusSpeed::startDealing()
{
    updateFunction = &VersusSpeed::updateDealing;
    decksShown = 0;
    tableShown = false;
}

VersusSpeed::Card* VersusSpeed::takeCard(s32 player)
{
    Card* card = decks[player][0];
    for (s32 i = 0; i < MAX_CARDS - 1; i++) {
        if (decks[player][i + 1] == NULL) {
            decks[player][i] = NULL;
            break;
        }
        decks[player][i] = decks[player][i + 1];
    }
    return card;
}

s32 VersusSpeed::onDestroy()
{
    return true;
}

// After a while without a touch, arrows show which cards fit.
void VersusSpeed::drawHints()
{
    if (updateFunction != &VersusSpeed::updatePlaying)
        return;
    s32 player = Net::localAid;
    if (idleTimers[player] < HINT_TIME)
        return;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        for (s32 pile = 0; pile < Net::connectedConsoleCount; pile++) {
            if (hands[player][i] != NULL && piles[pile] != NULL && fits(hands[player][i], piles[pile])) {
                drawPictureOnBoth(hintPicture, hands[player][i]->getPosition().x >> 12,
                                  (hands[player][i]->getPosition().y >> 12) + 32, OWN_PALETTE, OWN_PRIORITY);
            }
        }
    }
}

void VersusSpeed::drawCards()
{
    for (s32 i = 0; i < 4; i++) {
        if (namesVisible[i] == true) {
            drawPlayerName(i, getDeckPosition(i).x >> 12, (getDeckPosition(i).y >> 12) - 24, ON_BOTH, OWN_PRIORITY);
        }
    }
    for (s32 player = 0; player < 4; player++) {
        for (s32 i = HAND_SIZE - 1; i >= 0; i--) {
            if (hands[player][i] != NULL)
                hands[player][i]->draw();
        }
    }
    for (s32 i = 0; i < 4; i++) {
        for (Card* card = piles[i]; card != NULL; card = card->below)
            card->draw();
    }
    for (s32 i = 0; i < 4; i++) {
        if (decks[i][0] != NULL) {
            if (decks[i][0]->state == CARD_IN_DECK) {
                drawNumber((getDeckPosition(i).x >> 12) + 8, getDeckPosition(i).y >> 12, countDeck(i), ON_BOTH, 0,
                           RIGHT_ALIGNED, WHITE_DIGITS);
            }
            decks[i][0]->draw();
        }
    }
}

void VersusSpeed::drawCountdown()
{
    if (finished[Net::localAid] == true || countdown > COUNTDOWN_FRAMES || countdown <= START_FRAMES)
        return;
    s32 seconds = countdown / SECOND_FRAMES;
    if (seconds >= 4)
        seconds = 3;
    drawLargeNumber(128, 96, seconds, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0, WHITE_DIGITS);
}

s32 VersusSpeed::onRender()
{
    luigi.setupCamera(&camera);
    luigi.draw();
    ranking.draw();
    drawHints();
    drawCountdown();
    drawCards();
    return true;
}

void VersusSpeed::updateCards()
{
    for (s32 i = 0; i < 4; i++) {
        if (piles[i] != NULL)
            piles[i]->update();
    }
    for (s32 player = 0; player < 4; player++) {
        for (s32 i = 0; i < HAND_SIZE; i++) {
            if (hands[player][i] != NULL)
                hands[player][i]->update();
        }
    }
    for (s32 player = 0; player < 4; player++) {
        for (s32 i = 0; i < MAX_CARDS; i++) {
            if (decks[player][i] != NULL)
                decks[player][i]->update();
        }
    }
}

s32 VersusSpeed::onUpdate()
{
    ranking.update();
    luigi.update();
    if (isSet(updateFunction))
        (this->*updateFunction)();
    updateCards();
    return true;
}

void VersusSpeed::onShuffle()
{
}

bool VersusSpeed::isEndingDone(s32 step)
{
    return true;
}

// Two players share a whole pack; with more everybody gets both halves of one suit.
void VersusSpeed::prepareDecks()
{
    for (s32 player = 0; player < 4; player++) {
        for (s32 i = 0; i < MAX_CARDS; i++)
            decks[player][i] = NULL;
    }
    cardCount = 0;
    Vec2 position(FX32(128), -FX32(288));
    for (s32 player = 0; player < Net::connectedConsoleCount; player++) {
        s32 count = 0;
        for (s32 number = 0; number < CARD_NUMBER_COUNT; number++) {
            for (s32 i = 0; i < 2; i++) {
                if (Net::connectedConsoleCount <= 2)
                    cards[cardCount].setup(position, (u8)(i + player * 2), (u8)(number + 1), false);
                else
                    cards[cardCount].setup(position, (u8)player, (u8)(number + 1), false);
                decks[player][count] = &cards[cardCount];
                decks[player][count]->owner = player;
                count++;
                cardCount++;
            }
        }
        shuffle(decks[player], countDeck(player));
    }
}

void VersusSpeed::restart(s32 step)
{
    dealtCount = 0;
    luigi.shuffle(4, Net::connectedConsoleCount, &dealtCount);
    luigi.unk2EA = 1;
    luigi.afterDeal = CasinoLuigi::INVITE_2;
    updateFunction = &VersusSpeed::startDealing;
    for (s32 player = 0; player < 4; player++) {
        for (s32 i = 0; i < HAND_SIZE; i++)
            hands[player][i] = NULL;
        piles[player] = NULL;
        heldCards[player] = NULL;
        finished[player] = false;
        chosenCards[player] = -1;
        cardChosen[player] = false;
        heldNumbers[player] = -1;
        idleTimers[player] = 0;
        times[player] = 0;
        places[player] = 0;
        namesVisible[player] = false;
    }
    countdown = 0;
    decksShown = 0;
    tableShown = false;
    finishedCount = 0;
    passTimer = 0;
    stuckTimer = 0;
    prepareDecks();
}

s32 VersusSpeed::onCreate()
{
    loadCasinoBackgroundAbove();
    loadCasinoBackground();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;

    void* tiles = FS::loadExtFile(FILE_PLAYING_CARD_TILES);
    void* palette = FS::loadExtFile(FILE_PLAYING_CARD_PALETTE);
    void* subTiles = FS::loadExtFile(FILE_PLAYING_CARD_TILES);
    void* subPalette = FS::loadExtFile(FILE_PLAYING_CARD_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    MI_UncompressLZ16(subTiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(subPalette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    FS::unloadFile(subTiles);
    FS::unloadFile(subPalette);

    G2_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG0, 16, 8);
    G2S_BlendNone();
    for (GXOamAttr* sprite = handValuePanelPicture;; sprite++) {
        sprite->mode = GX_OAM_MODE_XLU;
        sprite->palette = 0;
        if (sprite->attr3 == PICTURE_END)
            break;
    }
    G2_SetBG0Priority(1);
    luigi.setupCamera(&camera);
    if (!luigi.create())
        return false;
    ranking.init();
    ranking.setupTimes();
    restart(VersusEndSequence::NONE);
    return true;
}

void VersusSpeed::Card::moveOtherTo(const Vec2& target, s32 frames)
{
    otherTarget.x = target.x;
    otherTarget.y = target.y;
    otherMoveFrames = frames;
    otherStep.y = (otherTarget.y - otherPosition.y) / otherMoveFrames;
    otherStep.x = (otherTarget.x - otherPosition.x) / otherMoveFrames;
}

void VersusSpeed::Card::onUpdate()
{
    if (otherMoveFrames > 0) {
        otherMoveFrames--;
        if (otherMoveFrames == 0) {
            otherPosition.x = otherTarget.x;
            otherPosition.y = otherTarget.y;
            otherStep.x = 0;
            otherStep.y = 0;
        } else {
            otherPosition.x += otherStep.x;
            otherPosition.y += otherStep.y;
        }
    }
    if (moveFrames == 0) {
        switch (state) {
        case CARD_HELD:
            if (!isTouched())
                state = CARD_IN_HAND;
            break;
        case CARD_TO_DECK:
            state = CARD_IN_DECK;
            break;
        case CARD_TO_HAND:
            state = CARD_IN_HAND;
            break;
        case CARD_TO_PILE:
            if (turned[Net::localAid] == FX32(4)) {
                state = CARD_ON_PILE;
                if (below != NULL)
                    below = NULL;
            }
            break;
        }
    }
    if (state == CARD_HIDDEN)
        hide();
    else
        show();
}

void VersusSpeed::Card::onSetup()
{
    state = CARD_HIDDEN;
    hide();
    turnSpeed = FX32(0.25);
    savedPosition.x = position.x;
    savedPosition.y = position.y;
    savedOtherPosition.x = position.x;
    savedOtherPosition.y = position.y;
    otherPosition.x = position.x;
    otherPosition.y = position.y;
    otherMoveFrames = 0;
    otherStep.x = 0;
    otherStep.y = 0;
    otherTarget.x = position.x;
    otherTarget.y = position.y;
    below = NULL;
}

void VersusSpeed::Card::goBack()
{
    moveTo(savedPosition, MOVE_FRAMES);
    moveOtherTo(savedOtherPosition, MOVE_FRAMES);
}

// The lower screen is shown smaller where the others see the card: its way up to the piles leads down there.
void VersusSpeed::Card::drag()
{
    position.x += FX32(Touch::consoles[owner].x - lastTouch.x);
    position.y += FX32(Touch::consoles[owner].y - lastTouch.y);
    if (owner == Net::localAid) {
        otherPosition.x = position.x;
        otherPosition.y = position.y;
    } else if (owner < Net::localAid) {
        otherPosition.x = FX32(((position.x >> 12) - 116) * (72 - (position.y >> 12)) / 32) + FX32(116);
        otherPosition.y = FX32(PILE_Y) - (position.y - FX32(PILE_Y)) * ((Net::connectedConsoleCount - 1 - owner) * 8 + 1) / 8;
    } else {
        otherPosition.x = FX32(((position.x >> 12) - 116) * (72 - (position.y >> 12)) / 32) + FX32(116);
        otherPosition.y = FX32(PILE_Y) - (position.y - FX32(PILE_Y)) * ((Net::connectedConsoleCount - 1 - owner) * 8 + 9) / 8;
    }
    lastTouch.x = Touch::consoles[owner].x;
    lastTouch.y = Touch::consoles[owner].y;
}

void VersusSpeed::Card::pickUp()
{
    savedPosition.x = position.x;
    savedPosition.y = position.y;
    savedOtherPosition.x = otherPosition.x;
    savedOtherPosition.y = otherPosition.y;
    lastTouch.x = Touch::consoles[owner].x;
    lastTouch.y = Touch::consoles[owner].y;
    moveFrames = 0;
    step.x = 0;
    step.y = 0;
    otherMoveFrames = 0;
    otherStep.x = 0;
    otherStep.y = 0;
    target.x = position.x;
    target.y = position.y;
    otherTarget.x = target.x;
    otherTarget.y = target.y;
}

Vec2 VersusSpeed::Card::getPosition()
{
    if (owner == Net::localAid)
        return Vec2(position.x, position.y);
    return Vec2(otherPosition.x, otherPosition.y);
}

Object* VersusSpeed::create()
{
    return new VersusSpeed;
}

VersusSpeed::Card::Card()
{
}

static const u32 speedArchives[] = {
    FS::Archive::ARCHIVE_MG_LUIGI_MODEL, FS::Archive::ARCHIVE_CASINO, FS::Archive::ARCHIVE_CARD, FS::Archive::ARCHIVE_TRANPU,
    FS::Archive::ARCHIVE_END
};

GameProfile versusSpeedProfile = {
    VersusSpeed::create, SCENE_VS_SPEED, SCENE_VS_SPEED, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO, speedArchives
};

static GXOamAttr speedHintSprites[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 157, 2)
};

const GXOamAttr* const VersusSpeed::hintPicture = speedHintSprites;

}
