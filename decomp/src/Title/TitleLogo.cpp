// ov009
#include "Title/TitleDemo.hpp"
#include "Graphics/UI.hpp"
#include "Math/Vec.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "Title/TitlePictures.hpp"
#include "Title/TitleSounds.hpp"

#define FILE_LAYOUT 0x7A3               // UI_O_menu_title_logo_u.bncl

#define MAX_SPEED FX32(8)
#define GRAVITY FX32(0.5)
#define HIT_SPEED -FX32(4)

#define SUPER_BOUNCE_Y -FX32(13)        // where it comes down on "Mario Bros."
#define MARIO_BROS_STOP_Y -FX32(20)

#define NEW_LYING_FRAMES 180
#define MARIO_BROS_STANDING_FRAMES 28

enum LayoutObject {
    OBJECT_EMPTY = 3,
    OBJECT_COPYRIGHT,
    OBJECT_LOGO
};

TitleLogo::Piece::StateFunction TitleLogo::Piece::updateFunctions[STATE_COUNT] = {
    &TitleLogo::Piece::updateNewWaiting,
    &TitleLogo::Piece::updateNewFalling,
    &TitleLogo::Piece::updateNewLying,
    &TitleLogo::Piece::updateSuperWaiting,
    &TitleLogo::Piece::updateSuperFalling,
    &TitleLogo::Piece::updateSuperBouncing,
    &TitleLogo::Piece::updateSuperHanging,
    &TitleLogo::Piece::updateSuperHit,
    &TitleLogo::Piece::updateMarioBrosWaiting,
    &TitleLogo::Piece::updateMarioBrosFalling,
    &TitleLogo::Piece::updateMarioBrosStopping,
    &TitleLogo::Piece::updateMarioBrosStanding,
    &TitleLogo::Piece::updateMarioBrosTipping,
    &TitleLogo::Piece::updateMarioBrosHanging,
    &TitleLogo::Piece::updateMarioBrosHit,
    &TitleLogo::Piece::updateRest
};

const TitleLogo::Piece::Start TitleLogo::Piece::starts[PIECE_COUNT] = {
    { -FX32(134), NEW_WAITS },
    { -FX32(437), SUPER_WAITS },
    { -FX32(116), MARIO_BROS_WAITS }
};

const TitleLogo::Piece::Picture TitleLogo::Piece::pictures[PIECE_COUNT][2] = {
    { { 2, TitlePictures::newPicture, 0, 3, 0 }, { 2, TitlePictures::newPicture, 0, 3, 0 } },
    { { 1, TitlePictures::superPicture, 0, -1, 0 }, { 1, TitlePictures::superTiltedPicture, 0, 5, 0 } },
    { { 0, TitlePictures::marioBrosPicture, 0, -13, 0 }, { 0, TitlePictures::marioBrosTiltedPicture, 0, -7, -3 } }
};

static inline void stop(TitleLogo::Piece* piece, s16 angle)
{
    piece->speed = 0;
    piece->acceleration = 0;
    piece->angle = angle;
    piece->angleSpeed = 0;
    piece->angleAcceleration = 0;
}

// Mario hit it from below: up it goes and into its place.
static inline void hit(TitleLogo::Piece* piece, s16 angleSpeed, s16 angleAcceleration)
{
    piece->speed = HIT_SPEED;
    piece->acceleration = GRAVITY;
    piece->angleSpeed = angleSpeed;
    piece->angleAcceleration = angleAcceleration;
    piece->tilted = false;
}

static inline void updateHit(TitleLogo::Piece* piece, s16 angleAcceleration)
{
    if (piece->angleSpeed >= 0) {
        if (piece->speed > 0) {
            piece->angleAcceleration = angleAcceleration;
        } else {
            piece->angleSpeed = 0;
            piece->angleAcceleration = 0;
        }
    }
    if (piece->y >= 0) {
        stop(piece, 0);
        piece->switchState(TitleLogo::Piece::RESTS);
    }
}

static inline void playSoundAt(s32 sound, fx32 x, fx32 y)
{
    Vec3 position(x, y, 0);
    SND::playSFX(sound, &position);
}

void TitleLogo::Piece::setInPlace()
{
    y = 0;
    angle = 0;
    tilted = false;
    switchState(RESTS);
}

void TitleLogo::Piece::switchState(s32 newState)
{
    state = newState;
    updateFunction = updateFunctions[newState];
    timer = 0;
}

void TitleLogo::Piece::updateRest()
{
}

void TitleLogo::Piece::updateMarioBrosHit()
{
    updateHit(this, 0x11);
}

void TitleLogo::Piece::updateMarioBrosHanging()
{
    if (TitleDemo::current->state != TitleDemo::LOGO_HIT)
        return;
    hit(this, -0x300, 0x100);
    switchState(MARIO_BROS_IS_HIT);
}

void TitleLogo::Piece::updateMarioBrosTipping()
{
    if (y != 0)
        return;
    stop(this, 0x1A0);
    tilted = true;
    switchState(MARIO_BROS_HANGS);
}

void TitleLogo::Piece::updateMarioBrosStanding()
{
    if (timer < MARIO_BROS_STANDING_FRAMES)
        return;
    TitleDemo::current->shake.startLightest();
    acceleration = FX32(0.40625);
    angleAcceleration = 8;
    switchState(MARIO_BROS_TIPS);
}

