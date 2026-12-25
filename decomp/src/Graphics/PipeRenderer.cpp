// ov010
#include "Graphics/PipeRenderer.hpp"
#include "Game/Game.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

#define TILE FX32(16)
#define TO_VERTEX(x) ((x) >> 6)         // with TextureHelper::vertexScale

enum { MINI_BROKEN_TOP = 17, MINI_BROKEN_BOTTOM };      // of loadedTextures

const u8 PipeRenderer::miniPipeExitTLTexIDs[2] = { 22, 19 };
const u8 PipeRenderer::miniPipeExitBRTexIDs[2] = { 16, 20 };
const u8 PipeRenderer::miniPipeBodyTexIDs[2] = { 21, 23 };
const u8 PipeRenderer::brokenPipeTLTexIDs[COLOR_COUNT][2] = { { 12, 14 }, { 36, 38 }, { 52, 54 } };
const u8 PipeRenderer::brokenPipeBRTexIDs[COLOR_COUNT][2] = { { 13, 15 }, { 37, 39 }, { 53, 55 } };
const u8 PipeRenderer::pipeExitBRTexIDs[COLOR_COUNT][2][2] = {
    { { 0, 1 }, { 10, 9 } }, { { 24, 25 }, { 34, 33 } }, { { 40, 41 }, { 50, 49 } }
};
const u8 PipeRenderer::pipeExitTLTexIDs[COLOR_COUNT][2][2] = {
    { { 3, 5 }, { 8, 7 } }, { { 27, 29 }, { 32, 31 } }, { { 43, 45 }, { 48, 47 } }
};
const u8 PipeRenderer::pipeBodyTexIDs[COLOR_COUNT][2][2] = {
    { { 2, 4 }, { 11, 6 } }, { { 26, 28 }, { 35, 30 } }, { { 42, 44 }, { 51, 46 } }
};
const u8 PipeRenderer::textureTiles[TEXTURE_COUNT] = {
    0, 1, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 24, 25, 26, 27, 108, 109, 110, 111, 112, 114, 115, 117,
    28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 44, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 64, 65, 66, 67
};

Vec2 PipeRenderer::noOffset(0, 0);

void PipeRenderer::render(const Vec3& position, u16 rotation)
{
    Vec3 pixel(position);
    pixel.x &= -FX32(1);
    pixel.y &= -FX32(1);
    (this->*renderFunction)(pixel, rotation);
}

void PipeRenderer::setup(fx32 length_, u32 color, u32 flags_, u32 topLeft, u32 bottomRight, u32 fromRight_)
{
    length = length_;
    if (color >= COLOR_COUNT)
        color = GREEN;
    if (topLeft >= END_TYPE_COUNT)
        topLeft = END_NONE;
    if (bottomRight >= END_TYPE_COUNT)
        bottomRight = END_NONE;
    flags = flags_ & (HORIZONTAL | MINI);
    fromRight = fromRight_;
    u32 horizontal = flags_ & HORIZONTAL;
    u32 mini = flags_ & MINI;
    if (horizontal) {
        if (topLeft == END_BROKEN)
            topLeft = END_NONE;
        if (bottomRight == END_BROKEN)
            bottomRight = END_NONE;
    }
    topLeftEnd = topLeft;
    bottomRightEnd = bottomRight;
    assignTextures(color, mini, horizontal, topLeft, bottomRight);
    if (mini)
        renderFunction = horizontal ? &PipeRenderer::renderHorizontalMini : &PipeRenderer::renderVerticalMini;
    else
        renderFunction = horizontal ? &PipeRenderer::renderHorizontal : &PipeRenderer::renderVertical;
}

static inline u32 getTextureCount()
{
    return Game::isVS() ? StageTileRenderer::PIPE_TEXTURE_COUNT : StageTileRenderer::TEXTURE_COUNT - 1;
}

bool PipeRenderer::setupTextures()
{
    TextureInfo* info = loadedTextures;
    u32 count = getTextureCount();
    for (const u8* tile = textureTiles; tile < &textureTiles[TEXTURE_COUNT]; tile++) {
        if (*tile < count) {
            const StageTileRenderer::TextureSource& source = StageTileRenderer::textureSources[*tile];
            NNSG3dResTex* texture = NNS_G3dGetTex(FS::Cache::getFile(source.fileID));
            if (!G3D::getTextureParams(texture, source.textureID, info->textureParams))
                return false;
            if (!G3D::getPaletteParams(texture, 0, info->paletteParams))
                return false;
            info->paletteParams += source.paletteOffset;
        }
        info++;
    }
    return true;
}

