// ov129
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Games/SnowballSlam.hpp"
#include "Minigame/Sound.hpp"
#include "System/App.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define AND_PICTURE playerNamePictures[4]
#define AND_WIDTH 22
#define NAME_WIDTH 20
#define ROULETTE_X FX32(128)
#define ROULETTE_Y FX32(96)

#define SNOWMAN_RADIUS FX32(24)                 // for the Yoshis
#define SNOWMAN_HIT_RADIUS FX32(22)
#define SNOWMAN_GONE_SCALE FX32(16)
#define BURST_INTERVAL 16
#define GONE_FRAMES 480

// ---------------------------------------------------------------- the roulette

// The own team stands to the lower right, the other one to the upper left.
bool SnowballSlam::Roulette::draw()
{
    if (!isSet(state))
        return false;
    if (state == &Roulette::updateMoveIn)
        return true;
    s32 shown = (arrangement + steps) % ARRANGEMENT_COUNT;
    const s32* places = Net::connectedConsoleCount == 3 ? placesOf3[shown] : placesOf4[shown];
    s32 ownTeam = places[Net::localAid] & 1;
    s32 ownCount = 0;
    s32 otherCount = 0;
    s32 ownX = 160;
    s32 otherX = 64;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        s32 team = places[i] & 1;
        if (ownTeam != team) {
            s32 y = (position.y >> 12) - 32;
            if (otherCount > 0) {
                drawPictureOnLower(AND_PICTURE, otherX, y, OWN_PALETTE, OWN_PRIORITY);
                otherX += AND_WIDTH;
            }
            drawPlayerName(i, otherX, y, ON_LOWER, OWN_PRIORITY);
            otherX += NAME_WIDTH;
            otherCount++;
        } else {
            if (team != LOWER_TEAM && Net::connectedConsoleCount == 3)
                ownX += AND_WIDTH + NAME_WIDTH;             // only one name
            s32 y = (position.y >> 12) + 32;
            if (ownCount > 0) {
                drawPictureOnLower(AND_PICTURE, ownX, y, OWN_PALETTE, OWN_PRIORITY);
                ownX += AND_WIDTH;
            }
            drawPlayerName(i, ownX, y, ON_LOWER, OWN_PRIORITY);
            ownX += NAME_WIDTH;
            ownCount++;
        }
    }
    drawPictureOnLower(snowballTeamsPicture, position.x >> 12, position.y >> 12, OWN_PALETTE, OWN_PRIORITY);
    return true;
}

bool SnowballSlam::Roulette::update()
{
    if (!isSet(state))
        return true;
    (this->*state)();
    return false;
}

void SnowballSlam::Roulette::updateShow()
{
    if (!Math::stepFx<s32>(timer, 0, 1))
        return;
    Yoshi::enterAll();
    state = NULL;
}

void SnowballSlam::Roulette::startShow()
{
    timer = 90;
    state = &Roulette::updateShow;
}

void SnowballSlam::Roulette::updateSpin()
{
    if (spin())
        startShow();
}

void SnowballSlam::Roulette::startSpin()
{
    state = &Roulette::updateSpin;
}

void SnowballSlam::Roulette::updateMoveIn()
{
    if (Math::stepFx<fx32>(position.y, ROULETTE_Y, FX32(4)))
        startSpin();
    spin();
}

// It is there already.
void SnowballSlam::Roulette::startMoveIn()
{
    position.x = ROULETTE_X;
    position.y = ROULETTE_Y;
    timer = 5;
    state = &Roulette::updateMoveIn;
}

bool SnowballSlam::Roulette::spin()
{
    if (!Math::stepFx<s32>(timer, 0, 1))
        return false;
    if (Math::stepFx<s32>(steps, 0, 1)) {
        Sound::playSFX(Sound::SFX_VS_MENU_GAMEDECISION);
        return true;
    }
    if (steps < 2)
        timer = 20;
    else if (steps < 5)
        timer = 12;
    else
        timer = 5;
    Sound::playSFX(Sound::SFX_VS_MENU_GAMESELECT);
    return false;
}

void SnowballSlam::Roulette::start(s32 arrangement)
{
    steps = ((s32)(Net::getRandom12() * 4) >> 12) + 22;
    this->arrangement = arrangement;
    startMoveIn();
}

// ---------------------------------------------------------------- scores

