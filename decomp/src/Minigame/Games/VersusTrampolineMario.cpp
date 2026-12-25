// ov129
#include "Minigame/VersusTrampolineMario.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/Games/VersusTrampolineTime.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusTrampoline.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"


namespace Minigame {

#define MIDDLE_HEIGHT FX32(48)          // to both sides of the middle he keeps going the way he goes
#define WALL FX32(104)
#define MAX_X FX32(144)
#define MISS_X FX32(108)                // no further to the side while he struggles
#define MISS_LINE FX32(236)             // behind a player's end
#define MAX_SIDE_SPEED FX32(2.5)
#define MAX_WALL_SPEED FX32(1.25)
#define MAX_WALL_JUMPS 5
#define SIDE_ANGLE 0x2000
#define TURN_SPEED 0xC00

#define SPEED_UP 0x60                   // with every bounce
#define MISS_TIME 40
#define WAIT_TIME 60                    // before he falls again
#define START_DELAY 20                  // from one to the next at the beginning

#define ALMOST_ONE 0xFF8                // the light vectors' numbers have only 10 bits

namespace VersusTrampolineMarios {

VersusTrampolineMario* marios;
s32 maxCount;
s32 count;
s32 unusedCount;                        // goes down with every miss; nobody reads this and the next one
s32 ending;
s32 nextGoesUp;
s32 missesLeft[2] = { TRAMPOLINE_MARIO_MISSES, TRAMPOLINE_MARIO_MISSES };

const VecFx32 modelScale = { FX32(2), FX32(2), FX32(2) };

static void* wallJumpAnimation;
static void* missAnimation;
static void* jump2Animation;
static void* bounceAnimation;
static void* jumpAnimation;
void* hurtAnimation;                    // these three aren't used
void* landAnimation;
void* jump2EndAnimation;

static ModelFile marioModelFile(0xD307);
static DataFile jumpFile(0xD305);
static DataFile jump2File(0xD300);
static DataFile wallJumpFile(0xD30F);
static DataFile jump2EndFile(0xD301);
static DataFile landFile(0xD304);
static DataFile bounceFile(0xD308);
static DataFile missFile(0xD30B);
static DataFile hurtFile(0xD30A);

static void** const jumpAnimations[VersusTrampolineMario::JUMP_COUNT] = {
    &jumpAnimation, &jump2Animation, &wallJumpAnimation
};

}
using namespace VersusTrampolineMarios;

// ---------------------------------------------------------------- what the trampolines ask

const Vec3* VersusTrampolineMario::getVelocity()
{
    return &velocity;
}

bool VersusTrampolineMario::canBounce()
{
    return !isInState(&VersusTrampolineMario::updateMiss) && !isInState(&VersusTrampolineMario::updateHidden);
}

const Vec3* VersusTrampolineMario::getLastPosition()
{
    return &lastPosition;
}

const Vec3* VersusTrampolineMario::getPosition()
{
    return &position;
}

// ---------------------------------------------------------------- every frame

void VersusTrampolineMario::draw()
{
    if (!visible)
        return;
    NNS_G3dMdlSetMdlDiffAll(model.data, GX_COLOR_WHITE);
    NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(31, 31, 16));
    model.draw(&modelScale);
}

Vec2 VersusTrampolineMario::getScreenPosition()
{
    return Vec2(screenPosition.x << 12, screenPosition.y << 12);
}

void VersusTrampolineMario::updateMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    model.matrix = Game::modelMatrix;
}

void VersusTrampolineMario::update()
{
    lastPosition = position;
    if (isSet(updateFunction))
        (this->*updateFunction)();
    move();
    updateMatrix();
    model.update();
}

void VersusTrampolineMario::move()
{
    bool goesUp;
    if (position.y >= 0 && (position.y >= MIDDLE_HEIGHT || velocity.y >= 0))
        goesUp = true;
    else
        goesUp = position.y > -MIDDLE_HEIGHT && velocity.y > 0;
    if (!goesUp)
        Math::stepFx<fx32>(velocity.y, fallSpeed, gravity);
    else
        Math::stepFx<fx32>(velocity.y, -fallSpeed, gravity);

    if (position.y < 0)
        rotation.z = 0;
    else
        rotation.z = -0x8000;
    position += velocity;
}

// ---------------------------------------------------------------- the end of the game

void VersusTrampolineMario::updateLeave()
{
    if (position.y < FX32(-336) || position.y > FX32(336)) {
        velocity.y = 0;
        hide();
    }
}

