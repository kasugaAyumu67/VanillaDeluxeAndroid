// ov129
#include "Minigame/Games/VersusLakituLaunch.hpp"
#include "Minigame/GamePictures.hpp"

// The two Toads next to the sling, the points and the clouds.
namespace Minigame {

#define TOAD_Y FX32(104)
#define TOAD_FRONT 16                   // of toadPictures[]
#define TOAD_WALK_SPEED FX32(1.5)
#define TOAD_TURN_FRAMES 3
#define TOAD_WALK_FRAMES 6
#define TOAD_IDLE_FRAMES 7
#define TOAD_CHEER_FRAMES 8

#define POPUP_FRAMES 64
#define POPUP_RISE_FRAMES 16            // it shoots up
#define POPUP_Y FX32(72)                // where it begins, below the basket
#define CLOUD_STEPS 4

// Where a Toad turns around, where it begins to slow down, and where it stands: of each one, in pixels.
enum { TOAD_EDGE, TOAD_BRAKE, TOAD_HOME, TOAD_PLACE_COUNT };
static const s32 launchToadLeftPlaces[TOAD_PLACE_COUNT][LAUNCH_TOADS] = { { 32, 160 }, { 40, 168 }, { 64, 192 } };
static const s32 launchToadRightPlaces[TOAD_PLACE_COUNT][LAUNCH_TOADS] = { { 96, 224 }, { 88, 216 }, { 64, 192 } };
static const s32 launchToadStartX[LAUNCH_TOADS] = { 64, 192 };

static const u8 launchToadTurnLeft[TOAD_TURN_FRAMES] = { 6, 5, 4 };       // from the right to the left
static const u8 launchToadTurnRight[TOAD_TURN_FRAMES] = { 4, 5, 6 };
static const u8 launchToadWalkLeft[TOAD_WALK_FRAMES] = { 0, 1, 2, 3, 2, 1 };
static const u8 launchToadWalkRight[TOAD_WALK_FRAMES] = { 7, 8, 9, 10, 9, 8 };
static const u8 launchToadCheer[TOAD_CHEER_FRAMES] = { 11, 12, 13, 14, 15, 14, 13, 12 };
static const u8 launchToadCheerTimes[TOAD_CHEER_FRAMES] = { 4, 2, 3, 2, 4, 2, 3, 2 };
static const u16 launchToadIdle0[TOAD_IDLE_FRAMES] = { 16, 19, 20, 19, 20, 19, 16 };
static const u16 launchToadIdle1[TOAD_IDLE_FRAMES] = { 16, 17, 18, 17, 18, 17, 16 };
static const u16 launchToadIdleTimes[TOAD_IDLE_FRAMES] = { 5, 5, 80, 8, 80, 5, 75 };
static const u16* const launchToadIdle[LAUNCH_TOADS] = { launchToadIdle0, launchToadIdle1 };

static const s32 launchDigits[LAUNCH_PLAYERS] = {
    VersusGame::RED_DIGITS, VersusGame::GREEN_DIGITS, VersusGame::YELLOW_DIGITS, VersusGame::BLUE_DIGITS
};

const VersusLakituLaunch::Function VersusLakituLaunch::toadFunctions[TOAD_STATE_COUNT] = {
    &VersusLakituLaunch::startToad, &VersusLakituLaunch::updateToadStanding, &VersusLakituLaunch::updateToadLeft,
    &VersusLakituLaunch::updateToadRight, &VersusLakituLaunch::chooseToad
};

// ---------------------------------------------------------------- the Toads

void VersusLakituLaunch::drawToads()
{
    for (s32 i = 0; i < LAUNCH_TOADS; i++) {
        if (toads[i].visible)
            drawPictureOnBoth(toadPictures[toads[i].picture], toads[i].x >> 12, toads[i].y >> 12, -1, 2);
    }
}

void VersusLakituLaunch::startCheering()
{
    for (s32 i = 0; i < LAUNCH_TOADS; i++) {
        toads[i].cheering = true;
        toads[i].lastChoice = NO_CHOICE;
        toads[i].repeats = 0;
        toads[i].sameChoices = 0;
    }
}

static inline void goRight(VersusLakituLaunch::Toad& toad)
{
    toad.state = VersusLakituLaunch::TOAD_GOES_RIGHT;
    toad.speed = TOAD_WALK_SPEED;
}

static inline void goLeft(VersusLakituLaunch::Toad& toad)
{
    toad.state = VersusLakituLaunch::TOAD_GOES_LEFT;
    toad.speed = -TOAD_WALK_SPEED;
}

// Something falls down on this one.
void VersusLakituLaunch::avoidShots(s32 index)
{
    Toad& toad = toads[index];
    s32 shotCount = 0;
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        const Shot& shot = shots[i];
        if (!shot.used || shot.state < SHOT_FALLS)
            continue;
        s32 distanceX = (shot.x - toad.x) >> 12;
        s32 distanceY = (shot.y - toad.y) >> 12;
        if (distanceX >= -24 && distanceX <= 24 && distanceY >= 0 && distanceY <= 64) {
            shotCount++;
            break;
        }
    }
    if (shotCount == 0)
        return;
    if (getSharedRandomBelow(2) != 0) {
        goRight(toad);
        toad.toRight = true;
    } else {
        goLeft(toad);
        toad.toRight = false;
    }
    toad.step = WALKS_AWAY;
    toad.picture = TOAD_FRONT;
    toad.frame = 0;
    toad.timer = 0;
}

