// ov054
#include "Actors/Liquid.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    OBJECT_WATER = 0x116,
    OBJECT_LAVA = 0x117,
    OBJECT_JUNGLE = 0x118,
    OBJECT_POISON = 0x119
};

enum {                                      // the pictures without waves, and the textures of the surface
    FILE_POISON_TEXTURES = 0x4EF,
    FILE_WATER_TEXTURES = 0x5D8,
    FILE_LAVA_TEXTURES = 0x617,
    FILE_POISON_PICTURE = 0x6FA,
    FILE_WATER_PICTURE = 0x706,
    FILE_LAVA_PICTURE = 0x724,
    FILE_JUNGLE_PICTURE = 0x725
};

enum {
    SFX_LEVEL_RISES = 0x179,
    SFX_LEVEL_FALLS = 0x17A
};

enum {
    PARTICLE_POISON_BUBBLES = 0x74,
    PARTICLE_POISON_STEAM = 0x75
};

#define SURFACE_Z FX32(640)
#define NOWHERE FX32(-4096)
#define HIGHEST_ON_SCREEN FX32(112)         // below the top of the picture behind the level

#define TIDE_START_FRAMES (Liquid::SIGN_COUNT * 32 - 1)
#define TIDE_TURN_FRAMES 63                 // it only goes through the last two signs
#define WAVE_FRAMES 128                     // a power of 2
#define WAVE_ANGLE(time) ((s16)((time) << 9))
#define HIGH_WAVES FX32(8)
#define LOW_WAVES FX32(3)

#define OPAQUE 31

const s8 Liquid::tideSigns[SIGN_COUNT][2] = { { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 }, { -1, -1 } };

const ActorProfile Liquid::jungleProfile = { Liquid::constructJungle, OBJECT_JUNGLE, 0x134, Liquid::loadJungle };
const ActorProfile Liquid::poisonProfile = { Liquid::constructPoison, OBJECT_POISON, 0x137, Liquid::loadPoison };
const ActorProfile Liquid::waterProfile = { Liquid::constructWater, OBJECT_WATER, 0x135, Liquid::loadWater };
const ActorProfile Liquid::lavaProfile = { Liquid::constructLava, OBJECT_LAVA, 0x136, Liquid::loadLava };

Liquid::StateFunctions Liquid::states[3] = {
    { NULL, &Liquid::updateEvents, NULL },
    { NULL, &Liquid::updateRising, NULL },
    { &Liquid::beginTide, &Liquid::updateTide, NULL }
};

LiquidSurface Liquid::waves;

// The game tests only the first word of a pointer to a member function.
template <class T> static inline bool isSet(const T& function) { return *(const u32*)&function != 0; }

// A number with its sign in bit 7, in 1/16 pixels.
static inline fx32 getSpeed(u32 settings)
{
    fx32 speed = (settings & Liquid::SETTING_SPEED) << 8;
    if (speed & 0x8000)
        speed = -(speed ^ 0x8000);
    return speed;
}

void Liquid::addRipple(fx32 x, u32 strengthID)
{
    waves.addRipple(x, strengthID);
}

bool Liquid::preUpdate()
{
    if (destroyInactive(INACTIVE_IN_VIEW))
        return false;
    return StageEntity::preUpdate();
}

s32 Liquid::onRender()
{
    followCamera();
    callRenderFunction();
    return 1;
}

// In steps, so that the texture doesn't move against the stage.
void Liquid::followCamera()
{
    fx32 step = setsPosition ? FX32(16) : FX32(256);
    s8 playerID = Game::localPlayerID;
    fx32 scroll = Stage::scrollX[playerID][Stage::BG_TILES];
    if (Stage::endFlags & Stage::END_CAMERA_STOPS) {
        fx32 moved = scroll - lastScrollX;
        position.x -= moved;
        textureX += moved;
    }
    else {
        left = Stage::cameraX[playerID];
        textureX = 0;
    }
    fx32 distance = scroll - position.x;
    lastScrollX = scroll;
    if (distance >= step)
        position.x += step;
    else if (distance <= -step)
        position.x -= step;
    if (position.x < Stage::viewSides[playerID].left)
        position.x = Stage::viewSides[playerID].left;
    surface.x = position.x;
}