void VersusTrampolineMario::leave()
{
    if (isInState(&VersusTrampolineMario::updateHidden))
        return;
    if (isInState(&VersusTrampolineMario::updateWaitToFall)) {
        hide();
        return;
    }
    fallSpeed = FX32(-4.5);
    gravity = FX32(0.0625);
    velocity.x = 0;
    velocity.y = FX32(2);
    playSFX(Sound::SFX_MGS_MVFALL1, position.x);
    model.init(missAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    model.setFrame(0);
    setState(&VersusTrampolineMario::updateLeave);
}

// ---------------------------------------------------------------- off a trampoline and off the walls

static inline fx32 limit(fx32 value, fx32 max)
{
    return MATH_MIN(MATH_MAX(value, -max), max);
}

static inline bool isAtWall(const VersusTrampolineMario* mario)
{
    return (mario->position.x < -WALL && mario->velocity.x < 0) || (mario->position.x > WALL && mario->velocity.x > 0);
}

static inline void playJump(VersusTrampolineMario* mario)
{
    mario->model.init(*jumpAnimations[mario->jump], 0, FrameCtrl::ONCE, FX32(0.5), 0);
    mario->model.setFrame(0);
}

static inline void jumpOffWall(VersusTrampolineMario* mario)
{
    mario->velocity.x = limit(FX_Mul(-mario->velocity.x, FX32(1.125)), MAX_WALL_SPEED);
    if (mario->position.y > 0) {
        mario->velocity.y -= FX_Mul(mario->jumpSpeed, FX32(0.25));
        mario->velocity.y = MATH_MAX(mario->velocity.y, -mario->superJumpSpeed);
    } else {
        mario->velocity.y += FX_Mul(mario->jumpSpeed, FX32(0.25));
        mario->velocity.y = MATH_MIN(mario->velocity.y, mario->superJumpSpeed);
    }
}

static inline void lookAhead(VersusTrampolineMario* mario)
{
    if (mario->velocity.x > SIDE_ANGLE)
        Math::stepFx<s16>(mario->rotation.y, SIDE_ANGLE, TURN_SPEED);
    else if (mario->velocity.x < -SIDE_ANGLE)
        Math::stepFx<s16>(mario->rotation.y, -SIDE_ANGLE, TURN_SPEED);
    else
        Math::stepFx<s16>(mario->rotation.y, mario->velocity.x, TURN_SPEED);
}

void VersusTrampolineMario::updateSuperRise()
{
    if ((velocity.y <= 0 && position.y < 0) || (velocity.y > 0 && position.y >= 0)) {
        fall();
        return;
    }

    // Twice more while he turns over.
    if (model.resAnimation == NNS_G3dGetAnmByIdx(bounceFile.data, 0)
        && (model.frameController.passing(12) || model.frameController.passing(24)))
        playSFX(Sound::SFX_MGS_MJUMP1, position.x);

    VersusGameDouble3D::lowerCamera->project(position, &screenPosition);
    if (isAtWall(this)) {
        position.x = limit(position.x, MAX_X);
        if (!Math::stepFx<s32>(wallCount, MAX_WALL_JUMPS, 1)) {
            jump = WALL_JUMP;
            playJump(this);
            playVoice(jump, position.x);
            jumpOffWall(this);
            playWallSFX();
        }
    } else if (contact == TURN_AROUND) {
        clearContact();
        velocity.x *= -1;
    }
    lookAhead(this);
}

// elasticity: how much of the way he came, along the normal, is taken back; 1 would be all.
static inline void applyTrampoline(VersusTrampolineMario* mario, const Vec3& normal, fx32 halfWidth, fx32 offset,
                                   fx32 elasticity, fx32 speed)
{
    fx32 along = VEC_DotProduct(&mario->velocity, &normal);
    mario->velocity -= Vec3::mul(normal, FX_Mul(along, elasticity));
    mario->velocity += Vec3::mul(normal, FX_Mul(speed, FX_Div(halfWidth, halfWidth + offset)));
    mario->velocity.x = limit(mario->velocity.x, MAX_SIDE_SPEED);
}

void VersusTrampolineMario::superBounce()
{
    speedUp(SPEED_UP);
    fx32 offset = MATH_ABS(trampolineOffset);
    fx32 halfWidth = trampolineHalfWidth;
    Vec3 normal(trampolineNormal);
    applyTrampoline(this, normal, halfWidth, offset, FX32(1.25), superJumpSpeed);
    if (position.y > 0)
        velocity.y = MATH_MIN(velocity.y, FX_Mul(-superJumpSpeed, FX32(0.75)));
    else
        velocity.y = MATH_MAX(velocity.y, FX_Mul(superJumpSpeed, FX32(0.75)));
    superJumpStart = velocity.y;

    VecFx16 direction;
    direction.x = normal.x;
    direction.y = normal.y;
    direction.z = normal.z;
    if (!isInState(&VersusTrampolineMario::updateStart)) {
        Particle::Handler::runEmitter(0, 6, Vec3(position), &direction, NULL, NULL, NULL);
        Particle::Handler::runEmitter(0, 7, Vec3(position), &direction, NULL, NULL, NULL);
        emitterID = Particle::Handler::runEmitter(emitterID, 8, Vec3(position), NULL, NULL, NULL, NULL);
    }
    clearContact();
    wallCount = 0;
    model.init(bounceAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    model.setFrame(0);
    playVoice(SUPER_JUMP, position.x);
    playSFX(Sound::SFX_MGS_MJUMP1, position.x);
    unk8C = 0;
    setState(&VersusTrampolineMario::updateSuperRise);
    updateSuperRise();
}

void VersusTrampolineMario::updateRise()
{
    if ((velocity.y <= 0 && position.y < 0) || (velocity.y > 0 && position.y >= 0)) {
        fall();
        return;
    }
    VersusGameDouble3D::lowerCamera->project(position, &screenPosition);
    if (isAtWall(this)) {
        position.x = limit(position.x, MAX_X);
        if (!Math::stepFx<s32>(wallCount, MAX_WALL_JUMPS, 1)) {
            jumpOffWall(this);
            jump = WALL_JUMP;
            playJump(this);
            playVoice(jump, position.x);
            playWallSFX();
        }
    } else if (contact == TURN_AROUND) {
        clearContact();
        velocity.x = FX_Mul(velocity.x, FX32(-0.875));
    }
    lookAhead(this);
}

void VersusTrampolineMario::bounce()
{
    speedUp(SPEED_UP);
    fx32 offset = MATH_ABS(trampolineOffset);
    fx32 halfWidth = trampolineHalfWidth;
    Vec3 normal(trampolineNormal);
    applyTrampoline(this, normal, halfWidth, offset, FX32(1.125), jumpSpeed);
    if (position.y > 0)
        velocity.y = MATH_MIN(velocity.y, FX_Mul(-jumpSpeed, FX32(0.375)));
    else
        velocity.y = MATH_MAX(velocity.y, FX_Mul(jumpSpeed, FX32(0.375)));
    clearContact();
    wallCount = 0;
    jump = jump == JUMP_1 ? JUMP_2 : JUMP_1;
    playJump(this);
    playVoice(jump, position.x);
    setState(&VersusTrampolineMario::updateRise);
    updateRise();
}

// ---------------------------------------------------------------- into the game

static inline void chooseDirection(VersusTrampolineMario* mario)
{
    if (!nextGoesUp) {
        mario->velocity.y = FX_Mul(-mario->jumpSpeed, FX32(0.75));
        nextGoesUp = true;
    } else {
        mario->velocity.y = FX_Mul(mario->jumpSpeed, FX32(0.75));
        nextGoesUp = false;
    }
}

void VersusTrampolineMario::throwIn()
{
    chooseDirection(this);
    clearContact();
    wallCount = 0;
    jump = JUMP_1;
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    playSFX(Sound::SFX_MGH_YAHHA, position.x);
    unk8C = 0;
    setState(&VersusTrampolineMario::updateFall);
}

void VersusTrampolineMario::updateWaitToFall()
{
    if (--timer != 0) {
        position.y = 0;
        velocity.y = 0;
        return;
    }
    position.y = 0;
    position.x = (s32)(Net::getRandom12() - 0x800) * 192;
    chooseDirection(this);
    velocity.x = FX_Mul((s32)(Net::getRandom12() - 0x800) << 1, sideSpeed);
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    lastPosition = position;
    setSpeed(FX32(1));
    fall();
}

void VersusTrampolineMario::waitToFall()
{
    timer = WAIT_TIME;
    position.y = 0;
    lastPosition = position;
    velocity.y = 0;
    model.init(wallJumpAnimation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
    setState(&VersusTrampolineMario::updateWaitToFall);
}

// ---------------------------------------------------------------- missed

void VersusTrampolineMario::updateMiss()
{
    if (--timer != 0) {
        velocity.x = FX_Mul(velocity.x, FX32(0.75));
        if (position.x < -MISS_X)
            position.x = -MISS_X;
        else if (position.x > MISS_X)
            position.x = MISS_X;
        return;
    }

    unusedCount--;
    s16 number;
    if (position.y > 0) {
        Math::stepFx<s32>(missesLeft[1], 0, 1);
        number = TRAMPOLINE_MARIO_MISSES - 1 - missesLeft[1];
    } else {
        Math::stepFx<s32>(missesLeft[0], 0, 1);
        number = TRAMPOLINE_MARIO_MISSES - 1 - missesLeft[0];
    }
    Sound::playGameSFX(Sound::SFX_MGM_HERU_MARIO);
    clearContact();
    wallCount = 0;
    Vec2 place = getScreenPosition();
    if (place.y >= 0)
        place.y = FX32(GX_LCD_HEIGHT);
    else
        place.y = FX32(-GX_LCD_HEIGHT - 16) - getScreenGap();       // the gap in pixels: next to nothing
    Minigame::VersusTrampolineTime::showMissed(Vec2(place), number);
    waitToFall();
}

void VersusTrampolineMario::miss()
{
    if (missesLeft[1] > 1 && missesLeft[0] > 1)
        playSFX(Sound::SFX_MGS_MVFALL2, position.x);
    else
        Sound::playGameSFX(Sound::SFX_MGS_MVFALL1);
    model.init(missAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    timer = MISS_TIME;
    setState(&VersusTrampolineMario::updateMiss);
}

// ---------------------------------------------------------------- down

void VersusTrampolineMario::updateFall()
{
    if (contact == BOUNCE) {
        bounce();
        return;
    }
    if (contact == SUPER_BOUNCE) {
        superBounce();
        return;
    }
    VersusGameDouble3D::lowerCamera->project(position, &screenPosition);
    if (isAtWall(this)) {
        position.x = limit(position.x, MAX_X);
        velocity.x = FX_Mul(velocity.x, FX32(-0.875));
        playWallSFX();

        // Near the highest point there is a little jump in it.
        if (((velocity.y > FX32(-0.5) && position.y < 0) || (velocity.y < FX32(0.5) && position.y > 0))
            && !Math::stepFx<s32>(wallCount, MAX_WALL_JUMPS, 1)) {
            if (position.y > 0)
                velocity.y = FX32(-0.5);
            else
                velocity.y = FX32(0.5);
            jump = WALL_JUMP;
            playJump(this);
            playVoice(jump, position.x);
            setState(&VersusTrampolineMario::updateRise);
            return;
        }
    } else if (contact == TURN_AROUND) {
        clearContact();
        velocity.x = FX_Mul(velocity.x, FX32(-0.875));
    }
    lookAhead(this);
    if (position.y < -MISS_LINE || position.y > MISS_LINE)
        miss();
}

void VersusTrampolineMario::fall()
{
    setState(&VersusTrampolineMario::updateFall);
    updateFall();
}

// ---------------------------------------------------------------- the beginning

void VersusTrampolineMario::updateStart()
{
    if (!Math::step<s16>(timer, 0, 1)) {
        position.y = 0;
        return;
    }
    position.y = 0;
    lastPosition = position;
    visible = true;
    throwIn();
}

void VersusTrampolineMario::startAfter(s16 delay)
{
    timer = delay;
    setSpeed(FX32(1));
    setState(&VersusTrampolineMario::updateStart);
}

void VersusTrampolineMario::playVoice(s32 jump, fx32 x)
{
    if (Net::localAid == 1)
        x = -x;
    VersusSound::playVoice3D(0, jump, x);
}

void VersusTrampolineMario::playSFX(s32 sfxID, fx32 x)
{
    if (Net::localAid == 1)
        x = -x;
    VersusSound::playSFX3D(sfxID, x);
}

void VersusTrampolineMario::playWallSFX()
{
    if ((position.x > 0 && Net::localAid == 0) || (position.x <= 0 && Net::localAid == 1))
        Sound::playGameSFX(Sound::SFX_VS_TRP_MCLASH_R);
    else
        Sound::playGameSFX(Sound::SFX_VS_TRP_MCLASH_L);
}

void VersusTrampolineMario::updateHidden()
{
    position.y = 0;
}

void VersusTrampolineMario::hide()
{
    visible = false;
    position.y = 0;
    position.x = 0;
    position.z = 0;
    velocity = zeroVec3;
    gravity = 0;
    wallCount = 0;
    model.init(jumpAnimation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
    setState(&VersusTrampolineMario::updateHidden);
}

bool VersusTrampolineMario::create()
{
    void* modelFile = marioModelFile.load();
    jumpAnimation = jumpFile.load();
    jump2Animation = jump2File.load();
    wallJumpAnimation = wallJumpFile.load();
    jump2EndAnimation = jump2EndFile.load();
    landAnimation = landFile.load();
    bounceAnimation = bounceFile.load();
    missAnimation = missFile.load();
    hurtAnimation = hurtFile.load();
    bool created = model.create(modelFile, jumpAnimation, 0, 0, 0);
    jump = JUMP_1;
    if (VersusGameDouble3D::lowerCamera != NULL)
        VersusGameDouble3D::lowerCamera->project(position, &screenPosition);
    gravity = 0;
    NNS_G3dMdlSetMdlDiffAll(model.data, GX_COLOR_WHITE);
    NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(31, 31, 16));
    hide();
    return created;
}

VersusTrampolineMario::~VersusTrampolineMario()
{
    marioModelFile.release();
    jumpFile.release();
    jump2File.release();
    wallJumpFile.release();
    jump2EndFile.release();
    landFile.release();
    bounceFile.release();
    missFile.release();
    hurtFile.release();
    jumpAnimation = NULL;
    jump2Animation = NULL;
    wallJumpAnimation = NULL;
    jump2EndAnimation = NULL;
    landAnimation = NULL;
    bounceAnimation = NULL;
    missAnimation = NULL;
    hurtAnimation = NULL;
}

VersusTrampolineMario::VersusTrampolineMario()
{
}

// ---------------------------------------------------------------- all of them

namespace VersusTrampolineMarios {

bool areAllHidden()
{
    for (s32 i = 0; i < count; i++) {
        if (!marios[i].isInState(&VersusTrampolineMario::updateHidden))
            return false;
    }
    return true;
}

void leaveAll()
{
    ending = true;
    for (s32 i = 0; i < count; i++) {
        marios[i].leave();
        marios[i].updateMatrix();
    }
}

void startNext()
{
    Math::stepFx<s32>(count, maxCount, 1);
    for (s32 i = 0; i < count; i++) {
        if (marios[i].isInState(&VersusTrampolineMario::updateHidden)) {
            marios[i].startAfter(i * START_DELAY);
            marios[i].position.x = 0;
            marios[i].velocity.x = FX_Mul(marios[i].sideSpeed, i * FX32(0.5) - FX32(1));
            marios[i].updateMatrix();
            return;
        }
    }
}

void start()
{
    s32 startCount = MATH_MIN(count, 3);
    for (s32 i = 0; i < startCount; i++) {
        marios[i].startAfter(i * START_DELAY);
        marios[i].position.x = i * FX32(16) - FX32(32);
        marios[i].velocity.x = FX_Mul(marios[i].sideSpeed, i * FX32(0.5) - FX32(1));
        marios[i].updateMatrix();
    }
}

void draw()
{
    Vec3 light(0, 0, -ALMOST_ONE);
    light.applyRotYZ(-0x2000);
    light.applyRotXZ(-0x3000);
    G3_LightVector(0, light.x, light.y, light.z);
    Vec3 light2(0, 0, -ALMOST_ONE);
    light2.applyRotYZ(-0x2000);
    G3_LightVector(1, light2.x, light2.y, light2.z);
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_LightColor(1, GX_COLOR_WHITE);
    for (s32 i = 0; i < count; i++)
        marios[i].draw();
}

void update()
{
    for (s32 i = 0; i < count; i++)
        marios[i].update();
}

void reset()
{
    for (s32 i = 0; i < 2; i++)
        missesLeft[i] = TRAMPOLINE_MARIO_MISSES;
    unusedCount = 0;
    ending = false;
    nextGoesUp = false;
    for (s32 i = 0; i < maxCount; i++) {
        marios[i].hide();
        marios[i].updateMatrix();
        marios[i].setSpeed(FX32(1));
    }
}

}

void VersusTrampolineMario::speedUp(fx32 difference)
{
    setSpeed(speed + difference);
}

void VersusTrampolineMario::setSpeed(fx32 speed)
{
    if (speed > FX32(3))
        speed = FX32(3);
    fx32 root = FX_Sqrt(speed);
    this->speed = speed;
    fallSpeed = FX_Mul(root, FX32(-1.5));
    gravity = FX_Mul(speed, 0xC0);
    jumpSpeed = FX_Mul(root, FX32(5.5));
    superJumpSpeed = FX_Mul(root, FX32(6));
    sideSpeed = FX_Mul(root, FX32(0.09375));
}

bool VersusTrampolineMarios::create(VersusTrampolineMario* newMarios, s32 newCount)
{
    count = newCount;
    maxCount = newCount;
    marios = newMarios;
    for (s32 i = 0; i < count; i++) {
        if (!marios[i].create())
            return false;
        if (i < VERSUS_TRAMPOLINE_JUMPERS)
            VersusTrampoline::jumpers[i] = &marios[i];
    }
    return true;
}

}
