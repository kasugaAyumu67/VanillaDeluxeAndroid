// ov129
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/Games/SnowballSlam.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3dInternal.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FIELD_TOP 96                            // on the screen: a touch above it is a throw
#define YOSHI_HEAD_NODE 15                      // of the body's model
#define YOSHI_RADIUS FX32(16)                   // for each other
#define YOSHI_HIT_RADIUS FX32(20)
#define TURN_SPEED 0x800
#define THROW_FRAME 6                           // of the animation: the snowball leaves the hand
#define FLAT_SCALE 256                          // of what is drawn without a model
#define FLAT_FX16(x) ((fx16)((x) / FLAT_SCALE))

static DataFile winAnimation(0xE005);
static DataFile loseAnimationA(0xE002);
static DataFile loseAnimationB(0xE003);
static DataFile hitAnimation(0xE008);
static ModelFile snowballModel(0xE00B);
static DataFile loseAnimationC(0xE004);
static DataFile runAnimation(0xE001);
static ModelFile bodyModel(0xE00A);
static DataFile headAnimation(0xE000);
static DataFile standAnimation(0xE006);
static ModelFile headModel(0xE009);
static DataFile throwAnimation(0xE007);

static const VecFx32 snowballScale = { FX32(4.6875), FX32(4.6875), FX32(4.6875) };
static const VecFx32 yoshiScale = { FX32(1.75), FX32(1.75), FX32(1.75) };

// The model has a palette for each color of Yoshi.
static const s32 paletteOffsets[SnowballSlam::PLAYER_COUNT] = { 2, 0, 6, 4 };

// A triangle strip.
static const VecFx16 shadowPoints[8] = {
    { FLAT_FX16(FX32(-16)), 0, 0 },
    { FLAT_FX16(FX32(-11.3125)), FLAT_FX16(FX32(5.625)), 0 },
    { FLAT_FX16(FX32(-11.3125)), FLAT_FX16(FX32(-5.6875)), 0 },
    { 0, FLAT_FX16(FX32(8)), 0 },
    { 0, FLAT_FX16(FX32(-8)), 0 },
    { FLAT_FX16(FX32(11.3125)), FLAT_FX16(FX32(5.625)), 0 },
    { FLAT_FX16(FX32(11.3125)), FLAT_FX16(FX32(-5.6875)), 0 },
    { FLAT_FX16(FX32(16)), 0, 0 }
};

static VecFx32 startPositions[SnowballSlam::PLAYER_COUNT] = {
    { FX32(64), FX32(-160), 0 },
    { FX32(-64), FX32(160), 0 },
    { FX32(-64), FX32(-160), 0 },
    { FX32(64), FX32(160), 0 }
};

// Begins a see-through shape of one color.
static inline void beginFlat(const MtxFx43* vectorMatrix, const MtxFx43* positionMatrix, u32 alpha, u16 color, u32 primitive)
{
    NNS_G3dGeMtxMode(GX_MTXMODE_POSITION_VECTOR);
    NNS_G3dGeLoadMtx43(vectorMatrix);
    NNS_G3dGeMtxMode(GX_MTXMODE_POSITION);
    NNS_G3dGeLoadMtx43(positionMatrix);
    NNS_G3dGeScale(FX32(FLAT_SCALE), FX32(FLAT_SCALE), FX32(FLAT_SCALE));
    NNS_G3dGeMtxMode(GX_MTXMODE_TEXTURE);
    NNS_G3dGeIdentity();
    NNS_G3dGeTexImageParam(0);
    NNS_G3dGeTexPlttBase(0);
    NNS_G3dGePolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 1, alpha, 0);
    NNS_G3dGeMaterialColorDiffAmb(color, 0, true);
    NNS_G3dGeMaterialColorSpecEmi(0, 0, false);
    NNS_G3dGeBegin(primitive);
}

static inline void sendFlatVertex(const Vec3& point)
{
    NNS_G3dGeVtx(point.x >> 8, point.y >> 8, point.z >> 8);
}

// ---------------------------------------------------------------- snowballs

void SnowballSlam::Snowball::drawAll()
{
    Snowball* ball = snowballs;
    for (s32 i = 0; i < count; i++, ball++) {
        if (ball->used)
            ball->draw();
    }
}

