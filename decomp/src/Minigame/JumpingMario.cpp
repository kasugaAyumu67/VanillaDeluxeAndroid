// ov127
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/FlyGuy.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/JumpingMario.hpp"
#include "Minigame/MissMark.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define SCREEN_SIDE FX32(108)           // as far as he goes to the left and to the right
#define TOP FX32(256)                   // where he waits, above the upper screen
#define MISS_LINE 188                   // on the lower screen, in pixels: too late to touch him
#define SIDE_ANGLE 0x2800

// How far from his middle a touch still counts, in pixels.
#define TOUCH_WIDTH 24
#define TOUCH_HEIGHT 38
#define MIDDLE_HEIGHT 32

#define HURT_TIME 32
#define MISS_TIME 40
#define WAIT_TIME 60                    // before he falls again

struct JumpStart {
    s32 delay;
    fx32 x;
    fx32 sideSpeed;
};

static const Vec3 marioScale(FX32(2), FX32(2), FX32(2));

static const JumpStart jumpStarts[15][3] = {
    { { 0, 0, 0 }, { 128, FX32(-32), FX32(-1) }, { 256, FX32(32), FX32(1) } },
    { { 0, 0, FX32(1) }, { 64, FX32(24), 0 }, { 128, FX32(48), FX32(-1) } },
    { { 0, FX32(-32), FX32(1) }, { 32, FX32(-16), FX32(0.5) }, { 64, 0, 0 } },
    { { 0, 0, 0 }, { 0, FX32(-12), FX32(-1) }, { 0, FX32(-24), FX32(-2) } },
    { { 0, FX32(-16), FX32(-0.5) }, { 0, FX32(16), FX32(0.5) }, { 0, 0, 0 } },
    { { 0, FX32(-64), FX32(-0.5) }, { 0, 0, FX32(-0.5) }, { 0, FX32(64), FX32(0.5) } },
    { { 0, 0, 0 }, { 32, FX32(-32), FX32(0.5) }, { 64, FX32(-64), FX32(1) } },
    { { 0, FX32(-32), FX32(1) }, { 32, FX32(-16), FX32(0.5) }, { 64, 0, 0 } },
    { { 0, 0, 0 }, { 0, FX32(-12), FX32(-1) }, { 0, FX32(-24), FX32(-2) } },
    { { 0, FX32(-16), FX32(-0.5) }, { 0, FX32(16), FX32(0.5) }, { 0, 0, 0 } },
    { { 0, 0, 0 }, { 0, FX32(-32), FX32(-1) }, { 0, FX32(32), FX32(1) } },
    { { 0, 0, 0 }, { 0, FX32(-24), 0 }, { 0, FX32(-48), 0 } },
    { { 0, 0, 0 }, { 96, FX32(-32), FX32(-0.5) }, { 96, FX32(32), FX32(0.5) } },
    { { 0, FX32(-92), 0 }, { 64, FX32(92), 0 }, { 128, FX32(-92), 0 } },
    { { 0, FX32(-32), FX32(-1) }, { 0, FX32(32), FX32(1) }, { 48, 0, 0 } }
};

// What depends on the game's speed.
static fx32 touchSpeed = FX32(4.75);        // upwards
static fx32 startSideSpeed = FX32(0.09375);
static fx32 stompSpeed = FX32(5);           // upwards
static fx32 maxFallSpeed = FX32(-2.25);
static fx32 gravity = 0xE0;
static fx32 sideFactor = FX32(0.125);       // for each pixel between the stylus and his middle

bool arrowsVisible;
static u16 arrowPhase;
static s32 startFormation;
static s32 level;

static void* jump2Animation;
static void* wallJumpAnimation;
static void* jumpAnimation;
static void* missAnimation;
static void* hurtAnimation;
static void* bounceAnimation;

static DataFile jumpFile(0xD305);
static DataFile jump2File(0xD300);
static DataFile bounceFile(0xD308);
static DataFile wallJumpFile(0xD30F);
static DataFile hurtFile(0xD30A);
static DataFile missFile(0xD30B);
static ModelFile marioModelFile(0xD307);

static void** const jumpAnimations[JumpingMario::JUMP_COUNT] = { &jumpAnimation, &jump2Animation, &wallJumpAnimation };

