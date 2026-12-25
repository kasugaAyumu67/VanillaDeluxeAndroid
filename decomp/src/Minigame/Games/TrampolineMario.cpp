// ov128
#include "Minigame/TrampolineMario.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/Camera.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/Games/TrampolineTime.hpp"
#include "Minigame/MissMark.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define MAX_SCORE 9999
#define LIVES 3
#define MISS_FRAMES 40

#define SCREEN_SIDE FX32(92)            // the walls, and the edges of the floors
#define FLOOR_SIDE FX32(112)            // as far as he goes on a floor
#define DOOR_SIDE FX32(144)             // there he is gone
#define MISS_SIDE FX32(108)
#define HIDDEN_X FX32(-144)
#define MISS_Y FX32(-200)
#define LEAVE_Y FX32(-288)
#define GRAB_HEIGHT FX32(32)            // so far below a floor he still gets hold of it
#define LOWER_ROOM_HEIGHT FX32(48)

#define SIDE_ANGLE 0x4000
#define SUPER_SIDE_ANGLE 0x6000
#define TURN_SPEED 0xC00

#define PARTICLE_SUPER_JUMP_1 6
#define PARTICLE_SUPER_JUMP_2 7
#define PARTICLE_SUPER_JUMP_TRAIL 8

namespace TrampolineMarios {

static const Vec3 scale(FX32(2), FX32(2), FX32(2));     // of the model

// Where one goes who is done. He is hidden right after it, so it isn't seen.
#define PLACE_COUNT 6
static const VecFx32 places[PLACE_COUNT] = {
    { FX32(-80), FX32(256), 0 }, { FX32(-48), FX32(256), 0 }, { FX32(16), FX32(256), 0 },
    { FX32(16), FX32(256), 0 }, { FX32(48), FX32(256), 0 }, { FX32(80), FX32(256), 0 }
};

s32 livesLeft = LIVES;

s16 openDoor;
static void* walkAnimation;
static fx32 gravity = 0xE0;
static void* fallAnimation;
static void* landAnimation;
static void* wallJumpAnimation;
static void* rollJumpAnimation;
static fx32 maxFallSpeed = FX32(-2.25);
static fx32 jumpSpeed = FX32(4.5);              // off a trampoline
static fx32 superJumpSpeed = FX32(5.25);
static void* turnAnimation;
static void* climbAnimation;
static void* jump2Animation;
void* jump2EndAnimation;                        // nothing uses it
static void* turnEndAnimation;
s32 atDoorCount;
s32 count;
static fx32 sideSpeed = FX32(0.75);             // off a floor
s32 inPlayCount;
s32 score;
static s32 place;
TrampolineMario* marios;
static void* jumpAnimation;
static void* rollJumpEndAnimation;
static fx32 floorHeights[FLOOR_COUNT] = { FX32(40), FX32(-152) };

static ModelFile modelFile(0xD307);
static DataFile jumpFile(0xD305);
static DataFile jump2File(0xD300);
static DataFile wallJumpFile(0xD30F);
static DataFile climbFile(0xD303);
static DataFile rollJumpEndFile(0xD309);
static DataFile walkFile(0xD30E);
static DataFile jump2EndFile(0xD301);
static DataFile landFile(0xD304);
static DataFile turnFile(0xD30D);
static DataFile turnEndFile(0xD30C);
static DataFile rollJumpFile(0xD308);
static DataFile fallFile(0xD30B);
static DataFile unusedFile(0xD30A);             // slips and falls down

static void** const jumpAnimations[TrampolineMario::JUMP_COUNT] = {
    &jumpAnimation, &jump2Animation, &wallJumpAnimation
};

}

using namespace TrampolineMarios;

static inline bool isPlaying(const ModelAnm& model, const DataFile& file)
{
    return model.resAnimation == NNS_G3dGetAnmByIdx(file.data, 0);
}

static inline void loop(ModelAnm& model, void* animation)
{
    model.init(animation, 0, FrameCtrl::LOOPING, FX32(0.5), 0);
}

static inline void playOnce(ModelAnm& model, void* animation)
{
    model.init(animation, 0, FrameCtrl::ONCE, FX32(0.5), 0);
}

static inline void playSoundAt(s32 sfxID, fx32 x)
{
    Sound::playSFXAt(sfxID, x + FX32(128));
}

// ---------------------------------------------------------------- TrampolineMario

const Vec3* TrampolineMario::getVelocity()
{
    return &velocity;
}