void PipeRenderer::loadTextures()
{
    u32 count = getTextureCount();
    for (const u8* tile = textureTiles; tile < &textureTiles[TEXTURE_COUNT]; tile++) {
        if (*tile < count)
            FS::Cache::loadFile(StageTileRenderer::textureSources[*tile].fileID, false);
    }
}

void PipeRenderer::renderHorizontal(const Vec3& position, u16 rotation)
{
    fx32 left = length;
    if (left <= 0)
        return;
    TextureHelper::beginRender(position, TextureHelper::vertexScale, rotation);

    if (fromRight) {
        TextureInfo** next = lastActiveTexture;
        Vec2 top(left >> 1, TILE);
        Vec2 bottom(left >> 1, 0);
        if (bottomRightEnd != END_NONE) {
            fx32 width = left < TILE ? left : TILE;
            bottom.x -= width;
            top.x -= width;
            Vec2 offset(TILE - width, 0);
            renderQuad(bottom, *next[-1], width, TILE, offset);
            renderQuad(top, *next[-2], width, TILE, offset);
            next -= 2;
            left -= width;
            if (left <= 0)
                return;
        }
        fx32 width = left;
        if (topLeftEnd != END_NONE)
            width -= TILE;
        top.x -= width;
        bottom.x -= width;
        renderQuad(bottom, *next[-1], width, TILE, noOffset);
        renderQuad(top, *next[-2], width, TILE, noOffset);
        left -= width;
        if (left <= 0)
            return;
        bottom.x -= left;
        top.x -= left;
        Vec2 offset(TILE - left, 0);
        renderQuad(bottom, *next[-3], left, TILE, offset);
        renderQuad(top, *next[-4], left, TILE, offset);
        return;
    }

    Vec2 top(-left >> 1, TILE);
    Vec2 bottom(-left >> 1, 0);
    TextureInfo** next = activeTextures;
    if (topLeftEnd != END_NONE) {
        fx32 width = left < TILE ? left : TILE;
        renderQuad(top, *next[0], width, TILE, noOffset);
        renderQuad(bottom, *next[1], width, TILE, noOffset);
        next += 2;
        left -= width;
        if (left <= 0)
            return;
        top.x += width;
        bottom.x += width;
    }
    fx32 width = left;
    if (bottomRightEnd != END_NONE)
        width -= TILE;
    renderQuad(top, *next[0], width, TILE, noOffset);
    renderQuad(bottom, *next[1], width, TILE, noOffset);
    left -= width;
    if (left <= 0)
        return;
    top.x += width;
    bottom.x += width;
    renderQuad(top, *next[2], left, TILE, noOffset);
    renderQuad(bottom, *next[3], left, TILE, noOffset);
}

void PipeRenderer::renderVertical(const Vec3& position, u16 rotation)
{
    fx32 left = length;
    if (left <= 0)
        return;
    TextureHelper::beginRender(position, TextureHelper::vertexScale, rotation);

    Vec2 leftHalf(-TILE, left >> 1);
    Vec2 rightHalf(0, left >> 1);
    TextureInfo** next = activeTextures;
    if (topLeftEnd != END_NONE) {
        fx32 height = left < TILE ? left : TILE;
        renderQuad(leftHalf, *next[0], TILE, height, noOffset);
        renderQuad(rightHalf, *next[1], TILE, height, noOffset);
        next += 2;
        left -= height;
        if (left <= 0)
            return;
        leftHalf.y -= height;
        rightHalf.y -= height;
    }
    fx32 height = left;
    if (bottomRightEnd != END_NONE)
        height -= TILE;
    renderQuad(leftHalf, *next[0], TILE, height, noOffset);
    renderQuad(rightHalf, *next[1], TILE, height, noOffset);
    left -= height;
    if (left <= 0)
        return;
    leftHalf.y -= height;
    rightHalf.y -= height;
    renderQuad(leftHalf, *next[2], TILE, left, noOffset);
    renderQuad(rightHalf, *next[3], TILE, left, noOffset);
}

