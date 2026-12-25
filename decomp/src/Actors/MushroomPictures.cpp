// ov090
#include "Actors/MushroomPictures.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"

enum {
    FILE_STRETCHING_CAP_YELLOW = 0x532,
    FILE_CAP_PURPLE = 0x534,
    FILE_BOUNCY_CAP = 0x535,
    FILE_STRETCHING_CAP_ORANGE = 0x536,
    FILE_WIDENING_CAP = 0x537,
    FILE_CAP_ORANGE = 0x538,
    FILE_CAP_GREEN = 0x539,
    FILE_SWAYING_STEM = 0x53B,
    FILE_SEESAW_STEM = 0x53D,
    FILE_BOUNCY_STEM = 0x53F,
    FILE_STRETCHING_STEM = 0x540,
    FILE_WIDENING_STEM = 0x543
};

#define PICTURE_SCALE FX32(64)
static inline fx16 toPoint(fx32 value) { return value >> 6; }

// Repeats from left to right, every second time turned around: the right end is the left one's reflection.
#define TEXPARAM_REFLECT_S (GX_TEXREPEAT_S | 0x40000)

#define STEM_DEPTH FX32(0.25)           // stems are that much farther back than their caps
#define TALL_STEM_Z FX32(32)

const s32 MushroomCap::fileIDs[TYPE_COUNT] = { FILE_CAP_ORANGE, FILE_CAP_GREEN, FILE_CAP_PURPLE };
const s32 StretchingMushroomCap::fileIDs[TYPE_COUNT] = { FILE_STRETCHING_CAP_ORANGE, FILE_STRETCHING_CAP_YELLOW };

// A piece of a cap; s: where it begins in the texture.
static inline void addPiece(fx16 left, fx16 right, fx16 top, fx16 bottom, fx32 s, fx32 width, fx32 height)
{
    G3_TexCoord(s, 0);
    G3_VtxXY(left, top);
    G3_TexCoord(s, height);
    G3_VtxXY(left, bottom);
    G3_TexCoord(s + width, height);
    G3_VtxXY(right, bottom);
    G3_TexCoord(s + width, 0);
    G3_VtxXY(right, top);
}

// The first one of a list, which also sets the depth for all.
static inline void addFirstPiece(fx16 left, fx16 right, fx16 top, fx16 bottom, fx32 width, fx32 height)
{
    G3_TexCoord(0, 0);
    G3_Vtx(left, top, 0);
    G3_TexCoord(0, height);
    G3_VtxXY(left, bottom);
    G3_TexCoord(width, height);
    G3_VtxXY(right, bottom);
    G3_TexCoord(width, 0);
    G3_VtxXY(right, top);
}

void MushroomCap::render(const Vec3& position, u16 angle)
{
    G3_Translate(position.x, position.y, position.z);
    TextureHelper::rotateZ(angle);
    G3_Scale(PICTURE_SCALE, PICTURE_SCALE, PICTURE_SCALE);
    TextureHelper::setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 31, 0);
    TextureHelper::setTextureIndentity();
    TextureHelper::bindTexture(info);

    const fx16 pieceWidth = FX32(32) >> 6;
    fx16 x = left + pieceWidth;
    G3_Begin(GX_BEGIN_QUADS);
    addFirstPiece(left, x, top, bottom, FX32(32), FX32(24));
    while (x < rightEnd) {
        fx16 next = x + pieceWidth;
        addPiece(x, next, top, bottom, FX32(32), FX32(32), FX32(24));
        x = next;
    }
    addPiece(x, x + pieceWidth, top, bottom, FX32(96), FX32(32), FX32(24));
    G3_End();
}

void MushroomCap::setup(fx32 y, s32 middles)
{
    setY(y);
    left = toPoint(-middles * FX32(16)) - toPoint(FX32(32));
    rightEnd = left + toPoint(FX32(32)) + middles * toPoint(FX32(32));
    TextureHelper::setupTexture(texture, info, TEXPARAM_REFLECT_S, 0, 0);
}

void MushroomCap::setY(fx32 y)
{
    top = toPoint(y + FX32(12));
    bottom = toPoint(y - FX32(12));
}

bool MushroomCap::load(s32 type)
{
    return texture.load(FS::Cache::getFile(fileIDs[type]));
}

void MushroomCap::loadFile(s32 type)
{
    FS::Cache::loadFile(fileIDs[type], false);
}

void MushroomStem::render(const Vec3& position, u16 angle)
{
    updateCorners(angle);
    strip.draw(position, corners, corners + CORNER_COUNT, lengths, points, 0);
}

