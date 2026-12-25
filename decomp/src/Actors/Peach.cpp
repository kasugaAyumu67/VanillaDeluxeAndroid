// ov040
#include "Actors/Peach.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"

enum {
    FILE_ANIMATION = 0x5B6,
    FILE_MODEL = 0x5B7,
    FILE_SIGN_WORLD_2 = 0x5F2,
    FILE_SIGN_WORLD_5 = 0x5F3
};

enum {                                      // the worlds with a second way out, counted from 0
    WORLD_2 = 1,
    WORLD_5 = 4
};

enum {
    SFX_SIGN_TURNS = 0x16E,
    SFX_PEACH_CRY = 0x199,
    SFX_PEACH_OH = 0x19A,
    SFX_PICTURE_CLOSES = 0x19B,
    SFX_PICTURE_GOES = 0x19C,
    SFX_THANK_YOU = 0x1AD
};

enum {
    PARTICLE_SIGN = 0xE1,
    PARTICLE_FALL = 0x20,                   // these two are in the boss's file
    PARTICLE_FALL_2 = 0x21
};

enum {                                      // frames
    FRAME_KISS = 71,
    FRAME_KISSED = 91
};

const CollisionMgr::PointSensor Peach::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const ActorProfile Peach::profile = { construct, PEACH_ID, 0x85, loadResources };

inline bool Peach::hasSign()
{
    return Save::mainSave.currentWorld == WORLD_2 || Save::mainSave.currentWorld == WORLD_5;
}

// After a while it turns around: Mini Mario goes on to another world.
inline void Peach::updateSign()
{
    if (!hasSign() || Game::getPlayer(0)->currentPowerup != POWERUP_MINI)
        return;
    if (timer == 0) {
        if (signRotation.y != -0x8000)
            signRotation.y += 0x800;
    } else {
        timer--;
        if (timer == 0) {
            Particle::Handler::createParticle(PARTICLE_SIGN, signPosition);
            SND::playSFX(SFX_SIGN_TURNS, &signPosition);
        }
    }
}

s32 Peach::onRender()
{
    if (isPeachVisible) {
        Vec3 place = position;
        Vec3s angles = rotation;
        wrapPosition(place, &angles, true);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
        peachModel.matrix = Game::modelMatrix;
        peachModel.draw(&scale);
    }
    if (hasSign()) {
        MTX::setTranslation(Game::modelMatrix, signPosition.x, signPosition.y, signPosition.z);
        MTX::rotate(Game::modelMatrix, signRotation.x, signRotation.y, signRotation.z);
        signModel.matrix = Game::modelMatrix;
        signModel.draw(&scale);
    }
    return 1;
}

s32 Peach::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    activeSize.x = 32;
    activeSize.y = 32;
    viewOffset.x = -128;
    viewOffset.y = 0;
    renderSize.x = 192;
    renderSize.y = 64;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = FX32(192);
    signPosition = position;
    signPosition.x += FX32(32);
    signPosition.z = 0;
    told = false;
    forceUpdate = true;
    collisionType = COLLISION_UNK1;
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);

    if (hasSign() && Save::animationPlayed()) {
        switchState(&Peach::signState, 0);
        isPeachVisible = false;
    } else {
        if (settings & SETTING_CARRIED_OFF)
            switchState(&Peach::carriedOffState, 0);
        else
            switchState(&Peach::rescuedState, 0);
        isPeachVisible = true;
    }
    return 1;
}

bool Peach::updateMain()
{
    updateState(0);
    return true;
}

bool Peach::updateState(s32 arg)
{
    return (this->*updateFunction)(arg);
}

bool Peach::signState(s32 arg)
{
    if (updateStep == 0) {
        phase = 0;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case 0:
        if (told) {
            timer = 125;
            phase = 1;
        }
        break;
    case 1:
        updateSign();
        break;
    }
    return true;
}

