// ov129
#include "Minigame/Games/VersusPuzzlePanel.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/Sound.hpp"

// The points, what the other consoles say, the clock and the sphinxes.
namespace Minigame {

#define POINT_FRAMES 64
#define POINT_WAY FX32(32)
#define ROUND_OVER_FRAMES 16

#define SCREEN_BOTTOM 192
#define SHAKE_FRAMES 60
#define SURPRISE_FRAMES 32

static const GXOamAttr versusPanelDust3[] = {
    SPRITE(-16, -18, SPRITE_8X8, 185, 2),
    LAST_SPRITE(-4, -4, SPRITE_8X8, 121, 2)
};

static const GXOamAttr versusPanelDust5[] = {
    SPRITE(5, -11, SPRITE_8X8, 121, 2),
    SPRITE(-8, -8, SPRITE_16X16, 122, 2),
    LAST_SPRITE(-11, -11, SPRITE_8X8, 153, 2)
};

static const GXOamAttr versusPanelDust1[] = {
    SPRITE(-19, -18, SPRITE_16X16, 186, 2),
    SPRITE(-16, 3, SPRITE_8X8, 121, 2),
    SPRITE(9, 1, SPRITE_8X8, 153, 2),
    SPRITE(-8, -8, SPRITE_16X16, 122, 2),
    LAST_SPRITE(5, -18, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 186, 2)
};

static const GXOamAttr versusPanelDust2[] = {
    SPRITE(9, -17, SPRITE_8X8, 185, 2),
    SPRITE(-19, -4, SPRITE_8X8, 185, 2),
    SPRITE(-12, -15, SPRITE_8X8, 121, 2),
    SPRITE(8, -1, SPRITE_8X8, 185, 2),
    LAST_SPRITE(-8, -8, SPRITE_16X16, 186, 2)
};

static const GXOamAttr versusPanelDust4[] = {
    SPRITE(-15, -14, SPRITE_16X16, 186, 2),
    SPRITE(-11, -13, SPRITE_16X16, 25, 2),
    SPRITE(5, -13, SPRITE_8X16, 27, 2),
    SPRITE(-11, 3, SPRITE_16X8, 89, 2),
    LAST_SPRITE(5, 3, SPRITE_8X8, 91, 2)
};

static const GXOamAttr versusPanelDust0[] = {
    SPRITE(5, -11, SPRITE_8X8, 121, 2),
    SPRITE(-12, -12, SPRITE_16X16, 25, 2),
    SPRITE(4, -12, SPRITE_8X16, 27, 2),
    SPRITE(-12, 4, SPRITE_16X8, 89, 2),
    SPRITE(4, 4, SPRITE_8X8, 91, 2),
    SPRITE(-19, -17, SPRITE_16X16, 122, 2),
    SPRITE(-18, 3, SPRITE_16X16, 186, 2),
    LAST_SPRITE(2, 1, SPRITE_16X16, 186, 2)
};

static const GXOamAttr* const versusPanelDustPictures[] = {
    versusPanelDust0, versusPanelDust1, versusPanelDust2, versusPanelDust3, versusPanelDust4, versusPanelDust5
};

static const s32 versusPanelHops[] = { 2, -2, 2, -2, 2 };
static const s32 versusPanelSmallHops[] = { 1, -1, 1, -1, 1 };

const VersusPuzzlePanel::PanelFunction VersusPuzzlePanel::surpriseFunctions[] = {
    &VersusPuzzlePanel::updateNoSurprise, &VersusPuzzlePanel::updateSurpriseHop,
    &VersusPuzzlePanel::updateSurpriseHopAgain
};

const VersusPuzzlePanel::StateFunction VersusPuzzlePanel::signFunctions[] = {
    &VersusPuzzlePanel::updateSignStart, &VersusPuzzlePanel::updateSignComeIn, &VersusPuzzlePanel::updateSignWait,
    &VersusPuzzlePanel::updateSignLeave, &VersusPuzzlePanel::updateSignInCorner
};

// ---------------------------------------------------------------- the points

VersusPuzzlePanel::PlusPoint::PlusPoint()
{
}

VersusPuzzlePanel::PlusPoint::~PlusPoint()
{
}

VersusPuzzlePanel::MinusPoint::MinusPoint()
{
}

VersusPuzzlePanel::MinusPoint::~MinusPoint()
{
}

// "P1" and below it a sign and a one. sign: RED_PLUS or RED_MINUS.
static inline void drawPoint(const Vec2& position, s32 player, s32 sign)
{
    s32 y = position.y >> 12;
    if (y <= 8)
        y = 8;
    s32 x = position.x >> 12;
    if (x >= 248)
        x = 248;
    if (x <= 8)
        x = 8;
    VersusGame::drawPlayerName(player, x, y, ON_BOTH, OWN_PRIORITY);
    drawSpriteOnLower(VersusGame::pictures[sign + player], x - 8, y + 16, NULL);
    drawSpriteOnLower(VersusGame::digitPictures[getPlayerDigits(player) + 1], x + 8, y + 16, NULL);
}

void VersusPuzzlePanel::MinusPoint::draw()
{
    drawPoint(position, player, RED_MINUS);
}

void VersusPuzzlePanel::MinusPoint::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
        return;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void VersusPuzzlePanel::MinusPoint::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y += POINT_WAY;
    player = player_;
    used = true;
    timer = POINT_FRAMES;
}