bool TrampolineMario::canBounce()
{
    return !isInState(&TrampolineMario::updateMiss) && !isInState(&TrampolineMario::updateHidden);
}

const Vec3* TrampolineMario::getLastPosition()
{
    return &lastPosition;
}

const Vec3* TrampolineMario::getPosition()
{
    return &position;
}

void TrampolineMario::draw()
{
    model.draw(&scale);
}

void TrampolineMario::updateMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.matrix = Game::modelMatrix;
}

inline void TrampolineMario::runTrail()
{
    emitterID = Particle::Handler::runEmitter(emitterID, PARTICLE_SUPER_JUMP_TRAIL, Vec3(position), NULL, NULL, NULL,
                                              NULL);
}

void TrampolineMario::update()
{
    lastPosition = position;
    if (isSet(updateFunction))
        (this->*updateFunction)();
    move();
    if (velocity.y > FX_Mul(superJumpStart, FX32(0.706)) && isPlaying(model, rollJumpFile))
        runTrail();
    updateMatrix();
    model.update();
}

void TrampolineMario::move()
{
    Math::stepFx<fx32>(velocity.y, maxFallSpeed, gravity);
    position += velocity;
}

void TrampolineMario::updateLeave()
{
    if (position.y < LEAVE_Y) {
        velocity.y = 0;
        hide();
    }
}

void TrampolineMario::leave()
{
    if (isInState(&TrampolineMario::updateHidden) || isInState(&TrampolineMario::updateGoal))
        return;
    gravity = FX32(0.0625);
    velocity.x = 0;
    velocity.y = FX32(2);
    Sound::playGameSFX(Sound::SFX_MGS_MVFALL1);
    loop(model, fallAnimation);
    model.setFrame(0);
    setState(&TrampolineMario::updateLeave);
}

void TrampolineMario::updateGoal()
{
    if (position.y <= floorHeights[floor]) {
        position.y = floorHeights[floor];
        velocity.y = 0;
    }
    if (isPlaying(model, rollJumpEndFile)) {
        Math::lerp(rotation.y, 0, 2, 0x1000);
        if (model.finished())
            loop(model, walkAnimation);
        return;
    }

    if (position.x > 0) {
        Math::stepFx<fx32>(velocity.x, FX32(4), FX32(0.5));
        Math::step<s16>(rotation.y, SIDE_ANGLE, 0x1000);
    } else {
        Math::stepFx<fx32>(velocity.x, FX32(-4), FX32(0.5));
        Math::step<s16>(rotation.y, -SIDE_ANGLE, 0x1000);
    }
    if (position.x <= DOOR_SIDE && position.x >= -DOOR_SIDE)
        return;

    Sound::playSFXAt(Sound::SFX_MGS_GOLSTA, FX32(256));
    Math::stepFx<s32>(score, MAX_SCORE, 1);
    inPlayCount--;
    atDoorCount--;
    s32 x;
    s32 y;
    if (position.y > 0) {
        OnePlayerGameDouble3D::upperCamera->project(position, &x, &y);
        y -= getScreenGap() + GX_LCD_HEIGHT;
    } else {
        OnePlayerGameDouble3D::lowerCamera->project(position, &x, &y);
    }
    y -= 32;
    DoorScores::add(y << 12, (s16)score);

    place++;
    if (place >= PLACE_COUNT)
        place = 0;
    position = places[place];
    velocity = zeroVec3;
    hide();
}

void TrampolineMario::goal()
{
    position.y = floorHeights[floor];
    velocity.x = 0;
    velocity.y = 0;
    playVoice3D(0, Sound::VOICE_LAND_H, position.x);
    playOnce(model, rollJumpEndAnimation);
    atDoorCount++;
    setState(&TrampolineMario::updateGoal);
    updateGoal();
}

void TrampolineMario::updateClimb()
{
    Math::stepFx<fx32>(position.y, floorHeights[floor], FX32(4));
    if (position.x > 0)
        Math::stepFx<s16>(rotation.y, SIDE_ANGLE, 0x1000);
    else
        Math::stepFx<s16>(rotation.y, -SIDE_ANGLE, 0x1000);
    velocity.x = 0;
    velocity.y = 0;
    if (!isPlaying(model, climbFile) || !model.finished())
        return;
    if (floor == openDoor)
        goal();
    else
        landRight();
}