void SnowballSlam::Snowball::updateAll()
{
    Snowball* ball = snowballs;
    for (s32 i = 0; i < count; i++, ball++) {
        if (ball->used)
            ball->update();
    }
}

void SnowballSlam::Snowball::removeAll()
{
    Snowball* ball = snowballs;
    for (s32 i = 0; i < count; i++, ball++)
        ball->used = false;
}

void SnowballSlam::Snowball::init(Snowball* snowballs, s32 count)
{
    Snowball::snowballs = snowballs;
    Snowball::count = count;
    Target::first = NULL;
    Snowball* ball = snowballs;
    for (s32 i = 0; i < Snowball::count; i++)
        ball++->setup();
}

void SnowballSlam::Snowball::throwOne(const Vec3& from, const Vec3& to, s32 player)
{
    Snowball* ball = snowballs;
    for (s32 i = 0; i < count; i++, ball++) {
        if (!ball->used) {
            ball->start(from, to, player);
            return;
        }
    }
}

// The ball and a trail behind it.
void SnowballSlam::Snowball::draw()
{
    VecFx32 scale = snowballScale;
    NNS_G3dGlbFlushP();
    Vec3 place(position.x, position.y, position.z);
    if (getTeam(Net::localAid) != LOWER_TEAM)
        place.y -= FX32(4);
    else
        place.y += FX32(4);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    model.render(&Game::modelMatrix, true, &scale, 0, 0);
    NNS_G3dGeFlushBuffer();

    MtxFx43 vectorMatrix;
    MtxFx43 positionMatrix;
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &vectorMatrix);
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &positionMatrix);
    beginFlat(&vectorMatrix, &positionMatrix, 10, GX_RGB(16, 16, 20), GX_BEGIN_TRIANGLES);
    Vec3 end = Vec3::mul(velocity, -trailLength);
    Vec3 left = Vec3::mul(side, FX32(-2));
    Vec3 right = Vec3::mul(side, FX32(2));
    sendFlatVertex(left);
    sendFlatVertex(right);
    sendFlatVertex(end);
    NNS_G3dGeEnd();
    NNS_G3dGeFlushBuffer();
}

void SnowballSlam::Snowball::update()
{
    if (Math::stepFx<s32>(timer, 0, 1) || checkTargets())
        used = false;
    position += velocity;
    Math::stepFx<fx32>(trailLength, FX32(12), FX32(0.75));
}

bool SnowballSlam::Snowball::checkTargets()
{
    for (Target* target = Target::first; target != NULL; target = target->next) {
        if (target->hit(this))
            return true;
    }
    return false;
}

void SnowballSlam::Snowball::start(const Vec3& from, const Vec3& to, s32 player)
{
    static const Vec3 toCamera(0, 0, FX32(1));
    position.x = from.x;
    position.y = from.y;
    position.z = from.z;
    Vec3 way = Vec3::sub(to, from);
    velocity.x = way.x;
    velocity.y = way.y;
    velocity.z = way.z;
    velocity.normalizeSafe();
    Vec3 across = velocity.cross(toCamera);
    side.x = across.x;
    side.y = across.y;
    side.z = across.z;
    trailLength = 0;
    velocity *= FX32(7);
    used = true;
    timer = 120;
    this->player = player;
    position.z += FX32(8);
    position += Vec3::mul(velocity, FX32(4));
}

void SnowballSlam::Snowball::setup()
{
    model.create(snowballModel.load(), 0, NULL);
    NNS_G3dMdlSetMdlDiffAll(model.data, GX_RGB(31, 31, 31));
    NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(12, 12, 16));
    used = false;
}

SnowballSlam::Snowball::~Snowball()
{
    snowballModel.release();
}

// ---------------------------------------------------------------- Yoshis

void SnowballSlam::Yoshi::drawAll()
{
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            yoshi->draw();
    }
}