bool Liquid::updateMain()
{
    s8 playerID = Game::localPlayerID;
    updateState();
    if (id == OBJECT_POISON) {
        Vec3 place(Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1), surface.y - FX32(32), surface.z);
        bubbleEmitterID = Particle::Handler::runEmitter(bubbleEmitterID, PARTICLE_POISON_BUBBLES, place, NULL, NULL, NULL,
                                                        NULL);
        steamEmitterID = Particle::Handler::runEmitter(steamEmitterID, PARTICLE_POISON_STEAM, place, NULL, NULL, NULL, NULL);
    }
    fx32 scroll = Stage::scrollY[playerID][Stage::BG_TILES];
    if (surface.y + scroll >= HIGHEST_ON_SCREEN)
        surface.y = HIGHEST_ON_SCREEN - scroll;
    fx32 zoom = Stage::cameraZoom[playerID];
    scale.x = zoom;
    scale.y = zoom;
    scale.z = zoom;
    fx32 cameraX = Stage::cameraX[playerID];
    if (StageLayout::loopExits[playerID] == 0)
        lastCameraX = cameraX;
    else
        waves.offset += lastCameraX - cameraX;          // the player was taken back: the waves stay as they are
    waves.update();
    return true;
}

void Liquid::updateState()
{
    (this->*stateFunctions->update)();
}

bool Liquid::setState(s32 newState)
{
    if (state == newState)
        return false;
    if (stateFunctions != NULL && isSet(stateFunctions->end))
        (this->*stateFunctions->end)();
    state = newState;
    stateFunctions = &states[state];
    if (isSet(stateFunctions->begin))
        (this->*stateFunctions->begin)();
    return true;
}

inline void Liquid::setLiquidPosition(fx32 y)
{
    u32 playerID = Game::localPlayerID;
    Stage::lastLiquidPosition[playerID] = Stage::liquidPosition[playerID];
    Stage::liquidPosition[playerID] = y;
}

void Liquid::updateTide()
{
    switch (tideStep) {
    case TIDE_STARTS: {                     // it swings more and more until it goes
        s32 i = tideTime >> 5;
        tideSpeed += (speed >> 5) * tideSigns[i][0];
        fx32 step = tideSpeed * tideSigns[i][1];
        if (direction != 0)
            step = -step;
        if (i != 0)
            step >>= 1;
        offset += step;
        surface.y = position.y + offset;
        setLiquidPosition(surface.y);
        tideTime--;
        if (tideTime == 0)
            tideStep = TIDE_MOVES;
        break;
    }
    case TIDE_MOVES:
        if (direction != 0) {
            offset -= speed;
            if (offset < 0) {
                offset = 0;
                direction = 0;
                waitTimer = bottomWait;
                waveHeight = HIGH_WAVES;
                tideStep = TIDE_STOPS;
            }
        }
        else {
            offset += speed;
            if (offset >= height) {
                offset = height;
                direction++;
                waitTimer = topWait;
                waveHeight = HIGH_WAVES;
                tideStep = TIDE_STOPS;
            }
        }
        surface.y = position.y + offset;
        setLiquidPosition(surface.y);
        break;
    case TIDE_STOPS:
        surface.y = position.y + offset + FX_Mul(waveHeight, FX_Sin(WAVE_ANGLE(tideTime)));
        setLiquidPosition(surface.y);
        if (offset == 0) {
            tideTime--;
            tideTime &= WAVE_FRAMES - 1;
        }
        else if (offset == height) {
            tideTime++;
            tideTime &= WAVE_FRAMES - 1;
        }
        waveHeight -= FX32(0.03125);
        if (waveHeight <= LOW_WAVES)
            tideStep = TIDE_WAITS;
        break;
    case TIDE_WAITS:
        if (waitTimer != 0) {
            waitTimer--;
        }
        else if ((tideTime & (WAVE_FRAMES - 1)) == 0) {
            tideSpeed = speed;
            tideTime = TIDE_TURN_FRAMES;
            tideStep = TIDE_STARTS;
            return;
        }
        surface.y = position.y + offset + FX_Mul(LOW_WAVES, FX_Sin(WAVE_ANGLE(tideTime)));
        setLiquidPosition(surface.y);
        if (offset == 0) {
            tideTime--;
            tideTime &= WAVE_FRAMES - 1;
        }
        else if (offset == height) {
            tideTime++;
            tideTime &= WAVE_FRAMES - 1;
        }
        break;
    }
}