void TrampolineMario::climb()
{
    velocity = zeroVec3;
    playOnce(model, climbAnimation);
    playVoice3D(0, Sound::VOICE_CLIMB, position.x);
    setState(&TrampolineMario::updateClimb);
    position.y += GRAB_HEIGHT;
    updateClimb();
}

void TrampolineMario::updateDropOnFloor()
{
    if (position.x > 0) {
        if (position.y <= floorHeights[floor]) {
            if (floor == openDoor)
                goal();
            else
                landRight();
            playSoundAt(Sound::SFX_MGS_MLAND, position.x);
        } else if (position.y >= floorHeights[LOWER_FLOOR] + LOWER_ROOM_HEIGHT && floor == LOWER_FLOOR) {
            position.y = floorHeights[LOWER_FLOOR] + LOWER_ROOM_HEIGHT;
        }
    } else if (position.y <= floorHeights[UPPER_FLOOR]) {
        playSoundAt(Sound::SFX_MGS_MLAND, position.x);
        landLeft();
        return;
    }

    if (position.x > FLOOR_SIDE) {
        position.x = FLOOR_SIDE;
        velocity.x = 0;
    } else if (position.x < -FLOOR_SIDE) {
        position.x = -FLOOR_SIDE;
        velocity.x = 0;
    }
}

void TrampolineMario::dropOnFloor()
{
    setState(&TrampolineMario::updateDropOnFloor);
    updateDropOnFloor();
}

inline void TrampolineMario::playJump()
{
    playOnce(model, *jumpAnimations[jump]);
    model.setFrame(0);
    playVoice3D(0, jump, position.x);
}

inline bool TrampolineMario::isAtSide() const
{
    return (position.x < -SCREEN_SIDE && velocity.x < 0) || (position.x > SCREEN_SIDE && velocity.x > 0);
}

// Beside the screen: false when there is only the wall.
inline bool TrampolineMario::reachFloor()
{
    fx32 height = floorHeights[UPPER_FLOOR];
    if (position.y > height) {
        floor = UPPER_FLOOR;
        dropOnFloor();
        return true;
    }
    if (position.x <= 0)
        return false;
    if (position.y > height - GRAB_HEIGHT) {
        floor = UPPER_FLOOR;
        climb();
        return true;
    }
    height = floorHeights[LOWER_FLOOR];
    if (position.y >= height + LOWER_ROOM_HEIGHT)
        return false;
    if (position.y > height) {
        floor = LOWER_FLOOR;
        dropOnFloor();
        return true;
    }
    if (position.y > height - GRAB_HEIGHT) {
        floor = LOWER_FLOOR;
        climb();
        return true;
    }
    return false;
}

inline void TrampolineMario::turnBySpeed(s16 angle, fx32 leftSpeed)
{
    if (velocity.x > FX32(4))
        Math::stepFx<s16>(rotation.y, angle, TURN_SPEED);
    else if (velocity.x < leftSpeed)
        Math::stepFx<s16>(rotation.y, -angle, TURN_SPEED);
    else
        Math::stepFx<s16>(rotation.y, (s16)velocity.x, TURN_SPEED);
}

void TrampolineMario::updateSuperRise()
{
    if (velocity.y <= 0) {
        fall();
        return;
    }
    // Twice more while he turns over.
    if (isPlaying(model, rollJumpFile) && (model.frameController.passing(12) || model.frameController.passing(24)))
        playSoundAt(Sound::SFX_MGS_MJUMP1, position.x);
    OnePlayerGameDouble3D::lowerCamera->project(position, &screenPosition);

    if (isAtSide()) {
        if (reachFloor())
            return;
        if (velocity.y > 0) {
            jump = WALL_JUMP;
            playJump();
        }
        playSoundAt(Sound::SFX_MGS_MCLASH, position.x);
        velocity.x *= -1;
    } else if (contact == TURN_AROUND) {
        clearContact();
        velocity.x *= -1;
    }
    turnBySpeed(SUPER_SIDE_ANGLE, FX32(-4));
}

