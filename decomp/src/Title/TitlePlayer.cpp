// ov009
#include "Title/TitlePlayer.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"
#include "Title/TitleDemo.hpp"
#include "Title/TitleHill.hpp"
#include "Title/TitleParticles.hpp"
#include "Title/TitleSounds.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define GROUND_Y FX32(-160)
#ifdef NSMB_PC
#define LEFT_END (FX32(-32) - FX32(PC_value(PC_INTRO_BEYOND)))
#define RIGHT_END (FX32(288) + FX32(PC_value(PC_INTRO_BEYOND)))
#else
#define LEFT_END FX32(-32)
#define RIGHT_END FX32(288)
#endif

#define FACE_LEFT -0x4000
#define FACE_RIGHT 0x4000
#define FACE_CASTLE 0x71C7              // away from the camera, a little to the right
#define FACE_CAMERA -0xE39              // a little to the left

#define WALK_SPEED FX32(0.5)
#define RUN_SPEED FX32(2.1875)
#define PATH_HEIGHT 20                  // whole pixels
#define PATH_TOP 0x5000

#define LARGE_SCALE FX32(2)             // of the large player; small ones are drawn with 1
#define SMALL_SCALE FX32(1)
#define HILL_SCALE FX32(0.125)

#define JUMP_LANDING_FRAME 13           // of ANIMATION_SURPRISE_2
#define JUMP_END_FRAME 40

const fx16 TitlePlayer::smallDustScale = FX16(4);

const ActorProfile TitlePlayer::profile = { TitlePlayer::construct, 0x134, 0x12B, TitlePlayer::loadResources };

const TitlePlayer::StateFunction TitlePlayer::stateFunctions[STATE_COUNT] = {
    &TitlePlayer::updateEntering,
    &TitlePlayer::updateNoticing,
    &TitlePlayer::updateWatching,
    &TitlePlayer::updateSurprised,
    &TitlePlayer::updateRunningAway,
    &TitlePlayer::updateRunningDown,
    &TitlePlayer::updateAtCastle,
    &TitlePlayer::updateNoticingBowserJr,
    &TitlePlayer::updateSeeingBowserJr,
    &TitlePlayer::updateRunningBack,
    &TitlePlayer::updateRunningUp,
    &TitlePlayer::updateBraking,
    &TitlePlayer::updateStartled,
    &TitlePlayer::updateChasingLeft,
    &TitlePlayer::updateOffLeft,
    &TitlePlayer::updateChasingRight,
    &TitlePlayer::updateOffRight,
    &TitlePlayer::updateComingBack,
    &TitlePlayer::updateTurning,
    &TitlePlayer::updateTurned,
    &TitlePlayer::updateStartledByShell,
    &TitlePlayer::updateChasingLeftAgain,
    &TitlePlayer::updateOffLeftAgain,
    &TitlePlayer::updateChasingRightAgain,
    &TitlePlayer::updateBrakingAgain,
    &TitlePlayer::updateTurningAgain,
    &TitlePlayer::updateLookingUp,
    &TitlePlayer::updateJumping,
    &TitlePlayer::updateLanding,
    &TitlePlayer::updateStopping,
    &TitlePlayer::updateLookingAtLogo,
    &TitlePlayer::updateLeaving,
    &TitlePlayer::updateGone,
    &TitlePlayer::updateOnHill,
    &TitlePlayer::updateLuigiAway,
    &TitlePlayer::updateLuigiEntering,
    &TitlePlayer::updateLuigiWalking,
    &TitlePlayer::updateLuigiWaiting,
    &TitlePlayer::updateLuigiStartled,
    &TitlePlayer::updateLuigiRunningLeft,
    &TitlePlayer::updateLuigiOffLeft,
    &TitlePlayer::updateLuigiRunningRight,
    &TitlePlayer::updateLuigiOffRight,
    &TitlePlayer::updateLuigiOnHill
};

static inline void turn(Vec3s& angles, s16 y)
{
    angles.x = 0;
    angles.y = y;
    angles.z = 0;
}

static inline void resize(Vec3& scale, fx32 size)
{
    scale.x = size;
    scale.y = size;
    scale.z = size;
}

static inline void grow(Vec3& scale, fx32 step)
{
    fx32 size = scale.x + step;
    resize(scale, size > LARGE_SCALE ? LARGE_SCALE : size);
}

static inline fx32 getPathY(s32 angle)
{
    return GROUND_Y - FX_Sin(angle) * PATH_HEIGHT;
}

