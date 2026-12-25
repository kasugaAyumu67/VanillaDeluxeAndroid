// ov009
#include "Title/TitleDemo.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/GFX.hpp"
#include "Net/Net.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "Title/TitleBirds.hpp"
#include "Title/TitleBowserJr.hpp"
#include "Title/TitleCloud.hpp"
#include "Title/TitleFlower.hpp"
#include "Title/TitleLogoModel.hpp"
#include "Title/TitlePeach.hpp"
#include "Title/TitlePlayer.hpp"
#include "Title/TitleScene.hpp"
#include "Title/TitleShell.hpp"
#include "Title/TitleSounds.hpp"
#include "Title/TitleToads.hpp"

#define LEFT_FLOWER_X FX32(89)
#define RIGHT_FLOWER_X FX32(216)
#define FLOWER_REACH FX32(4)
#define FLOWER_SPEED FX32(0.5)          // slower than this doesn't move them

#define SCROLL_SPEED FX32(0.5)
#define SCROLL_SLOWING 0x14
#define SCROLL_END 0x58D9C              // where the picture comes to a halt
#define FAR_SCROLL_END 0x23881
#define FAR_FACTOR FX32(0.4)            // how much of the way the farthest background goes
#define BACKGROUND_Y FX32(288)

#define DARK_FRAMES 20                  // between two parts
#define LOGO_FRAMES 600
#define FIRST_LOGO_FRAMES 300

BOOL TitleDemo::first = true;

TitleDemo::StateFunction TitleDemo::updateFunctions[STATE_COUNT] = {
    &TitleDemo::updateFadeIn,
    &TitleDemo::updateWalk,
    &TitleDemo::updateStop,
    &TitleDemo::updateCloudAppearing,
    &TitleDemo::updateCloudComing,
    &TitleDemo::updateLightning,
    &TitleDemo::updateNothing,
    &TitleDemo::updateNothing,
    &TitleDemo::updateMarioGone,
    &TitleDemo::updateNothing,
    &TitleDemo::updateChaseOver,
    &TitleDemo::updateLuigiChaseOver,
    &TitleDemo::updateNothing,
    &TitleDemo::updateNothing,
    &TitleDemo::updateNothing,
    &TitleDemo::updateLogoFall,
    &TitleDemo::updateNothing,
    &TitleDemo::updateNothing,
    &TitleDemo::updateNothing,
    &TitleDemo::updateNothing,
    &TitleDemo::updateLuigiStay,
    &TitleDemo::updateNothing,
    &TitleDemo::updateLogoShown,
    &TitleDemo::updateNothing,
    &TitleDemo::updateHillChaseEnd,
    &TitleDemo::updateRestart,
    &TitleDemo::updateSkip,
    &TitleDemo::updateLogoOnly,
    &TitleDemo::updateRestart,
    &TitleDemo::updateNothing
};

static inline fx32 distance(fx32 a, fx32 b)
{
    fx32 difference = a - b;
    return difference < 0 ? -difference : difference;
}

static inline void brush(TitleFlower* flower, Actor* actor)
{
    if (actor->velocity.x > 0)
        flower->bend(actor, TitleFlower::ANIMATION_BEND_RIGHT);
    else
        flower->bend(actor, TitleFlower::ANIMATION_BEND_LEFT);
}

// The player does something, on whichever screen.
static inline bool isAnythingPressed()
{
    Touch::updatePlayers();
    return Input::getFirstConsoleKeysPressed(NULL, 0xFFFF) || Touch::isPlayerPressed(0) || TitleScene::menuChosen;
}

void TitleDemo::brushFlowers(Actor* actor)
{
    if (distance(actor->velocity.x, 0) <= FLOWER_SPEED)
        return;
    if (distance(actor->position.x, LEFT_FLOWER_X) < FLOWER_REACH)
        brush(leftFlower, actor);
    else if (distance(actor->position.x, RIGHT_FLOWER_X) < FLOWER_REACH)
        brush(rightFlower, actor);
}

void TitleDemo::skip()
{
    s32 request = TitleFader::LOGO_OUT;
    s32 newState = SKIP;
    if (fader.lastRequest == TitleFader::DEMO_OUT) {        // it is dark already
        request = TitleFader::LOGO_IN;
        newState = LOGO_ONLY;
    }
    fader.start(request, false);
    scrollSpeed = 0;
    switchState(newState);
    cloud->reset();
    shake.reset();
    paused = true;
}

void TitleDemo::updateScroll()
{
    if (state > WALK)
        scrollSpeed -= SCROLL_SLOWING;
    if (scrollSpeed < 0)
        scrollSpeed = 0;
    scrollX += scrollSpeed;
    GFX::bgX[2] = scrollX - SCROLL_END;
    GFX::bgY[2] = shake.offset + BACKGROUND_Y;
    GFX::bgX[3] = (scrollX * FAR_FACTOR >> 12) - FAR_SCROLL_END;
    GFX::bgY[3] = (shake.offset * FAR_FACTOR >> 12) + BACKGROUND_Y;
}

void TitleDemo::updateState()
{
    timer++;
    (this->*updateFunction)();
}

