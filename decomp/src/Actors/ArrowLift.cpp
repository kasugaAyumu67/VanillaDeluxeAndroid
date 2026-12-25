// ov088
#include "Actors/ArrowLift.hpp"
#include "Game/Game.hpp"
#include "Game/StageView.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_ARROW_LIFT_TEXTURES = 0x4AC };

// Points of the picture are in units of 64 pixels.
#define PICTURE_LEFT (-FX32(56) >> 6)
#define PICTURE_TOP (FX32(8) >> 6)
#define PICTURE_BOTTOM (-FX32(8) >> 6)
#define TILE_WIDTH (FX32(16) >> 6)

#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_HALF_WIDTH FX32(60)

#define MAX_SIDE_SPEED FX32(4)
#define TURN_STEP 0x100
#define WRAP_WIDTH FX32(256)

enum {
    DEFAULT_TIME = 5,
    BLINK_TIME = 128,           // it blinks before it goes
    DOWN_TIME = 120,
    TURN_COOLDOWN = 30
};

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const s16 ArrowLift::leaningSpeeds[3] = { 0, 0x55, 0x88 };
const s32 ArrowLift::middleTiles[2] = { ArrowLiftPicture::TILE_UP, ArrowLiftPicture::TILE_DOWN };
const fx32 ArrowLift::verticalSpeeds[2] = { FX32(0.25), FX32(-0.25) };

const ActorProfile ArrowLift::profile = { ArrowLift::construct, 0xC6, 0xF5, ArrowLift::loadResources };

void ArrowLiftPicture::render(const Vec3& position, u16 angle)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale, angle);

    const u8* tile = tiles;
    const u8* end = tiles + PLACE_COUNT;
    fx16 left = PICTURE_LEFT;
    TextureHelper::bindTexture(infos[*tile++]);
    fx16 right = left + TILE_WIDTH;
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(left, PICTURE_TOP, 0);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(left, PICTURE_BOTTOM);
    G3_TexCoord(FX32(16), FX32(16));
    G3_VtxXY(right, PICTURE_BOTTOM);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, PICTURE_TOP);
    G3_End();

    do {
        TextureHelper::bindTexture(infos[*tile++]);
        G3_Begin(GX_BEGIN_QUADS);
        G3_TexCoord(0, 0);
        G3_VtxXY(right, PICTURE_TOP);
        G3_TexCoord(0, FX32(16));
        G3_VtxXY(right, PICTURE_BOTTOM);
        right += TILE_WIDTH;
        G3_TexCoord(FX32(16), FX32(16));
        G3_VtxXY(right, PICTURE_BOTTOM);
        G3_TexCoord(FX32(16), 0);
        G3_VtxXY(right, PICTURE_TOP);
        G3_End();
    } while (tile < end);
}

void ArrowLiftPicture::setup()
{
    for (u8* tile = tiles; tile < tiles + PLACE_COUNT; tile++)
        *tile = TILE_PLAIN;
    TextureHelper::setupTextures(texture, infos, 0, 0, TILE_COUNT);
}

bool ArrowLiftPicture::load()
{
    return texture.load(FS::Cache::getFile(FILE_ARROW_LIFT_TEXTURES));
}

void* ArrowLiftPicture::loadFile()
{
    return FS::Cache::loadFile(FILE_ARROW_LIFT_TEXTURES, false);
}

void ArrowLift::crush(StageEntity& entity)
{
    Vec3 center(entity.position);
    entity.permanentDestroy = true;
    VecFx32 offset = entity.centerOffset;
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == &entity)
            player->removeLinkedActor(entity);
    }
    VEC_Add(&center, &offset, &center);
    Particle::Handler::createSmokePuff(center);
    SND::playSFX(SFX_HIT, &center);
    entity.destroy(true);
    entity.getScorePointsRegular(1, 0, FX32(24), Game::localPlayerID);
}

s32 ArrowLift::onDestroy()
{
    if (stays) {
        destroyTried = true;
        return 0;
    }
    platform.unlink();
    return 1;
}

s32 ArrowLift::onRender()
{
    if (timeout != TIMEOUT_NONE && timeLeft < BLINK_TIME && (timeLeft >> 2 & 1))
        return 1;
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(Vec3(toWholePixels(place.x), toWholePixels(place.y), place.z), angle.z);
    if (Game::wrapType == Game::WRAP_STATIC) {
        // Again at the other end of the stage.
        if (place.x >> 19 != 0)
            place.x -= WRAP_WIDTH;
        else
            place.x += WRAP_WIDTH;
        G3_LoadMtx43(&Game::viewMatrix);
        picture.render(Vec3(toWholePixels(place.x), toWholePixels(place.y), place.z), angle.z);
    }
    return 1;
}