static inline void runDust(u32& emitterID, u32 particleID, const Vec3& position, const fx16* scale)
{
    emitterID = Particle::Handler::runEmitter(emitterID, particleID, position, NULL, NULL, scale, NULL);
}

void TitlePlayer::setState(s32 newState)
{
    state = newState;
    dustEmitter = 0;
    stateFunction = stateFunctions[newState];
    timer = 0;
}

void TitlePlayer::updateLuigiOnHill()
{
    pathAngle += TITLE_HILL_SPEED;
    if (pathAngle >= TITLE_HILL_END)
        pathAngle = TITLE_HILL_END;
    placeOnTitleHill(position, pathAngle);
}

void TitlePlayer::updateLuigiOffRight()
{
    if (demo->state != TitleDemo::HILL_CHASE)
        return;
    pathAngle = 0x5900;
    resize(scale, HILL_SCALE);
    turn(rotation, FACE_LEFT);
    model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_RUN, false);
    setState(STATE_LUIGI_ON_HILL);
}

void TitlePlayer::updateLuigiRunningRight()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, &smallDustScale);
    if (position.x > RIGHT_END) {
        velH = 0;
        accelH = 0;
        turn(rotation, FACE_LEFT);
        model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_WAIT, false);
        setState(STATE_LUIGI_OFF_RIGHT);
        demo->switchState(TitleDemo::LOGO_SHOWN);
    }
}

void TitlePlayer::updateLuigiOffLeft()
{
    if (demo->state != TitleDemo::LUIGI_LEAVES)
        return;
    targetVelH = RUN_SPEED;
    velH = RUN_SPEED;
    turn(lastRotation, FACE_RIGHT);
    turn(rotation, FACE_RIGHT);
    model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_RUN, false);
    SND::playSFX(SFX_TITLE_LUIGI_AWAWA_1, &position);
    setState(STATE_LUIGI_RUNNING_RIGHT);
}

void TitlePlayer::updateLuigiRunningLeft()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    if (position.x < LEFT_END) {
        velH = 0;
        accelH = 0;
        resize(scale, SMALL_SCALE);
        model.setSize(TitlePlayerModel::SIZE_SMALL);
        model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_WAIT, false);
        setState(STATE_LUIGI_OFF_LEFT);
    }
}

void TitlePlayer::updateLuigiStartled()
{
    if (model.model.getCurrentAnimationFrame() == JUMP_LANDING_FRAME)
        Particle::Handler::createParticle(PARTICLE_TITLE_LANDING, position);
    if (model.model.getCurrentAnimationFrame() >= JUMP_END_FRAME) {
        targetVelH = RUN_SPEED;
        accelH = FX32(0.125);
        turn(lastRotation, FACE_LEFT);
        turn(rotation, FACE_LEFT);
        model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_RUN, false);
        setState(STATE_LUIGI_RUNNING_LEFT);
    }
}

void TitlePlayer::updateLuigiWaiting()
{
    if (timer <= 120)
        return;
    SND::playSFX(SFX_TITLE_LUIGI_AWAWA_1, &position);
    model.setAnimation(TitlePlayerModel::ANIMATION_SURPRISE_2, false);
    setState(STATE_LUIGI_STARTLED);
}

void TitlePlayer::updateLuigiWalking()
{
    if (position.x <= FX32(40))
        return;
    SND::playSFX(SFX_TITLE_LUIGI_UN_2, &position);
    velH = 0;
    targetVelH = 0;
    model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_WAIT, false);
    setState(STATE_LUIGI_WAITING);
}

void TitlePlayer::updateLuigiEntering()
{
    if (position.x > FX32(-24)) {
        setState(STATE_LUIGI_WALKING);
        demo->switchState(TitleDemo::MARIO_RETURNS);
    }
}

void TitlePlayer::updateLuigiAway()
{
    if (demo->state != TitleDemo::LUIGI_COMES)
        return;
    velH = WALK_SPEED;
    setState(STATE_LUIGI_ENTERING);
}

void TitlePlayer::updateOnHill()
{
    pathAngle += TITLE_HILL_SPEED;
    if (pathAngle >= TITLE_HILL_END) {
        pathAngle = TITLE_HILL_END;
        if (demo->state < TitleDemo::HILL_CHASE_ENDS)
            demo->switchState(TitleDemo::HILL_CHASE_ENDS);
    }
    placeOnTitleHill(position, pathAngle);
}