namespace JumpingMarios {

s32 leftCount;
s32 count;
JumpingMario* marios;
s32 unused;                     // nothing reads it

void setSpeed(fx32 speed)
{
    if (speed > FX32(3))
        speed = FX32(3);
    fx32 root = FX_Sqrt(speed);
    maxFallSpeed = FX_Mul(root, FX32(-2.25));
    gravity = FX_Mul(speed, 0xE0);
    touchSpeed = FX_Mul(root, FX32(4.75));
    sideFactor = FX_Mul(root, FX32(0.125));
    startSideSpeed = FX_Mul(root, FX32(0.09375));
    stompSpeed = FX_Mul(root, FX32(5));
}

void draw()
{
    for (s32 i = 0; i < count; i++)
        marios[i].draw();
    MissMarks::draw();
}

void update()
{
    arrowPhase += 0x800;
    for (s32 i = 0; i < count; i++)
        marios[i].update();
    MissMarks::update();
}

void start(s32 newLevel, s32 formation)
{
    startFormation = formation;
    level = newLevel;
    if ((u32)newLevel < 5)
        setSpeed(newLevel * 0x140 + FX32(1));
    else
        setSpeed((newLevel % 5 + newLevel / 5) * 0x280 + FX32(1));

    // Every fifth level gives the lost ones back.
    if ((u32)level % 5 == 0)
        leftCount = count;
    for (s32 i = 0; i < count; i++)
        marios[i].hide();
    MissMarks::start(count - leftCount, NULL);
    unused = 0;
}

void hideArrows()
{
    arrowsVisible = false;
}

void showArrows()
{
    arrowsVisible = true;
}

bool areAllHidden()
{
    for (s32 i = 0; i < count; i++) {
        if (!marios[i].isInState(&JumpingMario::updateHidden))
            return false;
    }
    return true;
}

void leaveAll()
{
    maxFallSpeed = FX32(-4.5);
    gravity = FX32(0.0625);
    for (s32 i = 0; i < count; i++) {
        marios[i].leave();
        marios[i].updateMatrix();
    }
}

void startJumps()
{
    for (s32 i = 0; i < count; i++) {
        const JumpStart& start = jumpStarts[startFormation][i];
        marios[i].startJump(start.delay);
        marios[i].position.x = start.x;
        marios[i].velocity.x = FX_Mul(startSideSpeed, start.sideSpeed);
        marios[i].updateMatrix();
    }
}

bool create(JumpingMario* newMarios, s32 newCount)
{
    marios = newMarios;
    count = newCount;
    leftCount = newCount;
    for (s32 i = 0; i < count; i++) {
        if (!marios[i].create())
            return false;
        marios[i].hide();
        marios[i].updateMatrix();
        FlyGuys::addStomper(i, &marios[i]);
    }
    maxFallSpeed = FX32(-1.875);
    return true;
}

}

bool JumpingMario::canStomp()
{
    return !isInState(&JumpingMario::updateHidden) && !isInState(&JumpingMario::updateStart);
}

const Vec3* JumpingMario::getVelocity()
{
    return &velocity;
}

const Vec3* JumpingMario::getPosition()
{
    return &position;
}

void JumpingMario::updateMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.matrix = Game::modelMatrix;
}

void JumpingMario::draw()
{
    if (!visible)
        return;

    if (arrowsVisible) {
        Vec2s place;
        OnePlayerGameDouble3D::currentCamera->project(position, &place);
        fx16 sin = FX_Sin(arrowPhase);
        place.y -= ((sin << 2) + FX32(48)) >> 12;
        fx32 inverseWidth = FX_Inv((sin >> 2) + FX32(1));
        fx32 inverseHeight = -FX_Inv((FX_Cos(arrowPhase) >> 2) + FX32(1));    // upside down
        if (screen3D == 1)
            place.y -= getScreenGap() + 192;
        MtxFx22 matrix = { { { 0, 0 }, { 0, 0 } } };
        matrix.m[0][0] = inverseWidth;
        matrix.m[1][1] = inverseHeight;
        drawSpriteOnBoth(upArrowPicture, place.x, place.y, -1, -1, &matrix);
    }
    model.draw(&marioScale);
}

void JumpingMario::update()
{
    Math::stepFx<fx32>(velocity.y, maxFallSpeed, gravity);
    position += velocity;
    (this->*updateFunction)();
    OnePlayerGameDouble3D::lowerCamera->project(position, &screenPosition);
    updateMatrix();
    model.update();
}

void JumpingMario::updateMiss()
{
    if (--timer == 0) {
        Math::stepFx<s32>(JumpingMarios::leftCount, 0, 1);
        Sound::playGameSFX(Sound::SFX_MGM_HERU_MARIO);
        MissMarks::add(screenPosition.x, 192);
        waitToFall();
        return;
    }
    velocity.x = FX_Mul(velocity.x, FX32(0.75));
    if (position.x < -SCREEN_SIDE)
        position.x = -SCREEN_SIDE;
    else if (position.x > SCREEN_SIDE)
        position.x = SCREEN_SIDE;
}

