// ov010
#include "Actors/ScreenEffect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Graphics/Texture.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

u16 ScreenEffect::count;

enum ScreenEffectFile {
    FILE_CLOUD = 0x6E7,
    FILE_HAZE = 0x6E8,
    FILE_SEA_A = 0x6E9,
    FILE_SEA_B = 0x6EA,
    FILE_SNOW_A = 0x6EB,
    FILE_SNOW_B = 0x6EC,
    FILE_SNOW_C = 0x6ED,
    FILE_SPARK_A = 0x6EE,
    FILE_SPARK_B = 0x6EF,
    FILE_SPARK_C = 0x6F0,
    FILE_THUNDERCLOUD_A = 0x6F1,
    FILE_THUNDERCLOUD_B = 0x6F2,
    FILE_TREE_A = 0x6F3,
    FILE_TREE_B = 0x6F4
};

enum {
    OBJECT_HAZE = 0x11F,
    OBJECT_CLOUD = 0x120,
    OBJECT_SEA_A = 0x121,
    OBJECT_SEA_B = 0x122,
    OBJECT_SNOW_A = 0x123,
    OBJECT_SNOW_B = 0x124,
    OBJECT_SNOW_C = 0x125,
    OBJECT_SPARK_A = 0x126,
    OBJECT_SPARK_B = 0x127,
    OBJECT_SPARK_C = 0x128,
    OBJECT_TREE_A = 0x129,
    OBJECT_TREE_B = 0x12A,
    OBJECT_THUNDERCLOUD_A = 0x12B,
    OBJECT_THUNDERCLOUD_B = 0x12C
};

#define SCREEN_HEIGHT FX32(192)
#define FRONT_Z FX32(1007)                  // the first one's; the next ones are behind it
#define WRAP_WIDTH FX32(256)                // a stage that goes around has to be this wide to show on both sides

ScreenEffect::StateFunction ScreenEffect::updateFunctions[KIND_COUNT] = {
    &ScreenEffect::updateSway, &ScreenEffect::updateSway, &ScreenEffect::updateSway, &ScreenEffect::updateSway,
    &ScreenEffect::updateSway, &ScreenEffect::updateSway, &ScreenEffect::updateSway, &ScreenEffect::updateSway,
    &ScreenEffect::updateSway, &ScreenEffect::updateSway, &ScreenEffect::keepStill, &ScreenEffect::keepStill,
    &ScreenEffect::keepStill, &ScreenEffect::keepStill
};