void VersusPuzzlePanel::PlusPoint::draw()
{
    drawPoint(position, player, RED_PLUS);
}

void VersusPuzzlePanel::PlusPoint::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        VersusScoreboard::blinkPlayer(player, 3);
        remove();
        used = false;
        return;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void VersusPuzzlePanel::PlusPoint::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y -= POINT_WAY;
    player = player_;
    used = true;
    timer = POINT_FRAMES;
}

// ---------------------------------------------------------------- the other consoles

void VersusPuzzlePanel::handleMistakes()
{
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (!mistakePacket.read(i))
            continue;
        minusPool.spawn(getCursorPosition(i), i);
        cursors.disable(i);
        VersusScoreboard::subtractPlayerScore(i, 1);
    }
}

void VersusPuzzlePanel::releasePanels()
{
    for (s32 i = 0; i < panelCount; i++) {
        s32 count = 0;
        if (touchedBy[i] == 0)
            continue;
        for (s32 player = 0; player < NET_CONSOLE_COUNT; player++) {
            if (!readyPacket.read(player) || player + 1 != touchedBy[i])
                continue;
            cursors.disable(player);
            if (player == Net::localAid)
                readyPacket.write(0);
            count++;
        }
        if (count != 0)
            touchedBy[i] = 0;
    }
}

void VersusPuzzlePanel::stopClockWhenSolved()
{
    if (state < PLAY)
        return;
    s32 count = 0;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (solvedPacket.read(i))
            count++;
    }
    if (count != 0)
        stopClock();
}

// The point goes to one player even if two have solved it in the same frame.
bool VersusPuzzlePanel::checkRoundOver()
{
    if (seconds == 0) {
        Sound::lowerMusic();
        state = ROUND_OVER;
        solvedHere = false;
        blinkMistakes();
        timer = ROUND_OVER_FRAMES;
        return true;
    }

    s32 count = 0;
    s32 winner = 0;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        s32 player = getPlayerInOrder(i);
        if (solvedPacket.read(player)) {
            winner = player;
            count++;
            VersusScoreboard::addPlayerScore(player, 1);
            VersusScoreboard::blinkPlayer(player, 3);
            break;
        }
    }
    if (count == 0)
        return false;
    if (solvedPacket.read(Net::localAid)) {
        solvedHere = true;
        timer = ROUND_OVER_FRAMES;
    } else {
        solvedHere = false;
        blinkMistakes();
        timer = ROUND_OVER_FRAMES;
    }
    cursors.disable(ALL_PLAYERS);
    state = ROUND_OVER;
    plusPool.spawn(getCursorPosition(winner), winner);
    return true;
}

// ---------------------------------------------------------------- the time

void VersusPuzzlePanel::drawClock()
{
    if (!clockVisible)
        return;
    drawNumber(128, 24, seconds, ON_UPPER, 0, CENTERED, YELLOW_DIGITS);
    drawSpriteOnUpper(pictures[TIME], 128, 8, NULL);
}

void VersusPuzzlePanel::updateClock()
{
    if (!clockRunning || state >= ROUND_OVER || state < PLAY)
        return;
    frames++;
    if (frames < 60)
        return;
    frames = 0;
    seconds--;
    if (seconds <= 10) {
        if (seconds >= 7)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_B2);
        else if (seconds >= 4)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_B1);
        else if (seconds >= 1)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_B0);
        else
            Sound::playGameSFX(Sound::SFX_VS_PANEL_TIMEUP);
    }
    if ((s16)seconds <= 0) {
        seconds = 0;
        clockRunning = false;
    }
}