void Liquid::beginTide()
{
    topWait = (settings >> SETTING_TOP_WAIT_SHIFT & 0xF) * 60;
    bottomWait = (settings >> SETTING_BOTTOM_WAIT_SHIFT & 0xF) * 60;
}

static inline fx32 getWholePixels(fx32 distance)
{
    fx32 pixels = distance & ~0xFFF;
    return pixels < 0 ? -pixels : pixels;
}

void Liquid::updateEvents()
{
    if (direction == 0) {
        // The object's first event, then the ones behind it, as many as have moved it.
        event = startEvents;
        do {
            if (!(doneEvents & event)) {
                if (event & Stage::events) {
                    doneEvents |= event;
                    eventMask <<= 1;
                    offset = 0;
                    direction = 1;
                    break;
                }
            }
            else if (!(event & Stage::events)) {
                doneEvents ^= event;
                eventMask >>= 1;
                offset = 0;
                direction = -1;
                break;
            }
            event <<= 1;
        } while (event != 0 && event <= eventMask);
    }
    else if (direction > 0) {
        offset += speed;
        SND::playSFXContinuous(SFX_LEVEL_RISES);
        if (getWholePixels(offset) >= height) {
            surface.y = (position.y + height) & ~0xFFF;
            position.y = surface.y;
            offset = 0;
            direction = 0;
        }
    }
    else {
        offset -= speed;
        SND::playSFXContinuous(SFX_LEVEL_FALLS);
        if (getWholePixels(offset) >= height) {
            surface.y = (position.y - height) & ~0xFFF;
            position.y = surface.y;
            offset = 0;
            direction = 0;
        }
    }
    if (setsPosition == true) {
        surface.y = position.y + offset;
        setLiquidPosition(surface.y);
    }
}

void Liquid::updateRising()
{
    surface.y = position.y + offset;
    if (topWait != 0) {
        topWait--;
        return;
    }
    u32 playerID = Game::localPlayerID;
    if (Stage::liquidType[playerID] == LIQUID_LAVA && speed != 0) {
        fx32 top;
        if (Game::vsMode)
            top = Stage::cameraY[0] < Stage::cameraY[1] ? -Stage::cameraY[1] : -Stage::cameraY[0];
        else
            top = -Stage::cameraY[playerID];
        fx32 bottom = top - Stage::cameraHeight[playerID];
        u8 node = StageLayout::autoScrollNodes[playerID];
        if (node >= StageLayout::AUTO_SCROLL_FIRST) {
            // The lowest tile of the picture stays free.
            if (node != StageLayout::AUTO_SCROLL_ENDED && bottom + FX32(16) < surface.y)
                offset = bottom + FX32(16) - position.y;
        }
        else if (!(Stage::busyFlags & Stage::BUSY_OPENING)) {
            // It is never far behind.
            if (bottom - FX32(80) > surface.y)
                offset = bottom - FX32(80) - position.y;
        }
    }
    if (!(Stage::busyFlags & Stage::BUSY_OPENING) && setsPosition)
        setLiquidPosition(surface.y - depth);
    offset += speed;
}

s32 Liquid::createJungle()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    init();
    waves.setup(texture, LiquidSurface::TYPE_WATER);
    u32 playerID = Game::localPlayerID;
    Stage::liquidPosition[playerID] = NOWHERE;
    Stage::lastLiquidPosition[playerID] = NOWHERE;
    setsPosition = false;
    Stage::liquidType[(s8)playerID] = LIQUID_JUNGLE;
    alpha = OPAQUE;
    setRenderFunction(&Liquid::drawPlants);
    updateMain();
    followCamera();
    destroyInactive(INACTIVE_IN_VIEW);
    return 1;
}

s32 Liquid::createPoison()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    init();
    waves.setup(texture, LiquidSurface::TYPE_POISON);
    u32 playerID = Game::localPlayerID;
    depth = FX32(8);
    Stage::liquidPosition[playerID] = position.y - depth;
    Stage::lastLiquidPosition[playerID] = position.y - depth;
    Stage::liquidType[(s8)playerID] = LIQUID_POISON;
    alpha = 24;
    setRenderFunction(&Liquid::drawSurface);
    updateMain();
    followCamera();
    destroyInactive(INACTIVE_IN_VIEW);
    return 1;
}