void JumpingMario::miss()
{
    if (JumpingMarios::leftCount > 1)
        Sound::playGameSFX(Sound::SFX_MGS_MVFALL2);
    else
        Sound::playGameSFX(Sound::SFX_MGS_MVFALL1);
    model.init(missAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    timer = MISS_TIME;
    setState(&JumpingMario::updateMiss);
}

static inline bool isTouchStarting()
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    return touch.down && touch.changed;
}

static inline bool isTouched(const Vec2s& screenPosition)
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    s32 x = screenPosition.x - touch.x;
    s32 y = screenPosition.y - MIDDLE_HEIGHT - touch.y;
    return MATH_ABS(x) < TOUCH_WIDTH && MATH_ABS(y) < TOUCH_HEIGHT;
}

void JumpingMario::updateHurt()
{
    // Each touch makes it shorter.
    if (isTouchStarting() && isTouched(screenPosition))
        Math::step<s16>(timer, 0, 8);

    if (position.x < -SCREEN_SIDE)
        position.x = -SCREEN_SIDE;
    else if (position.x > SCREEN_SIDE)
        position.x = SCREEN_SIDE;

    if (contact == STOMPED) {
        contact = NO_CONTACT;
        velocity.y = stompSpeed;
        bounce();
        return;
    }
    if (Math::step<s16>(timer, 0, 1)) {
        contact = NO_CONTACT;
        if (velocity.y > 0) {
            rise();
            updateRise();
        } else {
            fall();
            updateFall();
        }
        return;
    }
    if (screenPosition.y >= MISS_LINE)
        miss();
}