const ActorProfile ScreenEffect::snowCProfile = { ScreenEffect::constructSnowC, OBJECT_SNOW_C, 0x13E, ScreenEffect::loadSnowC };
const ActorProfile ScreenEffect::sparkBProfile = { ScreenEffect::constructSparkB, OBJECT_SPARK_B, 0x140, ScreenEffect::loadSparkB };
const s32 ScreenEffect::polygonIDs[3] = { 10, 11, 12 };       // the game also uses a fourth: what stands behind them
const ActorProfile ScreenEffect::treeAProfile = { ScreenEffect::constructTreeA, OBJECT_TREE_A, 0x142, ScreenEffect::loadTreeA };
const ActorProfile ScreenEffect::treeBProfile = { ScreenEffect::constructTreeB, OBJECT_TREE_B, 0x143, ScreenEffect::loadTreeB };
const ActorProfile ScreenEffect::thundercloudAProfile = { ScreenEffect::constructThundercloudA, OBJECT_THUNDERCLOUD_A, 0x144, ScreenEffect::loadThundercloudA };
const ActorProfile ScreenEffect::snowBProfile = { ScreenEffect::constructSnowB, OBJECT_SNOW_B, 0x13D, ScreenEffect::loadSnowB };
const ActorProfile ScreenEffect::thundercloudBProfile = { ScreenEffect::constructThundercloudB, OBJECT_THUNDERCLOUD_B, 0x145, ScreenEffect::loadThundercloudB };
const ActorProfile ScreenEffect::hazeProfile = { ScreenEffect::constructHaze, OBJECT_HAZE, 0x138, ScreenEffect::loadHaze };
const ActorProfile ScreenEffect::seaAProfile = { ScreenEffect::constructSeaA, OBJECT_SEA_A, 0x13A, ScreenEffect::loadSeaA };
const ActorProfile ScreenEffect::seaBProfile = { ScreenEffect::constructSeaB, OBJECT_SEA_B, 0x13B, ScreenEffect::loadSeaB };
const ActorProfile ScreenEffect::sparkCProfile = { ScreenEffect::constructSparkC, OBJECT_SPARK_C, 0x141, ScreenEffect::loadSparkC };
const ActorProfile ScreenEffect::snowAProfile = { ScreenEffect::constructSnowA, OBJECT_SNOW_A, 0x13C, ScreenEffect::loadSnowA };
const ActorProfile ScreenEffect::sparkAProfile = { ScreenEffect::constructSparkA, OBJECT_SPARK_A, 0x13F, ScreenEffect::loadSparkA };
const ActorProfile ScreenEffect::cloudProfile = { ScreenEffect::constructCloud, OBJECT_CLOUD, 0x139, ScreenEffect::loadCloud };
const fx16 ScreenEffect::pieceWidths[KIND_COUNT] = {
    FX16(0.25), FX16(0.25), FX16(0.5), FX16(0.5), FX16(0.5), FX16(0.5), FX16(0.5), FX16(0.5),
    FX16(1), FX16(1), FX16(1), FX16(1), FX16(1), FX16(1)
};
const s16 ScreenEffect::rows[KIND_COUNT] = { 7, 7, 7, 5, 5, 5, 4, 4, 1, 1, 4, 4, 4, 4 };
const fx16 ScreenEffect::pieceHeights[KIND_COUNT] = {
    FX16(0.25), FX16(0.25), FX16(0.25), FX16(0.5), FX16(0.5), FX16(0.5), FX16(1), FX16(1),
    FX16(0.5), FX16(0.5), FX16(1), FX16(1), FX16(1), FX16(1)
};
const s16 ScreenEffect::columns[KIND_COUNT] = { 7, 7, 5, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4 };
const u16 ScreenEffect::alphas[KIND_COUNT] = { 22, 22, 25, 25, 25, 30, 30, 30, 30, 30, 30, 30, 30, 30 };

bool ScreenEffect::preUpdate()
{
    if (destroyInactive(INACTIVE_IN_VIEW) == true)
        return false;
    return StageEntity::preUpdate();
}

s32 ScreenEffect::onRender()
{
    followCameraX();
    followCameraY();
    Vec3 place;
    place.x = origin.x;
    place.y = origin.y;
    if (Stage::hasSetting(STAGE_WRAP_AROUND) && Game::scrollingWrapX >= WRAP_WIDTH)
        StageActor::wrapPosition(place, NULL, true);
    if (((Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY) == 0 && !Stage::paused) || (Stage::busyFlags & Stage::BUSY_OPENING))
        updateTexture();

    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(place.x + drawOffset.x, place.y + drawOffset.y, origin.z);
    G3_Scale(FX32(256), FX32(256), FX32(256));
    G3_MaterialColorDiffAmb(0x7FFF, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, polygonID, alpha, GX_POLYGON_ATTR_MISC_FOG);
    for (s16 y = 0; y < height; y += pieceHeight) {
        for (s16 x = 0; x < width; x += pieceWidth) {
            fx16 right = x + pieceWidth;
            fx16 top = y + pieceHeight;
            G3_TexImageParam(texImageParam);
            G3_TexPlttBase(texPlttBase);
            G3_Begin(GX_BEGIN_QUADS);
            G3_TexCoord(sway + (texCoordStart.x + texCoordOffset.x), texCoordStart.y + texCoordOffset.y);
            G3_Vtx10(x, top, 0);
            G3_TexCoord(sway + (texCoordStart.x + texCoordOffset.x), texCoordEnd.y + texCoordOffset.y);
            G3_VtxXY(x, y);
            G3_TexCoord(sway + (texCoordEnd.x + texCoordOffset.x), texCoordEnd.y + texCoordOffset.y);
            G3_VtxXY(right, y);
            G3_TexCoord(sway + (texCoordEnd.x + texCoordOffset.x), texCoordStart.y + texCoordOffset.y);
            G3_VtxXY(right, top);
            G3_End();
        }
    }
    return 1;
}