void MushroomStem::setup(fx32 newLength, s8 halfWidth, fx32 textureWidth, u16 angle)
{
    length = newLength;
    updateCorners(angle);
    corners[1].x = 0;
    corners[1].y = 0;
    strip.setup(halfWidth, textureWidth, 0, GX_BEGIN_QUAD_STRIP);
}

void MushroomStem::updateCorners(u16 angle)
{
    corners[0].x = FX_Mul(length, FX_Cos(angle + 0x4000));
    corners[0].y = FX_Mul(length, FX_Sin(angle + 0x4000));
    // A bit longer when the camera is far away, so that no gap to the ground shows.
    fx32 y = -length;
    if (Stage::cameraZoom[Game::localPlayerID] == FX32(1))
        y -= FX32(2);
    else
        y -= FX32(4);
    corners[2].x = 0;
    corners[2].y = y;
    lengths[0] = length;
    lengths[1] = length;
}

bool MushroomStem::load(u32 fileID)
{
    return strip.load(fileID);
}

bool MushroomStem::loadFile(u32 fileID)
{
    return CurveStrip::loadFile(fileID);
}

void SwayingMushroomPicture::setLength(fx32 length)
{
    cap.setY(length >> 1);
    stem.length = length;
}

void SwayingMushroomPicture::render(const Vec3& position, u16 angle)
{
    G3_PushMtx();
    cap.render(position, angle);
    G3_PopMtx(1);
    Vec3 stemPlace(position);
    stemPlace.z = TALL_STEM_Z;
    stem.render(stemPlace, angle);
}

void SwayingMushroomPicture::setup(fx32 length, s32 middles)
{
    cap.setup(length >> 1, middles);
    stem.setup(length, 16, FX32(32), 0);
}

bool SwayingMushroomPicture::load(s32 type)
{
    if (!cap.load(type))
        return false;
    return stem.load(FILE_SWAYING_STEM);
}

void SwayingMushroomPicture::loadFiles(s32 type)
{
    MushroomCap::loadFile(type);
    MushroomStem::loadFile(FILE_SWAYING_STEM);
}

SwayingMushroomPicture::~SwayingMushroomPicture()
{
}

void BouncyMushroomCap::render(const Vec3& position, fx32 bulge)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    TextureHelper::bindTexture(info);

    const fx16 edgeX = -FX32(48) >> 6;
    const fx16 stepX = FX32(24) >> 6;
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    G3_TexCoord(0, 0);
    G3_Vtx(edgeX, top, 0);
    G3_TexCoord(0, FX32(24));
    G3_VtxXY(edgeX, bottom);
    fx16 x = edgeX + stepX;
    u16 angle = 0x2000;
    fx16 s = FX32(24) >> 8;
    for (s32 i = 0; i < 4; i++) {
        fx16 y = toPoint(FX_Mul(bulge, FX_Sin(angle)));
        angle += 0x2000;
        G3_DirectTexCoord((u16)s);
        G3_VtxXY(x, top + y);
        G3_DirectTexCoord((u16)s | (FX32(24) >> 8) << 16);
        G3_VtxXY(x, bottom - y);
        s += FX32(24) >> 8;
        x += stepX;
    }
    G3_End();
}

void BouncyMushroomCap::setup(fx32 y)
{
    setY(y);
    TextureHelper::setupTexture(texture, info, 0, 0, 0);
}

void BouncyMushroomCap::setY(fx32 y)
{
    top = toPoint(y + FX32(12));
    bottom = toPoint(y - FX32(12));
}

bool BouncyMushroomCap::load()
{
    return texture.load(FS::Cache::getFile(FILE_BOUNCY_CAP));
}

void BouncyMushroomCap::loadFile()
{
    FS::Cache::loadFile(FILE_BOUNCY_CAP, false);
}

bool BouncyMushroomStem::load()
{
    return MushroomStem::load(FILE_BOUNCY_STEM);
}

bool BouncyMushroomStem::loadFile()
{
    return MushroomStem::loadFile(FILE_BOUNCY_STEM);
}

void BouncyMushroomPicture::render(const Vec3& position, fx32 bulge)
{
    G3_PushMtx();
    cap.render(position, bulge);
    G3_PopMtx(1);
    Vec3 stemPlace(position);
    stemPlace.z -= STEM_DEPTH;
    stem.render(stemPlace, 0);
}

void BouncyMushroomPicture::setup(fx32 length)
{
    cap.setup(length >> 1);
    stem.setup(length, 8, FX32(16), 0);
}