void TitlePlayer::updateGone()
{
    if (demo->state != TitleDemo::HILL_CHASE)
        return;
    pathAngle = 0x6B00;
    resize(scale, HILL_SCALE);
    turn(rotation, FACE_LEFT);
    setState(STATE_ON_HILL);
}

void TitlePlayer::updateLeaving()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, &smallDustScale);
    if (position.x > RIGHT_END)
        setState(STATE_GONE);
}

void TitlePlayer::updateLookingAtLogo()
{
    if (timer == 60)
        SND::playSFX(SFX_TITLE_YES, &position);
    if (timer >= 80) {
        targetVelH = RUN_SPEED;
        accelH = FX32(0.125);
        model.setAnimation(TitlePlayerModel::ANIMATION_RUN, false);
        setState(STATE_LEAVING);
    }
}

void TitlePlayer::updateStopping()
{
    if (velocity.x != 0)
        return;
    turn(rotation, FACE_RIGHT);
    turn(lastRotation, FACE_RIGHT);
    model.setAnimation(TitlePlayerModel::ANIMATION_LOOK_UP, false);
    setState(STATE_LOOKING_AT_LOGO);
}

void TitlePlayer::updateLanding()
{
    if (velocity.x > FX32(-1)) {
        model.setAnimation(TitlePlayerModel::ANIMATION_TURNED, false);
        setState(STATE_STOPPING);
    }
}

// Against the logo, which stops him.
void TitlePlayer::updateJumping()
{
    if (velocity.y > FX32(2.5)) {
        accelV = FX32(-0.0625);
    } else {
        if (velocity.y > FX32(1.5))
            accelV = FX32(-0.25);
        if (velocity.y <= FX32(1.5)) {
            if (demo->state == TitleDemo::MARIO_JUMPS) {
                demo->switchState(TitleDemo::LOGO_HIT);
                Vec3 head(position);
                head.y += FX32(24);
                Particle::Handler::createParticle(PARTICLE_TITLE_HIT_GLOW, head);
                Particle::Handler::createParticle(PARTICLE_TITLE_HIT_STAR, head);
                SND::playSFX(SFX_TITLE_HIT, &position);
                demo->shake.startLight();
            }
            accelV = FX32(-0.34375);
        }
    }

    if (velocity.y < 0 && position.y < GROUND_Y) {
        position.y = GROUND_Y;
        targetVelH = 0;
        accelH = FX32(0.15625);
        velocity.y = 0;
        accelV = 0;
        model.setAnimation(TitlePlayerModel::ANIMATION_LAND, false);
        Particle::Handler::createParticle(PARTICLE_TITLE_LANDING, position);
        setState(STATE_LANDING);
    }
}

void TitlePlayer::updateLookingUp()
{
    if (timer < 50)
        return;
    SND::playSFX(SFX_TITLE_JUMP, &position);
    accelV = FX32(-0.0625);
    targetVelV = FX32(-4);
    velocity.y = FX32(4);
    velH = FX32(3);
    accelH = 0;
    model.setAnimation(TitlePlayerModel::ANIMATION_JUMP, false);
    Particle::Handler::createParticle(PARTICLE_TITLE_LANDING, position);
    setState(STATE_JUMPING);
}

void TitlePlayer::updateTurningAgain()
{
    runDust(dustEmitter, PARTICLE_TITLE_BRAKE_DUST, position, &smallDustScale);
    if (model.model.animationFinished()) {
        SND::playSFX(SFX_TITLE_MARIO_UN_1, &position);
        turn(lastRotation, FACE_LEFT);
        turn(rotation, FACE_LEFT);
        model.setAnimation(TitlePlayerModel::ANIMATION_LOOK_UP, false);
        setState(STATE_LOOKING_UP);
    }
}

void TitlePlayer::updateBrakingAgain()
{
    runDust(dustEmitter, PARTICLE_TITLE_BRAKE_DUST, position, &smallDustScale);
    if (velocity.x > FX32(-1)) {
        model.setAnimation(TitlePlayerModel::ANIMATION_TURNED, false);
        setState(STATE_TURNING_AGAIN);
    }
}

void TitlePlayer::updateChasingRightAgain()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, &smallDustScale);
    if (position.x > FX32(160)) {
        SND::playSFX(SFX_TITLE_BRAKE, &position);
        targetVelH = 0;
        accelH = FX32(0.078125);
        model.setAnimation(TitlePlayerModel::ANIMATION_TURN, false);
        setState(STATE_BRAKING_AGAIN);
    }
}