void VersusPuzzlePanel::startClock()
{
    clockRunning = true;
}

void VersusPuzzlePanel::stopClock()
{
    clockRunning = false;
}

void VersusPuzzlePanel::resetClock()
{
    clockVisible = true;
    seconds = GAME_SECONDS;
    frames = 0;
}

// ---------------------------------------------------------------- the sphinxes

void VersusPuzzlePanel::drawDust()
{
    for (s32 i = 0; i < MAX_DUST; i++) {
        if (dust[i].visible)
            drawPictureOnBoth(versusPanelDustPictures[dust[i].picture], dust[i].x >> 12, dust[i].y >> 12,
                              OWN_PALETTE, OWN_PRIORITY);
    }
}

void VersusPuzzlePanel::updateDust()
{
    for (s32 i = 0; i < MAX_DUST; i++) {
        Dust& cloud = dust[i];
        if (!cloud.active)
            continue;
        if (!cloud.still) {
            cloud.x += cloud.speedX;
            cloud.y += cloud.speedY;
            cloud.speedY -= 0x300;
            if (cloud.speedX > 0)
                cloud.speedX += 0xC00;
            else
                cloud.speedX -= 0xC00;
        }
        cloud.timer++;
        if (cloud.timer >= 4) {
            cloud.frame++;
            if (cloud.frame >= 5) {
                cloud.active = false;
                cloud.visible = false;
            }
        }
    }
}

void VersusPuzzlePanel::addDust(fx32 x, fx32 y, s32 still)
{
    for (s32 i = 0; i < MAX_DUST; i++) {
        Dust& cloud = dust[i];
        if (cloud.active)
            continue;
        cloud.active = true;
        cloud.visible = true;
        cloud.timer = 0;
        cloud.picture = 0;
        cloud.frame = 0;
        cloud.still = still;
        cloud.speedX = 0;
        cloud.speedY = 0;
        cloud.x = x;
        cloud.y = y;
        if (still)
            cloud.unk16 = 0;
        else
            cloud.unk16 = getSharedRandomBelow(2);
        if (x >= FX32(128))             // away from the edge of the screen
            cloud.speedX = -0x100;
        else
            cloud.speedX = 0x100;
        return;
    }
}

void VersusPuzzlePanel::clearDust()
{
    for (s32 i = 0; i < MAX_DUST; i++) {
        dust[i].active = false;
        dust[i].visible = false;
    }
}

// They shake for a second, then they fly up through both screens.
void VersusPuzzlePanel::updateSphinxes()
{
    if (!sphinxesActive)
        return;
    if (!sphinxesFlying) {
        sphinxTimer++;
        sphinxX = (sphinxTimer >> 1 & 1) ? FX32(2) : -FX32(2);
        if (dustDelay != 0) {
            dustDelay--;
        } else {
            s32 x = getSharedRandomBelow(7) * 5;
            s32 y = getSharedRandomBelow(16) + 176;
            addDust(FX32(x), FX32(y), false);
            x = 256 - getSharedRandomBelow(7) * 5;
            y = getSharedRandomBelow(16) + 176;
            addDust(FX32(x), FX32(y), false);
            dustDelay = 3;
        }
        if (sphinxTimer >= SHAKE_FRAMES) {
            sphinxesFlying++;
            sphinxTimer = 0;
            dustDelay = 0;
            sphinxX = 0;
            sphinxSpeed = FX32(1);
        }
    } else if (sphinxY < FX32(512)) {
        sphinxY += sphinxSpeed;
        sphinxSpeed += FX32(0.125);
        if (sphinxY >= FX32(512))
            sphinxY = FX32(512);
        if (dustDelay != 0) {
            dustDelay--;
        } else {
            // Below them. Between the screens the number stays one of pixels.
            s32 y = sphinxY >> 12;
            if (y >= 0 && y <= SCREEN_BOTTOM)
                y = FX32(SCREEN_BOTTOM - y);
            else if (y >= 256)
                y = FX32(-32 - (y - 256));
            addDust(getSharedRandomBelow(7) * FX32(5), y, true);
            addDust(FX32(256 - getSharedRandomBelow(7) * 5), y, true);
            dustDelay = 2;
        }
    }
    s32 x = sphinxX >> 12;
    s32 y = sphinxY >> 12;
    setBG2Offset(x, y);
    if (y >= 256)
        y = 256;
    setSubBG2Offset(x, y);
}