void TrampolineMario::superBounce()
{
    fx32 offset = MATH_ABS(trampolineOffset);
    fx32 halfWidth = trampolineHalfWidth;
    Vec3 normal = trampolineNormal;
    velocity -= Vec3::mul(normal, FX_Mul(VEC_DotProduct(&velocity, &normal), FX32(1.25)));
    fx32 nearness = FX_Div(halfWidth, halfWidth + offset);
    gravity = TrampolineMarios::gravity;

    VecFx16 axis;
    axis.x = normal.x;
    axis.y = normal.y;
    axis.z = normal.z;
    Particle::Handler::runEmitter(0, PARTICLE_SUPER_JUMP_1, Vec3(position), &axis, NULL, NULL, NULL);
    Particle::Handler::runEmitter(0, PARTICLE_SUPER_JUMP_2, Vec3(position), &axis, NULL, NULL, NULL);
    runTrail();

    velocity += Vec3::mul(normal, FX_Mul(superJumpSpeed, nearness));
    velocity.x = velocity.x < FX32(-1) ? FX32(-1) : MATH_MIN(velocity.x, FX32(1));
    velocity.y = MATH_MAX(velocity.y, superJumpSpeed >> 1);
    superJumpStart = velocity.y;
    clearContact();
    jump = jump == JUMP_1 ? JUMP_2 : JUMP_1;
    playOnce(model, rollJumpAnimation);
    model.setFrame(0);
    playVoice3D(0, Sound::VOICE_JUMP_B0, position.x);
    playSoundAt(Sound::SFX_MGS_MJUMP1, position.x);
    unk74 = 0;
    setState(&TrampolineMario::updateSuperRise);
    updateSuperRise();
}

void TrampolineMario::updateRise()
{
    if (velocity.y <= 0) {
        fall();
        return;
    }
    OnePlayerGameDouble3D::lowerCamera->project(position, &screenPosition);

    if (isAtSide()) {
        if (reachFloor())
            return;
        if (velocity.y > 0) {
            jump = WALL_JUMP;
            playJump();
        }
        playSoundAt(Sound::SFX_MGS_MCLASH, position.x);
        velocity.x *= -1;
    } else if (contact == TURN_AROUND) {
        clearContact();
        velocity.x *= -1;
    }
    turnBySpeed(SIDE_ANGLE, FX32(-4));
}

void TrampolineMario::bounce()
{
    fx32 offset = MATH_ABS(trampolineOffset);
    fx32 halfWidth = trampolineHalfWidth;
    Vec3 normal = trampolineNormal;
    velocity -= Vec3::mul(normal, FX_Mul(VEC_DotProduct(&velocity, &normal), FX32(1.125)));
    fx32 nearness = FX_Div(halfWidth, halfWidth + offset);
    gravity = TrampolineMarios::gravity;
    velocity += Vec3::mul(normal, FX_Mul(jumpSpeed, nearness));
    velocity.x = velocity.x < FX32(-1) ? FX32(-1) : MATH_MIN(velocity.x, FX32(1));
    velocity.y = MATH_MAX(velocity.y, jumpSpeed >> 2);
    clearContact();
    jump = jump == JUMP_1 ? JUMP_2 : JUMP_1;
    playJump();
    setState(&TrampolineMario::updateRise);
    updateRise();
}

void TrampolineMario::jumpOff()
{
    gravity = TrampolineMarios::gravity;
    velocity.x = sideSpeed + Net::getRandom12();
    if (position.x > 0)
        velocity.x = -velocity.x;
    velocity.y += FX_Mul(jumpSpeed, FX32(0.5));
    clearContact();
    jump = JUMP_1;
    playJump();
    setState(&TrampolineMario::updateRise);
    updateRise();
}

void TrampolineMario::updateMiss()
{
    timer--;
    if (timer == 0) {
        MissMarks::add(screenPosition.x, GX_LCD_HEIGHT);
        inPlayCount--;
        Math::stepFx<s32>(livesLeft, 0, 1);
        Sound::playGameSFX(Sound::SFX_MGM_HERU_MARIO);
        hide();
        return;
    }
    velocity.x = FX_Mul(velocity.x, FX32(0.75));
    if (position.x < -MISS_SIDE)
        position.x = -MISS_SIDE;
    else if (position.x > MISS_SIDE)
        position.x = MISS_SIDE;
}

void TrampolineMario::miss()
{
    if (livesLeft > 1)
        playSoundAt(Sound::SFX_MGS_MVFALL2, position.x);
    else
        Sound::playGameSFX(Sound::SFX_MGS_MVFALL1);
    loop(model, fallAnimation);
    timer = MISS_FRAMES;
    setState(&TrampolineMario::updateMiss);
}