void SnowballSlam::Yoshi::updateAll()
{
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        yoshi->update();
        s32 halfGap = getScreenGap() >> 1;
        fx32 min;
        fx32 max;
        if (getTeam(yoshi->player) != LOWER_TEAM) {
            min = (halfGap + 96) << 12;
            max = (halfGap + 192) << 12;
        } else {
            min = -(halfGap + 192) << 12;
            max = -(halfGap + 96) << 12;
        }
        Snowman::meet(yoshi);
        if (yoshi->state == &Yoshi::updateWait || yoshi->state == &Yoshi::updateEnter)
            continue;
        fx32 y = yoshi->position.y;
        if (y < min)
            y = min;
        else if (y > max)
            y = max;
        yoshi->position.y = y;
        fx32 x = yoshi->position.x;
        if (x < FX32(-128))
            x = FX32(-128);
        else if (x > FX32(128))
            x = FX32(128);
        yoshi->position.x = x;
    }

    // Two of a team push each other away.
    Yoshi* first = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT - 1; i++, first++) {
        Yoshi* second = first + 1;
        for (s32 j = i + 1; j < PLAYER_COUNT; j++, second++) {
            if (getTeam(i) != getTeam(j))
                continue;
            Vec3 way = Vec3::sub(first->position, second->position);
            fx32 distance = way.length();
            if (distance < YOSHI_RADIUS && way.normalizeSafe()) {
                way *= (YOSHI_RADIUS - distance) >> 1;
                first->position += way;
                second->position -= way;
            }
        }
    }
}

void SnowballSlam::Yoshi::waitAll()
{
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            yoshi->startWait();
    }
}

void SnowballSlam::Yoshi::standAll()
{
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            yoshi->startStand();
    }
}

void SnowballSlam::Yoshi::enterAll()
{
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            yoshi->startEnter();
    }
}

void SnowballSlam::Yoshi::resetAll()
{
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED) {
            yoshi->reset();
            yoshi->showsName = true;
        }
    }
}

void SnowballSlam::Yoshi::init(Yoshi* yoshis, s32 count)
{
    Yoshi::yoshis = yoshis;
    Yoshi::count = count;
    Yoshi* yoshi = yoshis;
    for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            yoshi->setup(i);
    }
}

void SnowballSlam::Yoshi::updateMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    body.matrix = Game::modelMatrix;
}

void SnowballSlam::Yoshi::draw()
{
    u16 screen = screen3D;
    s32 isAbove = getTeam(player) ^ getTeam(Net::localAid);
    if (screen == 0 && isAbove)
        return;
    if (screen == 1 && !isAbove)
        return;

    if (player == Net::localAid) {
        walkMark.draw(walkTouch.x, walkTouch.y);
        throwMark.draw(throwTouch.x, throwTouch.y);
        if (showsName) {
            Vec2s place;
            worldToScreen(player, &position, &place);
            place.y += 12;
            drawPictureOnBoth(snowballNameArrows[player], place.x, place.y, OWN_PALETTE, OWN_PRIORITY);
            place.y += 8;
            drawPlayerName(player, place.x, place.y, ON_BOTH, OWN_PRIORITY);
        }
    }

    updateMatrix();
    VecFx32 scale = yoshiScale;
    if ((invincibleTimer & 15) < 8) {
        body.draw(&scale);
        NNS_G3dGeRestoreMtx(NNS_G3D_MTXSTACK_SYS);              // see storeHeadMatrix()
        head.draw();
    }
    NNS_G3dGeFlushBuffer();

    MtxFx43 vectorMatrix;
    MtxFx43 positionMatrix;
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &vectorMatrix);
    MTX::scale(Game::modelMatrix, FX32(0.75), FX32(0.75), FX32(0.75));
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &positionMatrix);
    beginFlat(&vectorMatrix, &positionMatrix, 12, GX_RGB(20, 20, 28), GX_BEGIN_TRIANGLE_STRIP);
    for (s32 i = 0; i < 8; i++)
        NNS_G3dGeVtx(shadowPoints[i].x, shadowPoints[i].y, 0);
    NNS_G3dGeEnd();
    NNS_G3dGeFlushBuffer();
}

