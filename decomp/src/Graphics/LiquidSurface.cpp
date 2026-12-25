// ov054
#include "Graphics/LiquidSurface.hpp"
#include "Game/Game.hpp"
#include "Game/StageActor.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#ifdef NSMB_PC
#include "Game/Stage.hpp"
#include "PC/View.hpp"
#endif

#define COLUMN_WIDTH FX32(2)
#define COLUMN_SHIFT 13
#define DEPTH FX32(480)                         // how far down the picture goes
#ifdef NSMB_PC
#define VERTEX_SHIFT 7                          // a wide view's end is out of reach in units of 64 pixels
#else
#define VERTEX_SHIFT 6
#endif
#define VERTEX_SCALE FX32(1 << VERTEX_SHIFT)
#define VERTEX(pixels) ((fx16)((pixels) >> VERTEX_SHIFT))

#define POLYGON_ID 4
#define HIGHEST FX32(64)
#define LOWEST FX32(0.5)                        // lower waves aren't seen

#define RIPPLE_FRAMES 96

const u16 Ripple::speeds[3] = { 0x1000, 0x800, 0xAAA };

const fx32 LiquidSurface::rippleStrengths[STRENGTH_COUNT] = { FX32(8), FX32(16), FX32(32), FX32(64) };

const LiquidSurface::WaveSettings LiquidSurface::waveSettings[TYPE_COUNT] = {
    { 0x444, 0x842, FX32(0.8125), 0x888, FX32(0.8125), 0x1084, 0x6EE, -0x9CE, FX32(1), 4, 0 },
    { 0x4D4, 0x9D8, FX32(1.9375), 0x9A9, FX32(1.625), 0x13B1, 0x26A, -0x276, FX32(0.75), 6, 1 },
    { 0x400, 0x787, FX32(1.5625), 0x800, FX32(1.5625), 0xF0F, 0x280, -0x34B, FX32(1), 4, 2 }
};

static inline fx32 roundToPixel(fx32 height)
{
    return (height + FX32(0.5)) & ~0xFFF;
}

