// ov052
#include "VS/VSStatus.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/UI.hpp"
#include "Net/Net.hpp"
#include "Nitro/Fx.hpp"
#include "Nitro/Mi.hpp"
#include "Player/Player.hpp"
#include "VS/VSMenuScene.hpp"
#include "VS/VSResultScene.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#include "PC/View.hpp"
#endif


#define MOST_STARS 10                   // with these the large star is used

#define STAR_BLINKS 5
#define STAR_BLINK_FRAMES 2
#define STAR_MOVE_FRAMES 5

#define PULSE_SPEED 0x5FF               // a frame, of a full circle
#define PULSE_DELAY 7                   // frames from one star to the next
#define PULSE_NEWEST FX32(0.75)         // how much larger
#define PULSE_OTHERS 0x4CD              // 0.3
#define PULSE_SMALLER 0x333             // 0.2, in the second half

#define LIFE_BLINKS 3
#define LIFE_BLINK_FRAMES 10

#define WIN_DELAY 20
#define WIN_SHRINK_FRAMES 20
#define WIN_SHRINK_SPEED 0xCD           // 0.05
#define WIN_BLINKS 5
#define WIN_VISIBLE_FRAMES 8
#define WIN_HIDDEN_FRAMES 5

#define PALETTE_LOCAL_NAME 6            // the name of this console's player

const s32 VSStatus::StarCounter::objects[2][1 + 2 * SMALL_COUNT] = {
    { 16, 11, 12, 13, 14, 15, 17, 18, 19, 20, 21 },
    { 27, 22, 23, 24, 25, 26, 28, 29, 30, 31, 32 }
};
GXOamAttr* VSStatus::StarCounter::smallPicture = smallStar;
GXOamAttr* VSStatus::StarCounter::largePicture = largeStar;

VSStatus::StarCounter::StateFunctions VSStatus::StarCounter::states[STATE_COUNT] = {
    { &StarCounter::enterShown, &StarCounter::updateShown },
    { &StarCounter::enterLostHidden, &StarCounter::updateLostHidden },
    { &StarCounter::enterLostVisible, &StarCounter::updateLostVisible },
    { &StarCounter::enterGathering, &StarCounter::updateGathering },
    { &StarCounter::enterSpreading, &StarCounter::updateSpreading }
};

VSStatus::LivesCounter::Layout VSStatus::LivesCounter::layouts[2] = {
    { marioHead, { 47, 48, 49, 50, 51 } },
    { luigiHead, { 52, 53, 54, 55, 56 } }
};

VSStatus::LivesCounter::StateFunctions VSStatus::LivesCounter::states[STATE_COUNT] = {
    { NULL, &LivesCounter::updateShown },
    { &LivesCounter::enterLostHidden, &LivesCounter::updateLostHidden },
    { &LivesCounter::enterLostVisible, &LivesCounter::updateLostVisible },
    { &LivesCounter::enterRemoved, &LivesCounter::updateRemoved },
    { &LivesCounter::enterLastHidden, &LivesCounter::updateLastHidden },
    { &LivesCounter::enterLastVisible, &LivesCounter::updateLastVisible }
};

VSStatus::WinCounter::Layout VSStatus::WinCounter::layouts[2] = {
    { 33, marioPanel, 34, marioName, { { 36, 36, 36 }, { 38, 39, 39 }, { 35, 36, 37 } }, marioCoin },
    { 40, luigiPanel, 41, luigiName, { { 43, 43, 43 }, { 45, 46, 46 }, { 42, 43, 44 } }, luigiCoin }
};

VSStatus::WinCounter::StateFunctions VSStatus::WinCounter::states[STATE_COUNT] = {
    { NULL, NULL },
    { &WinCounter::enterShown, &WinCounter::updateShown },
    { &WinCounter::enterNewShrinking, &WinCounter::updateNewShrinking },
    { &WinCounter::enterNewVisible, &WinCounter::updateNewVisible },
    { &WinCounter::enterNewHidden, &WinCounter::updateNewHidden },
    { &WinCounter::enterHidden, NULL }
};

VSStatus* VSStatus::instance;

void VSStatus::hideWins()
{
    if (instance == NULL)
        return;
    for (s32 i = 0; i < 2; i++)
        instance->players[i].hideWins();
}

void VSStatus::showWins()
{
    if (instance == NULL)
        return;
    for (s32 i = 0; i < 2; i++)
        instance->players[i].showWins();
}

void VSStatus::PlayerStatus::hideWins()
{
    wins.hide(info);
}