bool SnowballSlam::Yoshi::hit(Snowball* ball)
{
    if (state == &Yoshi::updateWait)
        return false;
    if (getTeam(ball->player) == getTeam(player) || invincibleTimer > 0)
        return false;
    Vec3 way = Vec3::sub(ball->position, position);
    way.z = 0;
    if (way.length() >= YOSHI_HIT_RADIUS)
        return false;
    Vec2s place;
    worldToScreen(Net::localAid, &position, &place);
    showPoints(&place, ball->player, 5);
    startHit();
    return true;
}

bool SnowballSlam::Yoshi::areBallsVisible()
{
    return (noBallsTimer & 8) == 0;
}

void SnowballSlam::Yoshi::updateLose()
{
    s16 angle = 0;
    if (getTeam(Net::localAid) != LOWER_TEAM)
        angle = -0x8000;
    Math::stepFx<s16>(rotation.y, angle, TURN_SPEED);
}

void SnowballSlam::Yoshi::startLose(s32 pose)
{
    void* animation;
    switch (pose) {
    case 0:
        animation = loseAnimationA.data;
        break;
    case 1:
        animation = loseAnimationB.data;
        break;
    default:
        animation = loseAnimationC.data;
        break;
    }
    body.pushAnimation(animation, 0, 4, FrameCtrl::LOOPING, FX32(0.5), 0);
    state = &Yoshi::updateLose;
}

void SnowballSlam::Yoshi::updateWin()
{
    s16 angle = 0;
    if (getTeam(Net::localAid) != LOWER_TEAM)
        angle = -0x8000;
    Math::stepFx<s16>(rotation.y, angle, TURN_SPEED);
}

void SnowballSlam::Yoshi::startWin()
{
    body.pushAnimation(winAnimation.data, 0, 4, FrameCtrl::LOOPING, FX32(0.5), 0);
    Sound::playGameSFX(Sound::SFX_MGS_YGENKI);
    state = &Yoshi::updateWin;
}

inline void SnowballSlam::Yoshi::goOn()
{
    if (Touch::consoles[player].down && Touch::consoles[player].y >= FIELD_TOP) {
        startWalk();
        updateWalk();
    } else {
        startStand();
    }
}

void SnowballSlam::Yoshi::updateHit()
{
    if (body.finished())
        goOn();
}

void SnowballSlam::Yoshi::startHit()
{
    Vec2s place;
    worldToScreen(Net::localAid, &position, &place);
    walkMark.visible = false;
    throwMark.visible = false;
    body.pushAnimation(hitAnimation.data, 0, 4, FrameCtrl::ONCE, FX32(0.5), 0);
    invincibleTimer = 90;
    burst(position);
    Sound::playSFXAt(Sound::SFX_MGS_YFALL, place.x << 12);
    Sound::playGameSFX(Sound::SFX_VS_SWAR_HIT);
    state = &Yoshi::updateHit;
}

void SnowballSlam::Yoshi::updateThrow()
{
    throwMark.update();
    Math::stepFx<s16>(rotation.y, direction, TURN_SPEED);
    if (body.frameController.passing(THROW_FRAME)) {
        s32 voice = isOpponent(player) ? Sound::SFX_VS_SWAR_THROW_VOICE_E : Sound::SFX_VS_SWAR_THROW_VOICE;
        Vec2s place;
        worldToScreen(Net::localAid, &position, &place);
        Sound::playGameSFX(Sound::SFX_VS_SWAR_THROW);
        Sound::playSFXAt(voice, place.x << 12);
        Snowball::throwOne(position, throwTarget, player);
        Math::stepFx<s32>(ballsLeft, 0, 1);
    }
    if (body.finished()) {
        throwMark.visible = false;
        goOn();
    } else if (body.frameController.getFrame() > THROW_FRAME && Touch::isPressed(Touch::consoles[player])
               && Touch::consoles[player].y < FIELD_TOP && ballsLeft > 0) {
        startThrow();
    }
}

void SnowballSlam::Yoshi::startThrow()
{
    throwTouch.x = Touch::consoles[player].x;
    throwTouch.y = Touch::consoles[player].y;
    screenToWorld(player, &throwTouch, &throwTarget);
    turnFromOpponent(player, &throwTouch);
    Vec3 way = Vec3::sub(throwTarget, position);
    direction = Math::atan2(way.x, -way.y);
    throwMark.visible = true;
    body.pushAnimation(throwAnimation.data, 0, 2, FrameCtrl::ONCE, FX32(0.5), 0);
    body.frameController.setFrame(0);
    state = &Yoshi::updateThrow;
}