// Never the same three times in a row.
void VersusLakituLaunch::chooseToad(s32 index)
{
    Toad& toad = toads[index];
    s32 walks = 0;
    if (getSharedRandomBelow(2) != 0) {
        walks = 1;
        if (getSharedRandomBelow(4) != 0)
            goRight(toad);
        else
            goLeft(toad);
        toad.repeats = getSharedRandomBelow(6) + 1;
    } else {
        toad.state = TOAD_STANDS;
        toad.repeats = getSharedRandomBelow(2);
    }

    if (toad.lastChoice != NO_CHOICE) {
        if (walks == toad.lastChoice) {
            toad.sameChoices++;
            if (toad.sameChoices >= 2) {
                if (walks) {
                    toad.state = TOAD_STANDS;
                    toad.repeats = getSharedRandomBelow(2);
                    walks = 0;
                } else {
                    if (getSharedRandomBelow(2) != 0)
                        goRight(toad);
                    else
                        goLeft(toad);
                    toad.repeats = getSharedRandomBelow(6) + 1;
                    walks = 1;
                }
            }
        } else {
            toad.sameChoices = 0;
        }
    }
    toad.lastChoice = walks;
    toad.step = WALKS_AWAY;
    toad.picture = TOAD_FRONT;
    toad.frame = 0;
    toad.timer = 0;
    toad.toRight = true;
}

// Away to the edge, where it turns around, and back home from the other one's way. A cheering Toad goes on to the edge
// there for as often as it has chosen. direction: 1 to the right, -1 to the left.
static inline void walkToad(VersusLakituLaunch::Toad& toad, s32 index, s32 direction,
                            const s32 (*places)[LAUNCH_TOADS], const u8* walkPictures, const u8* turnPictures)
{
    if (toad.step == VersusLakituLaunch::TURNS_ROUND) {
        toad.timer++;
        if (toad.timer < 4)
            return;
        toad.timer = 0;
        toad.frame++;
        if (toad.frame < TOAD_TURN_FRAMES) {
            toad.picture = turnPictures[toad.frame];
            return;
        }
        toad.frame = 0;
        toad.state = direction > 0 ? VersusLakituLaunch::TOAD_GOES_LEFT : VersusLakituLaunch::TOAD_GOES_RIGHT;
        if (toad.cheering && toad.repeats != 0) {
            toad.step = VersusLakituLaunch::WALKS_AWAY;
            toad.repeats--;
        } else {
            toad.step = VersusLakituLaunch::WALKS_HOME;
        }
        return;
    }

    toad.timer++;
    if (toad.timer >= 4) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_WALK_FRAMES)
            toad.frame = 0;
        toad.picture = walkPictures[toad.frame];
    }
    toad.x += toad.speed;
    s32 x = toad.x >> 12;
    if (toad.step == VersusLakituLaunch::WALKS_HOME) {
        s32 home = places[TOAD_HOME][index];
        if (x * direction >= home * direction) {
            toad.x = home << 12;
            toad.speed = 0;
            toad.step = VersusLakituLaunch::WALKS_AWAY;
            toad.state = VersusLakituLaunch::TOAD_STARTS;
            return;
        }
    }
    if (x * direction >= places[TOAD_BRAKE][index] * direction) {
        if (toad.speed * direction >= FX32(0.5))
            toad.speed -= FX32(0.03125) * direction;
    } else {
        toad.speed += FX32(0.03125) * direction;
    }
    s32 edge = places[TOAD_EDGE][index];
    if (x * direction >= edge * direction) {
        toad.x = edge << 12;
        toad.speed = FX32(-1) * direction;
        toad.step++;
        toad.timer = 0;
        toad.frame = 0;
        toad.picture = turnPictures[0];
    }
}

void VersusLakituLaunch::updateToadRight(s32 index)
{
    walkToad(toads[index], index, 1, launchToadRightPlaces, launchToadWalkRight, launchToadTurnLeft);
}

void VersusLakituLaunch::updateToadLeft(s32 index)
{
    walkToad(toads[index], index, -1, launchToadLeftPlaces, launchToadWalkLeft, launchToadTurnRight);
}