void TrampolineMario::updateFall()
{
    if (contact == BOUNCE) {
        bounce();
        return;
    }
    if (contact == SUPER_BOUNCE) {
        superBounce();
        return;
    }
    OnePlayerGameDouble3D::lowerCamera->project(position, &screenPosition);

    if (isAtSide()) {
        if (reachFloor())
            return;
        playSoundAt(Sound::SFX_MGS_MCLASH, position.x);
        velocity.x *= -1;
    } else if (contact == TURN_AROUND) {
        clearContact();
        velocity.x *= -1;
    }
    turnBySpeed(SIDE_ANGLE, FX32(-8));
    if (position.y < MISS_Y)
        miss();
}

void TrampolineMario::fall()
{
    setState(&TrampolineMario::updateFall);
    updateFall();
}

void TrampolineMario::updateWalkBack()
{
    position.y = floorHeights[floor];
    if (position.x < SCREEN_SIDE - 8) {
        atDoorCount--;
        jumpOff();
    }
}

void TrampolineMario::walkBack()
{
    gravity = 0;
    position.y = floorHeights[floor];
    position.z = 0;
    velocity.x = FX32(-1.5);
    velocity.y = 0;
    velocity.z = 0;
    rotation.y = -SIDE_ANGLE;
    loop(model, walkAnimation);
    setState(&TrampolineMario::updateWalkBack);
}

void TrampolineMario::updateLandRight()
{
    position.y = floorHeights[floor];
    if (isPlaying(model, landFile) && model.finished()) {
        loop(model, walkAnimation);
    } else if (isPlaying(model, walkFile)) {
        if (velocity.x > 0) {
            if (position.x > FLOOR_SIDE) {
                position.x = FLOOR_SIDE;
                velocity.x = 0;
                playOnce(model, turnAnimation);
            }
        } else if (Math::stepFx<s16>(rotation.y, SIDE_ANGLE, 0x800)) {
            velocity.x = FX32(1);
        }
    } else if (isPlaying(model, turnFile) && model.finished()) {
        playOnce(model, turnEndAnimation);
    } else if (isPlaying(model, turnEndFile) && model.finished()) {
        walkBack();
    }
}

void TrampolineMario::landRight()
{
    gravity = 0;
    position.y = floorHeights[floor];
    position.z = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    if (isInState(&TrampolineMario::updateDropOnFloor))
        playOnce(model, landAnimation);
    else
        loop(model, walkAnimation);
    atDoorCount++;
    setState(&TrampolineMario::updateLandRight);
}

void TrampolineMario::updateEnter()
{
    position.y = floorHeights[UPPER_FLOOR];
    if (position.x > -SCREEN_SIDE - 8)
        jumpOff();
}

void TrampolineMario::enter()
{
    gravity = 0;
    position.y = floorHeights[UPPER_FLOOR];
    position.z = 0;
    lastPosition = position;
    velocity.x = FX32(1.5);
    velocity.y = 0;
    velocity.z = 0;
    rotation.y = SIDE_ANGLE;
    loop(model, walkAnimation);
    if (!isInState(&TrampolineMario::updateLandLeft))
        inPlayCount++;
    setState(&TrampolineMario::updateEnter);
}

void TrampolineMario::updateLandLeft()
{
    position.y = floorHeights[UPPER_FLOOR];
    if (isPlaying(model, landFile) && model.finished()) {
        loop(model, walkAnimation);
    } else if (isPlaying(model, walkFile)) {
        if (velocity.x < 0) {
            if (position.x < -FLOOR_SIDE) {
                position.x = -FLOOR_SIDE;
                velocity.x = 0;
                playOnce(model, turnAnimation);
            }
        } else if (Math::stepFx<s16>(rotation.y, -SIDE_ANGLE, 0x800)) {
            velocity.x = FX32(-1);
        }
    } else if (isPlaying(model, turnFile) && model.finished()) {
        playOnce(model, turnEndAnimation);
    } else if (isPlaying(model, turnEndFile) && model.finished()) {
        enter();
    }
}

void TrampolineMario::landLeft()
{
    gravity = 0;
    position.y = floorHeights[UPPER_FLOOR];
    position.z = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    playOnce(model, landAnimation);
    setState(&TrampolineMario::updateLandLeft);
}

bool TrampolineMario::isHidden()
{
    return isInState(&TrampolineMario::updateHidden);
}

void TrampolineMario::updateHidden()
{
    position.y = floorHeights[UPPER_FLOOR];
}

void TrampolineMario::hide()
{
    position.y = floorHeights[UPPER_FLOOR];
    position.x = HIDDEN_X;
    position.z = 0;
    velocity = zeroVec3;
    gravity = 0;
    loop(model, walkAnimation);
    setState(&TrampolineMario::updateHidden);
}