void TitlePlayer::updateOffLeftAgain()
{
    if (demo->state != TitleDemo::MARIO_JUMPS)
        return;
    SND::playSFX(SFX_TITLE_HOEE, &position);
    targetVelH = RUN_SPEED;
    velH = RUN_SPEED;
    turn(lastRotation, FACE_RIGHT);
    turn(rotation, FACE_RIGHT);
    setState(STATE_CHASING_RIGHT_AGAIN);
}

// He gets small where nobody sees it.
void TitlePlayer::updateChasingLeftAgain()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    if (position.x < LEFT_END) {
        resize(scale, SMALL_SCALE);
        model.setSize(TitlePlayerModel::SIZE_SMALL);
        setState(STATE_OFF_LEFT_AGAIN);
    }
}

void TitlePlayer::updateStartledByShell()
{
    if (model.model.getCurrentAnimationFrame() == JUMP_LANDING_FRAME)
        Particle::Handler::createParticle(PARTICLE_TITLE_LANDING, position);
    if (model.model.getCurrentAnimationFrame() >= JUMP_END_FRAME) {
        targetVelH = RUN_SPEED;
        accelH = FX32(0.125);
        turn(lastRotation, FACE_LEFT);
        turn(rotation, FACE_LEFT);
        model.setAnimation(TitlePlayerModel::ANIMATION_RUN, false);
        setState(STATE_CHASING_LEFT_AGAIN);
    }
}

void TitlePlayer::updateTurned()
{
    runDust(dustEmitter, PARTICLE_TITLE_BRAKE_DUST, position, NULL);
    if (model.model.animationFinished()) {
        SND::playSFX(SFX_TITLE_AWAWA_3, &position);
        turn(rotation, FACE_RIGHT);
        demo->switchState(TitleDemo::SHELL_COMES);
        model.setAnimation(TitlePlayerModel::ANIMATION_SURPRISE_2, false);
        setState(STATE_STARTLED_BY_SHELL);
    }
}

void TitlePlayer::updateTurning()
{
    runDust(dustEmitter, PARTICLE_TITLE_BRAKE_DUST, position, NULL);
    if (velocity.x > FX32(-1)) {
        model.setAnimation(TitlePlayerModel::ANIMATION_TURNED, false);
        setState(STATE_TURNED);
    }
}

void TitlePlayer::updateComingBack()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    if (position.x < FX32(100)) {
        SND::playSFX(SFX_TITLE_BRAKE, &position);
        targetVelH = 0;
        accelH = FX32(0.078125);
        model.setAnimation(TitlePlayerModel::ANIMATION_TURN, false);
        setState(STATE_TURNING);
    }
}

void TitlePlayer::updateOffRight()
{
    if (demo->state != TitleDemo::MARIO_RETURNS)
        return;
    targetVelH = RUN_SPEED;
    turn(lastRotation, FACE_LEFT);
    turn(rotation, FACE_LEFT);
    model.setAnimation(TitlePlayerModel::ANIMATION_RUN, false);
    setState(STATE_COMING_BACK);
}

void TitlePlayer::updateChasingRight()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    if (position.x > RIGHT_END) {
        if (!demo->luigiComes)
            demo->switchState(TitleDemo::CHASE_OVER);
        else
            demo->switchState(TitleDemo::CHASE_OVER_LUIGI);
        setState(STATE_OFF_RIGHT);
    }
}

void TitlePlayer::updateOffLeft()
{
    if (demo->state != TitleDemo::CHASE)
        return;
    position.x = FX32(-160);
    targetVelH = FX32(2.3125);
    turn(lastRotation, FACE_RIGHT);
    turn(rotation, FACE_RIGHT);
    setState(STATE_CHASING_RIGHT);
}

void TitlePlayer::updateChasingLeft()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    if (position.x < LEFT_END) {
        velH = 0;
        targetVelH = 0;
        demo->switchState(TitleDemo::MARIO_GONE);
        setState(STATE_OFF_LEFT);
        if (settings & SETTING_NEW_GAME) {
            demo->shake.startStrongest();
            SND::playSFX(SFX_TITLE_BABEL);
            resize(scale, SMALL_SCALE);
            model.setSize(TitlePlayerModel::SIZE_SMALL);
        }
    }
}