bool ScreenEffect::updateMain()
{
    if (isSea()) {
        Stage::lastLiquidPosition[Game::localPlayerID] = 0;
        Stage::liquidPosition[Game::localPlayerID] = 0;
    }
    return true;
}

void ScreenEffect::updateTexture()
{
    texCoordStart.x += speed.x;
    fx32 repeatX = pieceWidth << 8;
    if (isSea())
        repeatX <<= 1;
    if (isHalfAsWide())
        repeatX >>= 1;
    if (texCoordStart.x >= repeatX)
        texCoordStart.x -= repeatX;
    if (texCoordStart.x <= -repeatX)
        texCoordStart.x += repeatX;

    texCoordStart.y -= speed.y;
    fx32 repeatY = pieceHeight << 8;
    if (isSea())
        repeatY <<= 1;
    // Unlike above, but it doesn't show.
    if (texCoordStart.y <= repeatY)
        texCoordStart.y += repeatY;
    if (texCoordStart.y >= -repeatY)
        texCoordStart.y -= repeatY;

    (this->*updateFunctions[kind])();

    if (isSea()) {
        texCoordEnd.x = texCoordStart.x + (pieceWidth << 9);
        texCoordEnd.y = texCoordStart.y + (pieceHeight << 9);
        return;
    }
    if (isHalfAsWide())
        texCoordEnd.x = texCoordStart.x + (pieceWidth << 7);
    else
        texCoordEnd.x = texCoordStart.x + (pieceWidth << 8);
    texCoordEnd.y = texCoordStart.y + (pieceHeight << 8);
}

void ScreenEffect::updateSway()
{
    sway = FX_Mul(swayWidth, FX_Sin(swayAngle));
    swayAngle += swaySpeed;
}

void ScreenEffect::keepStill()
{
}

void ScreenEffect::followCameraY()
{
    s8 playerID = Game::localPlayerID;
    position.y = FX_Mul(-Stage::cameraY[playerID], cameraFactor.y);
    fx32 step = pieceHeight << 8;
    fx32 distance = -(Stage::cameraY[playerID] + (position.y + cameraSteps.y));
    if (distance >= step)
        cameraSteps.y += step;
    else if (distance <= -step)
        cameraSteps.y -= step;
    position.y += cameraSteps.y;
    origin.y = position.y - step;
    origin.y -= SCREEN_HEIGHT;
    if (kind == KIND_CLOUD)
        origin.y -= SCREEN_HEIGHT;
}

void ScreenEffect::followCameraX()
{
    s8 playerID = Game::localPlayerID;
    position.x = FX_Mul(Stage::cameraX[playerID], cameraFactor.x);
    fx32 step = pieceWidth << 8;
    fx32 distance = Stage::cameraX[playerID] - (position.x + cameraSteps.x);
    if (distance >= step)
        cameraSteps.x += step;
    else if (distance <= -step)
        cameraSteps.x -= step;
    position.x += cameraSteps.x;
    origin.x = position.x - step;
}