void VersusLakituLaunch::updateToadStanding(s32 index)
{
    Toad& toad = toads[index];
    if (toad.cheering) {
        toad.timer++;
        if (toad.timer >= launchToadCheerTimes[toad.frame]) {
            toad.timer = 0;
            toad.frame++;
            if (toad.frame >= TOAD_CHEER_FRAMES) {
                toad.frame = 0;
                if (toad.repeats == 0) {
                    toad.state = TOAD_CHOOSES;
                    toad.picture = TOAD_FRONT;
                    return;
                }
                toad.repeats--;
            }
        }
        toad.picture = launchToadCheer[toad.frame];
        return;
    }

    toad.timer++;
    if (toad.timer >= launchToadIdleTimes[toad.frame]) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_IDLE_FRAMES)
            toad.frame = 0;
        toad.picture = launchToadIdle[index][toad.frame];
    }
    avoidShots(index);
}

void VersusLakituLaunch::startToad(s32 index)
{
    Toad& toad = toads[index];
    toad.picture = TOAD_FRONT;
    toad.frame = 0;
    toad.timer = 0;
    toad.visible = true;
    toad.state = TOAD_STANDS;
}

void VersusLakituLaunch::updateToads()
{
    for (s32 i = 0; i < LAUNCH_TOADS; i++) {
        if (toads[i].used)
            (this->*toadFunctions[toads[i].state])(i);
    }
}

void VersusLakituLaunch::setupToads()
{
    for (s32 i = 0; i < LAUNCH_TOADS; i++) {
        Toad& toad = toads[i];
        toad.used = true;
        toad.visible = false;
        toad.state = TOAD_STARTS;
        toad.step = WALKS_AWAY;
        toad.picture = 0;
        toad.frame = 0;
        toad.toRight = false;
        toad.x = launchToadStartX[i] << 12;
        toad.y = TOAD_Y;
    }
}

void VersusLakituLaunch::clearToads()
{
    for (s32 i = 0; i < LAUNCH_TOADS; i++) {
        toads[i].used = false;
        toads[i].visible = false;
        toads[i].cheering = false;
    }
}

void VersusLakituLaunch::choosePattern()
{
    pattern = getSharedRandomBelow(PATTERN_COUNT);
}

// ---------------------------------------------------------------- a player's points

void VersusLakituLaunch::drawPopups()
{
    for (s32 i = 0; i < LAUNCH_POPUPS; i++) {
        const Popup& popup = popups[i];
        if (popup.visible)
            drawNumber(popup.x >> 12, popup.y >> 12, popup.number, ON_BOTH, -1, CENTERED, launchDigits[popup.player]);
    }
}

void VersusLakituLaunch::updatePopups()
{
    for (s32 i = 0; i < LAUNCH_POPUPS; i++) {
        Popup& popup = popups[i];
        if (!popup.used)
            continue;
        if (!popup.stopped) {
            popup.y += popup.speed;
            popup.speed -= FX32(0.125);
            if (popup.timer == POPUP_FRAMES - POPUP_RISE_FRAMES)
                popup.stopped++;
        }
        if (popup.timer != 0) {
            popup.timer--;
        } else {
            popup.visible = false;
            popup.used = false;
            popup.timer = 0;
        }
    }
}

void VersusLakituLaunch::addPopup(fx32 x, fx32 y, s32 number, s32 player)
{
    for (s32 i = 0; i < LAUNCH_POPUPS; i++) {
        Popup& popup = popups[i];
        if (popup.used)
            continue;
        popup.used = true;
        popup.visible = true;
        popup.x = x;
        popup.y = y + POPUP_Y;
        popup.unkC = 0;
        popup.speed = 0;
        popup.number = number;
        popup.stopped = false;
        popup.timer = POPUP_FRAMES;
        popup.player = player;
        break;
    }
}

// ---------------------------------------------------------------- clouds

void VersusLakituLaunch::drawClouds()
{
    for (s32 i = 0; i < LAUNCH_CLOUDS; i++) {
        const Cloud& cloud = clouds[i];
        if (cloud.visible)
            drawPictureOnBoth(toadCloudPictures[cloud.frame], cloud.x >> 12, cloud.y >> 12, -1, -1);
    }
}

// The timer goes on: only the first picture stays for 8 frames, the others for one each.
void VersusLakituLaunch::updateClouds()
{
    for (s32 i = 0; i < LAUNCH_CLOUDS; i++) {
        Cloud& cloud = clouds[i];
        if (!cloud.used)
            continue;
        cloud.timer++;
        if (cloud.timer < 8)
            continue;
        cloud.frame++;
        if (cloud.frame >= CLOUD_STEPS) {
            cloud.used = false;
            cloud.frame = 0;
            cloud.visible = false;
        }
    }
}

void VersusLakituLaunch::addCloud(fx32 x, fx32 y)
{
    for (s32 i = 0; i < LAUNCH_CLOUDS; i++) {
        Cloud& cloud = clouds[i];
        if (cloud.used)
            continue;
        cloud.x = x;
        cloud.y = y;
        cloud.used = true;
        cloud.timer = 0;
        cloud.unk8 = 0;
        cloud.unkC = 0;
        cloud.visible = true;
        cloud.frame = 0;
        break;
    }
}

}