s32 Liquid::createLava()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    init();
    waves.setup(texture, LiquidSurface::TYPE_LAVA);
    if (Stage::spawningEvents != 0)
        setState(STATE_EVENTS);
    else
        setState(STATE_RISES);
    topWait = settings >> SETTING_TOP_WAIT_SHIFT & 0xF;
    topWait *= 10;
    u32 playerID = Game::localPlayerID;
    depth = FX32(3);
    Stage::liquidPosition[playerID] = position.y - depth;
    Stage::lastLiquidPosition[playerID] = position.y - depth;
    Stage::liquidType[(s8)playerID] = LIQUID_LAVA;
    alpha = OPAQUE;
    setRenderFunction(&Liquid::drawSurface);
    updateMain();
    followCamera();
    destroyInactive(INACTIVE_IN_VIEW);
    if (Game::checkpointCollected && speed != 0 && Stage::spawningEvents == 0) {
        playerID = Game::localPlayerID;
        offset = -(Stage::cameraY[playerID] + Stage::cameraHeight[playerID]);   // it begins below the picture
        offset -= position.y;
    }
    return 1;
}

s32 Liquid::createWater()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    init();
    waves.setup(texture, LiquidSurface::TYPE_WATER);
    tideStep = TIDE_STARTS;
    tideTime = TIDE_START_FRAMES;
    tideSpeed = getSpeed(settings);
    s8 playerID = Game::localPlayerID;
    Stage::liquidType[playerID] = LIQUID_WATER;
    if (!Game::vsMode)
        Stage::stageLayout->startWaves(playerID);
    alpha = settings >> SETTING_ALPHA_SHIFT & 0xFF;
    Stage::waterAlpha = alpha;
    setRenderFunction(&Liquid::drawSurface);
    updateMain();
    followCamera();
    destroyInactive(INACTIVE_IN_VIEW);
    return 1;
}

void Liquid::init()
{
    s8 playerID = Game::localPlayerID;
    position.x = Stage::scrollX[playerID][Stage::BG_TILES];
    surface.y = position.y;
    surface.z = SURFACE_Z;
    Stage::liquidPosition[Game::localPlayerID] = surface.y;
    Stage::lastLiquidPosition[Game::localPlayerID] = surface.y;
    setsPosition = true;
    bubbleEmitterID = 0;
    steamEmitterID = 0;
    depth = 0;
    lastScrollX = 0;
    left = Stage::cameraX[playerID];
    textureX = 0;
    direction = 0;
    waitTimer = 0;
    topWait = 0;
    lastCameraX = Stage::cameraX[playerID];
    if (settings & SETTING_TIDE)
        setState(STATE_TIDE);
    else if (Stage::spawningEvents != 0)
        setState(STATE_EVENTS);
    else
        setState(STATE_RISES);
    speed = getSpeed(settings);
    offset = 0;
    collisionType = COLLISION_UNK1;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    height = (settings & SETTING_HEIGHT) << 8;
    doneEvents = 0;
    startEvents = Stage::spawningEvents;
}

s32 Liquid::onCreate()
{
    s32 count = getActorCount(id);
    if (count >= 2)
        return 0;
    forceRender = true;
    forceUpdate = true;
    switch (id) {
    case OBJECT_WATER:
        return createWater();
    case OBJECT_LAVA:
        return createLava();
    case OBJECT_POISON:
        return createPoison();
    case OBJECT_JUNGLE:
        return createJungle();
    }
    return 1;
}