s32 ScreenEffect::onCreate()
{
    u32 bits = settings;
    u32 playerID = Game::localPlayerID;
    viewID = StageView::getAt(position);
    if (!isInActiveView())
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    forceRender = true;
    drawOffset.y = 0;
    drawOffset.x = 0;

    switch (id) {
    default:
    case OBJECT_HAZE:
        kind = KIND_HAZE;
        readLargeOffset(bits);
        break;
    case OBJECT_CLOUD:
        kind = KIND_CLOUD;
        readLargeOffset(bits);
        break;
    case OBJECT_SEA_A:
        if (!Game::vsMode)
            Stage::stageLayout->startWaves(playerID);
        kind = KIND_SEA_A;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SEA_B:
        kind = KIND_SEA_B;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SNOW_A:
        kind = KIND_SNOW_A;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SNOW_B:
        kind = KIND_SNOW_B;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SNOW_C:
        kind = KIND_SNOW_C;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SPARK_A:
        kind = KIND_SPARK_A;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SPARK_B:
        kind = KIND_SPARK_B;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_SPARK_C:
        kind = KIND_SPARK_C;
        readOffset(bits);
        readSway(bits);
        break;
    case OBJECT_TREE_A:
        kind = KIND_TREE_A;
        readLargeOffset(bits);
        readSway(bits);
        drawOffset.y = texCoordOffset.y;
        drawOffset.x = texCoordOffset.x;
        texCoordOffset.y = 0;
        texCoordOffset.x = 0;
        break;
    case OBJECT_TREE_B:
        kind = KIND_TREE_B;
        readLargeOffset(bits);
        readSway(bits);
        drawOffset.y = texCoordOffset.y;
        drawOffset.x = texCoordOffset.x;
        texCoordOffset.y = 0;
        texCoordOffset.x = 0;
        break;
    case OBJECT_THUNDERCLOUD_A:
        kind = KIND_THUNDERCLOUD;
        readLargeOffset(bits);
        break;
    case OBJECT_THUNDERCLOUD_B:
        kind = KIND_THUNDERCLOUD;
        readLargeOffset(bits);
        break;
    }

    u16 number = count;
    speed.y = (bits & SETTING_SPEED_Y) << 9;
    if (bits & SETTING_DOWNWARD)
        speed.y *= -1;
    speed.x = (bits & SETTING_SPEED_X) << 5;
    if (bits & SETTING_LEFTWARD)
        speed.x *= -1;
    cameraFactor.y = bits & SETTING_FOLLOW_Y;
    cameraFactor.y += FX32(0.5);
    cameraFactor.y -= FX32(1);
    cameraFactor.y *= -1;
    cameraFactor.x = (bits & SETTING_FOLLOW_X) >> 4;
    cameraFactor.x += FX32(0.5);
    cameraFactor.x -= FX32(1);
    cameraFactor.x *= -1;

    pieceWidth = pieceWidths[kind];
    pieceHeight = pieceHeights[kind];
    width = pieceWidth * columns[kind];
    height = pieceHeight * rows[kind];
    position.x = FX_Mul(Stage::cameraX[playerID], cameraFactor.x);
    position.y = FX_Mul(-Stage::cameraY[playerID], cameraFactor.y);
    origin.z = FRONT_Z;
    origin.z -= number << 12;
    cameraSteps.x = 0;
    cameraSteps.y = 0;
    texCoordStart.x = 0;
    texCoordStart.y = 0;
    texCoordEnd.x = pieceWidth << 8;
    texCoordEnd.y = pieceHeight << 8;
    if (isSea()) {
        Stage::lastLiquidPosition[Game::localPlayerID] = 0;
        Stage::liquidPosition[Game::localPlayerID] = 0;
        texCoordEnd.x <<= 1;
        texCoordEnd.y <<= 1;
    }
    if (isHalfAsWide())
        texCoordEnd.x >>= 1;
    swayAngle = (bits & SETTING_SWAY_START) >> 16;
    sway = 0;
    polygonID = polygonIDs[number & 3];
    alpha = alphas[kind];
    if (kind >= KIND_CLOUD)
        alpha = bits >> SETTING_ALPHA_SHIFT & 0x1F;
    count = number + 1;

    fx32 stepX = pieceWidth << 8;
    while (MATH_ABS(Stage::cameraX[playerID] - position.x) >= stepX)
        followCameraX();
    fx32 stepY = pieceHeight << 8;
    while (MATH_ABS(-(Stage::cameraY[playerID] + position.y)) >= stepY)
        followCameraY();
    return 1;
}

void ScreenEffect::readLargeOffset(u32 settings)
{
    texCoordOffset.y = (settings & SETTING_OFFSET_Y) << 2;
    texCoordOffset.x = settings & SETTING_OFFSET_X;
}

void ScreenEffect::readOffset(u32 settings)
{
    texCoordOffset.y = settings & SETTING_OFFSET_Y;
    texCoordOffset.x = (settings & SETTING_OFFSET_X) >> 2;
}

void ScreenEffect::readSway(u32 settings)
{
    swaySpeed = (settings & SETTING_SWAY_SPEED) >> 12;
    swayWidth = (settings & SETTING_SWAY_WIDTH) >> 12;
}