bool BouncyMushroomPicture::load()
{
    if (!cap.load())
        return false;
    return stem.load();
}

void BouncyMushroomPicture::loadFiles()
{
    BouncyMushroomCap::loadFile();
    BouncyMushroomStem::loadFile();
}

void WideningMushroomCap::render(const Vec3& position, fx32 width)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    TextureHelper::bindTexture(info);

    fx32 middleLeft = -width >> 1;
    fx32 middleRight = middleLeft + width;
    fx16 x0 = toPoint(middleLeft - FX32(16));
    fx16 x1 = toPoint(middleLeft);
    fx16 x2 = toPoint(middleRight);
    fx16 x3 = toPoint(middleRight + FX32(16));
    G3_Begin(GX_BEGIN_QUADS);
    addFirstPiece(x0, x1, top, bottom, FX32(16), FX32(16));
    addPiece(x1, x2, top, bottom, FX32(16), FX32(16), FX32(16));
    addPiece(x2, x3, top, bottom, FX32(48), FX32(16), FX32(16));
    G3_End();
}

void WideningMushroomCap::setup(fx32 newTop, fx32 newBottom)
{
    setTop(newTop);
    setBottom(newBottom);
    TextureHelper::setupTexture(texture, info, TEXPARAM_REFLECT_S, 0, 0);
}

void WideningMushroomCap::setBottom(fx32 y)
{
    bottom = toPoint(y);
}

void WideningMushroomCap::setTop(fx32 y)
{
    top = toPoint(y);
}

bool WideningMushroomCap::load()
{
    return texture.load(FS::Cache::getFile(FILE_WIDENING_CAP));
}

void WideningMushroomCap::loadFile()
{
    FS::Cache::loadFile(FILE_WIDENING_CAP, false);
}

bool WideningMushroomStem::load()
{
    return MushroomStem::load(FILE_WIDENING_STEM);
}

bool WideningMushroomStem::loadFile()
{
    return MushroomStem::loadFile(FILE_WIDENING_STEM);
}

void WideningMushroomPicture::setCapHeight(fx32 capHeight)
{
    stemLength = height - capHeight + FX32(8);
    stem.length = stemLength;
    cap.setBottom(height - capHeight);
}

void WideningMushroomPicture::render(fx32 width)
{
    G3_PushMtx();
    cap.render(position, width);
    G3_PopMtx(1);
    Vec3 stemPlace(position);
    stemPlace.y += stemLength >> 1;
    stemPlace.z = TALL_STEM_Z;
    stem.render(stemPlace, 0);
}

void WideningMushroomPicture::setup(const Vec3& newPosition, fx32 newHeight, fx32 capHeight)
{
    position.x = newPosition.x;
    position.y = newPosition.y;
    position.z = newPosition.z;
    height = newHeight;
    fx32 capBottom = newHeight - capHeight;
    stemLength = capBottom + FX32(8);
    cap.setup(newHeight, capBottom);
    stem.setup(capBottom + FX32(8), 8, FX32(16), 0);
}

bool WideningMushroomPicture::load()
{
    if (!cap.load())
        return false;
    return stem.load();
}

void WideningMushroomPicture::loadFiles()
{
    WideningMushroomCap::loadFile();
    WideningMushroomStem::loadFile();
}

bool SeesawMushroomCap::load()
{
    return texture.load(FS::Cache::getFile(FILE_CAP_PURPLE));
}

void SeesawMushroomCap::loadFile()
{
    FS::Cache::loadFile(FILE_CAP_PURPLE, false);
}

bool SeesawMushroomStem::load()
{
    return MushroomStem::load(FILE_SEESAW_STEM);
}

bool SeesawMushroomStem::loadFile()
{
    return MushroomStem::loadFile(FILE_SEESAW_STEM);
}

void SeesawMushroomPicture::render(const Vec3& position, u16 angle)
{
    G3_PushMtx();
    cap.render(position, angle);
    G3_PopMtx(1);
    Vec3 stemPlace(position);
    stemPlace.z -= STEM_DEPTH;
    stem.render(stemPlace, angle);
}

void SeesawMushroomPicture::setup(s32 middles)
{
    cap.setup(LENGTH / 2, middles);
    stem.setup(LENGTH, 16, FX32(32), 0);
}

bool SeesawMushroomPicture::load()
{
    if (!cap.load())
        return false;
    return stem.load();
}

void SeesawMushroomPicture::loadFiles()
{
    SeesawMushroomCap::loadFile();
    SeesawMushroomStem::loadFile();
}

