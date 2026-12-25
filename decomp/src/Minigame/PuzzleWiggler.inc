#include "Minigame/PuzzleWiggler.hpp"

#include "Math/Math.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

// The bodies of PuzzleWiggler.cpp (ov128) and VersusWiggler.cpp (ov129), which define first what differs:
// WANTED_WIGGLER_Y (on the upper screen), how often an arrangement comes, and ONE_PLAYER_WIGGLER.
namespace Minigame {

#define WIGGLER_SPEED FX32(0.625)
#define FURIOUS_WIGGLER_SPEED FX32(1)
#define WIGGLER_SWAY_SPEED 0x600
#define FURIOUS_WIGGLER_SWAY_SPEED 0x900
#define WIGGLER_HEAD_DISTANCE 16
#define MAX_WIGGLER_BEND 0x2000                 // from one segment to the next
#define WIGGLER_COLUMNS 3

s32 PuzzleWiggler::count = 3;
s16 PuzzleWiggler::arrangement;
u16 PuzzleWiggler::twinPattern;
s16 PuzzleWiggler::twinCount;
u16 PuzzleWiggler::twins[4];
u16 PuzzleWiggler::usedPatterns[MAX_PUZZLE_WIGGLERS + 1];

GXOamAttr* const PuzzleWiggler::pictures[11] = {
    wigglerBlinkPicture, wigglerFrownPicture, wigglerFacePicture, wigglerAngryPictures[0], wigglerFuriousPicture,
    wigglerOpenMouthPictures[0], wigglerOpenMouthPictures[1],
    wigglerBodyPictures[0], wigglerBodyPictures[3], wigglerBodyPictures[6], wigglerBodyPictures[9]
};

// How a segment turns with the swaying: the head differently, the others less and less.
inline s16 PuzzleWiggler::getTilt(s32 segment, s16 phase)
{
    if (asleep)
        return 0;
    if (segment == 0)
        return FX_Sin(phase) >> 1;
    return FX_Mul(FX_Sin(phase), FX32(1.5) - FX32(0.125) * segment);
}

void PuzzleWiggler::drawOnUpper()
{
    Vec2 places[WIGGLER_SEGMENTS];
    places[WIGGLER_SEGMENTS - 1].x = FX32(180);
    places[WIGGLER_SEGMENTS - 1].y = WANTED_WIGGLER_Y;
    for (s32 i = WIGGLER_SEGMENTS - 2; i >= 0; i--) {
        places[i] = places[i + 1];
        places[i].x -= distances[i] + FX32(2) * (i + 1);
    }

    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        s16 angle = -0x4000;
        Vec2 place = places[i];
        Vec2 side(0, FX32(1));
        s16 phase = swayAngle - 0x1800 * i;
        side.applyRot(angle);
        angle += getTilt(i, phase);
        Vec2 sway = side.mul(FX_Sin(phase * 2));
        place.x += sway.x;
        place.y += sway.y;

        s32 palette = getPalette(i);
        drawSprite(TOP_SCREEN, pictures[getPicture(i)], place.x >> 12, place.y >> 12, palette, OWN_PRIORITY, FX32(1),
                   (u16)angle);
        if (i == 0 && asleep && canBeTouched()) {
            Vec2 bubble(FX32(2), -FX32(24));
            bubble.applyRot(angle);
            bubble.x += place.x;
            bubble.y += place.y;
            drawSprite(TOP_SCREEN, wigglerDropPictures[0], bubble.x >> 12, bubble.y >> 12, OWN_PALETTE, OWN_PRIORITY,
                       FX_Inv((FX_Sin(phase) >> 2) + FX32(0.75)), (u16)angle);
        }
    }
}