void TitleLogo::Piece::updateMarioBrosStopping()
{
    if (y < MARIO_BROS_STOP_Y)
        return;
    y = MARIO_BROS_STOP_Y;
    speed = 0;
    acceleration = 0;
    switchState(MARIO_BROS_STANDS);
}

void TitleLogo::Piece::updateMarioBrosFalling()
{
    if (y < MARIO_BROS_STOP_Y)
        return;
    y = MARIO_BROS_STOP_Y;
    speed = -FX32(3);
    switchState(MARIO_BROS_STOPS);
}

void TitleLogo::Piece::updateMarioBrosWaiting()
{
    if (TitleDemo::current->state != TitleDemo::LOGO_FALLS)
        return;
    playSoundAt(SFX_TITLE_LOGO_FALL_L, FX32(120), -FX32(32));
    speed = FX32(8);
    acceleration = GRAVITY;
    unk22 = 0;
    angle = 0;
    switchState(MARIO_BROS_FALLS);
}

void TitleLogo::Piece::updateSuperHit()
{
    updateHit(this, 0x1A);
}

void TitleLogo::Piece::updateSuperHanging()
{
    if (TitleDemo::current->state != TitleDemo::LOGO_HIT)
        return;
    hit(this, 0x300, -0x100);
    switchState(SUPER_IS_HIT);
}

void TitleLogo::Piece::updateSuperBouncing()
{
    if (angleSpeed >= 0) {
        angleSpeed = 0;
        angleAcceleration = 0;
    }
    if (y < 0)
        return;
    stop(this, -0x426);
    tilted = true;
    switchState(SUPER_HANGS);
}

void TitleLogo::Piece::updateSuperFalling()
{
    if (y < SUPER_BOUNCE_Y)
        return;
    y = SUPER_BOUNCE_Y;
    speed = -FX32(4);
    angleSpeed = -0x300;
    angleAcceleration = 0xC0;
    switchState(SUPER_BOUNCES);
    TitleDemo::current->shake.startLight();
}

void TitleLogo::Piece::updateSuperWaiting()
{
    if (TitleDemo::current->state != TitleDemo::LOGO_FALLS)
        return;
    playSoundAt(SFX_TITLE_LOGO_FALL_S, FX32(144), -FX32(400));
    speed = FX32(8);
    acceleration = GRAVITY;
    unk22 = 0;
    angle = 0;
    switchState(SUPER_FALLS);
}

void TitleLogo::Piece::updateNewLying()
{
    if (timer <= NEW_LYING_FRAMES)
        return;
    TitleDemo::current->switchState(TitleDemo::LOGO_SET);
    switchState(RESTS);
}

void TitleLogo::Piece::updateNewFalling()
{
    if (y < 0)
        return;
    playSoundAt(SFX_TITLE_NEW_SET, FX32(66), FX32(34));
    TitleDemo::current->shake.startStrong();
    TitleDemo::current->switchState(TitleDemo::LOGO_SET);
    switchState(RESTS);
}

void TitleLogo::Piece::updateNewWaiting()
{
    if (TitleDemo::current->state != TitleDemo::LOGO_HIT)
        return;
    playSoundAt(SFX_TITLE_NEW_FALL, FX32(66), -FX32(100));
    speed = FX32(4);
    switchState(NEW_FALLS);
}

void TitleLogo::Piece::update()
{
    speed += acceleration;
    if (speed > MAX_SPEED)
        speed = MAX_SPEED;
    y += speed;
    if (y > 0)
        y = 0;
    angleSpeed += angleAcceleration;
    angle += angleSpeed;
    timer++;
    (this->*updateFunction)();
}

void TitleLogo::Piece::render(s32 pieceID)
{
    const Picture& picture = pictures[pieceID][tilted];
    UI::draw(picture.object, picture.oamAttrs, OAM::PRIORITY_1, picture.palette, 0, NULL, tilted ? 0 : angle, NULL,
             OAM::SETTINGS_NONE, picture.x, picture.y + ((y - TitleDemo::current->shake.offset) >> 12));
}

void TitleLogo::Piece::reset(s32 pieceID)
{
    y = starts[pieceID].y;
    stop(this, 0);
    tilted = false;
    switchState(starts[pieceID].state);
}

static inline void drawStill(s32 object, const GXOamAttr* oamAttrs, s32 x)
{
    UI::draw(object, oamAttrs, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE, x,
             -TitleDemo::current->shake.offset >> 12);
}

void TitleLogo::render()
{
    if (complete) {
        drawStill(OBJECT_EMPTY, TitlePictures::emptyPicture, 1);
        drawStill(OBJECT_COPYRIGHT, TitlePictures::copyrightPicture, 0);
        drawStill(OBJECT_LOGO, TitlePictures::logoPicture, 3);
    }
    for (s32 i = 0; i < PIECE_COUNT; i++)
        pieces[i].render(i);
}

void TitleLogo::setInPlace()
{
    for (s32 i = 0; i < PIECE_COUNT; i++)
        pieces[i].setInPlace();
    complete = true;
}

void TitleLogo::update()
{
    if (TitleDemo::current->paused)
        return;
    for (s32 i = 0; i < PIECE_COUNT; i++)
        pieces[i].update();
}

void TitleLogo::reset()
{
    for (s32 i = 0; i < PIECE_COUNT; i++)
        pieces[i].reset(i);
    complete = false;
}

void TitleLogo::loadLayout()
{
    UI::bncl = (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false);
}
