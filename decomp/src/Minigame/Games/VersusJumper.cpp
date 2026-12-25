// ov129
#include "Minigame/VersusJumper.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/FlyGuy.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define SCREEN_SIDE FX32(108)           // as far as they go to the left and to the right
#define BURN_LINE 224                   // on the lower screen, in pixels: out of sight
#define SIDE_ANGLE 0x2800

// How far from the middle a touch still counts, in pixels.
#define TOUCH_WIDTH 24
#define TOUCH_HEIGHT 38
#define MIDDLE_HEIGHT 32

#define JUMPER_DISTANCE FX32(24)        // between the middles of two that touch
#define PUSH_SPEED FX32(1.5)

#define HURT_TIME 32
#define MISS_TIME 40
#define WAIT_TIME 60                    // before the next one falls

namespace VersusJumpers {

u16 ambientLower = GX_RGB(23, 23, 23);
u16 ambientUpper = GX_RGB(21, 21, 21);

const VecFx32 modelScale = { FX32(2), FX32(2), FX32(2) };

// What depends on the game's speed.
static fx32 stompSpeed = FX32(5);           // upwards
static fx32 maxFallSpeed = FX32(-2.25);
static fx32 touchSpeed = FX32(4.75);        // upwards
static fx32 gravity = 0xE0;
static fx32 sideFactor = FX32(0.125);       // for each pixel between the stylus and the middle

fx32 startSideSpeed = FX32(0.09375);         // nothing reads it
fx32 startHeight = FX32(256);        // where they wait, above the upper screen

u8 ending;
u8 arrowsVisible;
static u16 arrowPhase;

static void* missAnimation;
static void* jumpAnimation;
static void* bounceAnimation;
static void* jump2Animation;
static void* wallJumpAnimation;
static void* hurtAnimation;
static void* burnAnimation;

static DataFile jumpFile(0xD305);
static DataFile jump2File(0xD300);
static DataFile bounceFile(0xD308);
static DataFile wallJumpFile(0xD30F);
static DataFile hurtFile(0xD30A);
static DataFile missFile(0xD30B);
static DataFile burnFile(0xD302);

GXOamAttr* arrowPicture = upArrowPicture;

static ModelFile marioModelFile(0xD307);
static ModelFile luigiModelFile(0xD306);

static void** const jumpAnimations[VersusJumper::JUMP_COUNT] = { &jumpAnimation, &jump2Animation, &wallJumpAnimation };

}
using namespace VersusJumpers;

// ---------------------------------------------------------------- all of them