bool Liquid::onPrepareResources()
{
    void* file;
    switch (id) {
    case OBJECT_WATER:
        file = FS::Cache::getFile(FILE_WATER_PICTURE);
        break;
    case OBJECT_LAVA:
        file = FS::Cache::getFile(FILE_LAVA_PICTURE);
        break;
    case OBJECT_POISON:
        file = FS::Cache::getFile(FILE_POISON_PICTURE);
        break;
    case OBJECT_JUNGLE:
        file = FS::Cache::getFile(FILE_JUNGLE_PICTURE);
        break;
    default:
        file = FS::Cache::getFile(FILE_WATER_PICTURE);
        break;
    }
    if (file == NULL)
        return false;
    NNSG3dResTex* picture = NNS_G3dGetTex(file);
    if (picture == NULL)
        return false;
    G3D::getTextureParams(picture, 0, textureParams);
    G3D::getPaletteParams(picture, 0, paletteParams);
    textureParams &= ~GX_TEXREPEAT_MASK;
    textureParams |= GX_TEXREPEAT_S;

    switch (id) {
    case OBJECT_LAVA:
        return texture.load(FS::Cache::getFile(FILE_LAVA_TEXTURES));
    case OBJECT_POISON:
        return texture.load(FS::Cache::getFile(FILE_POISON_TEXTURES));
    default:
        return texture.load(FS::Cache::getFile(FILE_WATER_TEXTURES));
    }
}

Liquid::Liquid()
{
    state = NO_STATE;
}

bool Liquid::loadPoison()
{
    FS::Cache::loadFile(FILE_POISON_PICTURE, false);
    FS::Cache::loadFile(FILE_POISON_TEXTURES, false);
    return true;
}

bool Liquid::loadJungle()
{
    FS::Cache::loadFile(FILE_JUNGLE_PICTURE, false);
    FS::Cache::loadFile(FILE_WATER_TEXTURES, false);
    return true;
}

bool Liquid::loadLava()
{
    FS::Cache::loadFile(FILE_LAVA_PICTURE, false);
    FS::Cache::loadFile(FILE_LAVA_TEXTURES, false);
    return true;
}

bool Liquid::loadWater()
{
    FS::Cache::loadFile(FILE_WATER_PICTURE, false);
    FS::Cache::loadFile(FILE_WATER_TEXTURES, false);
    return true;
}

void Liquid::drawSurface()
{
    if (alpha == 0)
        return;
    u32 playerID = Game::localPlayerID;
    Vec3 place(left - FX32(1), surface.y + FX32(2), surface.z);
    if (surface.y < FX32(-80) - (Stage::cameraY[playerID] + Stage::cameraHeight[playerID]))
        return;
    G3_LoadMtx43(&Game::viewMatrix);
    waves.draw(place, alpha);
}

#ifdef NSMB_PC
#define PLANTS_WIDTH 768                        // for the widest view (the texture repeats)
#else
#define PLANTS_WIDTH 385
#endif

// One picture, 385 x 64 pixels.
void Liquid::drawPlants()
{
    if (alpha == 0)
        return;
    u32 playerID = Game::localPlayerID;
    fx32 top = -Stage::cameraY[playerID];
    if (surface.y < top - Stage::cameraHeight[playerID] || surface.y - FX32(64) > top)
        return;
    fx32 x = left - FX32(1);
    fx32 textureLeft = (x + textureX) & 0x1FF000;
    fx32 textureRight = textureLeft + FX32(PLANTS_WIDTH);
    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(x, surface.y, surface.z);
    G3_Scale(FX32(128), FX32(128), FX32(1));
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, 0, GX_CULL_BACK, 0, OPAQUE, 0);
    G3_TexImageParam(textureParams);
    G3_TexPlttBase(paletteParams);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(textureLeft, 0);
    G3_Vtx10(0, 0, 0);
    G3_TexCoord(textureLeft, FX32(64));
    G3_VtxXY(0, FX32(-0.5));
    G3_TexCoord(textureRight, FX32(64));
    G3_VtxXY(FX32(PLANTS_WIDTH / 128.0), FX32(-0.5));
    G3_TexCoord(textureRight, 0);
    G3_VtxXY(FX32(PLANTS_WIDTH / 128.0), 0);
    G3_End();
}

void Liquid::callRenderFunction()
{
    (this->*renderFunction)();
}

bool Liquid::setRenderFunction(RenderFunction function)
{
    renderFunction = function;
    return true;
}

Object* Liquid::constructPoison()
{
    return new Liquid;
}

Object* Liquid::constructJungle()
{
    return new Liquid;
}

Object* Liquid::constructLava()
{
    return new Liquid;
}

Object* Liquid::constructWater()
{
    return new Liquid;
}