void PuzzleWiggler::drawOnLower()
{
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        s16 angle = angles[i];
        Vec2 place = segments[i];
        Vec2 side(0, FX32(1));
        s16 phase = swayAngle - 0x1800 * i;
        side.applyRot(angle);
        angle += getTilt(i, phase);
        if (count >= 6)
            angle &= 0xFC00;                    // there are only 32 matrices for all sprites
        Vec2 sway = side.mul(FX_Sin(phase * 2));
        place.x += sway.x;
        place.y += sway.y;

        s32 palette = getPalette(i);
        drawSprite(BOTTOM_SCREEN, pictures[getPicture(i)], place.x >> 12, place.y >> 12, palette, OWN_PRIORITY, FX32(1),
                   (u16)angle);
        if (i != 0)
            continue;
        if (asleep && bubbleTime > 0) {
            s32 frame = (FX32(3) - bubbleTime) >> 12;
            Vec2 bubble(FX32(2), -FX32(24));
            bubble.applyRot(angle);
            bubble.x += place.x;
            bubble.y += place.y;
            fx32 scale = frame == 0 ? FX_Inv((FX_Sin(phase) >> 2) + FX32(0.75)) : FX32(1);
            drawSprite(BOTTOM_SCREEN, wigglerDropPictures[frame], bubble.x >> 12, bubble.y >> 12, OWN_PALETTE, OWN_PRIORITY,
                       scale, (u16)angle);
        } else if (updateFunction == &PuzzleWiggler::updateAnger && angerTimer > 26 && angerTimer < 48) {
            s32 frame = 0;
            Vec2 steam(0, -FX32(20));
            if (angerTimer < 38) {
                frame = 1;
                steam.y -= (48 - angerTimer) * FX32(0.375);
            }
            steam.applyRot(angle);
            steam.x += place.x;
            steam.y += place.y;
            drawSprite(BOTTOM_SCREEN, wigglerSteamPictures[frame], steam.x >> 12, steam.y >> 12, OWN_PALETTE, OWN_PRIORITY,
                       FX32(1), angle & 0xF800);
        }
    }
}

// The body gets shorter, first at the end.
inline void PuzzleWiggler::pullTogether()
{
    timer++;
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        if (timer > (WIGGLER_SEGMENTS - i) * 3)
            Math::lerpFx32(distances[i], FX32(9.5), FX32(0.25), FX32(0.125) + 0x140 * i);
    }
    followTail();
}

void PuzzleWiggler::updateLaughing()
{
    (this->*nextFunction)();
    if (face == LAUGHING)
        pullTogether();
}

void PuzzleWiggler::updateScreaming()
{
    if (Math::step<s16>(angerTimer, 0, 1)) {
        asleep = false;
        furious = true;
        furyTimer = 33;
        targetSpeed = FURIOUS_WIGGLER_SPEED;
        swaySpeed = FURIOUS_WIGGLER_SWAY_SPEED;
        face = SCREAMING;
    } else {
        (this->*nextFunction)();
        if (angerTimer == 48 && face != FURIOUS)
            face = ANGRY;
    }
    if (face == SCREAMING)
        pullTogether();
}

inline void PuzzleWiggler::placeHead()
{
    Vec2 neck(0, -FX32(WIGGLER_HEAD_DISTANCE));
    neck.applyRot(angles[0]);
    segments[0] = segments[1].add(neck);
}

void PuzzleWiggler::updateWaking()
{
    Math::stepFx<fx32>(bubbleTime, 0, FX32(0.125));
    if (Math::step<s16>(turnTimer, 0, 1)) {
        if (nextFunction == &PuzzleWiggler::updateAsleep) {
            asleep = true;
            bubbleTime = FX32(3);
            furious = false;
            face = EYES_CLOSED;
        }
        return;
    }
    Math::stepFx<s16>(angles[0], direction - 0x1000, 0x400);
    placeHead();
    face = turnTimer & 16 && turnTimer >= 56 ? EYES_CLOSED : FROWNING;
}

void PuzzleWiggler::updateAnger()
{
    angerTimer--;
    if (angerTimer == 0) {
        asleep = false;
        furious = true;
        targetSpeed = FURIOUS_WIGGLER_SPEED;
        swaySpeed = FURIOUS_WIGGLER_SWAY_SPEED;
        face = FURIOUS;
        furyTimer = 120;
        updateFunction = nextFunction;
        return;
    }
    (this->*nextFunction)();
    if (angerTimer == 48) {
        if (!silent)
            Sound::playGameSFX(Sound::SFX_MGS_HGEKIDO);
        face = ANGRY;
    }
}