void VSStatus::PlayerStatus::showWins()
{
    wins.show(info);
}

void VSStatus::PlayerStatus::render()
{
    stars.render(info);
    lives.render(info);
    wins.render(info);
}

void VSStatus::PlayerStatus::update(s32 winner)
{
    info.update();
    stars.update(info, winner);
    lives.update(info);
    wins.update(info);
    info.endUpdate();
}

void VSStatus::PlayerStatus::create(u8 playerID)
{
    info.create(playerID);
    stars.create(info);
    lives.create(info);
    wins.create(info);
}

VSStatus::PlayerStatus::~PlayerStatus()
{
}

VSStatus::PlayerStatus::PlayerStatus()
{
}

void VSStatus::WinCounter::hide(const PlayerInfo& player)
{
    setState(HIDDEN, player);
}

void VSStatus::WinCounter::show(const PlayerInfo& player)
{
    setState(SHOWN, player);
}

#ifdef NSMB_PC
// UI::draw moves what is on one side to the wide screen's end there: this brings it back beside the middle.
static s32 toMiddle(s32 object)
{
    s32 x = UI::bncl->getObject(object)->x.position;
    return x + PC_value(PC_TEXT_SHIFT) - PC_hudX(x);
}
#define TO_MIDDLE(object) toMiddle(object)
#else
#define TO_MIDDLE(object) 0
#endif

void VSStatus::WinCounter::render(const PlayerInfo& player)
{
    if (!shown)
        return;
    const Layout& layout = layouts[player.character];
    const s32* objects = layout.coinObjects[VSMenuScene::getWinsNeeded() - 1];
    for (s32 i = 0; i < COIN_COUNT; i++) {
        if (visibleMask >> i & 1) {
            Vec2 coinScale(FX32(1), FX32(1));
            if (newWin == i) {
                coinScale.x = scale.x;
                coinScale.y = scale.y;
            }
            UI::draw(objects[i], layout.coinPicture, OAM::FLAGS_NONE, 0, 0, &coinScale, 0, NULL, OAM::SETTINGS_NONE,
                     TO_MIDDLE(objects[i]), 0);
        }
    }
    u8 namePalette = player.playerID == Game::localPlayerID ? PALETTE_LOCAL_NAME : 0;
    UI::draw(layout.nameObject, layout.namePicture, namePalette, TO_MIDDLE(layout.nameObject), 0);
    UI::draw(layout.panelObject, layout.panelPicture, 0, TO_MIDDLE(layout.panelObject), 0);
}

void VSStatus::WinCounter::update(const PlayerInfo& player)
{
    if (timer > 0)
        timer--;
    if (isSet(updateFunction))
        (this->*updateFunction)(player);
}

BOOL VSStatus::WinCounter::enterHidden(const PlayerInfo&)
{
    visibleMask = 0;
    shown = false;
    return true;
}

void VSStatus::WinCounter::updateNewHidden(const PlayerInfo& player)
{
    if (timer == 0)
        setState(NEW_VISIBLE, player);
}

BOOL VSStatus::WinCounter::enterNewHidden(const PlayerInfo&)
{
    timer = WIN_HIDDEN_FRAMES;
    blinks--;
    visibleMask &= ~(1 << newWin);
    return true;
}

void VSStatus::WinCounter::updateNewVisible(const PlayerInfo& player)
{
    if (blinks == 0)
        setState(IDLE, player);
    else if (timer == 0)
        setState(NEW_HIDDEN, player);
}

BOOL VSStatus::WinCounter::enterNewVisible(const PlayerInfo&)
{
    timer = WIN_VISIBLE_FRAMES;
    visibleMask |= 1 << newWin;
    return true;
}

void VSStatus::WinCounter::updateNewShrinking(const PlayerInfo& player)
{
    if (timer != 0) {
        scale.x -= WIN_SHRINK_SPEED;
        scale.y = scale.x;
        return;
    }
    scale.x = FX32(1);
    scale.y = FX32(1);
    blinks = WIN_BLINKS;
    setState(NEW_VISIBLE, player);
}

BOOL VSStatus::WinCounter::enterNewShrinking(const PlayerInfo&)
{
    scale.x = FX32(2);
    scale.y = FX32(2);
    visibleMask |= 1 << newWin;
    timer = WIN_SHRINK_FRAMES;
    return true;
}