void TitlePlayer::updateStartled()
{
    if (model.model.getCurrentAnimationFrame() == JUMP_LANDING_FRAME)
        Particle::Handler::createParticle(PARTICLE_TITLE_LANDING, position);
    if (model.model.getCurrentAnimationFrame() >= JUMP_END_FRAME) {
        targetVelH = RUN_SPEED;
        accelH = FX32(0.125);
        turn(lastRotation, FACE_LEFT);
        model.setAnimation(TitlePlayerModel::ANIMATION_DASH, false);
        setState(STATE_CHASING_LEFT);
    }
}

void TitlePlayer::updateBraking()
{
    runDust(dustEmitter, PARTICLE_TITLE_BRAKE_DUST, position, NULL);
    grow(scale, 0x29);
    if (timer > 40) {
        velH = 0;
        accelH = 0;
        turn(rotation, FACE_LEFT);
        model.setAnimation(TitlePlayerModel::ANIMATION_SURPRISE_2, false);
        setState(STATE_STARTLED);
    }
}

void TitlePlayer::updateRunningUp()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    grow(scale, 0x42);
    pathAngle -= 0x180;
    if (pathAngle < 0)
        pathAngle = 0;
    position.y = getPathY(pathAngle);
    if (pathAngle <= 0) {
        SND::playSFX(SFX_TITLE_BRAKE, &position);
        model.setAnimation(TitlePlayerModel::ANIMATION_BRAKE, false);
        setState(STATE_BRAKING);
    }
}

void TitlePlayer::updateRunningBack()
{
    grow(scale, 8);
    pathAngle += 0x140;
    position.y = getPathY(pathAngle);
    if (pathAngle >= PATH_TOP)
        setState(STATE_RUNNING_UP);
}

void TitlePlayer::updateSeeingBowserJr()
{
    if (model.model.getCurrentAnimationFrame() < 60)
        return;
    targetVelH = FX32(0.625);
    accelH = FX32(0.0390625);
    turn(lastRotation, FACE_CAMERA);
    model.setAnimation(TitlePlayerModel::ANIMATION_DASH, false);
    setState(STATE_RUNNING_BACK);
}

void TitlePlayer::updateNoticingBowserJr()
{
    if (demo->state != TitleDemo::KIDNAPPING)
        return;
    SND::playSFX(settings & SETTING_LUIGI ? SFX_TITLE_LUIGI_AWAWA_2 : SFX_TITLE_MARIO_AWAWA_2, &position);
    turn(rotation, FACE_CAMERA);
    model.setAnimation(TitlePlayerModel::ANIMATION_SURPRISE_2, false);
    setState(STATE_SEEING_BOWSER_JR);
}

void TitlePlayer::updateAtCastle()
{
    if (timer <= 76)
        return;
    SND::playSFX(settings & SETTING_LUIGI ? SFX_TITLE_LUIGI_UN_1 : SFX_TITLE_MARIO_UN_1, &position);
    model.setAnimation(TitlePlayerModel::ANIMATION_NOTICE_BOWSER_JR, false);
    setState(STATE_NOTICING_BOWSER_JR);
}

void TitlePlayer::updateRunningDown()
{
    resize(scale, scale.x - 8);
    pathAngle -= 0x140;
    position.y = getPathY(pathAngle);
    if (pathAngle < -0x600) {
        velH = 0;
        targetVelH = 0;
        model.setAnimation(TitlePlayerModel::ANIMATION_PERSON, false);
        turn(rotation, FACE_CASTLE);
        setState(STATE_AT_CASTLE);
    }
}

// The further he gets the smaller he is.
void TitlePlayer::updateRunningAway()
{
    runDust(dustEmitter, PARTICLE_TITLE_RUN_DUST, position, NULL);
    resize(scale, scale.x - 0x29);
    if (timer > 60) {
        pathAngle += 0x180;
        position.y = getPathY(pathAngle);
    }
    if (pathAngle > PATH_TOP) {
        velH = FX32(0.375);
        accelH = 0;
        setState(STATE_RUNNING_DOWN);
    }
}

void TitlePlayer::updateSurprised()
{
    if (model.model.getCurrentAnimationFrame() == 11)
        Particle::Handler::createParticle(PARTICLE_TITLE_LANDING, position);
    if (model.model.animationFinished()) {
        targetVelH = FX32(0.625);
        accelH = FX32(0.0390625);
        turn(rotation, FACE_CASTLE);
        model.setAnimation(TitlePlayerModel::ANIMATION_DASH, false);
        pathAngle = 0;
        setState(STATE_RUNNING_AWAY);
    }
}