void StretchingMushroomCap::render(const Vec3& position)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    TextureHelper::bindTexture(info);

    const fx16 pieceWidth = FX32(16) >> 6;
    fx16 x = left + pieceWidth;
    G3_Begin(GX_BEGIN_QUADS);
    addFirstPiece(left, x, top, bottom, FX32(16), FX32(24));
    while (x < rightEnd) {
        fx16 next = x + pieceWidth;
        addPiece(x, next, top, bottom, FX32(16), FX32(16), FX32(24));
        x = next;
    }
    addPiece(x, x + pieceWidth, top, bottom, FX32(112), FX32(16), FX32(24));
    G3_End();
}

void StretchingMushroomCap::setup(fx32 y, s32 middles)
{
    setY(y);
    left = toPoint(-middles * FX32(8)) - toPoint(FX32(16));
    rightEnd = left + toPoint(FX32(16)) + middles * toPoint(FX32(16));
    TextureHelper::setupTexture(texture, info, TEXPARAM_REFLECT_S, 0, 0);
}

void StretchingMushroomCap::setY(fx32 y)
{
    top = toPoint(y + FX32(17));
    bottom = toPoint(y - FX32(7));
}

bool StretchingMushroomCap::load(s32 type)
{
    return texture.load(FS::Cache::getFile(fileIDs[type]));
}

void StretchingMushroomCap::loadFiles()
{
    FS::Cache::loadFile(FILE_STRETCHING_CAP_ORANGE, false);
    FS::Cache::loadFile(FILE_STRETCHING_CAP_YELLOW, false);
}

void StretchingMushroomStem::render(const Vec3& position, fx32 fullHeight, fx32 height)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);

    const fx16 left = -FX32(8) >> 6;
    const fx16 right = FX32(8) >> 6;
    fx16 jointY = toPoint(height);
    fx16 topY = jointY + (FX32(16) >> 6);
    G3_TexPlttBase(paletteParams);
    G3_TexImageParam(params);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, fullHeight);
    G3_Vtx(left, 0, 0);
    G3_TexCoord(FX32(16), fullHeight);
    G3_VtxXY(right, 0);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, jointY);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, jointY);
    G3_End();

    G3_TexImageParam(topParams);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(left, jointY);
    G3_TexCoord(FX32(16), FX32(16));
    G3_VtxXY(right, jointY);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(right, topY);
    G3_TexCoord(0, 0);
    G3_VtxXY(left, topY);
    G3_End();
}

void StretchingMushroomStem::setup()
{
    // Bits of G3_TexImageParam.
    const u32 addressMask = 0xFFFF;         // in 8 bytes
    const u32 heightMask = 0x3800000;
    const u32 height16 = 0x800000;

    // The rest's texture is the lower half of the whole one: it alone can repeat.
    topParams = TextureHelper::getTextureParams(texture, 0);
    u32 lowerHalf = ((topParams & addressMask) + 0x20) & addressMask;
    params = (topParams & ~(heightMask | GX_TEXREPEAT_MASK | addressMask)) | lowerHalf | height16 | GX_TEXREPEAT_T;
    paletteParams = TextureHelper::getPaletteParams(texture, 0);
}

bool StretchingMushroomStem::load()
{
    return texture.load(FS::Cache::getFile(FILE_STRETCHING_STEM));
}

void StretchingMushroomStem::loadFile()
{
    FS::Cache::loadFile(FILE_STRETCHING_STEM, false);
}

void StretchingMushroomPicture::setHeight(fx32 newHeight)
{
    cap.setY((newHeight >> 1) + FX32(16));
    height = newHeight;
}

void StretchingMushroomPicture::render(const Vec3& position)
{
    G3_PushMtx();
    Vec3 capPlace(position);
    capPlace.y += height >> 1;
    cap.render(capPlace);
    G3_PopMtx(1);
    Vec3 stemPlace(position);
    stemPlace.z -= STEM_DEPTH;
    stem.render(stemPlace, fullHeight, height);
}

void StretchingMushroomPicture::setup(fx32 newFullHeight, fx32 newHeight, s32 middles)
{
    fullHeight = newFullHeight;
    height = newHeight;
    cap.setup((newHeight >> 1) + FX32(16), middles);
    stem.setup();
}

bool StretchingMushroomPicture::load(s32 type)
{
    if (!cap.load(type))
        return false;
    return stem.load();
}

void StretchingMushroomPicture::loadFiles()
{
    StretchingMushroomCap::loadFiles();
    StretchingMushroomStem::loadFile();
}