namespace VersusJumpers {

u8 burning;
s32 count;
VersusJumper* jumpers;
const s32* players;
OnMiss onMiss;
s32 goneCount;
OnStomp onStomp;
s32 leftCount;
fx32 baseGravity = 0xE0;
s32 groundY = 188;

const s32 onePerPlayer[4] = { 0, 1, 2, 3 };
const s32 twoPerPlayer[4] = { 0, 0, 1, 1 };

const fx32 startPlacesOfSix[6] = { FX32(-72), FX32(-44), FX32(-16), FX32(16), FX32(44), FX32(72) };
const fx32 startPlaces[3][4] = {                    // of two, three and four
    { FX32(-16), FX32(16), 0, 0 },
    { FX32(-32), 0, FX32(32), 0 },
    { FX32(-48), FX32(-16), FX32(16), FX32(48) }
};

void setSpeed(fx32 speed)
{
    if (speed > FX32(4))
        speed = FX32(4);
    fx32 root = FX_Sqrt(speed);
    maxFallSpeed = FX_Mul(root, FX32(-2.25));
    gravity = FX_Mul(baseGravity, speed);
    touchSpeed = FX_Mul(root, FX32(4.75));
    sideFactor = FX_Mul(root, FX32(0.125));
    startSideSpeed = FX_Mul(root, FX32(0.09375));
    stompSpeed = FX_Mul(root, FX32(5));
}

void draw()
{
    for (s32 i = 0; i < count; i++)
        jumpers[i].draw();
}

void update()
{
    arrowPhase += 0x800;
    for (s32 i = 0; i < count; i++)
        jumpers[i].update();

    // Those of different players push each other away; the upper one jumps on the lower one.
    for (s32 i = 0; i < count - 1; i++) {
        if (!jumpers[i].canStomp())
            continue;
        for (s32 j = i + 1; j < count; j++) {
            if (jumpers[i].getPlayer() == jumpers[j].getPlayer() || !jumpers[j].canStomp())
                continue;
            Vec3 distance = Vec3::sub(jumpers[i].position, jumpers[j].position);
            fx32 length = distance.length();
            if (length >= JUMPER_DISTANCE)
                continue;
            Vec3 direction(distance);
            if (!direction.normalizeSafe())
                continue;
            Vec3 push = Vec3::mul(direction, JUMPER_DISTANCE - length);
            jumpers[i].position += push;
            jumpers[j].position -= push;
            jumpers[i].velocity += direction;
            jumpers[j].velocity -= direction;
            if (direction.y > FX32(0.5)) {
                jumpers[i].contactPosition = jumpers[j].position;
                jumpers[i].contact = VersusJumper::STOMPED_JUMPER;
                jumpers[j].contact = VersusJumper::STOMPED_BY_JUMPER;
                if (onStomp != NULL)
                    onStomp(&jumpers[i], &jumpers[j]);
                jumpers[i].velocity.y = MATH_MAX(jumpers[i].velocity.y, PUSH_SPEED);
                jumpers[j].velocity.y = MATH_MIN(jumpers[i].velocity.y, -PUSH_SPEED);
            } else if (direction.y < FX32(-0.5)) {
                jumpers[j].contactPosition = jumpers[i].position;
                jumpers[j].contact = VersusJumper::STOMPED_JUMPER;
                jumpers[i].contact = VersusJumper::STOMPED_BY_JUMPER;
                if (onStomp != NULL)
                    onStomp(&jumpers[j], &jumpers[i]);
                jumpers[j].velocity.y = MATH_MAX(jumpers[i].velocity.y, PUSH_SPEED);
                jumpers[i].velocity.y = MATH_MIN(jumpers[i].velocity.y, -PUSH_SPEED);
            }
        }
    }
}

void reset()
{
    setSpeed(FX32(1));
    baseGravity = 0xE0;
    for (s32 i = 0; i < count; i++)
        jumpers[i].hide();
    goneCount = 0;
    groundY = 188;
    burning = false;
    arrowPicture = upArrowPicture;
    ending = false;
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
        if (!jumpers[i].isInState(&VersusJumper::updateHidden))
            return false;
    }
    return true;
}

void leaveAll(const u8* winners)
{
    ending = true;
    gravity = FX32(0.0625);
    maxFallSpeed = FX32(-4.5);
    for (s32 i = 0; i < count; i++) {
        if (winners[jumpers[i].getPlayer()])
            jumpers[i].leave();
        else
            jumpers[i].lose();
        jumpers[i].updateMatrix();
    }
}

void startJumps()
{
    const fx32* places = count == 6 ? startPlacesOfSix : startPlaces[count - 2];
    for (s32 i = 0; i < count; i++) {
        jumpers[i].startJump(0);
        jumpers[i].position.x = places[i];
        jumpers[i].velocity.x = 0;
        jumpers[i].updateMatrix();
    }
}

bool create(VersusJumper* newJumpers, s32 playerCount)
{
    if (playerCount == 2) {
        players = twoPerPlayer;
        playerCount = 4;
    } else {
        players = onePerPlayer;
    }
    jumpers = newJumpers;
    count = playerCount;
    leftCount = playerCount;
    for (s32 i = 0; i < count; i++) {
        if (!jumpers[i].create(players[i]))
            return false;
        jumpers[i].hide();
        jumpers[i].updateMatrix();
        FlyGuys::addStomper(i, &jumpers[i]);
    }
    maxFallSpeed = FX32(-1.875);
    startHeight = FX32(256);
    onStomp = NULL;
    onMiss = NULL;
    return true;
}

}

// ---------------------------------------------------------------- what others ask

bool VersusJumper::canStomp()
{
    return !isInState(&VersusJumper::updateHidden) && !isInState(&VersusJumper::updateStart)
        && !isInState(&VersusJumper::updateLose) && !isInState(&VersusJumper::updateMiss)
        && !isInState(&VersusJumper::updateBurn) && !isInState(&VersusJumper::updateLeave)
        && !isInState(&VersusJumper::updateWaitToFall);
}

const Vec3* VersusJumper::getVelocity()
{
    return &velocity;
}

const Vec3* VersusJumper::getPosition()
{
    return &position;
}

s32 VersusJumper::getPlayer()
{
    return player;
}

Vec2 VersusJumper::getScreenPosition()
{
    return Vec2(screenPosition.x << 12, screenPosition.y << 12);
}

// ---------------------------------------------------------------- every frame

void VersusJumper::updateMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.matrix = Game::modelMatrix;
}