bool Peach::rescuedState(s32 arg)
{
    if (updateStep == 0) {
        peachModel.init(ANIMATION_WAIT, FrameCtrl::LOOPING, FX32(1), 0);
        phase = RESCUE_IN_CAGE;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case RESCUE_IN_CAGE:
        if (told) {
            peachModel.init(ANIMATION_SURPRISE, FrameCtrl::ONCE, FX32(1), 0);
            SND::playSFX(SFX_PEACH_OH, &position);
            told = false;
            phase = RESCUE_SURPRISED;
        }
        break;
    case RESCUE_SURPRISED:
        if (told) {
            SND::playSFX(SFX_PEACH_CRY, &position);
            peachModel.init(ANIMATION_LOOKS_BACK_SURPRISED, FrameCtrl::ONCE, FX32(1), 0);
            rotation.y = -0x4000;
            told = false;
            phase = RESCUE_LOOKS_BACK;
        }
        break;
    case RESCUE_LOOKS_BACK:
        if (told) {
            peachModel.init(ANIMATION_LOOKS_BACK, FrameCtrl::LOOPING, FX32(1), 0);
            told = false;
            phase = RESCUE_LOOKS_ASIDE;
        }
        break;
    case RESCUE_LOOKS_ASIDE:
        rotation.y -= 0x80;
        if (rotation.y == -0x4980)
            phase = RESCUE_WATCHES_PLAYER;
        break;
    case RESCUE_WATCHES_PLAYER:
        if (told) {
            peachModel.init(ANIMATION_FALL_START, FrameCtrl::LOOPING, FX32(1), 0);
            rotation.y = 0x2000;
            told = false;
            phase = RESCUE_IS_FREE;
        } else {
            Vec3 player = Game::getPlayer(0)->position;
            s32 angle = Math::atan2(player.x - position.x, -(player.y - position.y));
            if (angle >= 0)
                angle = 0;
            if (angle <= -0x4000)
                angle = -0x4000;
            rotation.y = angle - 0x2000;
        }
        break;
    case RESCUE_IS_FREE:
        if (told) {
            peachModel.init(ANIMATION_FALL_START, FrameCtrl::ONCE, FX32(1), 0);
            SND::playBGM(BGM_KUPPACLEAR_DEMO, false);
            Stage::endFlags |= Stage::END_PEACH_COMES;
            phase = RESCUE_JUMPS;
        } else if (rotation.y != 0) {
            rotation.y -= 0x40;
        }
        break;
    case RESCUE_JUMPS:
        if (peachModel.finished()) {
            peachModel.init(ANIMATION_FALL, FrameCtrl::LOOPING, FX32(1), 0);
            Vec3 center = Game::getPlayer(0)->position;
            center.y += FX32(40);
            Stage::zoomCenterX = center.x;
            Stage::zoomCenterY = -center.y;
            Stage::zoomCenter = Stage::ZOOM_AROUND_POINT;
            Stage::setZoom(FX32(0.5), 160, 0, 0);
            velocity.y = FX32(-0.75);
            told = false;
            fallEmitterIDs[0] = 0;
            fallEmitterIDs[1] = 0;
            fallEmitterIDs[2] = 0;
            phase = RESCUE_FLOATS_DOWN;
        }
        break;
    case RESCUE_FLOATS_DOWN:
        fallEmitterIDs[0] = Particle::Handler::runEmitterBoss(fallEmitterIDs[0], PARTICLE_FALL, position, NULL, NULL,
            NULL, NULL);
        fallEmitterIDs[1] = Particle::Handler::runEmitterBoss(fallEmitterIDs[1], PARTICLE_FALL_2, position, NULL, NULL,
            NULL, NULL);
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            peachModel.init(ANIMATION_FALL_END, FrameCtrl::ONCE, FX32(1), 0);
            velocity.y = 0;
            phase = RESCUE_LANDS;
        }
        break;
    case RESCUE_LANDS:
        if (peachModel.finished()) {
            peachModel.init(ANIMATION_KISS_WAIT, FrameCtrl::LOOPING, FX32(1), 0);
            timer = 10;
            phase = RESCUE_STANDS;
        }
        break;
    case RESCUE_STANDS:
        timer--;
        if (timer == 0) {
            Stage::endFlags &= ~Stage::END_PEACH_COMES;
            timer = 50;
            phase = RESCUE_TURNS;
        }
        break;
    case RESCUE_TURNS:
        if (timer == 0) {
            rotation.y += 0x200;
            position.x += FX32(0.125);
            if (rotation.y == 0x4000) {
                timer = 24;
                phase = RESCUE_FACES_PLAYER;
            }
        } else {
            timer--;
        }
        break;
    case RESCUE_FACES_PLAYER:
        timer--;
        if (timer == 0) {
            SND::playSFX(SFX_THANK_YOU, &position);
            timer = 70;
            phase = RESCUE_THANKS;
        }
        break;
    case RESCUE_THANKS:
        timer--;
        if (timer == 0) {
            Game::fader.fadeMaskShape[0] = 0;
            Game::fader.fadingMode = 0;
            Fader::fadeFrames = 100;
            Game::fader.prepareFadeOut();
            timer = 75;
            kissFrame = 5;
            phase = RESCUE_PICTURE_CLOSES;
            SND::playSFX(SFX_PICTURE_CLOSES, &position);
        } else if (timer == 30) {
            Stage::endFlags |= Stage::END_PEACH_KISSES;
        }
        break;
    case RESCUE_PICTURE_CLOSES:
        timer--;
        if (timer == 0) {
            Game::fader.fadingStopped = true;   // with a hole around the two
            if (Game::getPlayer(0)->currentPowerup == POWERUP_SMALL)
                peachModel.init(ANIMATION_KISS_SMALL, FrameCtrl::ONCE, FX32(1), 0);
            else
                peachModel.init(ANIMATION_KISS, FrameCtrl::ONCE, FX32(1), 0);
            kissFrame = 0;
            phase = RESCUE_KISSES;
        }
        break;
    case RESCUE_KISSES:
        kissFrame++;
        if (kissFrame == FRAME_KISSED) {
            SND::playSFX(SFX_VOICE_MARIO_KISSED, &position);
            timer = 0;
            phase = RESCUE_AFTER_KISS;
        } else if (kissFrame == FRAME_KISS) {
            Stage::endFlags |= Stage::END_PEACH_HAS_KISSED;
            SND::playSFX(SFX_KISS, &position);
        }
        break;
    case RESCUE_AFTER_KISS:
        timer++;
        if (timer == 41) {
            Game::fader.fadingStopped = false;
            timer = 88;
            SND::playSFX(SFX_PICTURE_GOES, &position);
            phase = RESCUE_PICTURE_GOES;
        }
        break;
    case RESCUE_PICTURE_GOES:
        timer--;
        if (timer == 0) {
            Stage::endFlags |= Stage::END_OVER;
            phase = RESCUE_DONE;
        }
        break;
    }
    if (phase != RESCUE_IS_FREE)
        peachModel.update();
    return true;
}

