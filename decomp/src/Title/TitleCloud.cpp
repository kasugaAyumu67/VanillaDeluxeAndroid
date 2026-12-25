// ov009
#include "Title/TitleCloud.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "Title/TitleDemo.hpp"
#include "Title/TitleParticles.hpp"
#include "Title/TitleSounds.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#define RIGHT_END (FX32(288) + FX32(PC_value(PC_INTRO_BEYOND)))
#else
#define RIGHT_END FX32(288)
#endif

#define CASTLE_TOP FX32(-40)
#define START_Y FX32(-30)
#define THUNDER_Y FX32(-40)
#define FULL_LIGHT 31
#define FLASH_LIGHT 10
#define FLASH_FRAMES 8
#define PAUSE_FRAMES 40
#define START_SCALE 0x99A               // 0.6
#define SCALE_STEP 0x31                 // 0.012
#define COMING_SPEED 0xF6               // 0.06
#define LEAVING_ACCELERATION 0x7B       // 0.03

const fx32 TitleCloud::strikesX[STRIKE_COUNT] = { FX32(192), FX32(177), FX32(207) };

const ActorProfile TitleCloud::profile = { TitleCloud::construct, 0x131, 0xB, TitleCloud::loadResources };

const TitleCloud::StateFunction TitleCloud::stateFunctions[STATE_COUNT] = {
    &TitleCloud::updateGone,
    &TitleCloud::updateComing,
    &TitleCloud::updateThunder,
    &TitleCloud::updateLeaving
};

bool TitleCloud::loadResources()
{
    return true;
}

void TitleCloud::runSmoke()
{
    smokeEmitter = Particle::Handler::runEmitter(smokeEmitter, PARTICLE_TITLE_CASTLE_SMOKE,
                                                 Vec3(strikesX[0], CASTLE_TOP, position.z), NULL, NULL, NULL, NULL);
}

void TitleCloud::runLightning(s32 number)
{
    Vec3 place(strikesX[number], CASTLE_TOP, position.z);
    for (s32 i = 0; i < LIGHTNING_PARTS; i++) {
        u32 particleID = PARTICLE_TITLE_LIGHTNING_GLOW + i;
        lightningEmitters[i] = Particle::Handler::runEmitter(lightningEmitters[i], particleID, place, NULL, NULL, NULL,
                                                             NULL);
    }
}

void TitleCloud::runCloud()
{
    cloudEmitters[0] = Particle::Handler::runEmitter(cloudEmitters[0], PARTICLE_TITLE_CLOUD_1, position, NULL, NULL,
                                                     &particleScale, NULL);
    cloudEmitters[1] = Particle::Handler::runEmitter(cloudEmitters[1], PARTICLE_TITLE_CLOUD_2, position, NULL, NULL,
                                                     &particleScale, NULL);
}

void TitleCloud::setLight(s32 brightness)
{
    NNS_G3dGlbLightColor(0, GX_RGB(brightness, brightness, brightness));
}

void TitleCloud::reset()
{
    state = STATE_GONE;
    position.x = strikesX[0];
    position.y = START_Y;
    position.z = 0;
    timer = 0;
    swayAngle = 0;
    strike = STRIKE_NONE;
    particleScale = START_SCALE;
    cloudEmitters[0] = 0;
    cloudEmitters[1] = 0;
    for (s32 i = 0; i < LIGHTNING_PARTS; i++)
        lightningEmitters[i] = 0;
    smokeEmitter = 0;
    unk154 = 0;
    unk158 = 0;
    setLight(FULL_LIGHT);
}

// From side to side over the castle, each time less far.
void TitleCloud::sway(s32 speed, s32 slowing)
{
    if (Math::distance(swayAngle, speed + 1) > speed) {
        swayAngle -= speed;
        position.x = strikesX[0] + FX_Mul(FX_Sin(swayAngle), swayWidth);
    } else {
        swayWidth >>= slowing;
        swayAngle = 0;
    }
}

void TitleCloud::updateLeaving()
{
    runSmoke();
    if (position.x < RIGHT_END)
        runCloud();
    if (Math::distance(swayAngle, 0x5000) >= 0x100)
        swayAngle -= 0x350;
    position.x += timer * FX_Mul(FX_Sin(swayAngle), LEAVING_ACCELERATION);
    position.y += FX32(0.25);
    if (demo->state == TitleDemo::CHASE)
        reset();
    else
        timer++;
}