void VersusJumper::draw()
{
    if (!visible)
        return;

    if (screen3D == ON_UPPER) {
        NNS_G3dMdlSetMdlDiffAll(model.data, GX_COLOR_WHITE);
        NNS_G3dMdlSetMdlAmbAll(model.data, ambientUpper);
    } else {
        NNS_G3dMdlSetMdlDiffAll(model.data, GX_COLOR_WHITE);
        NNS_G3dMdlSetMdlAmbAll(model.data, ambientLower);
    }

    if (arrowsVisible && player == Net::localAid) {
        Vec2s place;
        VersusGameDouble3D::currentCamera->project(position, &place);
        fx16 sin = FX_Sin(arrowPhase);
        place.y -= ((sin << 2) + FX32(48)) >> 12;
        if (screen3D == ON_UPPER)
            place.y -= getScreenGap() + GX_LCD_HEIGHT;
        fx32 inverseWidth = FX_Inv((sin >> 2) + FX32(1));
        fx32 inverseHeight = -FX_Inv((FX_Cos(arrowPhase) >> 2) + FX32(1));    // upside down
        MtxFx22 matrix = { { { 0, 0 }, { 0, 0 } } };
        matrix.m[0][0] = inverseWidth;
        matrix.m[1][1] = inverseHeight;
        drawSpriteOnBoth(VersusJumpers::arrowPicture, place.x, place.y, OWN_PALETTE, OWN_PRIORITY, &matrix);
    }
    model.draw(&modelScale);
}

void VersusJumper::update()
{
    if (!isInState(&VersusJumper::updateLeave) && !isInState(&VersusJumper::updateBurn))
        Math::stepFx<fx32>(velocity.y, maxFallSpeed, gravity);
    position += velocity;
    (this->*updateFunction)();
    VersusGameDouble3D::lowerCamera->project(position, &screenPosition);
    updateMatrix();
    model.update();
}

// ---------------------------------------------------------------- too late

static inline void loseOne(VersusJumper* jumper)
{
    if (!ending) {
        Math::stepFx<s32>(VersusJumpers::leftCount, 0, 1);
        Sound::playGameSFX(Sound::SFX_MGM_HERU_MARIO);
        if (VersusJumpers::onMiss != NULL)
            VersusJumpers::onMiss(jumper);
    }
    jumper->waitToFall();
}

static inline void stayOnScreen(VersusJumper* jumper)
{
    if (jumper->position.x < -SCREEN_SIDE)
        jumper->position.x = -SCREEN_SIDE;
    else if (jumper->position.x > SCREEN_SIDE)
        jumper->position.x = SCREEN_SIDE;
}

void VersusJumper::updateBurn()
{
    if (screenPosition.y > BURN_LINE)
        loseOne(this);
    Math::stepFx<fx32>(velocity.y, FX32(-4), FX32(0.125));
}