bool ArrowLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    if (timeout != TIMEOUT_NONE && timeLeft <= 0) {
        Base::destroy();
        if (objectSpawnFlags != NULL)
            *objectSpawnFlags = 0;
        return true;
    }
    updateState(NULL);
    platform.angle = rotation.z;
    platform.follow();
    return true;
}

s32 ArrowLift::onCreate()
{
    stays = 0;
    platform.init(this, 0, 0, PLATFORM_HEIGHT, PLATFORM_HALF_WIDTH, -PLATFORM_HALF_WIDTH, 0, 0, NULL);
    if ((settings & SETTING_AFTER_CHECKPOINT) && !Game::checkpointCollected)
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    viewOffset.x = 0;
    viewOffset.y = 0;
    activeSize.x = 112;
    activeSize.y = 16;
    renderSize.x = 112;
    renderSize.y = 16;
    rotation.z = 0;
    picture.setup();
    platform.link();

    movement = settings & SETTING_MOVEMENT;
    goesDown = false;
    u32 start = (settings & SETTING_START) >> 4;
    if (start == START_ONE_PLAYER)
        ridersToStart = 1;
    else if (start == START_ALL_PLAYERS)
        ridersToStart = Game::getPlayerCount();
    stays = settings & SETTING_STAYS;
    destroyTried = false;
    timeout = (settings & SETTING_TIMEOUT) >> 12;
    if (timeout == TIMEOUT_EMPTY)
        ridersToStay = 1;
    else if (timeout == TIMEOUT_NOT_ALL)
        ridersToStay = Game::getPlayerCount();
    u32 time = (settings & SETTING_TIME) >> 16;
    if (time == 0)
        time = DEFAULT_TIME;
    timeLimit = time << 6;
    timeLeft = timeLimit;
    turnCooldown = 0;
    downTimer = 0;
    updateFunction = NULL;
    if (start == START_AT_ONCE)
        switchState(&ArrowLift::moveState, NULL);
    else
        switchState(&ArrowLift::waitState, NULL);
    return 1;
}

inline void ArrowLift::showArrows(bool white)
{
    picture.tiles[ArrowLiftPicture::PLACE_LEFT] =
        white ? ArrowLiftPicture::TILE_LEFT_WHITE : ArrowLiftPicture::TILE_LEFT;
    switch (movement) {
    case MOVES_UP:
        picture.tiles[ArrowLiftPicture::PLACE_MIDDLE] = white ? ArrowLiftPicture::TILE_UP_WHITE : ArrowLiftPicture::TILE_UP;
        break;
    case MOVES_DOWN:
        picture.tiles[ArrowLiftPicture::PLACE_MIDDLE] =
            white ? ArrowLiftPicture::TILE_DOWN_WHITE : ArrowLiftPicture::TILE_DOWN;
        break;
    case MOVES_BOTH:
        // There are no such tiles for one that goes down; it always goes up when it starts or stops.
        picture.tiles[ArrowLiftPicture::PLACE_MIDDLE] =
            (white ? ArrowLiftPicture::TILE_UP_WHITE : ArrowLiftPicture::TILE_UP) + goesDown * 2;
        break;
    }
    picture.tiles[ArrowLiftPicture::PLACE_RIGHT] =
        white ? ArrowLiftPicture::TILE_RIGHT_WHITE : ArrowLiftPicture::TILE_RIGHT;
}

bool ArrowLift::topState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        showArrows(true);
    } else if (updateStep != -1) {
        turnTowards(0);
    }
    return true;
}