#ifdef ONE_PLAYER_WIGGLER
void PuzzleWiggler::updateDisturbed()
{
    Math::stepFx<fx32>(bubbleTime, 0, FX32(0.125));
    turnTimer--;
    if (turnTimer == 0) {
        if (nextFunction == &PuzzleWiggler::updateAsleep) {
            asleep = true;
            bubbleTime = FX32(3);
            furious = false;
            face = EYES_CLOSED;
        } else {
            asleep = false;
            furious = false;
            targetSpeed = WIGGLER_SPEED;
            swaySpeed = WIGGLER_SWAY_SPEED;
            face = CALM;
            soundID = 0;
            sfx = Sound::SFX_MGS_HWALK;
        }
        updateFunction = nextFunction;
        return;
    }
    Math::stepFx<s16>(angles[0], direction - 0x1000, 0x400);
    placeHead();
    face = turnTimer & 16 && turnTimer >= 56 ? EYES_CLOSED : FROWNING;
}
#endif

void PuzzleWiggler::updateSway()
{
    if (updateFunction == &PuzzleWiggler::updateAsleep && !silent) {
        s16 next = swayAngle + swaySpeed;
        if (swayAngle < 0 && next > 0)
            Sound::playGameSFX(Sound::SFX_MGS_HANABUE);
        else if (swayAngle > 0 && next < 0)
            Sound::playGameSFX(Sound::SFX_MGS_IBIKIH);
    }
    swayAngle += swaySpeed;
}

void PuzzleWiggler::update()
{
    if (moving) {
        Math::stepFx<fx32>(speed, targetSpeed, speed < WIGGLER_SPEED ? FX32(0.25) : FX32(1));
        Vec2 way(0, -speed);
        way.applyRot(angles[1]);
        segments[1].x += way.x;
        segments[1].y += way.y;
        if (furious) {
            furyTimer--;
            if (furyTimer == 0)
                calmDown();
        }
    }
    if (sfx != 0 && !silent)
        soundID = Sound::runSound(soundID, Sound::SFX_ARCHIVE, sfx, Sound::SET_PITCH, 0, furious ? 500 : 0, 0, 0);
    else
        soundID = 0;
    if (isSet(updateFunction))
        (this->*updateFunction)();
    if (moving)
        follow();
}

bool PuzzleWiggler::isTouched(const Vec2& point)
{
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        if (segments[i].distance(point) < FX32(20))
            return true;
    }
    return false;
}

bool PuzzleWiggler::canBeTouched()
{
    return !furious && updateFunction == usualFunction;
}

void PuzzleWiggler::scream()
{
    if (updateFunction == &PuzzleWiggler::updateAsleep) {
        furious = false;
        turnTimer = 96;
        if (!silent)
            Sound::playGameSFX(Sound::SFX_MGS_HAJIKE);
        updateFunction = &PuzzleWiggler::updateWaking;
        return;
    }
    if (updateFunction != &PuzzleWiggler::updateAnger) {
        angerTimer = 49;
        nextFunction = usualFunction;
        Sound::playGameSFX(Sound::SFX_MGS_HDAMAGE);
    }
    timer = 0;
    updateFunction = &PuzzleWiggler::updateScreaming;
}

void PuzzleWiggler::laugh()
{
    if (updateFunction == &PuzzleWiggler::updateAsleep) {
        furious = false;
        turnTimer = 96;
        if (!silent)
            Sound::playGameSFX(Sound::SFX_MGS_HAJIKE);
        updateFunction = &PuzzleWiggler::updateWaking;
        return;
    }
    face = LAUGHING;
    timer = 0;
    nextFunction = usualFunction;
    updateFunction = &PuzzleWiggler::updateLaughing;
}

void PuzzleWiggler::calmDown()
{
    targetSpeed = WIGGLER_SPEED;
    swaySpeed = WIGGLER_SWAY_SPEED;
    furyTimer = 0;
    furious = false;
    asleep = false;
    face = CALM;
}

#ifdef ONE_PLAYER_WIGGLER
void PuzzleWiggler::disturb(fx32 distance)
{
    disturbances++;
    if (usualFunction == &PuzzleWiggler::updateAsleep && disturbances < 3) {
        furious = false;
        turnTimer = (Net::getRandom() & 32) + 96;
        if (disturbances == 1) {
            nextFunction = &PuzzleWiggler::updateAsleep;
            usualFunction = nextFunction;
        } else {
            nextFunction = &PuzzleWiggler::updateWandering;
            usualFunction = nextFunction;
        }
        if (!silent)
            Sound::playGameSFX(Sound::SFX_MGS_HAJIKE);
        updateFunction = &PuzzleWiggler::updateDisturbed;
        return;
    }
    speed = 0;
    angerTimer = (distance >> 12) / 4 + 49;
    nextFunction = usualFunction;
    updateFunction = &PuzzleWiggler::updateAnger;
}
#endif