bool TrampolineMario::create()
{
    void* modelData = modelFile.load();
    jumpAnimation = jumpFile.load();
    jump2Animation = jump2File.load();
    wallJumpAnimation = wallJumpFile.load();
    climbAnimation = climbFile.load();
    rollJumpEndAnimation = rollJumpEndFile.load();
    walkAnimation = walkFile.load();
    jump2EndAnimation = jump2EndFile.load();
    landAnimation = landFile.load();
    turnAnimation = turnFile.load();
    turnEndAnimation = turnEndFile.load();
    rollJumpAnimation = rollJumpFile.load();
    fallAnimation = fallFile.load();
    bool created = model.create(modelData, walkAnimation, 0, 0, 0);
    jump = JUMP_1;
    if (OnePlayerGameDouble3D::lowerCamera)
        OnePlayerGameDouble3D::lowerCamera->project(position, &screenPosition);
    gravity = 0;
    NNS_G3dMdlSetMdlDiffAll(model.data, GX_RGB(31, 31, 26));
    NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(29, 16, 0));
    hide();
    return created;
}

TrampolineMario::~TrampolineMario()
{
    modelFile.release();
    jumpFile.release();
    jump2File.release();
    wallJumpFile.release();
    climbFile.release();
    rollJumpEndFile.release();
    walkFile.release();
    jump2EndFile.release();
    landFile.release();
    turnFile.release();
    turnEndFile.release();
    rollJumpFile.release();
    fallFile.release();
    jumpAnimation = NULL;
    jump2Animation = NULL;
    wallJumpAnimation = NULL;
    climbAnimation = NULL;
    rollJumpEndAnimation = NULL;
    walkAnimation = NULL;
    jump2EndAnimation = NULL;
    landAnimation = NULL;
    turnAnimation = NULL;
    turnEndAnimation = NULL;
    rollJumpAnimation = NULL;
    fallAnimation = NULL;
}

TrampolineMario::TrampolineMario()
{
}

// ---------------------------------------------------------------- TrampolineMarios

namespace TrampolineMarios {

bool areAllHidden()
{
    for (s32 i = 0; i < count; i++) {
        if (!marios[i].isInState(&TrampolineMario::updateHidden))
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

void draw()
{
    Vec3 light(0, 0, -0xFF8);
    light.applyRotYZ(0x2000);
    light.applyRotXZ(0);
    NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);

    // The same light again: only this one counts.
    Vec3 light2(0, 0, -0xFF8);
    light2.applyRotYZ(-0x2000);
    NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightVector(0, light2.x, light2.y, light2.z);

    for (s32 i = 0; i < count; i++)
        marios[i].draw();
    MissMarks::draw();
}

void update()
{
    for (s32 i = 0; i < count; i++)
        marios[i].update();
    if (atDoorCount != 0)
        TrampolineTime::holdDoors();
    else
        TrampolineTime::releaseDoors();
    MissMarks::update();
}

void start(u32 level, s32 height)
{
    setSpeed((level % 5 + level / 5) * 0x150 + FX32(1));
    setHeight(height);
    livesLeft = LIVES;
    score = 0;
    inPlayCount = 0;
    atDoorCount = 0;
    for (s32 i = 0; i < count; i++) {
        marios[i].hide();
        marios[i].updateMatrix();
    }
    MissMarks::start(0, NULL);
}

void setSpeed(fx32 speed)
{
    if (speed > FX32(2.5))
        speed = FX32(2.5);
    fx32 root = FX_Sqrt(speed);
    gravity = FX_Mul(speed, 0xE0);
    maxFallSpeed = FX_Mul(root, FX32(-2.25));
    sideSpeed = FX_Mul(root, FX32(0.75));
    jumpSpeed = FX_Mul(root, FX32(4.5));
    superJumpSpeed = FX_Mul(root, FX32(5.25));
}

void setHeight(s32 height)
{
    floorHeights[UPPER_FLOOR] = FX32(40) + (height << 12);
    floorHeights[LOWER_FLOOR] = FX32(-152) + (height << 12);
}

bool create(TrampolineMario* newMarios, s32 newCount)
{
    marios = newMarios;
    count = newCount;
    for (s32 i = 0; i < count; i++) {
        if (!marios[i].create())
            return false;
        if (i < TRAMPOLINE_JUMPERS)
            Trampoline::jumpers[i] = &marios[i];
    }
    return true;
}

}
}