void JumpingMario::beHurt()
{
    Vec3 away = Vec3::sub(position, contactPosition);
    if (away.normalizeSafe()) {
        velocity = away;
    } else {
        velocity.x = -velocity.x;
        velocity.y = -velocity.y;
    }
    model.init(hurtAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    model.setFrame(0);
    playVoice3D(0, Sound::VOICE_DAMAGE_S, position.x);
    timer = HURT_TIME;
    setState(&JumpingMario::updateHurt);
}

static inline void playJump(JumpingMario& mario)
{
    mario.model.init(*jumpAnimations[mario.jump], 0, FrameCtrl::ONCE, FX32(0.5), 0);
    mario.model.setFrame(0);
}

static inline void bounceOffSide(JumpingMario& mario)
{
    mario.velocity.x = -FX_Mul(mario.velocity.x, FX32(0.8125));
    if (mario.velocity.y > 0) {
        mario.jump = JumpingMario::WALL_JUMP;
        playJump(mario);
        playVoice3D(0, mario.jump, mario.position.x);
    }
}

static inline void lookAhead(JumpingMario& mario)
{
    if (mario.velocity.x > 0)
        Math::lerp(mario.rotation.y, SIDE_ANGLE, 2, 0x1000);
    else
        Math::lerp(mario.rotation.y, -SIDE_ANGLE, 2, 0x1000);
}

void JumpingMario::updateFall()
{
    if (contact == STOMPED) {
        contact = NO_CONTACT;
        velocity.y = stompSpeed;
        jump = jump == JUMP_1 ? JUMP_2 : JUMP_1;
        bounce();
        return;
    }
    if (contact == HURT) {
        contact = NO_CONTACT;
        beHurt();
        return;
    }

    if (isTouchStarting() && isTouched(screenPosition) && screenPosition.y < MISS_LINE) {
        const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
        Vec3 stylus((touch.x - 128) << 12, -touch.y << 12, 0);
        s32 side = screenPosition.x - touch.x;
        JumpingMarios::hideArrows();
        velocity.y = touchSpeed;
        velocity.x = sideFactor * side;
        jump = jump == JUMP_1 ? JUMP_2 : JUMP_1;
        playJump(*this);
        Particle::Handler::createParticle(0, Vec3(position));
        Particle::Handler::createParticle(1, Vec3(stylus));
        Particle::Handler::createParticle(2, Vec3(stylus));
        playVoice3D(0, jump, position.x);
        Sound::playSFXAt(Sound::SFX_MGS_MPUSH, screenPosition.x << 12);
        rise();
    }

    if (screenPosition.y > MISS_LINE) {
        miss();
        return;
    }
    if (position.x < -SCREEN_SIDE && velocity.x < 0)
        bounceOffSide(*this);
    else if (position.x > SCREEN_SIDE && velocity.x > 0)
        bounceOffSide(*this);
    lookAhead(*this);
}

void JumpingMario::fall()
{
    setState(&JumpingMario::updateFall);
}

void JumpingMario::updateLeave()
{
    if (position.y < FX32(-288)) {
        velocity.y = 0;
        hide();
    }
}

void JumpingMario::leave()
{
    if (isInState(&JumpingMario::updateWaitToFall)) {
        velocity.y = 0;
        hide();
        return;
    }
    velocity.x = 0;
    velocity.y = FX32(2);
    Sound::playGameSFX(Sound::SFX_MGS_MVFALL1);
    model.init(missAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    model.setFrame(0);
    setState(&JumpingMario::updateLeave);
}

void JumpingMario::bounce()
{
    model.init(bounceAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    model.setFrame(0);
    if (isInState(&JumpingMario::updateStart))
        Sound::playSFXAt(Sound::SFX_MGH_YAHHA, screenPosition.x << 12);
    else
        playVoice3D(0, Sound::VOICE_JUMP_B0, position.x);
    Sound::playSFXAt(Sound::SFX_MGS_MJUMP1, screenPosition.x << 12);
    setState(&JumpingMario::updateRise);
}

void JumpingMario::updateRise()
{
    if (velocity.y < 0) {
        fall();
        updateFall();
        return;
    }

    // Twice more while he turns over.
    if (model.resAnimation == NNS_G3dGetAnmByIdx(bounceFile.data, 0) &&
        (model.frameController.passing(12) || model.frameController.passing(24)))
        Sound::playSFXAt(Sound::SFX_MGS_MJUMP1, position.x + FX32(128));

    if (position.x < -SCREEN_SIDE && velocity.x < 0) {
        bounceOffSide(*this);
    } else if (position.x > SCREEN_SIDE && velocity.x > 0) {
        bounceOffSide(*this);
    } else if (contact == STOMPED) {
        contact = NO_CONTACT;
        velocity.y = stompSpeed;
        bounce();
        return;
    } else if (contact == HURT) {
        contact = NO_CONTACT;
        beHurt();
        return;
    }
    lookAhead(*this);
}

void JumpingMario::rise()
{
    setState(&JumpingMario::updateRise);
}

void JumpingMario::updateStart()
{
    if (!Math::step<s16>(timer, 0, 1)) {
        position.y = 0;
        return;
    }
    visible = true;
    position.y = 0;
    velocity.x <<= 1;
    velocity.y = touchSpeed;
    contact = NO_CONTACT;
    bounce();
}

void JumpingMario::startJump(s16 delay)
{
    timer = delay;
    setState(&JumpingMario::updateStart);
}

void JumpingMario::updateHidden()
{
    position.y = 0;
}

void JumpingMario::hide()
{
    visible = false;
    position.y = 0;
    setState(&JumpingMario::updateHidden);
}

void JumpingMario::updateWaitToFall()
{
    if (--timer != 0) {
        position.y = TOP;
        velocity.y = 0;
        return;
    }
    position.y = TOP;
    position.x = (s32)(Net::getRandom12() - 0x800) * 192;
    velocity.y = 0;
    velocity.x = FX_Mul((s32)(Net::getRandom12() - 0x800) << 1, sideFactor);
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    fall();
}

void JumpingMario::waitToFall()
{
    timer = WAIT_TIME;
    position.y = TOP;
    velocity.y = 0;
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    setState(&JumpingMario::updateWaitToFall);
}

bool JumpingMario::create()
{
    void* modelFile = marioModelFile.load();
    jumpAnimation = jumpFile.load();
    jump2Animation = jump2File.load();
    bounceAnimation = bounceFile.load();
    wallJumpAnimation = wallJumpFile.load();
    hurtAnimation = hurtFile.load();
    missAnimation = missFile.load();
    if (!model.create(modelFile, jumpAnimation, 0, 0, 0))
        return false;
    jump = JUMP_1;
    if (OnePlayerGameDouble3D::lowerCamera)
        OnePlayerGameDouble3D::lowerCamera->project(position, &screenPosition);
    if (Scene::currentScene->id == SCENE_BOUNCE_AND_TROUNCE) {
        NNS_G3dMdlSetMdlDiffAll(model.data, GX_RGB(31, 31, 31));
        NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(16, 16, 0));
    }
    model.init(jumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    hide();
    return true;
}

JumpingMario::~JumpingMario()
{
    marioModelFile.release();
    jumpFile.release();
    jump2File.release();
    bounceFile.release();
    wallJumpFile.release();
    hurtFile.release();
    missFile.release();
    jumpAnimation = NULL;
    jump2Animation = NULL;
    wallJumpAnimation = NULL;
    hurtAnimation = NULL;
    missAnimation = NULL;
}

JumpingMario::JumpingMario()
{
}

}