void PipeRenderer::renderHorizontalMini(const Vec3& position, u16 rotation)
{
    fx32 left = length;
    if (left <= 0)
        return;
    TextureHelper::beginRender(position, TextureHelper::vertexScale, rotation);

    Vec2 corner(-left >> 1, TILE / 2);
    TextureInfo** next = activeTextures;
    if (topLeftEnd != END_NONE) {
        fx32 width = left < TILE ? left : TILE;
        renderQuad(corner, **next++, width, TILE, noOffset);
        left -= width;
        if (left <= 0)
            return;
        corner.x += width;
    }
    fx32 width = left;
    if (bottomRightEnd != END_NONE)
        width -= TILE;
    renderQuad(corner, *next[0], width, TILE, noOffset);
    left -= width;
    if (left <= 0)
        return;
    corner.x += width;
    renderQuad(corner, *next[1], left, TILE, noOffset);
}

void PipeRenderer::renderVerticalMini(const Vec3& position, u16 rotation)
{
    fx32 left = length;
    if (left <= 0)
        return;
    TextureHelper::beginRender(position, TextureHelper::vertexScale, rotation);

    Vec2 corner(-TILE / 2, left >> 1);
    TextureInfo** next = activeTextures;
    if (topLeftEnd != END_NONE) {
        fx32 height = left < TILE ? left : TILE;
        renderQuad(corner, **next++, TILE, height, noOffset);
        left -= height;
        if (left <= 0)
            return;
        corner.y -= height;
    }
    fx32 height = left;
    if (bottomRightEnd != END_NONE)
        height -= TILE;
    renderQuad(corner, *next[0], TILE, height, noOffset);
    left -= height;
    if (left <= 0)
        return;
    corner.y -= height;
    renderQuad(corner, *next[1], TILE, left, noOffset);
}

// vertex is the upper left corner.
void PipeRenderer::renderQuad(const Vec2& vertex, const TextureInfo& info, fx32 width, fx32 height, const Vec2& texCoords)
{
    TextureHelper::bindTexture(info);
    fx16 left = TO_VERTEX(vertex.x);
    fx16 top = TO_VERTEX(vertex.y);
    fx16 right = TO_VERTEX(vertex.x + width);
    fx16 bottom = TO_VERTEX(vertex.y - height);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(texCoords.x, texCoords.y);
    G3_Vtx(left, top, 0);
    G3_TexCoord(texCoords.x, texCoords.y + height);
    G3_VtxXY(left, bottom);
    G3_TexCoord(texCoords.x + width, texCoords.y + height);
    G3_VtxXY(right, bottom);
    G3_TexCoord(texCoords.x + width, texCoords.y);
    G3_VtxXY(right, top);
    G3_End();
}

void PipeRenderer::assignTextures(u32 color, u32 mini, u32 horizontal, u32 topLeft, u32 bottomRight)
{
    TextureInfo** next = activeTextures;
    if (topLeft == END_EXIT) {
        if (mini) {
            *next++ = &loadedTextures[miniPipeExitTLTexIDs[horizontal]];
        } else {
            *next++ = &loadedTextures[pipeExitTLTexIDs[color][horizontal][0]];
            *next++ = &loadedTextures[pipeExitTLTexIDs[color][horizontal][1]];
        }
    } else if (topLeft == END_BROKEN) {
        if (mini) {
            *next++ = &loadedTextures[MINI_BROKEN_BOTTOM];
        } else {
            *next++ = &loadedTextures[brokenPipeBRTexIDs[color][0]];
            *next++ = &loadedTextures[brokenPipeBRTexIDs[color][1]];
        }
    }

    if (mini) {
        *next++ = &loadedTextures[miniPipeBodyTexIDs[horizontal]];
    } else {
        *next++ = &loadedTextures[pipeBodyTexIDs[color][horizontal][0]];
        *next++ = &loadedTextures[pipeBodyTexIDs[color][horizontal][1]];
    }

    if (bottomRight == END_EXIT) {
        if (mini) {
            *next++ = &loadedTextures[miniPipeExitBRTexIDs[horizontal]];
        } else {
            *next++ = &loadedTextures[pipeExitBRTexIDs[color][horizontal][0]];
            *next++ = &loadedTextures[pipeExitBRTexIDs[color][horizontal][1]];
        }
    } else if (bottomRight == END_BROKEN) {
        if (mini) {
            *next++ = &loadedTextures[MINI_BROKEN_TOP];
        } else {
            *next++ = &loadedTextures[brokenPipeTLTexIDs[color][0]];
            *next++ = &loadedTextures[brokenPipeTLTexIDs[color][1]];
        }
    }
    lastActiveTexture = next;
}
