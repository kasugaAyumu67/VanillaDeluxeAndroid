// The DS's 3D picture at any scale, on the GPU: melonDS's OpenGL 3D renderer (GPU3D_OpenGL.h,
// GPL-3.0-or-later, Copyright 2016-2025 melonDS team), changed to draw a captured frame
// (Frame3D, capture.h) instead of the emulated GPU's, at any scale (not only whole multiples), and
// without melonDS's compositor (the program's 2D renderer puts the 3D layer in the picture).
#pragma once

#include <memory>

#include "GPU3D.h"
#include "OpenGLSupport.h"
#include "capture.h"
#include "hdtex.h"
#include "models.h"

namespace render
{
using melonDS::Polygon;
using melonDS::Vertex;

// Vertex positions reach the shader as 16-bit numbers with this added (gl3d_shaders.h subtracts it).
constexpr int kPosBias = 16384;

class GL3D
{
public:
    ~GL3D();
    // Needs a current OpenGL 3.3 context with the functions loaded.
    static std::unique_ptr<GL3D> New() noexcept;

    // The picture is round(256*scaleX) x round(192*scaleY) (scaleX is larger for a wide view: the
    // game squeezes a wide view's 3D into the DS's 256 pixels, and it is drawn stretched back).
    void SetScale(float scaleX, float scaleY) noexcept;
    void SetScale(float scale) noexcept { SetScale(scale, scale); }
    float GetScale() const { return ScaleY; }
    void SetTime(float t) noexcept { ShaderConfig.uTime = t; }   // of the liquids' motion, 0 to 1
    // Draws f's polygons with tex's texture memory (the same frame, or a frame whose geometry was
    // moved between two game frames, which keeps the game frame's textures).
    // hd: a texture pack to take the polygons' textures from, where it has them (hdtex.h).
    // models: what else is in the scene (models.h).
    void Render(const Frame3D& f, const Frame3D& tex, const HdTextures* hd = nullptr, std::vector<Models*> models = {});
    void Render(const Frame3D& f) { Render(f, f); }
    // The most polygons a scene can have: as many as the geometry engine keeps a frame
    // (melonDS::GPU3D::MaxPolygons, more than a DS's 2048) and some the renderer adds (GLRenderer::Hold3D).
    static constexpr u32 MaxPolygons = melonDS::GPU3D::MaxPolygons + 256;

    // The picture: RGBA8 holding blue, green, red (6 bits each, /63) and alpha (5 bits, /31), as
    // melonDS's compositor reads it; row 0 is the top line (the DS's orientation).
    GLuint OutputTexture() const { return ColorBufferTex; }
    int Width() const { return ScreenW; }
    int Height() const { return ScreenH; }

private:
    GL3D() noexcept = default;
    float HiresScale = 16.0f;       // (Frame3D::HiresScale)

    struct RendererPolygon
    {
        Polygon* PolyData;

        u32 NumIndices;
        u32 IndicesOffset;
        GLuint PrimType;

        u32 NumEdgeIndices;
        u32 EdgeIndicesOffset;

        u32 RenderKey;
    };

    RendererPolygon PolygonList[MaxPolygons] {};

    bool BuildRenderShader(u32 flags, const std::string& vs, const std::string& fs);
    void UseRenderShader(u32 flags);
    void SetupPolygon(RendererPolygon* rp, Polygon* polygon) const;
    u32* SetupVertex(const Polygon* poly, int vid, const Vertex* vtx, u32 vtxattr, u32* vptr) const;
    void BuildPolygons(RendererPolygon* polygons, int npolys);
    int RenderSinglePolygon(int i) const;
    int RenderPolygonBatch(int i) const;
    int RenderPolygonEdgeBatch(int i) const;
    void RenderSceneChunk(const Frame3D& gpu3d, int y, int h);

    enum
    {
        RenderFlag_WBuffer     = 0x01,
        RenderFlag_Trans       = 0x02,
        RenderFlag_ShadowMask  = 0x04,
        RenderFlag_Edge        = 0x08,
    };

    GLuint ClearShaderPlain {};

    GLuint RenderShader[16] {};
    GLuint CurShaderID = -1;

    GLuint FinalPassEdgeShader {};
    GLuint FinalPassFogShader {};

    // std140 compliant structure
    struct
    {
        float uScreenSize[2];       // vec2       0 / 2
        u32 uDispCnt;               // int        2 / 1
        u32 __pad0;
        float uToonColors[32][4];   // vec4[32]   4 / 128
        float uEdgeColors[8][4];    // vec4[8]    132 / 32
        float uFogColor[4];         // vec4       164 / 4
        float uFogDensity[34][4];   // float[34]  168 / 136
        u32 uFogOffset;             // int        304 / 1
        u32 uFogShift;              // int        305 / 1
        float uTime;                // float      306 / 1
        u32 _pad1[1];               // int        307 / 1
    } ShaderConfig {};

    GLuint ShaderConfigUBO {};
    const HdTextures* Hd = nullptr;    // (Render's)
    std::vector<Models*> Others;          // (the same)
    mutable uint64_t HdOf = ~0ull;          // the last texture looked up, and what it was
    mutable u32 HdIs = 0;
    u32 HdTexture(const Polygon* poly) const;
    int NumFinalPolys {}, NumOpaqueFinalPolys {};

    GLuint ClearVertexBufferID = 0, ClearVertexArrayID {};
    GLint ClearUniformLoc[4] {};

    // vertex buffer
    // * XYZW: 4x16bit
    // * RGBA: 4x8bit
    // * ST: 2x16bit
    // * polygon data: 3x32bit (polygon/texture attributes), 1x32bit (HdTextures::Texture)
    GLuint VertexBufferID {};
    u32 VertexBuffer[MaxPolygons * 11 * 8] {};   // (each polygon its own: up to 10 and a center one)
    u32 NumVertices {};

    GLuint VertexArrayID {};
    GLuint IndexBufferID {};
    u32 IndexBuffer[MaxPolygons * 50] {};   // (triangles: up to 30 a polygon; then edges: up to 20)
    u32 NumIndices {}, NumEdgeIndices {};

    const u32 EdgeIndicesOffset = MaxPolygons * 30;

    GLuint TexMemID {};
    GLuint TexPalMemID {};
    uint64_t TexNumber = ~0ull;   // the frame whose texture memory was sent last

    float ScaleX = 0, ScaleY = 0;
    bool BetterPolygons {};
    int ScreenW {}, ScreenH {};

    GLuint ColorBufferTex {}, DepthBufferTex {}, AttrBufferTex {};
    GLuint MainFramebuffer {};
};
}