void SnowballSlam::Yoshi::updateWalk()
{
    if (!Touch::consoles[player].down) {
        target.x = position.x;
        target.y = position.y;
        target.z = position.z;
        walkMark.visible = false;
        startStand();
        return;
    }
    walkTouch.x = Touch::consoles[player].x;
    walkTouch.y = Touch::consoles[player].y;
    walkTouch.y = MATH_MAX(walkTouch.y, FIELD_TOP);
    screenToWorld(player, &walkTouch, &target);
    turnFromOpponent(player, &walkTouch);
    walkMark.update();
    walkMark.visible = true;
    if (position != target) {
        Vec3 way = Vec3::sub(target, position);
        Math::lerp(position, target, FX32(2.5));
        direction = Math::atan2(way.x, -way.y);
        Math::stepFx<s16>(rotation.y, direction, TURN_SPEED);
    }
    Vec2s place;
    worldToScreen(Net::localAid, &position, &place);
    s32 sound = isOpponent(player) ? Sound::SFX_VS_SWAR_WALK_E_LV : Sound::SFX_VS_SWAR_WALK_LV;
    // The game mixes up the two: the place changes the pitch.
    stepSound = Sound::runSound(stepSound, Sound::SFX_ARCHIVE, sound, Sound::SET_PITCH, 0, Sound::getPan(place.x << 12), 0, 0);
}

void SnowballSlam::Yoshi::startWalk()
{
    body.pushAnimation(runAnimation.data, 0, 4, FrameCtrl::LOOPING, FX32(1), 0);
    stepSound = 0;
    state = &Yoshi::updateWalk;
}

void SnowballSlam::Yoshi::updateStand()
{
    if (!Touch::consoles[player].down)
        return;
    if (showsName)
        showsName = false;
    if (Touch::consoles[player].y >= FIELD_TOP) {
        startWalk();
        updateWalk();
        return;
    }
    if (!Touch::isPressed(Touch::consoles[player]))
        return;
    if (ballsLeft > 0) {
        startThrow();
        updateThrow();
        return;
    }
    if (noBallsTimer == 0)
        noBallsTimer = 48;
    if (player == Net::localAid)
        Sound::playGameSFX(Sound::SFX_VS_SWAR_NOBALL);
}

void SnowballSlam::Yoshi::startStand()
{
    if (ballsLeft == 0 && player == Net::localAid)
        Snowman::showArrows();
    body.pushAnimation(standAnimation.data, 0, 4, FrameCtrl::LOOPING, FX32(0.5), 0);
    state = &Yoshi::updateStand;
}

void SnowballSlam::Yoshi::updateEnter()
{
    if (Math::lerp(position, target, FX32(2)))
        startWait();
}

void SnowballSlam::Yoshi::startEnter()
{
    body.pushAnimation(runAnimation.data, 0, 4, FrameCtrl::LOOPING, FX32(0.5), 0);
    state = &Yoshi::updateEnter;
}

void SnowballSlam::Yoshi::updateWait()
{
}

void SnowballSlam::Yoshi::startWait()
{
    walkMark.visible = false;
    throwMark.visible = false;
    body.pushAnimation(standAnimation.data, 0, 4, FrameCtrl::LOOPING, FX32(0.5), 0);
    state = &Yoshi::updateWait;
}

void SnowballSlam::Yoshi::update()
{
    (this->*state)();
    Math::stepFx<s32>(invincibleTimer, 0, 1);
    Math::stepFx<s32>(noBallsTimer, 0, 1);
    body.update();
}