void VersusJumper::burn()
{
    Sound::playGameSFX(Sound::SFX_VS_JMP_OVER_M + player);
    model.init(burnAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    velocity.x = 0;
    velocity.y = FX32(3);
    rotation.y = 0;
    setState(&VersusJumper::updateBurn);
}

void VersusJumper::updateMiss()
{
    if (--timer == 0) {
        loseOne(this);
        return;
    }
    velocity.x = FX_Mul(velocity.x, FX32(0.75));
    stayOnScreen(this);
}

void VersusJumper::miss()
{
    Sound::playGameSFX(Sound::SFX_VS_JMP_OVER_M + player);
    model.init(missAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    timer = MISS_TIME;
    setState(&VersusJumper::updateMiss);
}

// ---------------------------------------------------------------- hurt

void VersusJumper::beStomped()
{
    contact = NO_CONTACT;
    model.init(hurtAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    model.setFrame(0);
    VersusSound::playSFX3D(Sound::SFX_VS_JMP_DAMAGE_M + player, position.x);
    timer = HURT_TIME;
    setState(&VersusJumper::updateHurt);
}

void VersusJumper::stompJumper()
{
    contact = NO_CONTACT;
    velocity.y = stompSpeed;
    bounce();
}

static inline bool isTouched(const VersusJumper* jumper)
{
    const Touch::State& touch = Touch::consoles[jumper->player];
    s32 x = jumper->screenPosition.x - touch.x;
    s32 y = jumper->screenPosition.y - MIDDLE_HEIGHT - touch.y;
    return MATH_ABS(x) < TOUCH_WIDTH && MATH_ABS(y) < TOUCH_HEIGHT;
}

void VersusJumper::updateHurt()
{
    // Each touch makes it shorter.
    if (Touch::isPressed(Touch::consoles[player]) && isTouched(this))
        Math::step<s16>(timer, 0, 16);
    stayOnScreen(this);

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
    if (screenPosition.y >= VersusJumpers::groundY) {
        if (!VersusJumpers::burning)
            miss();
        else
            burn();
    }
}

void VersusJumper::beHurt()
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
    VersusSound::playSFX3D(Sound::SFX_VS_JMP_DAMAGE_M + player, position.x);
    timer = HURT_TIME;
    setState(&VersusJumper::updateHurt);
}

// ---------------------------------------------------------------- down and up

static inline void playJump(VersusJumper* jumper)
{
    jumper->model.init(*jumpAnimations[jumper->jump], 0, FrameCtrl::ONCE, FX32(0.5), 0);
    jumper->model.setFrame(0);
}

static inline void bounceOffSide(VersusJumper* jumper, bool withVoice)
{
    jumper->velocity.x = -FX_Mul(jumper->velocity.x, FX32(0.8125));
    if (jumper->velocity.y > 0) {
        jumper->jump = VersusJumper::WALL_JUMP;
        playJump(jumper);
        if (withVoice)
            VersusSound::playVoice3D(0, jumper->jump, jumper->position.x);
    }
}

static inline void lookAhead(VersusJumper* jumper)
{
    if (jumper->velocity.x > 0)
        Math::lerp(jumper->rotation.y, SIDE_ANGLE, 2, 0x1000);
    else
        Math::lerp(jumper->rotation.y, -SIDE_ANGLE, 2, 0x1000);
}

void VersusJumper::updateFall()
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
    if (contact == STOMPED_JUMPER) {
        stompJumper();
        return;
    }
    if (contact == STOMPED_BY_JUMPER) {
        beStomped();
        return;
    }

    if (Touch::isPressed(Touch::consoles[player]) && isTouched(this) && screenPosition.y < VersusJumpers::groundY) {
        const Touch::State& touch = Touch::consoles[player];
        Vec3 stylus((touch.x - 128) << 12, -touch.y << 12, 0);
        velocity.y = touchSpeed;
        velocity.x = sideFactor * (screenPosition.x - touch.x);
        jump = jump == JUMP_1 ? JUMP_2 : JUMP_1;
        playJump(this);
        Particle::Handler::createParticle(0, Vec3(position));
        if (player == Net::localAid) {
            VersusJumpers::hideArrows();
            Particle::Handler::createParticle(1, Vec3(stylus));
            Particle::Handler::createParticle(2, Vec3(stylus));
        }
        VersusSound::playVoice3D(player, jump, position.x);
        Sound::playSFXAt(Sound::SFX_MGS_MPUSH, screenPosition.x << 12);
        rise();
    }

    if (screenPosition.y >= VersusJumpers::groundY) {
        if (!VersusJumpers::burning)
            miss();
        else
            burn();
        return;
    }
    if (position.x < -SCREEN_SIDE && velocity.x < 0)
        bounceOffSide(this, true);
    else if (position.x > SCREEN_SIDE && velocity.x > 0)
        bounceOffSide(this, true);
    lookAhead(this);
}

void VersusJumper::fall()
{
    setState(&VersusJumper::updateFall);
}

// ---------------------------------------------------------------- the end of the game

void VersusJumper::updateLose()
{
    if (position.y < FX32(-288)) {
        velocity.y = 0;
        hide();
    }
}

void VersusJumper::lose()
{
    if (isInState(&VersusJumper::updateWaitToFall)) {
        velocity.y = 0;
        hide();
        return;
    }
    if (!canStomp())
        return;
    velocity.x = 0;
    velocity.y = FX32(2);
    Sound::playGameSFX(Sound::SFX_VS_JMP_OVER_M + player);
    model.init(missAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    model.setFrame(0);
    setState(&VersusJumper::updateLose);
}

static inline void playSomersault(VersusJumper* jumper)
{
    // Twice more while he turns over.
    if (jumper->model.resAnimation == NNS_G3dGetAnmByIdx(bounceFile.data, 0)
        && (jumper->model.frameController.passing(12) || jumper->model.frameController.passing(24)))
        VersusSound::playSFX3D(Sound::SFX_MGS_MJUMP1, jumper->position.x);
}

void VersusJumper::updateLeave()
{
    playSomersault(this);
    if (position.y > FX32(384)) {
        velocity.y = 0;
        VersusJumpers::goneCount++;
        hide();
    }
}

void VersusJumper::leave()
{
    if (!canStomp())
        return;
    velocity.x = 0;
    velocity.y = touchSpeed;
    model.init(bounceAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    model.setFrame(0);
    Sound::playGameSFX(Sound::SFX_VS_JMP_WIN_M + player);
    Sound::playSFXAt(Sound::SFX_MGS_MJUMP1, screenPosition.x << 12);
    setState(&VersusJumper::updateLeave);
}

// ---------------------------------------------------------------- up again

void VersusJumper::bounce()
{
    model.init(bounceAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    model.setFrame(0);
    if (isInState(&VersusJumper::updateStart))
        Sound::playSFXAt(Sound::SFX_VS_JMP_START_M + player, screenPosition.x << 12);
    else
        Sound::playSFXAt(Sound::SFX_VS_JMP_STEPON_M + player, screenPosition.x << 12);
    Sound::playSFXAt(Sound::SFX_MGS_MJUMP1, screenPosition.x << 12);
    setState(&VersusJumper::updateRise);
}

void VersusJumper::updateRise()
{
    if (velocity.y < 0) {
        fall();
        updateFall();
        return;
    }
    playSomersault(this);

    if (position.x < -SCREEN_SIDE && velocity.x < 0) {
        bounceOffSide(this, false);
    } else if (position.x > SCREEN_SIDE && velocity.x > 0) {
        bounceOffSide(this, false);
    } else if (contact == STOMPED) {
        contact = NO_CONTACT;
        velocity.y = stompSpeed;
        bounce();
        return;
    } else if (contact == HURT) {
        contact = NO_CONTACT;
        beHurt();
        return;
    } else if (contact == STOMPED_JUMPER) {
        stompJumper();
        return;
    } else if (contact == STOMPED_BY_JUMPER) {
        beStomped();
        return;
    }
    lookAhead(this);
}

void VersusJumper::rise()
{
    setState(&VersusJumper::updateRise);
}

// ---------------------------------------------------------------- waiting

void VersusJumper::updateStart()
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

void VersusJumper::startJump(s16 delay)
{
    timer = delay;
    setState(&VersusJumper::updateStart);
}

void VersusJumper::updateHidden()
{
    position.y = 0;
}

void VersusJumper::hide()
{
    visible = false;
    position.y = 0;
    setState(&VersusJumper::updateHidden);
}

void VersusJumper::updateWaitToFall()
{
    if (--timer != 0) {
        position.y = startHeight;
        velocity.y = 0;
        return;
    }
    visible = true;
    position.y = startHeight;
    position.x = (s32)(Net::getRandom12() - 0x800) * 192;
    velocity.y = 0;
    velocity.x = FX_Mul((s32)(Net::getRandom12() - 0x800) << 1, sideFactor);
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    if (ending)
        hide();
    else
        fall();
}

void VersusJumper::waitToFall()
{
    if (ending) {
        hide();
        return;
    }
    timer = WAIT_TIME;
    visible = false;
    position.y = startHeight;
    velocity.y = 0;
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    setState(&VersusJumper::updateWaitToFall);
}

// ---------------------------------------------------------------- setting up

bool VersusJumper::create(s32 player)
{
    this->player = player;
    if (this->player == 0)
        modelFile = &marioModelFile;
    else
        modelFile = &luigiModelFile;
    jumpAnimation = jumpFile.load();
    jump2Animation = jump2File.load();
    bounceAnimation = bounceFile.load();
    wallJumpAnimation = wallJumpFile.load();
    hurtAnimation = hurtFile.load();
    missAnimation = missFile.load();
    burnAnimation = burnFile.load();
    model.create(modelFile->load(), bounceAnimation, 0, 0, 0);
    jump = JUMP_1;
    if (VersusGameDouble3D::lowerCamera != NULL)
        VersusGameDouble3D::lowerCamera->project(position, &screenPosition);
    if (Scene::currentScene->id == SCENE_VS_JUMPING_BROTHERS) {
        NNS_G3dMdlSetMdlDiffAll(model.data, GX_COLOR_WHITE);
        NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(16, 16, 0));
    }
    model.init(jumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    hide();
    return true;
}

VersusJumper::~VersusJumper()
{
    if (modelFile == NULL)
        return;
    modelFile->release();
    modelFile = NULL;
    jumpFile.release();
    jump2File.release();
    bounceFile.release();
    wallJumpFile.release();
    hurtFile.release();
    missFile.release();
    burnFile.release();
    jumpAnimation = NULL;
    jump2Animation = NULL;
    wallJumpAnimation = NULL;
    hurtAnimation = NULL;
    missAnimation = NULL;
    burnAnimation = NULL;
}

VersusJumper::VersusJumper()
{
    modelFile = NULL;
}

}
