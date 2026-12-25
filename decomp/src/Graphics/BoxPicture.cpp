// ov010
#include "Graphics/BoxPicture.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

#define TILE FX32(16)
#define BOX_SCALE FX32(64)
#define TO_VERTEX(y) ((fx16)((y) >> 6))
#define TEXPARAM_REPEAT 0x30000

const u32 BoxPicture::fileIDs[TEXTURE_COUNT] = { 0xC7130618, 0xC7020557, 0xC7030558, 0xC7000555, 0xC7010556 };

void BoxPicture::render(const Vec3& position)
{
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(BOX_SCALE, BOX_SCALE, BOX_SCALE);
    TextureHelper::setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 31, 0);
    TextureHelper::setTextureIndentity();
    renderCorners();
    u8 x = tilesX;
    if (x != 0)
        renderTopAndBottom();
    u8 y = tilesY;
    if (y != 0)
        renderSides();
    if (x != 0 && y != 0)
        renderInside();
    u8 sides = spikeSides;
    if (sides & SPIKES_ABOVE)
        renderSpikesAbove();
    if (sides & SPIKES_BELOW)
        renderSpikesBelow();
    if (sides & SPIKES_RIGHT)
        renderSpikesRight();
    if (sides & SPIKES_LEFT)
        renderSpikesLeft();
}

void BoxPicture::setup(u32 tilesX_, u32 tilesY_, u32 spikeSides_)
{
    tilesX = tilesX_;
    tilesY = tilesY_;
    spikeSides = spikeSides_;
    setSizes(tilesX_, tilesY_);
    setLines(tilesX_, tilesY_);
    setupTextures();
}

void BoxPicture::renderSpikesLeft()
{
    renderPart(spikes[2], 0, spikesHeight, TILE, TO_VERTEX(linesY[1]), TO_VERTEX(linesY[4]), linesX[0], linesX[1]);
}

void BoxPicture::renderSpikesRight()
{
    renderPart(spikes[3], 0, spikesHeight, TILE, TO_VERTEX(linesY[1]), TO_VERTEX(linesY[4]), linesX[4], linesX[5]);
}

void BoxPicture::renderSpikesBelow()
{
    renderPart(spikes[0], 0, TILE, spikesWidth, TO_VERTEX(linesY[4]), TO_VERTEX(linesY[5]), linesX[1], linesX[4]);
}

void BoxPicture::renderSpikesAbove()
{
    renderPart(spikes[1], 0, TILE, spikesWidth, TO_VERTEX(linesY[0]), TO_VERTEX(linesY[1]), linesX[1], linesX[4]);
}

void BoxPicture::renderInside()
{
    renderPart(parts[INSIDE], 0, innerHeight, innerWidth, TO_VERTEX(linesY[2]), TO_VERTEX(linesY[3]), linesX[2], linesX[3]);
}

void BoxPicture::renderSides()
{
    fx16 top = TO_VERTEX(linesY[2]);
    fx16 bottom = TO_VERTEX(linesY[3]);
    fx32 height = innerHeight;
    renderPart(parts[LEFT], 0, height, TILE, top, bottom, linesX[1], linesX[2]);
    renderPart(parts[RIGHT], 0, height, TILE, top, bottom, linesX[3], linesX[4]);
}

void BoxPicture::renderTopAndBottom()
{
    fx32 width = innerWidth;
    renderPart(parts[TOP], TILE / 2, TILE, width, TO_VERTEX(linesY[1]), TO_VERTEX(linesY[2]), linesX[2], linesX[3]);
    renderPart(parts[BOTTOM], 0, TILE / 2, width, TO_VERTEX(linesY[3]), TO_VERTEX(linesY[4]), linesX[2], linesX[3]);
}

void BoxPicture::renderCorners()
{
    fx16 top = TO_VERTEX(linesY[1]);
    fx16 bottom = TO_VERTEX(linesY[2]);

    // The first vertex sets the depth for all that follow.
    TextureHelper::bindTexture(parts[TOP_LEFT]);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, TILE / 2);
    G3_Vtx(linesX[1], top, 0);
    G3_TexCoord(0, TILE);
    G3_VtxXY(linesX[1], bottom);
    G3_TexCoord(TILE, TILE);
    G3_VtxXY(linesX[2], bottom);
    G3_TexCoord(TILE, TILE / 2);
    G3_VtxXY(linesX[2], top);
    G3_End();
    renderPart(parts[TOP_RIGHT], TILE / 2, TILE, TILE, top, bottom, linesX[3], linesX[4]);

    top = TO_VERTEX(linesY[3]);
    bottom = TO_VERTEX(linesY[4]);
    renderPart(parts[BOTTOM_LEFT], 0, TILE / 2, TILE, top, bottom, linesX[1], linesX[2]);
    renderPart(parts[BOTTOM_RIGHT], 0, TILE / 2, TILE, top, bottom, linesX[3], linesX[4]);
}

void BoxPicture::renderPart(const TextureInfo& texture, fx32 textureTop, fx32 textureBottom, fx32 textureRight, fx16 top,
                            fx16 bottom, fx16 left, fx16 right)
{
    TextureHelper::bindTexture(texture);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, textureTop);
    G3_VtxXY(left, top);
    G3_TexCoord(0, textureBottom);
    G3_VtxXY(left, bottom);
    G3_TexCoord(textureRight, textureBottom);
    G3_VtxXY(right, bottom);
    G3_TexCoord(textureRight, textureTop);
    G3_VtxXY(right, top);
    G3_End();
}

void BoxPicture::setLines(u32 tilesX_, u32 tilesY_)
{
    fx32 halfWidth = tilesX_ << 15;             // of the inside
    linesX[3] = halfWidth >> 6;
    linesX[2] = -halfWidth >> 6;
    linesX[4] = (halfWidth + TILE) >> 6;
    linesX[1] = -(halfWidth + TILE) >> 6;
    linesX[5] = (halfWidth + 2 * TILE) >> 6;
    linesX[0] = -(halfWidth + 2 * TILE) >> 6;

    // The corners are only half as high as their pictures.
    fx32 halfHeight = tilesY_ << 15;
    linesY[2] = halfHeight;
    linesY[3] = -halfHeight;
    linesY[1] = halfHeight + TILE / 2;
    linesY[4] = -(halfHeight + TILE / 2);
    linesY[0] = halfHeight + TILE * 3 / 2;
    linesY[5] = -(halfHeight + TILE * 3 / 2);
}

void BoxPicture::setSizes(u32 tilesX_, u32 tilesY_)
{
    innerWidth = tilesX_ << 16;
    innerHeight = tilesY_ << 16;
    spikesWidth = innerWidth + 2 * TILE;
    spikesHeight = innerHeight + TILE;
}

void BoxPicture::setupTextures()
{
    TextureInfo* info = TextureHelper::setupTextures(textures[0], parts, TEXPARAM_REPEAT, 0, PART_COUNT);
    for (Texture* texture = &textures[1]; texture < &textures[TEXTURE_COUNT]; texture++) {
        TextureHelper::setupTexture(*texture, *info, TEXPARAM_REPEAT, 0, 0);
        info++;
    }
}

bool BoxPicture::load()
{
    const u32* fileID = fileIDs;
    for (Texture* texture = textures; texture < &textures[TEXTURE_COUNT]; texture++) {
        if (!texture->load(FS::Cache::getFile(*fileID)))
            return false;
        fileID++;
    }
    return true;
}

void BoxPicture::loadFiles()
{
    for (const u32* fileID = fileIDs; fileID < &fileIDs[TEXTURE_COUNT]; fileID++)
        FS::Cache::loadFile(*fileID, false);
}