void SnowballSlam::TeamScore::draw()
{
    s32 count = 0;
    bool isOwn = false;
    s32 offset = App::region == 'J' ? 0 : 2;
    s32 x = position.x;
    s32 y = position.y;
    if (players & 1 << Net::localAid) {
        isOwn = true;
        if (Math::step<s16>(arrowTimer, 50, 1)) {
            arrowFrame ^= 1;
            arrowTimer = 0;
        }
    }
    if (isOwn)
        drawPictureOnBoth(VersusGame::bracketPictures[arrowFrame], x - 15, y, OWN_PALETTE, OWN_PRIORITY);
    for (s32 i = 0; i < PLAYER_COUNT; i++) {
        if ((players & 1 << i) && (Net::consoleStates[i] & Net::CONSOLE_PAIRED)) {
            if (count > 0) {
                drawPictureOnBoth(AND_PICTURE, x, y, OWN_PALETTE, OWN_PRIORITY);
                x += AND_WIDTH;
            }
            drawPlayerName(i, x, y, ON_BOTH, OWN_PRIORITY);
            x += NAME_WIDTH;
            count++;
        }
    }
    if (isOwn)
        drawPictureOnBoth(VersusGame::bracketPictures[arrowFrame + 2], x - 10 + offset, y, OWN_PALETTE, OWN_PRIORITY);

    s32 numberX = position.x + (count == 2 ? 84 : 42) + offset;
    if (score < 100)
        drawNumber(numberX, y, score, ON_BOTH, OWN_PRIORITY, RIGHT_ALIGNED, WHITE_DIGITS);
    else
        drawSmallNumber(numberX, y, score, ON_BOTH, OWN_PRIORITY, RIGHT_ALIGNED, YELLOW_DIGITS);
}

void SnowballSlam::TeamScore::setup(const Vec2& position, u32 players)
{
    this->players = players;
    score = 0;
    arrowFrame = 0;
    arrowTimer = 0;
    this->position.x = position.x;
    this->position.y = position.y;
}

// ---------------------------------------------------------------- points

void SnowballSlam::Points::draw()
{
    s32 x = (position.x - 8) >> 12;
    s32 y = position.y >> 12;
    if (points > 9)
        x -= 8;
    drawSpriteOnBoth(pictures[RED_PLUS + player], x, y, NULL);
    s32 digits;
    switch (player) {
    case 0:
        digits = RED_DIGITS;
        break;
    case 1:
        digits = GREEN_DIGITS;
        break;
    case 2:
        digits = YELLOW_DIGITS;
        break;
    case 3:
        digits = BLUE_DIGITS;
        break;
    default:
        digits = WHITE_DIGITS;
        break;
    }
    drawNumber(x + 16, y, points, ON_BOTH, OWN_PRIORITY, LEFT_ALIGNED, digits);
}

void SnowballSlam::Points::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void SnowballSlam::Points::setup(Vec2 position, s16 player, s16 points)
{
    this->position.x = position.x;
    this->position.y = position.y;
    target.x = this->position.x;
    target.y = this->position.y;
    target.y -= FX32(16);
    this->player = player;
    this->points = points;
    addScore(this->player, points);
    used = true;
    timer = 64;
}

void SnowballSlam::PointsBase::spawnIn(SpritePool* pool, Vec2 position, s16 player, s16 points)
{
    Arguments arguments;
    arguments.position.x = position.x;
    arguments.position.y = position.y;
    arguments.player = player;
    arguments.points = points;
    pool->spawn(&arguments);
}

void SnowballSlam::PointsBase::spawn(const void* arguments)
{
    const Arguments* values = (const Arguments*)arguments;
    setup(Vec2(values->position.x, values->position.y), values->player, values->points);
}

// ---------------------------------------------------------------- snowmen

// The players see their own snowmen on the lower screen: y is negative on the upper one.
inline bool SnowballSlam::Snowman::isOfPlayer(s32 player) const
{
    return (getTeam(player) != LOWER_TEAM && screenPosition.y < 0)
        || (getTeam(player) == LOWER_TEAM && screenPosition.y >= 0);
}

inline bool SnowballSlam::Snowman::isOfOwnTeam() const
{
    return (getTeam(Net::localAid) != LOWER_TEAM && screenPosition.y < 0)
        || (getTeam(Net::localAid) == LOWER_TEAM && screenPosition.y > 0);
}