void TitleDemo::switchState(s32 newState)
{
    if (state == SKIP && !paused)               // actors can't stop it
        return;
    state = newState;
    timer = 0;
    updateFunction = updateFunctions[newState];
}

void TitleDemo::updateNothing()
{
}

void TitleDemo::updateLogoOnly()
{
    if (!Game::fader.fadedIn())
        return;
    s32 frames = first ? FIRST_LOGO_FRAMES : LOGO_FRAMES;
    if (isAnythingPressed())
        timer = 0;
#ifdef NSMB_PC
    timer = 0;                                  // the title stays until the player presses a button
#endif
    if (timer < frames)
        return;
    first = false;
    fader.start(TitleFader::LOGO_OUT, false);
    switchState(LOGO_ONLY_ENDS);
}

void TitleDemo::updateSkip()
{
    if (Game::fader.fadedOut() && timer >= DARK_FRAMES)
        showLogo();
}

void TitleDemo::updateRestart()
{
    if (!Game::fader.fadedOut() || timer < DARK_FRAMES)
        return;
    u32 choice = (Net::getRandom() & 0x7FFF) * 4 >> 15;
    restart();
    luigiComes = choice == 0;
}

void TitleDemo::updateHillChaseEnd()
{
    if (timer < 600)
        return;
    paused = true;
    planes.setActorsInFront();
    fader.start(TitleFader::DEMO_OUT, false);
    switchState(RESTART);
}

void TitleDemo::updateLogoShown()
{
    if (timer < 220)
        return;
    planes.setActorsBehind();
    switchState(HILL_CHASE);
}

void TitleDemo::updateLuigiStay()
{
    if (timer >= 360)
        switchState(LUIGI_LEAVES);
}

void TitleDemo::updateLogoFall()
{
    if (timer >= 48)
        switchState(MARIO_JUMPS);
}

void TitleDemo::updateLuigiChaseOver()
{
    if (timer >= 30)
        switchState(LUIGI_COMES);
}

void TitleDemo::updateChaseOver()
{
    if (scene->settings != TitleScene::SETTINGS_TITLE) {
        if (timer < 60)
            return;
        Scene::switchScene(SCENE_WORLD_MAP, 0);
        paused = true;
        switchState(LEAVE);
    } else if (timer >= 80) {
        switchState(MARIO_RETURNS);
    }
}

void TitleDemo::updateMarioGone()
{
    if (timer < 80)
        return;
    windows.setMode(WindowCtrl::OFF);
    switchState(CHASE);
}

void TitleDemo::updateLightning()
{
    if (timer >= 192)
        switchState(BOWSER_JR_COMES);
}

void TitleDemo::updateCloudComing()
{
    if (timer < 160)
        return;
    windows.setMode(WindowCtrl::COVER_BOTTOM);
    switchState(LIGHTNING);
}

void TitleDemo::updateCloudAppearing()
{
    if (timer >= 4)
        switchState(CLOUD_COMES);
}

void TitleDemo::updateStop()
{
    if (timer >= 200)
        switchState(CLOUD_APPEARS);
}

void TitleDemo::updateWalk()
{
    if (timer < 128)
        return;
    SND::playSFX(SFX_TITLE_WARBLE, NULL);
    switchState(STOP);
}

void TitleDemo::updateFadeIn()
{
    if (!Game::fader.fadedIn())
        return;
    paused = false;
    hidden = false;
    switchState(WALK);
}

void TitleDemo::update()
{
    particles.updateParticles();
    if (Game::fader.fadedIn() && Game::fader.fadedOut()) {
        updateState();
        shake.update();
        updateScroll();
        logo.update();
        if (scene->settings == TitleScene::SETTINGS_TITLE && !paused && isAnythingPressed())
            skip();
    }
    if (scene->settings == TitleScene::SETTINGS_TITLE)
        fader.update();
    sky.update();
}

void TitleDemo::render()
{
    Particle::Handler::renderParticles();
    logo.render();
}

void TitleDemo::enableFading()
{
    fader.enableBothScreens();
}

void TitleDemo::destroy()
{
    windows.setMode(WindowCtrl::OFF);
    FS::Cache::clear();
    SND::stopSounds();
    windows.detach();
    sky.destroy();
}

void TitleDemo::restart()
{
    player->reset();
    if (luigi != NULL)
        luigi->reset();
    bowserJr->reset();
    peach->reset();
    shell->reset();
    cloud->reset();
    toads->reset();
    logoModel->reset();
    leftFlower->reset();
    rightFlower->reset();
    birds->reset();
    sky.reset();
    shake.reset();
    logo.reset();
    paused = true;
    hidden = true;
    fader.start(TitleFader::DEMO_IN, false);
    scrollSpeed = SCROLL_SPEED;
    scrollX = 0;
    planes.setActorsInFront();
    switchState(FADE_IN);
}

void TitleDemo::showLogo()
{
    leftFlower->reset();
    rightFlower->reset();
    sky.reset();
    shake.reset();
    paused = true;
    hidden = true;
    logo.setInPlace();
    fader.start(TitleFader::LOGO_IN, false);
    scrollX = SCROLL_END;
    scrollSpeed = 0;
    planes.setActorsInFront();
    switchState(LOGO_ONLY);
}