// With more than two players they come in from outside of the picture.
void SnowballSlam::Yoshi::reset()
{
    invincibleTimer = 0;
    ballsLeft = Net::connectedConsoleCount == 3 && getTeam(player) != LOWER_TEAM ? 20 : 10;
    const VecFx32& start = startPositions[places[player]];
    position.x = start.x;
    position.y = start.y;
    position.z = start.z;
    target.x = position.x;
    target.y = position.y;
    target.z = position.z;
    if (getTeam(Net::localAid) != LOWER_TEAM)
        rotation.x = 0x6000;
    else
        rotation.x = 0x2000;
    if (getTeam(player) != LOWER_TEAM) {
        rotation.y = 0;
        if (Net::connectedConsoleCount != 2)
            position.y += FX32(96);
    } else {
        rotation.y = -0x8000;
        if (Net::connectedConsoleCount != 2)
            position.y -= FX32(96);
    }
    startWait();
}

void SnowballSlam::Yoshi::setup(s32 player)
{
    void* model = bodyModel.load();
    body.create(model, standAnimation.load(), 0, 0, 0);
    runAnimation.load();
    throwAnimation.load();
    hitAnimation.load();
    winAnimation.load();
    loseAnimationA.load();
    loseAnimationB.load();
    loseAnimationC.load();
    model = headModel.load();
    head.create(model, headAnimation.load(), 0, 0, 0);
    paletteBase = body.getMaterialData(0)->texPlttBase;
    body.renderObj.ptrUser = this;
    body.setInitFunction(initBody);
    head.renderObj.ptrUser = this;
    head.setCommandCallback(setPaletteCallback, NULL, NNS_G3D_SBC_MAT, NNS_G3D_SBC_CALLBACK_TIMING_B);
    body.frameController.speed = FX32(0.5);
    this->player = player;
    walkMark.start(&snowballWalkAnimation, SpriteAnimation::BOTH_SCREENS, SpriteAnimation::FOREVER, true, true);
    walkMark.visible = false;
    walkMark.screenGap = getScreenGap();
    walkMark.priority = 2;
    throwMark.start(&snowballThrowAnimation, SpriteAnimation::BOTH_SCREENS, SpriteAnimation::FOREVER, true, true);
    throwMark.visible = false;
    throwMark.screenGap = getScreenGap();
    throwMark.priority = 0;
    noBallsTimer = 0;
    add();
    reset();
    updateMatrix();
}

SnowballSlam::Yoshi::~Yoshi()
{
    if (player != -1) {
        bodyModel.release();
        standAnimation.release();
        runAnimation.release();
        throwAnimation.release();
        hitAnimation.release();
        winAnimation.release();
        loseAnimationA.release();
        loseAnimationB.release();
        loseAnimationC.release();
        headModel.release();
        headAnimation.release();
    }
}

void SnowballSlam::Yoshi::initBody(NNSG3dRS* state)
{
    state->cbVecFunc[NNS_G3D_SBC_MAT] = setPaletteCallback;
    state->cbVecTiming[NNS_G3D_SBC_MAT] = NNS_G3D_SBC_CALLBACK_TIMING_B;
    state->cbVecFunc[NNS_G3D_SBC_NODEDESC] = storeHeadMatrix;
    state->cbVecTiming[NNS_G3D_SBC_NODEDESC] = NNS_G3D_SBC_CALLBACK_TIMING_C;
}

void SnowballSlam::Yoshi::setPalette(NNSG3dRS* state)
{
    state->pMatAnmResult->prmTexPltt = paletteBase + paletteOffsets[player];
}

void SnowballSlam::Yoshi::setPaletteCallback(NNSG3dRS* state)
{
    ((Yoshi*)state->pRenderObj->ptrUser)->setPalette(state);
}

void SnowballSlam::Yoshi::storeHeadMatrix(NNSG3dRS* state)
{
    if (NNS_G3dRSGetCurrentNodeID(state) != YOSHI_HEAD_NODE)
        return;
    fx32 scale = state->posScale;
    fx32 invScale = state->invPosScale;
    NNS_G3dGeScale(scale, scale, scale);
    NNS_G3dGeStoreMtx(NNS_G3D_MTXSTACK_SYS);
    NNS_G3dGeScale(invScale, invScale, invScale);
}

SnowballSlam::Snowball* SnowballSlam::Snowball::snowballs;
s32 SnowballSlam::Snowball::count;
SnowballSlam::Yoshi* SnowballSlam::Yoshi::yoshis;
s32 SnowballSlam::Yoshi::count;
u32 SnowballSlam::Yoshi::paletteBase;

}