void SnowballSlam::Snowman::meet(Yoshi* yoshi)
{
    Snowman* snowman = snowmen;
    for (s32 i = 0; i < count; i++, snowman++) {
        if (!snowman->isOfPlayer(yoshi->player))
            continue;
        if (snowman->state == &Snowman::updateStand) {
            Vec3 way = Vec3::sub(yoshi->position, snowman->position);
            fx32 distance = way.length();
            if (distance < SNOWMAN_RADIUS && way.normalizeSafe()) {
                way *= SNOWMAN_RADIUS - distance;
                yoshi->position += way;
            }
        } else if (snowman->state == &Snowman::updateBroken) {
            Vec3 way = Vec3::sub(yoshi->position, snowman->position);
            if (way.length() < SNOWMAN_RADIUS && way.normalizeSafe()) {
                Sound::playGameSFX(Sound::SFX_VS_SWAR_GET_SNOWBALL);
                yoshi->ballsLeft = Net::connectedConsoleCount == 3 && getTeam(yoshi->player) != LOWER_TEAM ? 20 : 10;
                if (Net::localAid == yoshi->player)
                    hideArrows();
                snowman->startGone();
            }
        }
    }
}

void SnowballSlam::Snowman::waitAll()
{
    Snowman* snowman = snowmen;
    for (s32 i = 0; i < count; i++)
        snowman++->startWait();
}

void SnowballSlam::Snowman::standAll()
{
    Snowman* snowman = snowmen;
    for (s32 i = 0; i < count; i++)
        snowman++->startStand();
}

void SnowballSlam::Snowman::hideArrows()
{
    arrowsShown = false;
    Snowman* snowman = snowmen;
    if (getTeam(Net::localAid) != LOWER_TEAM) {
        for (s32 i = 0; i < count; i++, snowman++) {
            if (snowman->screenPosition.y < 0)
                snowman->showsArrow = false;
        }
    } else {
        for (s32 i = 0; i < count; i++, snowman++) {
            if (snowman->screenPosition.y > 0)
                snowman->showsArrow = false;
        }
    }
}

void SnowballSlam::Snowman::showArrows()
{
    arrowsShown = true;
    Snowman* snowman = snowmen;
    if (getTeam(Net::localAid) != LOWER_TEAM) {
        for (s32 i = 0; i < count; i++, snowman++) {
            if (snowman->screenPosition.y < 0)
                snowman->showsArrow = true;
        }
    } else {
        for (s32 i = 0; i < count; i++, snowman++) {
            if (snowman->screenPosition.y > 0)
                snowman->showsArrow = true;
        }
    }
}

void SnowballSlam::Snowman::drawAll()
{
    Snowman* snowman = snowmen;
    for (s32 i = 0; i < count; i++)
        snowman++->draw();
}

void SnowballSlam::Snowman::updateAll()
{
    Snowman* snowman = snowmen;
    for (s32 i = 0; i < count; i++)
        snowman++->update();
}

void SnowballSlam::Snowman::placeAll()
{
    Vec2s places[SNOWMAN_COUNT] = {
        { 20, 104 }, { 128, 128 }, { 236, 152 },
        { 20, (s16)(-104 - getScreenGap()) }, { 128, (s16)(-128 - getScreenGap()) }, { 236, (s16)(-152 - getScreenGap()) }
    };
    Snowman* snowman = snowmen;
    for (s32 i = 0; i < count; i++) {
        Vec2s place = places[i];
        snowman++->setup(place);
    }
}

void SnowballSlam::Snowman::init(Snowman* snowmen, s32 count)
{
    Snowman::snowmen = snowmen;
    Snowman::count = count;
}

void SnowballSlam::Snowman::draw()
{
    if (state == &Snowman::updateGone && scale.x == SNOWMAN_GONE_SCALE)
        return;
    Vec2s place = screenPosition;
    turnFromPlayer(Net::localAid, &place);
    sprite.draw(place.x, place.y);
    if (showsArrow && sprite.frame == 0)
        arrow.draw(place.x + 16, place.y - 12);
}

void SnowballSlam::Snowman::update()
{
    (this->*state)();
    sprite.update();
    arrow.update();
}

void SnowballSlam::Snowman::setup(const Vec2s& place)
{
    sprite.start(&snowmanAnimation, SpriteAnimation::BOTH_SCREENS, 1, true, true);
    sprite.playing = false;
    sprite.screenGap = getScreenGap();
    arrow.start(&snowmanArrowAnimation, SpriteAnimation::BOTH_SCREENS, SpriteAnimation::FOREVER, true, true);
    arrow.screenGap = getScreenGap();
    sprite.setFrame(0);
    screenPosition.x = place.x;
    screenPosition.y = place.y;
    scale.x = FX32(1);
    scale.y = FX32(1);
    screenToWorld(&screenPosition, &position);
    startWait();
    showsArrow = false;
    add();
}