void LiquidMesh::draw(const Vec3& position, u32 alpha, fx16 textureScale)
{
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(VERTEX_SCALE, VERTEX_SCALE, VERTEX_SCALE);
    TextureHelper::setDefaultColor();
    G3_PolygonAttr(0, 0, GX_CULL_BACK, POLYGON_ID, alpha, 0);
    TextureHelper::setTextureIndentity();
    TextureHelper::bindTexture(info);
    G3_Begin(GX_BEGIN_QUAD_STRIP);

    fx32 height = roundToPixel(heights[0]);
    fx32 textureHeight = height + DEPTH;
    G3_TexCoord(0, 0);
    G3_Vtx(0, VERTEX(height), 0);
    G3_TexCoord(0, FX_Mul(textureHeight, textureScale));
    G3_VtxXY(0, VERTEX(-DEPTH));
#ifdef NSMB_PC
    // To the view's right side; it starts up to 16 pixels left of it, and moves on with the picture between two frames.
    fx32 width = PC_viewWidth();
    if (width < Stage::cameraWidth[Game::localPlayerID])
        width = Stage::cameraWidth[Game::localPlayerID];
    s32 columns = (width + FX32(48)) >> COLUMN_SHIFT;
    if (columns < 224)
        columns = 224;
    if (columns > COLUMN_COUNT)
        columns = COLUMN_COUNT;
    for (s32 i = 1; i < columns; i++) {
#else
    for (s32 i = 1; i < COLUMN_COUNT; i++) {
#endif
        height = roundToPixel(heights[i]);
        textureHeight = height + DEPTH;
        G3_TexCoord(i * COLUMN_WIDTH, 0);
        G3_VtxXY(VERTEX(i * COLUMN_WIDTH), VERTEX(height));
        G3_TexCoord(i * COLUMN_WIDTH, FX_Mul(textureHeight, textureScale));
        G3_VtxXY(VERTEX(i * COLUMN_WIDTH), VERTEX(-DEPTH));
    }
    G3_End();
}

void LiquidMesh::animate()
{
    timer--;
    if (timer != 0)
        return;
    timer = delay;
    const u32* next = current + 1;
    if (next == textureParams + TEXTURE_COUNT)
        next = textureParams;
    current = next;
    info.textureParams = *next;
}

void LiquidMesh::setup(Texture& texture, u8 newDelay)
{
    delay = newDelay;
    loadTextures(texture);
    current = textureParams;
    info.textureParams = *current;
    timer = newDelay;
}

void LiquidMesh::loadTextures(Texture& texture)
{
    for (u32 i = 0; i < TEXTURE_COUNT; i++)
        textureParams[i] = TextureHelper::getTextureParams(texture, i) | GX_TEXREPEAT_S;
    info.paletteParams = TextureHelper::getPaletteParams(texture, 0);
}

void LiquidSurface::addRipple(fx32 x, u32 strengthID)
{
    if (strengthID >= STRENGTH_COUNT)
        return;
    u32 i = nextRipple & (RIPPLE_COUNT - 1);
    ripples[i].start(x, rippleStrengths[strengthID]);
    nextRipple = i + 1;
}

void LiquidSurface::draw(const Vec3& position, u32 alpha)
{
    Vec3 place(position.x & ~0xFFFF, position.y, position.z);   // a texture's edge: it moves with the stage
    Vec3 wrapped(place);
    StageActor::wrapPosition(wrapped, NULL, true);
    if (Game::wrapType == 1)
        wrapped.x = FX32(-16);
    updateHeights(place, wrapped);
    limitHeights();
#ifdef NSMB_PC
    // (its first column goes on by 16 pixels at a time: another part of it then, that moves with the level)
    PC_tag3D(PC_owner, place.x >> 16);
    PC_tagHeld = true;
    mesh.draw(wrapped, alpha, settings->textureScale);
    PC_tagHeld = false;
#else
    mesh.draw(wrapped, alpha, settings->textureScale);
#endif
}

void LiquidSurface::updateHeights(const Vec3& position, const Vec3& wrapped)
{
    MI_CpuClear32(mesh.heights, sizeof(mesh.heights));
    addWaves(wrapped.x + offset);
    for (s32 i = 0; i < RIPPLE_COUNT; i++) {
        const Ripple& ripple = ripples[i];
        if (ripple.isResting())
            continue;
        Vec3 middle(ripple.x, position.y, position.z);
        StageActor::wrapPosition(middle, NULL, true);
        middle.x -= wrapped.x;
        s32 column = middle.x >> COLUMN_SHIFT;
        addToColumn(column, ripple.getHeight(0));
        for (s32 distance = 1; distance < Ripple::HEIGHT_COUNT; distance++) {
            fx32 height = ripple.getHeight(distance);
            addToColumn(column + distance, height);
            addToColumn(column - distance, height);
        }
    }
}

void LiquidSurface::update()
{
    phaseA -= settings->speedA;
    phaseB -= settings->speedB;
    mesh.animate();
    for (s32 i = 0; i < RIPPLE_COUNT; i++)
        ripples[i].update();
}

void LiquidSurface::setup(Texture& texture, u32 type)
{
    if (type >= TYPE_COUNT)
        OS_Terminate();
    settings = &waveSettings[type];
    offset = 0;
    mesh.setup(texture, settings->textureDelay);
    u8 speedID = settings->rippleSpeedID;
    for (s32 i = 0; i < RIPPLE_COUNT; i++)
        ripples[i].init(speedID);
    phaseA = 0;
    phaseB = 0;
    nextRipple = 0;
}

void LiquidSurface::limitHeights()
{
    for (s32 i = 0; i < LiquidMesh::COLUMN_COUNT; i++) {
        fx32 height = mesh.heights[i];
        if (height > HIGHEST)
            mesh.heights[i] = HIGHEST;
        else if (height < -HIGHEST)
            mesh.heights[i] = -HIGHEST;
        else if (height <= LOWEST && height >= -LOWEST)
            mesh.heights[i] = 0;
    }
}

void LiquidSurface::addWaves(fx32 x)
{
    u16 angle = phaseA + (u16)FX_Mul(x, settings->frequencyA);
    for (s32 i = 0; i < LiquidMesh::COLUMN_COUNT; i++) {
        mesh.heights[i] += FX_Mul(FX_Sin(angle), settings->heightA);
        angle += settings->stepA;
    }
    angle = phaseB + (u16)FX_Mul(x, settings->frequencyB);
    for (s32 i = 0; i < LiquidMesh::COLUMN_COUNT; i++) {
        mesh.heights[i] += FX_Mul(FX_Sin(angle), settings->heightB);
        angle += settings->stepB;
    }
}

void Ripple::start(fx32 newX, fx32 newStrength)
{
    MI_CpuClear32(heights, sizeof(heights));
    updateFunction = &Ripple::spread;
    x = newX;
    strength = newStrength;
    angle = angleStep;
    timer = RIPPLE_FRAMES;
    head = 0;
    addHeight();
}

void Ripple::update()
{
    (this->*updateFunction)();
}

void Ripple::init(u32 speedID)
{
    angleStep = speeds[speedID];
    updateFunction = &Ripple::rest;
}

void Ripple::spread()
{
    timer--;
    if (timer == 0) {
        updateFunction = &Ripple::rest;
        return;
    }
    strength -= strength >> 3;
    angle += angleStep;
    addHeight();
}

void Ripple::rest()
{
}

void Ripple::addHeight()
{
    s32 i = head & (HEIGHT_COUNT - 1);
    heights[i] = FX_Mul(FX_Sin(angle), strength);
    head = (i + 1) & (HEIGHT_COUNT - 1);
    fade();
}

void Ripple::fade()
{
    for (s32 i = 0; i < HEIGHT_COUNT; i++)
        heights[i] -= heights[i] >> 4;
}