void VersusPuzzlePanel::startSphinxes()
{
    sphinxesActive = true;
    sphinxX = 0;
    sphinxY = 0;
    unk5D8 = 0;
    sphinxSpeed = 0;
    sphinxTimer = 0;
    dustDelay = 0;
    sphinxesFlying = false;
    Sound::playGameSFX(Sound::SFX_MGS_PNLYOSI2);
}

void VersusPuzzlePanel::resetSphinxes()
{
    sphinxesActive = false;
    setBG2Offset(0, 0);
    setSubBG2Offset(0, 0);
}

void VersusPuzzlePanel::startSurprise()
{
    if (surprises[0].state != SURPRISE_NONE)
        return;
    surprises[0].state = SURPRISE_HOP;
    surprises[0].timer = 0;
    visiblePlanesSub |= GX_PLANE_BG0;
}

void VersusPuzzlePanel::updateSurpriseHopAgain(s32 index)
{
    surprises[index].timer++;
    if (surprises[index].timer >= SURPRISE_FRAMES) {
        surprises[index].timer = 0;
        surprises[index].state = SURPRISE_NONE;
        setSubBG0Offset(0, 0);
        visiblePlanesSub &= ~GX_PLANE_BG0;
        Sound::playSFX(Sound::SFX_MGM_HERU_HEART);
        return;
    }
    surprises[index].y = versusPanelSmallHops[surprises[index].timer >> 3];
    if (surprises[index].timer == 1 || surprises[index].timer == 17)
        Sound::playGameSFX(Sound::SFX_MGS_PNLYOSI);
    setSubBG0Offset(0, surprises[index].y);
}

void VersusPuzzlePanel::updateSurpriseHop(s32 index)
{
    surprises[index].timer++;
    if (surprises[index].timer >= SURPRISE_FRAMES) {
        surprises[index].timer = 0;
        surprises[index].state = SURPRISE_HOP_AGAIN;
        return;
    }
    surprises[index].y = versusPanelHops[surprises[index].timer >> 3];
    if (surprises[index].timer == 1 || surprises[index].timer == 17)
        Sound::playGameSFX(Sound::SFX_MGS_PNLYOSI);
    setSubBG0Offset(0, surprises[index].y);
}

void VersusPuzzlePanel::updateNoSurprise(s32 index)
{
}

void VersusPuzzlePanel::updateSurprise()
{
    if (surprises[0].active)
        (this->*surpriseFunctions[surprises[0].state])(0);
}

void VersusPuzzlePanel::showSurprise()
{
    surprises[0].active = true;
    surprises[0].unk0 = 0;
    surprises[0].y = 0;
    surprises[0].timer = 0;
    surprises[0].state = SURPRISE_NONE;
}

void VersusPuzzlePanel::hideSurprise()
{
    surprises[0].active = false;
}

// ---------------------------------------------------------------- the turns that are left

void VersusPuzzlePanel::resetTurnsLeft()
{
    turnsLeft = solutionLength;
}

void VersusPuzzlePanel::countTurn()
{
    if (turnsLeft != 0)
        turnsLeft--;
}

void VersusPuzzlePanel::showSign()
{
    signVisible = true;
}

void VersusPuzzlePanel::updateSignInCorner()
{
}

void VersusPuzzlePanel::updateSignLeave()
{
    signX += signSpeed;
    signSpeed -= FX32(0.25);
    if ((signX >> 12) > -64)
        return;
    goalStep++;
    signActive = false;
    signVisible = false;
    turnsLeft = solutionLength;
    signTimer = 0;
    showPanels();
    Sound::playGameSFX(Sound::SFX_MGS_PNLBACK);
}

void VersusPuzzlePanel::updateSignWait()
{
    if (signTimer != 0) {
        signTimer--;
        if (signTimer < 0)
            signTimer = 0;
        return;
    }
    signSpeed = -FX32(3);
    signState = SIGN_LEAVE;
}

void VersusPuzzlePanel::updateSignComeIn()
{
    signX += signSpeed;
    signSpeed -= FX32(0.25);
    if ((signX >> 12) > 88)
        return;
    signX = FX32(88);
    signState = SIGN_WAIT;
    signTimer = 128;
}

void VersusPuzzlePanel::updateSignStart()
{
    signX = FX32(272);
    signY = FX32(96);
    signSpeed = -FX32(3);
    signVisible = true;
    signState = SIGN_COME_IN;
}

void VersusPuzzlePanel::updateSign()
{
    if (signActive)
        (this->*signFunctions[signState])();
}

}