bool ScreenEffect::onPrepareResources()
{
    void* file = NULL;
    switch (id) {
    case OBJECT_HAZE:
        file = FS::Cache::getFile(FILE_HAZE);
        break;
    case OBJECT_CLOUD:
        file = FS::Cache::getFile(FILE_CLOUD);
        break;
    case OBJECT_SEA_A:
        file = FS::Cache::getFile(FILE_SEA_A);
        break;
    case OBJECT_SEA_B:
        file = FS::Cache::getFile(FILE_SEA_B);
        break;
    case OBJECT_SNOW_A:
        file = FS::Cache::getFile(FILE_SNOW_A);
        break;
    case OBJECT_SNOW_B:
        file = FS::Cache::getFile(FILE_SNOW_B);
        break;
    case OBJECT_SNOW_C:
        file = FS::Cache::getFile(FILE_SNOW_C);
        break;
    case OBJECT_SPARK_A:
        file = FS::Cache::getFile(FILE_SPARK_A);
        break;
    case OBJECT_SPARK_B:
        file = FS::Cache::getFile(FILE_SPARK_B);
        break;
    case OBJECT_SPARK_C:
        file = FS::Cache::getFile(FILE_SPARK_C);
        break;
    case OBJECT_TREE_A:
        file = FS::Cache::getFile(FILE_TREE_A);
        break;
    case OBJECT_TREE_B:
        file = FS::Cache::getFile(FILE_TREE_B);
        break;
    case OBJECT_THUNDERCLOUD_A:
        file = FS::Cache::getFile(FILE_THUNDERCLOUD_A);
        break;
    case OBJECT_THUNDERCLOUD_B:
        file = FS::Cache::getFile(FILE_THUNDERCLOUD_B);
        break;
    }
    if (file == NULL)
        return false;
    NNSG3dResTex* texture = NNS_G3dGetTex(file);
    if (texture == NULL)
        return false;
    G3D::getTextureParams(texture, 0, texImageParam);
    G3D::getPaletteParams(texture, 0, texPlttBase);
    texImageParam &= ~0xF0000;
    texImageParam |= 0x20000;               // it repeats itself in both directions
    texImageParam |= 0x10000;
    return true;
}

ScreenEffect::ScreenEffect()
{
}

bool ScreenEffect::loadThundercloudB()
{
    FS::Cache::loadFile(FILE_THUNDERCLOUD_B, false);
    return true;
}

bool ScreenEffect::loadThundercloudA()
{
    FS::Cache::loadFile(FILE_THUNDERCLOUD_A, false);
    return true;
}

bool ScreenEffect::loadTreeB()
{
    FS::Cache::loadFile(FILE_TREE_B, false);
    return true;
}

bool ScreenEffect::loadTreeA()
{
    FS::Cache::loadFile(FILE_TREE_A, false);
    return true;
}

bool ScreenEffect::loadSparkC()
{
    FS::Cache::loadFile(FILE_SPARK_C, false);
    return true;
}

bool ScreenEffect::loadSparkB()
{
    FS::Cache::loadFile(FILE_SPARK_B, false);
    return true;
}

bool ScreenEffect::loadSparkA()
{
    FS::Cache::loadFile(FILE_SPARK_A, false);
    return true;
}

bool ScreenEffect::loadSnowC()
{
    FS::Cache::loadFile(FILE_SNOW_C, false);
    return true;
}

bool ScreenEffect::loadSnowB()
{
    FS::Cache::loadFile(FILE_SNOW_B, false);
    return true;
}

bool ScreenEffect::loadSnowA()
{
    FS::Cache::loadFile(FILE_SNOW_A, false);
    return true;
}

bool ScreenEffect::loadSeaB()
{
    FS::Cache::loadFile(FILE_SEA_B, false);
    return true;
}

bool ScreenEffect::loadSeaA()
{
    FS::Cache::loadFile(FILE_SEA_A, false);
    return true;
}

bool ScreenEffect::loadCloud()
{
    FS::Cache::loadFile(FILE_CLOUD, false);
    return true;
}

bool ScreenEffect::loadHaze()
{
    FS::Cache::loadFile(FILE_HAZE, false);
    return true;
}

Object* ScreenEffect::constructThundercloudB()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructThundercloudA()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructTreeB()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructTreeA()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSparkC()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSparkB()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSparkA()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSnowC()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSnowB()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSnowA()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSeaB()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructSeaA()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructCloud()
{
    return new ScreenEffect;
}

Object* ScreenEffect::constructHaze()
{
    return new ScreenEffect;
}