void SnowballSlam::Snowman::updateRevive()
{
    bool isDone = Math::stepFx<fx32>(scale.x, FX32(1), FX32(0.125));
    scale.y = scale.x;
    sprite.scale.x = scale.x;
    sprite.scale.y = scale.y;
    if (isDone) {
        showsArrow = arrowsShown && isOfOwnTeam();
        timer = 0;
        startStand();
    } else if (Math::stepFx<s32>(timer, BURST_INTERVAL, 1)) {
        burst(position);
        timer = 0;
    }
}

// The game hasn't set the place on the screen that decides on the side the sound comes from, here and in startBroken().
void SnowballSlam::Snowman::startRevive()
{
    Vec2s place;
    turnFromPlayer(Net::localAid, &place);
    s32 pan;
    if (place.x > 32)
        pan = 20;
    else if (place.x < -32)
        pan = 64;
    else
        pan = 108;
    scale.x = SNOWMAN_GONE_SCALE;
    scale.y = SNOWMAN_GONE_SCALE;
    sprite.setFrame(0);
    sprite.playing = false;
    burst(position);
    Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_VS_SWAR_RIVIVAL, Sound::SET_PAN, 0, 0, pan);
    showsArrow = false;
    timer = 0;
    state = &Snowman::updateRevive;
}

void SnowballSlam::Snowman::updateGone()
{
    Math::stepFx<fx32>(scale.x, SNOWMAN_GONE_SCALE, FX32(0.125));
    scale.y = scale.x;
    sprite.scale.x = scale.x;
    sprite.scale.y = scale.y;
    if (Math::stepFx<s32>(timer, 0, 1))
        startRevive();
}

void SnowballSlam::Snowman::startGone()
{
    timer = GONE_FRAMES;
    state = &Snowman::updateGone;
}

void SnowballSlam::Snowman::updateBroken()
{
}

void SnowballSlam::Snowman::startBroken()
{
    Vec2s place;
    turnFromPlayer(Net::localAid, &place);
    s32 pan;
    if (place.x > 32)
        pan = 20;
    else if (place.x < -32)
        pan = 64;
    else
        pan = 108;
    sprite.playing = true;
    burst(position);
    Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_VS_SWAR_BREAK_SNOWMAN, Sound::SET_PAN, 0, 0, pan);
    showsArrow = false;
    state = &Snowman::updateBroken;
}

// Its own team breaks it with a touch.
void SnowballSlam::Snowman::updateStand()
{
    for (s32 i = 0; i < PLAYER_COUNT; i++) {
        if ((getTeam(i) == LOWER_TEAM && screenPosition.y < 0) || (getTeam(i) != LOWER_TEAM && screenPosition.y >= 0))
            continue;
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED) || !Touch::isPressed(Touch::consoles[i]))
            continue;
        Vec2s touch = { Touch::consoles[i].x, Touch::consoles[i].y };
        Vec3 touched;
        screenToWorld(i, &touch, &touched);
        Vec3 way = Vec3::sub(touched, position);
        if (way.length() < FX32(10)) {
            startBroken();
        } else {
            if (getTeam(i) != LOWER_TEAM)               // the head
                way.y += FX32(16);
            else
                way.y -= FX32(16);
            if (way.length() < FX32(8))
                startBroken();
        }
    }
}

void SnowballSlam::Snowman::startStand()
{
    state = &Snowman::updateStand;
}

void SnowballSlam::Snowman::updateWait()
{
}

void SnowballSlam::Snowman::startWait()
{
    state = &Snowman::updateWait;
}

bool SnowballSlam::Snowman::hit(Snowball* ball)
{
    if (state != &Snowman::updateStand)
        return false;
    if (getTeam(ball->player) != LOWER_TEAM && screenPosition.y < 0)
        return false;
    if (getTeam(ball->player) == LOWER_TEAM && screenPosition.y >= 0)
        return false;
    Vec3 way = Vec3::sub(ball->position, position);
    way.z = 0;
    if (way.length() >= SNOWMAN_HIT_RADIUS)
        return false;
    Vec2s place = screenPosition;
    turnFromPlayer(Net::localAid, &place);
    showPoints(&place, ball->player, 1);
    startBroken();
    return true;
}

void SnowballSlam::Target::add()
{
    Target** link = &first;
    while (*link != NULL && *link != this)
        link = &(*link)->next;
    *link = this;
    next = NULL;
}

SnowballSlam::Snowman* SnowballSlam::Snowman::snowmen;
s32 SnowballSlam::Snowman::count;
BOOL SnowballSlam::Snowman::arrowsShown;
SnowballSlam::Target* SnowballSlam::Target::first;

}