bool Peach::carriedOffState(s32 arg)
{
    if (updateStep == 0) {
        peachModel.init(ANIMATION_WAIT, FrameCtrl::LOOPING, FX32(1), 0);
        phase = CARRIED_WAITS;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    switch (phase) {
    case CARRIED_WAITS:
        if (Stage::endFlags & Stage::END_PEACH_IS_SEEN) {
            peachModel.init(ANIMATION_SURPRISE, FrameCtrl::ONCE, FX32(1), 0);
            SND::playSFX(SFX_PEACH_OH, &position);
            phase = CARRIED_SURPRISED;
        }
        break;
    case CARRIED_SURPRISED:
        if (Stage::endFlags & Stage::END_PEACH_IS_TAKEN) {
            peachModel.init(ANIMATION_CARRIED, FrameCtrl::ONCE, FX32(1), 0);
            rotation.y = 0x4000;
            velocity.x = FX32(2);
            velocity.y = 0;
            phase = CARRIED_LIFTED;
            SND::playSFX(SFX_PEACH_CRY, &position);
            Stage::endFlags |= Stage::END_PLAYER_WALKS;
        }
        break;
    case CARRIED_LIFTED:
        if (peachModel.finished()) {
            timer = 30;
            phase = CARRIED_AWAY;
        } else if (peachModel.getFrame() >= 8) {
            rotation.y -= 0x200;
            if (rotation.y < 0x3000)
                rotation.y = 0x3000;
        }
        updateHorizontalVelocity();
        applyMovement();
        break;
    case CARRIED_AWAY:
        updateSign();
        updateHorizontalVelocity();
        applyMovement();
        break;
    }
    peachModel.update();
    return true;
}

bool Peach::switchState(StateFunction function, s32 arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

bool Peach::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!peachModel.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (Save::mainSave.currentWorld == WORLD_2)
        return signModel.create(FS::Cache::getFile(FILE_SIGN_WORLD_2), 0, 0);
    if (Save::mainSave.currentWorld == WORLD_5)
        return signModel.create(FS::Cache::getFile(FILE_SIGN_WORLD_5), 0, 0);
    return true;
}

bool Peach::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    if (Save::mainSave.currentWorld == WORLD_2)
        FS::Cache::loadFile(FILE_SIGN_WORLD_2, false);
    else if (Save::mainSave.currentWorld == WORLD_5)
        FS::Cache::loadFile(FILE_SIGN_WORLD_5, false);
    return true;
}

Object* Peach::construct()
{
    return new Peach;
}