// The redder, the angrier.
s32 PuzzleWiggler::getPalette(s32 segment)
{
    if (furious) {
        if (furyTimer > 32)
            return 1;
        if (furyTimer > 16) {
            face = ANGRY;
            return 5;
        }
        return furyTimer > 0 ? 4 : 0;
    }
    if (updateFunction == &PuzzleWiggler::updateAnger || updateFunction == &PuzzleWiggler::updateScreaming) {
        if (angerTimer < 16)
            return 5;
        if (angerTimer < 32)
            return 4;
    }
    return 0;
}

s32 PuzzleWiggler::getPicture(s32 segment)
{
    switch (segment) {
    case 0:
        return face;
    case 1:
        return (pattern & 3) + BODY;
    case 2:
        return (pattern >> 2 & 3) + BODY;
    case 3:
        return (pattern >> 4 & 3) + BODY;
    default:
        return (pattern >> 6 & 3) + BODY;
    }
}

u16 PuzzleWiggler::makePattern(s32 index, u32 mask)
{
    bool isTwin = false;
    for (s32 i = 0; i < twinCount; i++) {
        if (index == twins[i]) {
            isTwin = true;
            break;
        }
    }

    u16 pattern = Net::getRandom() & mask;
    if (isTwin)
        pattern = (pattern & 0xF0) | twinPattern;
    for (s32 i = 0; i < index; i++) {
        if (pattern == usedPatterns[i]) {       // another one, compared with all from the beginning
            pattern = Net::getRandom() & mask;
            if (isTwin)
                pattern = (pattern & 0xF0) | twinPattern;
            i = -1;
        }
    }
    usedPatterns[index] = pattern;
    return pattern;
}

void PuzzleWiggler::chooseTwins(s32 twinCount_)
{
    twinPattern = Net::getRandom() & 15;
    twinCount = twinCount_;
    for (s32 i = 0; i < twinCount_; i++) {
        twins[i] = getRandomNumber(count);
        for (s32 j = 0; j < i;) {
            if (twins[j] == twins[i]) {
                twins[i] = getRandomNumber(count);
                j = 0;
            } else {
                j++;
            }
        }
    }
}

s32 PuzzleWiggler::getRandomArrangement()
{
    fx32 number = Net::getRandom12();
    if (number < ASLEEP_CHANCE)
        return ASLEEP_IN_ROWS;
    if (number < ASLEEP_CHANCE + CROSSING_CHANCE)
        return CROSSING;
    if (number < ASLEEP_CHANCE + CROSSING_CHANCE + WANDERING_CHANCE)
        return WANDERING;
    return IN_ROWS;
}

s32 PuzzleWiggler::stayInside()
{
    u8 edges = 0;
    if (segments[1].x >= FX32(232)) {
        segments[1].x = FX32(232);
        edges |= RIGHT_EDGE;
    } else if (segments[1].x <= FX32(24)) {
        segments[1].x = FX32(24);
        edges |= LEFT_EDGE;
    }
    if (segments[1].y >= FX32(168)) {
        segments[1].y = FX32(168);
        edges |= LOWER_EDGE;
    } else if (segments[1].y <= FX32(24)) {
        segments[1].y = FX32(24);
        edges |= UPPER_EDGE;
    }
    return edges;
}

// Keeps a segment's angle near enough to that of the one before it; returns what was too much.
static inline s16 limitBend(s16& angle, s16 previous)
{
    s16 bend = previous - angle;
    if (bend > MAX_WIGGLER_BEND) {
        angle = previous - MAX_WIGGLER_BEND;
        return bend - MAX_WIGGLER_BEND;
    }
    if (bend < -MAX_WIGGLER_BEND) {
        angle = previous + MAX_WIGGLER_BEND;
        return bend + MAX_WIGGLER_BEND;
    }
    return 0;
}