void VSStatus::WinCounter::updateShown(const PlayerInfo& player)
{
    shown = true;
    if (timer != 0)
        return;
    u8 newWins = VSMenuScene::wins[player.playerID];
    if (newWins != wins) {
        newWin = newWins - 1;
        setState(NEW_SHRINKING, player);
    }
    else {
        setState(IDLE, player);
    }
}

BOOL VSStatus::WinCounter::enterShown(const PlayerInfo&)
{
    timer = WIN_DELAY;
    for (s32 i = 0; i < wins; i++)
        visibleMask |= 1 << i;
    return true;
}

void VSStatus::WinCounter::setState(s32 state, const PlayerInfo& player)
{
    if (state < STATE_COUNT) {
        const StateFunctions& functions = states[state];
        if (isSet(functions.enter) && !(this->*functions.enter)(player))
            return;
        updateFunction = functions.update;
    }
    else {
        updateFunction = NULL;
    }
}

void VSStatus::WinCounter::create(const PlayerInfo& player)
{
    visibleMask = 0;
    shown = false;
    newWin = NO_NEW_WIN;
    timer = 0;
    wins = VSMenuScene::wins[player.playerID];
    scale.x = FX32(1);
    scale.y = FX32(1);
    setState(IDLE, player);
}

VSStatus::WinCounter::~WinCounter()
{
}

VSStatus::WinCounter::WinCounter()
{
}