bool ArrowLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        showArrows(false);
        return true;
    }
    if (updateStep == -1)
        return true;

    fx32 leaning;
    BOOL turned;
    u32 flags;
    s32 riders = updateRiders(leaning, turned, flags);
    if (leaning < 0) {
        picture.tiles[ArrowLiftPicture::PLACE_LEFT] = ArrowLiftPicture::TILE_LEFT;
        picture.tiles[ArrowLiftPicture::PLACE_RIGHT] = ArrowLiftPicture::TILE_RIGHT_WHITE;
    } else if (leaning > 0) {
        picture.tiles[ArrowLiftPicture::PLACE_LEFT] = ArrowLiftPicture::TILE_LEFT_WHITE;
        picture.tiles[ArrowLiftPicture::PLACE_RIGHT] = ArrowLiftPicture::TILE_RIGHT;
    } else {
        picture.tiles[ArrowLiftPicture::PLACE_LEFT] = ArrowLiftPicture::TILE_LEFT_WHITE;
        picture.tiles[ArrowLiftPicture::PLACE_RIGHT] = ArrowLiftPicture::TILE_RIGHT_WHITE;
    }

    switch (timeout) {
    case TIMEOUT_ALWAYS:
        timeLeft--;
        break;
    case TIMEOUT_EMPTY:
    case TIMEOUT_NOT_ALL:
        if (riders < ridersToStay)
            timeLeft--;
        else
            timeLeft = timeLimit;
        break;
    }

    fx32 step;
    if (flags & RIDER_HITS_WALL) {
        step = 0;
    } else {
        step = FX_Mul(leaning, leaningSpeeds[riders]);
        if (step < -MAX_SIDE_SPEED)
            step = -MAX_SIDE_SPEED;
        else if (step > MAX_SIDE_SPEED)
            step = MAX_SIDE_SPEED;
    }
    position.x += step;

    switch (movement) {
    case MOVES_UP:
        position.y += FX32(0.25);
        break;
    case MOVES_DOWN:
        position.y -= FX32(0.25);
        break;
    case MOVES_BOTH:
        if (flags & RIDER_HITS_CEILING) {
            goesDown = true;
            downTimer = DOWN_TIME;
        } else if (turned && goesDown) {
            goesDown = false;
            downTimer = 0;
        }
        if (downTimer != 0) {
            downTimer--;
            if (downTimer == 0)
                goesDown = false;
        }
        picture.tiles[ArrowLiftPicture::PLACE_MIDDLE] = middleTiles[goesDown];
        position.y += verticalSpeeds[goesDown];
        break;
    }
    if (!(flags & RIDER_HITS_WALL))
        turnTowards(-step >> 2);

    fx32 highest = -(StageView::get(viewID, NULL)->rect.y << 12) - FX32(128);
    if (position.y >= highest) {
        position.y = highest;
        switchState(&ArrowLift::topState, NULL);
    }
    return true;
}

bool ArrowLift::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        showArrows(true);
    } else if (updateStep != -1) {
        fx32 leaning;
        BOOL turned;
        u32 flags;
        if (updateRiders(leaning, turned, flags) >= ridersToStart)
            switchState(&ArrowLift::moveState, NULL);
    }
    return true;
}

void ArrowLift::turnTowards(s16 angle)
{
    s16 turned = rotation.z;
    if ((s16)(angle - turned) < 0) {
        turned -= TURN_STEP;
        if ((s16)(angle - turned) > 0)
            turned = angle;
    } else {
        turned += TURN_STEP;
        if ((s16)(angle - turned) < 0)
            turned = angle;
    }
    rotation.z = turned;
}

s32 ArrowLift::updateRiders(fx32& leaning, BOOL& turned, u32& flags)
{
    s32 riders = 0;
    turned = false;
    leaning = 0;
    flags = 0;
    u8 cooldown = turnCooldown;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        StageActor* rider = manager->owner;
        if (rider->actorType == ACTOR_PLAYER) {
            Player& player = *(Player*)rider;
            leaning += manager->distance - PLATFORM_HALF_WIDTH;
            riders++;
            if (!goesDown && (player.collisionFlag & Player::TOUCHES_CEILING)) {
                cooldown = TURN_COOLDOWN;
                flags |= RIDER_HITS_CEILING;
            }
            if (player.collisionFlag & (Player::TOUCHES_WALL_LEFT | Player::TOUCHES_WALL_RIGHT))
                flags |= RIDER_HITS_WALL;
            if (cooldown == 0 && (player.actionFlag & Player::ACTION_GROUND_POUNDING)) {
                cooldown = TURN_COOLDOWN;
                turned = true;
            }
        } else if (rider->actorType == ACTOR_STAGE_ENTITY) {
            StageEntity& entity = *(StageEntity*)rider;
            if (entity.collisionMgr.updateTopSensor(CollisionMgr::NOTHING)) {
                entity.collisionDirection = manager->distance - PLATFORM_HALF_WIDTH < 0;
                crush(entity);
            }
        }
    }
    if (cooldown != 0)
        turnCooldown = cooldown - 1;
    return riders;
}

bool ArrowLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool ArrowLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool ArrowLift::onPrepareResources()
{
    return picture.load();
}

bool ArrowLift::loadResources()
{
    ArrowLiftPicture::loadFile();
    return true;
}

Object* ArrowLift::construct()
{
    return new ArrowLift;
}