void PuzzleWiggler::follow()
{
    if (asleep)
        return;
    Math::lerp(angles[1], direction, 8, 0x100);
    for (s32 i = 2; i < WIGGLER_SEGMENTS; i++) {
        Vec2 link = segments[i].sub(segments[i - 1]);
        if (link.normalizeSafe()) {
            link *= distances[i] + FX32(2) * i;
            s16 angle = -Math::atan2(link.x, link.y);
            s16 rest = limitBend(angle, angles[i - 1]);
            Math::lerp(angles[i], angle, 2, 0x100);
            link.applyRot(rest - (angle - angles[i]));
        }
        segments[i] = segments[i - 1].add(link);
    }
    Math::lerp(angles[0], direction, 8, 0x100);
    placeHead();
}

void PuzzleWiggler::followTail()
{
    for (s32 i = WIGGLER_SEGMENTS - 1; i >= 1; i--) {
        Vec2 link = segments[i].sub(segments[i - 1]);
        if (link.normalizeSafe()) {
            link *= distances[i] + FX32(2) * i;
            s16 angle = -Math::atan2(link.x, link.y);
            s16 rest = limitBend(angle, angles[i - 1]);
            link.applyRot(rest - (angle - angles[i]));
        }
        segments[i - 1] = segments[i].sub(link);
    }
    placeHead();
}

void PuzzleWiggler::followAtOnce()
{
    for (s32 i = 2; i < WIGGLER_SEGMENTS; i++) {
        Vec2 link = segments[i].sub(segments[i - 1]);
        if (link.normalizeSafe()) {
            link *= FX32(16) + FX32(2) * i;
            s16 angle = -Math::atan2(link.x, link.y);
            s16 rest = limitBend(angle, angles[i - 1]);
            angles[i] = angle;
            link.applyRot(rest);
        }
        segments[i] = segments[i - 1].add(link);
    }
    angles[0] = angles[1] + ((angles[1] - angles[2]) >> 2);
    placeHead();
}

inline void PuzzleWiggler::comeBack()
{
    if (direction < 0 && segments[0].x < -FX32(96)) {
        for (s32 i = 0; i < WIGGLER_SEGMENTS; i++)
            segments[i].x += FX32(368);
    } else if (direction > 0 && segments[0].x > FX32(352)) {
        for (s32 i = 0; i < WIGGLER_SEGMENTS; i++)
            segments[i].x -= FX32(368);
    }
}

void PuzzleWiggler::updateInRows()
{
    comeBack();
}

inline void PuzzleWiggler::start(StateFunction function)
{
    soundID = 0;
    sfx = Sound::SFX_MGS_HWALK;
    updateFunction = function;
    usualFunction = updateFunction;
}

void PuzzleWiggler::setupInRows(s32 index)
{
    speed = WIGGLER_SPEED;
    targetSpeed = WIGGLER_SPEED;
    s32 row = index / WIGGLER_COLUMNS;
    s32 column = index % WIGGLER_COLUMNS;
    s32 lastRow = count / WIGGLER_COLUMNS - 1;
    fx32 upper = FX_Div(row << 12, lastRow << 12);
    fx32 lower = FX_Div((lastRow - row) << 12, lastRow << 12);
    fx32 right = FX_Div(column << 12, FX32(WIGGLER_COLUMNS - 1));
    fx32 left = FX_Div((WIGGLER_COLUMNS - 1 - column) << 12, FX32(WIGGLER_COLUMNS - 1));

    fx32 rightX;                                // of the last column and of the first one
    fx32 leftX;
    if (row & 1) {
        direction = -0x4000;
        swayAngle = -0x8000;
        rightX = FX32(8);
        leftX = FX32(254);
    } else {
        direction = 0x4000;
        swayAngle = 0;
        rightX = FX32(256);
        leftX = FX32(10);
    }
    Vec2 place(FX_Mul(rightX, right) + FX_Mul(leftX, left), FX_Mul(FX32(16), upper) + FX_Mul(FX32(176), lower));
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        segments[i] = place;
        if (direction < 0)
            segments[i].x += FX32(32) * i;
        else
            segments[i].x -= FX32(32) * i;
        angles[i] = direction;
    }
    followAtOnce();
    start(&PuzzleWiggler::updateInRows);
}

// At most 45 degrees at once.
inline void PuzzleWiggler::turnTo(fx32 x, fx32 y)
{
    s32 turn = (s16)(Math::atan2(x - segments[1].x, -(y - segments[1].y)) - angles[0]);
    if (turn > 0x2000)
        turn = 0x2000;
    else if (turn < -0x2000)
        turn = -0x2000;
    direction = angles[1] + turn;
}