void TitleCloud::updateThunder()
{
    if (strike >> 4 != 0)
        runSmoke();
    runCloud();
    sway(0x1E1, 1);
    if (strike == STRIKE_NONE) {
        setLight(FULL_LIGHT);
    } else if (strike & STRIKE_FLASHES) {
        setLight(FLASH_LIGHT);
        runLightning(strike >> 4);
        demo->shake.startStrong();
        if (timer >= FLASH_FRAMES) {
            timer = 0;
            strike += 0x10;
            strike &= 0xF0;
        }
    } else {
        setLight(FULL_LIGHT);
        if (strike >> 4 == STRIKE_COUNT) {
            strike = STRIKE_NONE;
        } else if (timer >= PAUSE_FRAMES) {
            timer = 0;
            strike |= STRIKE_FLASHES;
            SND::playSFX(SFX_TITLE_THUNDER, &position);
        }
    }

    if (demo->state == TitleDemo::BOWSER_JR_COMES) {
        state = STATE_LEAVING;
        timer = 0;
        swayAngle = 0x4500;
        strike = STRIKE_NONE;
    } else {
        timer++;
    }
}

void TitleCloud::updateComing()
{
    runCloud();
    Math::step(position.y, THUNDER_Y, (fx32)COMING_SPEED);
    sway(0x222, 2);
    Math::step(particleScale, FX16(2), (fx16)SCALE_STEP);
    if (demo->state == TitleDemo::LIGHTNING) {
        state = STATE_THUNDER;
        strike = STRIKE_FLASHES;
        timer = 0;
        swayAngle = 0;
        swayWidth = FX32(22);
        SND::playSFX(SFX_TITLE_THUNDER, &position);
    } else {
        timer++;
    }
}

void TitleCloud::updateGone()
{
    if (demo->state == TitleDemo::CLOUD_APPEARS) {
        state = STATE_COMING;
        timer = 0;
        swayWidth = FX32(7);
        swayAngle = 0;
        SND::playSFX(SFX_TITLE_CLOUD_COMES, &position);
    }
}

s32 TitleCloud::onUpdate()
{
    if (demo->paused)
        return true;
    if (isSet(stateFunctions[state]))
        (this->*stateFunctions[state])();
    return true;
}

// The cloud itself is made of particles. This is the lightning: all of the screen gets brighter.
s32 TitleCloud::onRender()
{
    if (demo->hidden)
        return true;
    if (state == STATE_THUNDER && strike & STRIKE_FLASHES) {
        NNS_G3dGeFlushBuffer();
        G3_TexImageParam(0);
        G3_TexPlttBase(0);
        MTX::setTranslation(Game::modelMatrix, FX32(128), FX32(-96), position.z - FX32(2));
        MTX::scale(Game::modelMatrix, FX32(32), FX32(32), FX32(32));
        MtxFx43 matrix;
        MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &matrix);
        G3_MtxMode(GX_MTXMODE_POSITION);
        G3_LoadMtx43(&matrix);
        G3_MtxMode(GX_MTXMODE_TEXTURE);
        G3_Identity();
        G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
        G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 16, 0);
        G3_Begin(GX_BEGIN_QUAD_STRIP);
        G3_Normal(0, 0, FX16(1) - 1);
        G3_Color(GX_RGB(7, 7, 7));
        G3_Vtx(FX16(-4.3125), FX16(3.3125), 0);
        G3_Vtx(FX16(-4.3125), FX16(-3.3125), 0);
        G3_Vtx(FX16(4.3125), FX16(3.3125), 0);
        G3_Vtx(FX16(4.3125), FX16(-3.3125), 0);
        G3_End();
        G3_PopMtx(1);
    }
    return true;
}

s32 TitleCloud::onDestroy()
{
    return true;
}

s32 TitleCloud::onCreate()
{
    reset();
    return true;
}

TitleCloud::~TitleCloud()
{
}

TitleCloud::TitleCloud()
{
    state = STATE_GONE;
}

Object* TitleCloud::construct()
{
    return new TitleCloud;
}