void TitlePlayer::updateWatching()
{
    if (demo->state != TitleDemo::LIGHTNING)
        return;
    SND::playSFX(settings & SETTING_LUIGI ? SFX_TITLE_LUIGI_AWAWA_1 : SFX_TITLE_MARIO_AWAWA_1, &position);
    model.setAnimation(TitlePlayerModel::ANIMATION_SURPRISE_1, false);
    setState(STATE_SURPRISED);
}

void TitlePlayer::updateNoticing()
{
    if (!model.model.animationFinished())
        return;
    SND::playSFX(settings & SETTING_LUIGI ? SFX_TITLE_LUIGI_UN_2 : SFX_TITLE_MARIO_UN_2, &position);
    model.setAnimation(TitlePlayerModel::ANIMATION_WATCH, false);
    setState(STATE_WATCHING);
}

void TitlePlayer::updateEntering()
{
    if (demo->state != TitleDemo::CLOUD_APPEARS)
        return;
    velH = 0;
    targetVelH = 0;
    model.setAnimation(TitlePlayerModel::ANIMATION_NOTICE, false);
    watchX = position.x;
    setState(STATE_NOTICING);
}

bool TitlePlayer::loadResources()
{
    return TitlePlayerModel::loadResources();
}

static inline bool passes(u32 lastFrame, u32 frame, u32 stepFrame)
{
    return lastFrame < stepFrame && frame >= stepFrame;
}

// On the hill far away they make no sound.
void TitlePlayer::playSteps(u32 lastFrame)
{
    if (demo->planes.order != TitlePlanes::ACTORS_IN_FRONT)
        return;
    u32 frame = model.model.getCurrentAnimationFrame();
    switch (model.animationID) {
    case TitlePlayerModel::ANIMATION_DASH:
        if (passes(lastFrame, frame, 7) || passes(lastFrame, frame, 40))
            SND::playSFX(SFX_TITLE_STEP, &position);
        break;
    case TitlePlayerModel::ANIMATION_RUN:
        if (passes(lastFrame, frame, 8) || passes(lastFrame, frame, 38))
            SND::playSFX(SFX_TITLE_STEP, &position);
        break;
    case TitlePlayerModel::ANIMATION_LUIGI_RUN:
        if (passes(lastFrame, frame, 15) || passes(lastFrame, frame, 45))
            SND::playSFX(SFX_TITLE_STEP, &position);
        break;
    }
}

s32 TitlePlayer::onUpdate()
{
    if (demo->paused)
        return true;
    timer++;
    updateVelocityClamped();
    velocity.x -= demo->scrollSpeed;
    applyDirectionalVelocity3D();
    position.z = 0;
    u32 lastFrame = model.model.getCurrentAnimationFrame();
    (this->*stateFunction)();
    model.update();
    playSteps(lastFrame);
    if (scale.x != HILL_SCALE)
        demo->brushFlowers(this);
    return true;
}

s32 TitlePlayer::onRender()
{
    if (demo->hidden)
        return true;
#ifdef NSMB_PC
    if (state == STATE_LUIGI_AWAY)      // beside the DS's screen, but in a wide view
        return true;
#endif
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateReversed(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.render(scale);
    return true;
}

void TitlePlayer::onCleanupResources()
{
}

s32 TitlePlayer::onDestroy()
{
    return true;
}

bool TitlePlayer::onPrepareResources()
{
    return model.create(settings & SETTING_LUIGI, TitlePlayerModel::ANIMATION_WALK);
}

void TitlePlayer::reset()
{
    position.x = FX32(-64);
    position.y = GROUND_Y;
    position.z = 0;
    turn(rotation, FACE_RIGHT);
    turn(lastRotation, FACE_RIGHT);
    resize(scale, LARGE_SCALE);
    model.setSize(TitlePlayerModel::SIZE_LARGE);
    accelV = 0;
    targetVelV = 0;
    velocity.y = 0;
    if (settings & SETTING_COMES_BY) {
        model.setAnimation(TitlePlayerModel::ANIMATION_LUIGI_WALK, false);
        velH = 0;
        accelH = 0;
        setState(STATE_LUIGI_AWAY);
    } else {
        model.setAnimation(TitlePlayerModel::ANIMATION_WALK, false);
        velH = WALK_SPEED;
        targetVelH = WALK_SPEED;
        accelH = 0;
        setState(STATE_ENTERING);
    }
}

s32 TitlePlayer::onCreate()
{
    return prepareResourcesSafe(0x700, Memory::gameHeapPtr);
}

Object* TitlePlayer::construct()
{
    return new TitlePlayer;
}