void PuzzleWiggler::updateWandering()
{
    if (stayInside() != 0) {
        turnTo(FX32(128), FX32(96));
        return;
    }
    turnTimer--;
    if (turnTimer < 0) {
        turnTimer = getRandomNumber(30) + 60;
        fx32 x = Net::getRandom12() * 256;
        fx32 y = Net::getRandom12() * 192;
        turnTo(x, y);
    }
}

void PuzzleWiggler::setupWandering(s32 index)
{
    speed = WIGGLER_SPEED;
    targetSpeed = WIGGLER_SPEED;
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        segments[i].x = Net::getRandom12() * 256;
        segments[i].y = Net::getRandom12() * 192;
        angles[i] = Net::getRandom() >> 16;
    }
    direction = (angles[0] + angles[1]) >> 1;
    stayInside();
    followAtOnce();
    turnTimer = 30;
    start(&PuzzleWiggler::updateWandering);
}

void PuzzleWiggler::updateCrossing()
{
    comeBack();
}

void PuzzleWiggler::setupCrossing(s32 index)
{
    speed = WIGGLER_SPEED;
    targetSpeed = WIGGLER_SPEED;
    s32 last = count - 1;
    fx32 upper = FX_Div(index << 12, last << 12);
    fx32 lower = FX_Div((last - index) << 12, last << 12);
    s32 space = (last - 2) * 8;                 // that more of them take
    Vec2 place(0, FX_Mul((40 - space) << 12, upper) + FX_Mul((space + 152) << 12, lower));
    if (Net::getRandom() >> 16 & 0x800) {
        direction = -0x4000;
        place.x = FX32(128) + Net::getRandom12() * 128;
    } else {
        direction = 0x4000;
        place.x = FX32(128) - Net::getRandom12() * 128;
    }
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++) {
        segments[i] = place;
        if (direction < 0)
            segments[i].x += FX32(32) * i;
        else
            segments[i].x -= FX32(32) * i;
        angles[i] = direction;
    }
    followAtOnce();
    start(&PuzzleWiggler::updateCrossing);
}

void PuzzleWiggler::updateAsleep()
{
    Math::stepFx<s16>(angles[0], direction - 0x2000, 0x100);
}

void PuzzleWiggler::setupAsleep(s32 index)
{
    asleep = true;
    bubbleTime = FX32(3);
    face = EYES_CLOSED;
    swaySpeed = 0x200;
    speed = 0;
    targetSpeed = 0;
    s32 last = count - 1;
    fx32 upper = FX_Div(index << 12, last << 12);
    fx32 lower = FX_Div((last - index) << 12, last << 12);
    s32 space = (last - 2) * 8;
    fx32 y = FX_Mul((64 - space) << 12, upper) + FX_Mul((space + 152) << 12, lower);
    fx32 x = index & 1 ? FX32(168) : FX32(56);

    direction = -0x8000;
    segments[0] = Vec2(x, y);
    angles[0] = direction - 0x2000;
    for (s32 i = 1; i < WIGGLER_SEGMENTS; i++) {
        Vec2 link(0, FX32(16) + FX32(2) * i);
        link.applyRot(angles[i - 1] + 0x2000);
        angles[i] = angles[i - 1] + 0x2000;
        segments[i] = segments[i - 1].add(link);
    }
    followAtOnce();
    angles[0] = direction - 0x2000;
    placeHead();
    updateFunction = &PuzzleWiggler::updateAsleep;
    usualFunction = updateFunction;
}

void PuzzleWiggler::setup(s32 index_, s32 level_)
{
    soundID = 0;
    sfx = 0;
    silent = true;
    index = index_;
    disturbances = 0;
    swayAngle = Net::getRandom() & 0xFFF0;
    swaySpeed = WIGGLER_SWAY_SPEED;
    furious = false;
    asleep = false;
    face = CALM;
    level = level_;
    moving = true;
    for (s32 i = 0; i < WIGGLER_SEGMENTS; i++)
        distances[i] = FX32(16);
    pattern = makePattern(index_, 0xFF);

    switch (arrangement) {
    case ASLEEP_IN_ROWS:
        setupAsleep(index_);
        break;
    case CROSSING:
        setupCrossing(index_);
        break;
    case WANDERING:
        setupWandering(index_);
        break;
    default:
        setupInRows(index_);
        break;
    }
}

}