void VSStatus::LivesCounter::render(const PlayerInfo& player)
{
    const Layout& layout = layouts[player.character];
#ifdef NSMB_PC
    PCHud hudPiece(PC_HUD_LIVES);
    PC_matchHud.lives[player.character] = visibleMask & ((1 << count) - 1);
    PC_matchHud.endless = VSMenuScene::livesOption == VSMenuScene::LIVES_ENDLESS;
#endif
    for (s32 i = 0; i < count; i++) {
        if (visibleMask >> i & 1) {
            s16 position[2];
            UI::getObjectPosition(position, layout.objects[i]);
            OAM::draw(layout.picture, position[0], position[1], OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
        }
    }
}

void VSStatus::LivesCounter::update(const PlayerInfo& player)
{
    if (timer > 0)
        timer--;
    if (isSet(updateFunction))
        (this->*updateFunction)(player);
}

inline void VSStatus::LivesCounter::hideLast()
{
    timer = LIFE_BLINK_FRAMES;
    visibleMask &= ~(1 << (count - 1));
}

inline void VSStatus::LivesCounter::showLast()
{
    timer = LIFE_BLINK_FRAMES;
    visibleMask |= 1 << (count - 1);
}

void VSStatus::LivesCounter::updateLastVisible(const PlayerInfo& player)
{
    if (isLosingLife(player.playerID)) {
        blinks = LIFE_BLINKS;
        setState(LOST_HIDDEN);
    }
    else if (timer == 0) {
        setState(LAST_HIDDEN);
    }
}

BOOL VSStatus::LivesCounter::enterLastVisible()
{
    showLast();
    return true;
}

void VSStatus::LivesCounter::updateLastHidden(const PlayerInfo& player)
{
    if (isLosingLife(player.playerID)) {
        blinks = LIFE_BLINKS;
        setState(LOST_HIDDEN);
    }
    else if (timer == 0) {
        setState(LAST_VISIBLE);
    }
}

BOOL VSStatus::LivesCounter::enterLastHidden()
{
    hideLast();
    return true;
}

void VSStatus::LivesCounter::updateRemoved(const PlayerInfo& player)
{
    if (isLosingLife(player.playerID))
        return;
    if (count == 1)
        setState(LAST_HIDDEN);
    else
        setState(SHOWN);
}

BOOL VSStatus::LivesCounter::enterRemoved()
{
    if (count != 0)
        count--;
    return true;
}

void VSStatus::LivesCounter::updateLostVisible(const PlayerInfo&)
{
    if (timer == 0)
        setState(LOST_HIDDEN);
}

BOOL VSStatus::LivesCounter::enterLostVisible()
{
    blinks--;
    showLast();
    return true;
}

void VSStatus::LivesCounter::updateLostHidden(const PlayerInfo&)
{
    if (blinks == 0)
        setState(REMOVED);
    else if (timer == 0)
        setState(LOST_VISIBLE);
}

BOOL VSStatus::LivesCounter::enterLostHidden()
{
    hideLast();
    return true;
}

void VSStatus::LivesCounter::updateShown(const PlayerInfo& player)
{
    if (!isLosingLife(player.playerID))
        return;
    blinks = LIFE_BLINKS;
    setState(LOST_HIDDEN);
}

void VSStatus::LivesCounter::setState(s32 state)
{
    if (state < STATE_COUNT) {
        const StateFunctions& functions = states[state];
        if (isSet(functions.enter) && !(this->*functions.enter)())
            return;
        updateFunction = functions.update;
    }
    else {
        updateFunction = NULL;
    }
}

void VSStatus::LivesCounter::create(const PlayerInfo& player)
{
    if (VSMenuScene::livesOption == VSMenuScene::LIVES_ENDLESS) {
        count = 0;
        setState(STATE_COUNT);
    }
    else {
        count = Game::getPlayerLives(player.playerID);
        setState(SHOWN);
    }
    visibleMask = 0;
    for (s32 i = 0; i < count; i++)
        visibleMask |= 1 << i;
    timer = 0;
    blinks = 0;
}

VSStatus::LivesCounter::~LivesCounter()
{
}

VSStatus::LivesCounter::LivesCounter()
{
}

void VSStatus::StarCounter::render(const PlayerInfo& player)
{
    s32 needed = VSMenuScene::getStarsNeeded();
    s32 drawn = 0;
#ifdef NSMB_PC
    PCHud hudPiece(PC_HUD_STAR_COINS);
    int (&sizes)[6] = PC_matchHud.stars[player.character];
    for (s32 i = 0; i < 1 + SMALL_COUNT; i++) {
        sizes[i] = 0;
        PC_matchHud.starMoves[player.character][i] = i != 0 ? offsets[i - 1] : 0;
    }
    if (largeCount == 1)
        sizes[0] = scales[0].x;
#endif
    if (largeCount == 1) {
        s16 position[2];
        UI::getObjectPosition(position, objects[player.character][0]);
        OAM::draw(largePicture, position[0], position[1], OAM::FLAGS_NONE, 0, 0, &scales[0], 0, NULL, OAM::SETTINGS_NONE);
        drawn++;
    }
    for (s32 i = 0; i < needed; i++) {
        if (visibleMask >> i & 1) {
            s16 x = positions[largeCount][i].x;
            s16 y = positions[largeCount][i].y;
#ifdef NSMB_PC
            // (the wide screen's side may not have been known when they were created)
            s16 position[2];
            UI::getObjectPosition(position, objects[player.character][1 + largeCount * SMALL_COUNT + i]);
            x = position[0];
            sizes[1 + i] = scales[drawn + i].x;
#endif
            x += offsets[i];
            OAM::draw(smallPicture, x, y, OAM::FLAGS_NONE, 0, 0, &scales[drawn + i], 0, NULL, OAM::SETTINGS_NONE);
        }
    }
}

void VSStatus::StarCounter::update(const PlayerInfo& player, s32 winner)
{
    if (timer > 0)
        timer--;
    if (isSet(updateFunction))
        (this->*updateFunction)(player, winner);
}

inline void VSStatus::StarCounter::clearOffsets()
{
    for (s32 i = 0; i < SMALL_COUNT; i++)
        offsets[i] = 0;
}

inline void VSStatus::StarCounter::moveStars()
{
    for (s32 i = 0; i < SMALL_COUNT; i++)
        offsets[i] += speeds[i];
}

void VSStatus::StarCounter::updateSpreading(const PlayerInfo&, s32)
{
    if (timer == 0) {
        clearOffsets();
        setState(SHOWN);
        return;
    }
    moveStars();
}

BOOL VSStatus::StarCounter::enterSpreading()
{
    resetScales();
    if (timer == 0) {
        visibleMask = 0;
        s32 smallCount;
        if (count >= SMALL_COUNT) {
            largeCount = 1;
            smallCount = count - SMALL_COUNT;
        }
        else {
            largeCount = 0;
            smallCount = count;
        }
        for (s32 i = 0; i < smallCount; i++)
            visibleMask |= 1 << i;
        timer = STAR_MOVE_FRAMES;
        for (s32 i = 0; i < SMALL_COUNT; i++)
            offsets[i] = positions[0][0].x - positions[largeCount][i].x;
    }
    for (s32 i = 0; i < SMALL_COUNT; i++)
        speeds[i] = -offsets[i] / timer;
    return true;
}

void VSStatus::StarCounter::updateGathering(const PlayerInfo&, s32)
{
    if (timer == 0) {
        if (count == SMALL_COUNT) {
            clearOffsets();
            largeCount = 1;
            visibleMask = 0;
            setState(SHOWN);
        }
        else {
            setState(SPREADING);
        }
        return;
    }
    moveStars();
}

BOOL VSStatus::StarCounter::enterGathering()
{
    resetScales();
    if (timer == 0)
        timer = STAR_MOVE_FRAMES;
    for (s32 i = 0; i < SMALL_COUNT; i++)
        speeds[i] = (positions[0][0].x - positions[largeCount][i].x) / timer;
    return true;
}

void VSStatus::StarCounter::updateLostVisible(const PlayerInfo&, s32)
{
    if (timer == 0)
        setState(LOST_HIDDEN);
}

BOOL VSStatus::StarCounter::enterLostVisible()
{
    timer = STAR_BLINK_FRAMES;
    resetScales();
    blinks--;
    for (s32 i = 0; i < lostCount; i++)
        visibleMask |= 1 << (firstLost + i);
    return true;
}

void VSStatus::StarCounter::updateLostHidden(const PlayerInfo&, s32)
{
    if (blinks == 0)
        setState(SHOWN);
    else if (timer == 0)
        setState(LOST_VISIBLE);
}

BOOL VSStatus::StarCounter::enterLostHidden()
{
    timer = STAR_BLINK_FRAMES;
    resetScales();
    for (s32 i = 0; i < lostCount; i++)
        visibleMask &= ~(1 << (firstLost + i));
    return true;
}

void VSStatus::StarCounter::updateShown(const PlayerInfo& player, s32 winner)
{
    u8 stars = player.stars;
    if (winner == NO_WINNER) {
        s32 newest;                     // the star that came last, when all but one are there
        if (VSMenuScene::getStarsNeeded() == MOST_STARS)
            newest = 4;
        else if (VSMenuScene::getStarsNeeded() == 5)
            newest = 3;
        else
            newest = 1;
        if (count == VSMenuScene::getStarsNeeded() - 1) {
            for (s32 i = 0; i < 1 + SMALL_COUNT; i++) {
                if (pulsingMask >> i & 1) {
                    fx32 height;
                    if (angles[i] < 0x8000)
                        height = i == newest ? PULSE_NEWEST : PULSE_OTHERS;
                    else
                        height = PULSE_SMALLER;
                    fx32 scale = FX_Mul(height, FX_Sin(angles[i])) + FX32(1);
                    scales[i].x = scale;
                    scales[i].y = scale;
                }
                else if (angles[i] < 0x8000) {
                    pulsingMask |= 1 << i;
                }
                angles[i] += PULSE_SPEED;
            }
        }
    }
    else {
        resetScales();
    }

    if (stars == count)
        return;
    bool usesLarge = VSMenuScene::getStarsNeeded() == MOST_STARS;
    s32 change = stars - count;
    if (change > 0) {
        if (usesLarge && stars >= SMALL_COUNT && count < SMALL_COUNT) {
            count = stars;
            setState(GATHERING);
            return;
        }
        s32 smallCount = usesLarge && stars >= SMALL_COUNT ? stars - SMALL_COUNT : stars;
        visibleMask = 0;
        for (s32 i = 0; i < smallCount; i++)
            visibleMask |= 1 << i;
        count = stars;
        enterShown();
    }
    else {
        if (usesLarge && stars < SMALL_COUNT && count >= SMALL_COUNT) {
            count = stars;
            setState(GATHERING);
            return;
        }
        lostCount = -change;
        firstLost = usesLarge && stars >= SMALL_COUNT ? stars - SMALL_COUNT : stars;
        blinks = STAR_BLINKS;
        count = stars;
        setState(LOST_HIDDEN);
    }
}

BOOL VSStatus::StarCounter::enterShown()
{
    timer = 0;
    resetScales();
    if (count == VSMenuScene::getStarsNeeded() - 1)
        startPulsing();
    return true;
}

void VSStatus::StarCounter::setState(s32 state)
{
    if (state < STATE_COUNT) {
        const StateFunctions& functions = states[state];
        if (isSet(functions.enter) && !(this->*functions.enter)())
            return;
        updateFunction = functions.update;
    }
    else {
        updateFunction = NULL;
    }
}

void VSStatus::StarCounter::create(const PlayerInfo& player)
{
    const s32* object = &objects[player.character][1];
    visibleMask = 0;
    largeCount = 0;
    for (s32 i = 0; i < 2; i++) {
        for (s32 j = 0; j < SMALL_COUNT; j++) {
            s16 position[2];
            UI::getObjectPosition(position, *object++);
            positions[i][j].x = position[0];
            positions[i][j].y = position[1];
        }
    }
    clearOffsets();
    lostCount = 0;
    blinks = 0;
    firstLost = 0;
    timer = 0;
    count = 0;
    unk98 = 0;
    resetScales();
    setState(SHOWN);
}

void VSStatus::StarCounter::startPulsing()
{
    for (s32 i = 0; i < 1 + SMALL_COUNT; i++)
        angles[i] = -(i * PULSE_DELAY * PULSE_SPEED);
    pulsingMask = 0;
}

void VSStatus::StarCounter::resetScales()
{
    for (Vec2* scale = scales; scale != scales + 1 + SMALL_COUNT; scale++) {
        scale->x = FX32(1);
        scale->y = FX32(1);
    }
    MI_CpuFill8(angles, 0, sizeof(angles));
    pulsingMask = 0;
}

VSStatus::StarCounter::~StarCounter()
{
}

VSStatus::StarCounter::StarCounter()
{
}

VSStatus::Position::Position()
{
}

void VSStatus::PlayerInfo::endUpdate()
{
    oldStars = stars;
}

void VSStatus::PlayerInfo::update()
{
    stars = Game::getPlayerBattleStars(playerID);
}

void VSStatus::PlayerInfo::create(u8 playerID)
{
    stars = 0;
    oldStars = 0;
    this->playerID = playerID;
    character = Game::getPlayerCharacter(this->playerID);
}

VSStatus::PlayerInfo::~PlayerInfo()
{
}

VSStatus::PlayerInfo::PlayerInfo()
{
}

s32 VSStatus::onDestroy()
{
    hideWins();
    instance = NULL;
    return 1;
}

s32 VSStatus::onRender()
{
    for (s32 i = 0; i < 2; i++)
        players[i].render();
    return 1;
}

s32 VSStatus::onUpdate()
{
    if (Stage::paused)
        return 1;
    for (s32 i = 0; i < 2; i++)
        players[i].update(winner);
    updateWinner();
    return 1;
}

void VSStatus::updateWinner()
{
    if (winner != NO_WINNER) {
        Player* player = Game::getPlayer(winner);
        if (player != NULL)
            player->winMatch();
        return;
    }

    s32 stars1 = Game::getPlayerBattleStars(0);
    s32 stars2 = Game::getPlayerBattleStars(1);
    s32 needed = VSMenuScene::getStarsNeeded();
    s32 newWinner = NO_WINNER;
    if (stars1 >= needed) {
        if (stars2 >= needed)
            newWinner = findWinner(stars1, stars2);
        else
            newWinner = 0;
    }
    else if (stars2 >= needed) {
        newWinner = 1;
    }

    if (newWinner == NO_WINNER && VSMenuScene::livesOption != VSMenuScene::LIVES_ENDLESS) {
        if (hasLostLastLife(0)) {
            if (hasLostLastLife(1))
                newWinner = findWinner(stars1, stars2);
            else
                newWinner = 1;
        }
        else if (hasLostLastLife(1)) {
            newWinner = 0;
        }
    }

    if (newWinner != NO_WINNER) {
        Player* player = Game::getPlayer(newWinner);
        if (player != NULL) {
            player->winMatch();
            VSMenuScene::wins[newWinner]++;
            VSMenuScene::gamesPlayed++;
            VSResultScene::winner = newWinner;
            Stage::lookDisabled[0] = true;
            Stage::lookDisabled[1] = true;
            winner = newWinner;
        }
    }
    for (s32 i = 0; i < 2; i++)
        wasLosingLife[i] = isLosingLife(i);
}

BOOL VSStatus::hasLostLastLife(s32 playerID)
{
    return Game::getPlayerLives(playerID) <= 1 && !wasLosingLife[playerID] && isLosingLife(playerID);
}

BOOL VSStatus::isLosingLife(s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    return player != NULL && player->constrainedMovement == PlayerBase::CONSTRAINED_DAMAGED;
}

s32 VSStatus::findWinner(s32 stars1, s32 stars2)
{
    if (stars2 > stars1)
        return 1;
    if (stars1 != stars2)
        return 0;
    return Net::getRandom() >> 12 & 1;
}

s32 VSStatus::onCreate()
{
    instance = this;
    for (s32 i = 0; i < 2; i++) {
        players[i].create(i);
        wasLosingLife[i] = false;
    }
    winner = NO_WINNER;
    return 1;
}

VSStatus::~VSStatus()
{
}

VSStatus::VSStatus()
{
}

Object* VSStatus::construct()
{
    return new VSStatus;
}

ObjectProfile VSStatus::profile = { construct, 304, 5 };
