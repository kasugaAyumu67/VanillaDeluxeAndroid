// ov127
#include "Minigame/FlowerYoshi.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define FILE_YOSHI_MODEL 0xCF03
#define FILE_PETAL_MODEL 0xCF00
#define FILE_YOSHI_WAIT 0xCF05
#define FILE_YOSHI_PICK 0xCF04
#define FILE_YOSHI_LIKE 0xCF02
#define FILE_YOSHI_HATE 0xCF01

#define ANIMATION_SPEED FX32(0.5)
#define PETAL_GRAVITY FX32(-1.0 / 64)
#define PETAL_FRAMES 180

const VecFx32 kPetalNormal = { 0, FX32(1), 0 };
const MtxFx43 kYoshiMatrix = { { { FX32(1), 0 }, { 0, FX32(1), 0 }, { 0, 0, FX32(1) }, { 0 } } };

// ---------------------------------------------------------------- a petal

FlowerPetal::FlowerPetal()
{
}

FlowerPetal::~FlowerPetal()
{
}

void FlowerPetal::updateMatrix()
{
    MtxFx43 turned;
    toMatrix(&rotation, &turned);
    MTX_MultVec33(&kPetalNormal, (const MtxFx33*)&turned, &normal);
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX_Concat43(&turned, &Game::modelMatrix, &Game::modelMatrix);
    model.matrix = Game::modelMatrix;
}

void FlowerPetal::draw()
{
    updateMatrix();
    VecFx32 scale;
    scale.x = scale.y = scale.z = FX32(1);
    model.draw(&scale);
}

void FlowerPetal::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        active = false;
        return;
    }
    position += velocity;
    acceleration.y = PETAL_GRAVITY;
    velocity += acceleration;

    // The wind changes with the height. The air holds the petal back across its flat side, not along it.
    fx32 sine = FX_SinIdx((u16)(position.y >> 1));
    Vec3 wind(sine, 0, sine);
    wind *= FX32(0.25);
    Vec3 flow = Vec3::add(velocity, wind);
    Vec3 drag = Vec3::mul(normal, VEC_DotProduct(&normal, &flow));
    drag *= FX32(0.1875);
    velocity -= drag;

    // It slowly turns its flat side to where it flies.
    Vec3 direction(flow);
    if (direction.normalizeSafe()) {
        Quaternion turn = identityQuaternion;
        Quaternion whole;
        setRotationBetween(&whole, normal, direction);
        lerp(&turn, &whole, FX32(0.125), &turn);
        turn.normalize();
        multiply(&rotation, &turn, &rotation);
    }
}

void FlowerPetal::start(const Vec3& position, const Vec3& velocity)
{
    static const Vec3 up(0, FX32(1), 0);
    this->position.x = position.x;
    this->position.y = position.y;
    this->position.z = position.z;
    this->velocity.x = velocity.x;
    this->velocity.y = velocity.y;
    this->velocity.z = velocity.z;
    acceleration.x = 0;
    acceleration.y = PETAL_GRAVITY;
    acceleration.z = 0;
    timer = PETAL_FRAMES;
    normal = up;
    normal.applyRotYZ(Net::getRandom());
    rotation = identityQuaternion;
    setRotationBetween(&rotation, up, normal);
    active = true;
}

void FlowerPetal::create(void* modelData)
{
    model.create(modelData, 0, 0);
    active = false;
}

// ---------------------------------------------------------------- the Yoshi

void FlowerYoshi::updateHate()
{
}

void FlowerYoshi::hate()
{
    model.init(hateFile.data, 0, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
    updateFunction = &FlowerYoshi::updateHate;
}

void FlowerYoshi::updateLike()
{
}

void FlowerYoshi::like()
{
    model.init(likeFile.data, 0, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
    updateFunction = &FlowerYoshi::updateLike;
}

void FlowerYoshi::updatePick()
{
    if (model.finished())
        wait();
}

void FlowerYoshi::pickPetal()
{
    model.init(pickFile.data, 0, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
    model.setFrame(0);                  // init() doesn't start again what is running
    for (s32 i = 0; i < FLOWER_YOSHI_PETALS; i++) {
        if (petals[i].active)
            continue;
        Vec3 velocity(FX32(0.375), FX32(0.625), FX32(0.625));
        velocity.x += (s32)Net::getRandom12() >> 2;
        velocity.y += (s32)Net::getRandom12() >> 2;
        velocity.z += (s32)Net::getRandom12() >> 2;
        petals[i].start(Vec3(FX32(2), FX32(10), FX32(1)), velocity);
        break;
    }
    updateFunction = &FlowerYoshi::updatePick;
}

void FlowerYoshi::updateWait()
{
}

void FlowerYoshi::wait()
{
    model.init(waitFile.data, 0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    updateFunction = &FlowerYoshi::updateWait;
}

void FlowerYoshi::setupCamera(Camera* camera)
{
    camera->target.x = FX32(27);
    camera->target.y = FX32(23.375);
    camera->target.z = FX32(-34.9375);
    camera->position.x = FX32(56);
    camera->position.y = FX32(34.3125);
    camera->position.z = FX32(-81.125);
    camera->halfFieldOfView = 0xB30;
    camera->apply();
}

void FlowerYoshi::reset()
{
    for (s32 i = 0; i < FLOWER_YOSHI_PETALS; i++)
        petals[i].active = false;
    wait();
}

void FlowerYoshi::draw()
{
    Vec3 light(0, 0, -0xFF8);           // almost 1: the hardware's numbers have only 10 bits
    light.applyRotYZ(0);
    light.applyRotXZ(0x600);
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
    NNS_G3dMdlSetMdlDiffAll(model.data, GX_RGB(31, 31, 10));
    NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(17, 16, 4));
    model.matrix = kYoshiMatrix;
    model.draw(NULL);
    for (s32 i = 0; i < FLOWER_YOSHI_PETALS; i++) {
        if (petals[i].active)
            petals[i].draw();
    }
}

void FlowerYoshi::update()
{
    (this->*updateFunction)();
    model.update();
    for (s32 i = 0; i < FLOWER_YOSHI_PETALS; i++) {
        if (petals[i].active)
            petals[i].update();
    }
}

bool FlowerYoshi::create()
{
    void* modelData = modelFile.load();
    void* animation = waitFile.load();
    pickFile.load();
    likeFile.load();
    hateFile.load();
    model.create(modelData, animation, 0, 0, 0);
    wait();
    void* petalData = petalFile.load();
    for (s32 i = 0; i < FLOWER_YOSHI_PETALS; i++) {
        petals[i].create(petalData);
        petals[i].active = false;
    }
    return true;
}

FlowerYoshi::~FlowerYoshi()
{
    modelFile.release();
    petalFile.release();
    waitFile.release();
    pickFile.release();
    likeFile.release();
    hateFile.release();
}

FlowerYoshi::FlowerYoshi()
    : modelFile(FILE_YOSHI_MODEL),
      petalFile(FILE_PETAL_MODEL),
      waitFile(FILE_YOSHI_WAIT),
      pickFile(FILE_YOSHI_PICK),
      likeFile(FILE_YOSHI_LIKE),
      hateFile(FILE_YOSHI_HATE)
{
}

}
