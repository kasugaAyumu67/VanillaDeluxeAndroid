// Pieces drawn over the game's picture (overlay.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "overlay.h"

#include "frontend/glad/glad.h"

namespace render
{
namespace
{
const char* kVertex = R"(#version 330 core
uniform vec4 uDst;   // left, top, right, bottom (clip space)
uniform vec4 uSrc;   // the texture's coordinates at those corners
out vec2 vUV;
void main()
{
    vec2 p = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1));
    gl_Position = vec4(mix(uDst.xy, uDst.zw, p), 0.0, 1.0);
    vUV = mix(uSrc.xy, uSrc.zw, p);
}
)";

const char* kFragment = R"(#version 330 core
uniform sampler2D uTex;
uniform int uMode;       // 0 the texture, 1 a rounded box, 2 the texture out of focus
uniform float uAlpha;
uniform vec4 uRect;      // the box (window pixels, GL's: from the bottom left): x, y, w, h
uniform float uRadius, uBorder;
uniform vec4 uFill, uEdge;
in vec2 vUV;
out vec4 oColor;
void main()
{
    if (uMode == 0)
    {
        vec4 c = texture(uTex, vUV);
        oColor = vec4(c.rgb, c.a * uAlpha);
        return;
    }
    if (uMode == 2)
    {
        // Its small picture (8 pixels in 1 of a DS's), each point the average of those around it.
        float level = log2(float(textureSize(uTex, 0).x) / 32.0);
        vec3 sum = vec3(0.0);
        float all = 0.0;
        for (int y = -4; y <= 4; y++)
            for (int x = -4; x <= 4; x++)
            {
                float w = exp(-float(x * x + y * y) / 6.0);
                sum += textureLod(uTex, vUV + vec2(x, y) * vec2(0.6 / 32.0, 0.6 / 24.0), level).rgb * w;
                all += w;
            }
        oColor = vec4(sum / all * uAlpha, 1.0);
        return;
    }
    // The distance to the box's rounded outline (inside: negative), for smooth edges.
    vec2 middle = uRect.zw * 0.5;
    vec2 q = abs(gl_FragCoord.xy - (uRect.xy + middle)) - (middle - vec2(uRadius));
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - uRadius;
    float inside = clamp(0.5 - d, 0.0, 1.0);
    float edge = uBorder > 0.0 ? clamp(d + uBorder + 0.5, 0.0, 1.0) : 0.0;
    vec4 c = mix(uFill, uEdge, edge);
    oColor = vec4(c.rgb, c.a * inside);
}
)";

unsigned Stage(unsigned type, const char* src, std::string& why)
{
    const GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (ok) return s;
    char log[2048];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    why += std::string("overlay shader: ") + log;
    glDeleteShader(s);
    return 0;
}
}

Overlay::~Overlay()
{
    if (Program) glDeleteProgram(Program);
    if (Vao) glDeleteVertexArrays(1, &Vao);
    if (Sampler) glDeleteSamplers(1, &Sampler);
}

bool Overlay::Init(std::string& why)
{
    const GLuint v = Stage(GL_VERTEX_SHADER, kVertex, why), f = Stage(GL_FRAGMENT_SHADER, kFragment, why);
    if (!v || !f) return false;
    Program = glCreateProgram();
    glAttachShader(Program, v);
    glAttachShader(Program, f);
    glLinkProgram(Program);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
    glGetProgramiv(Program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[2048];
        glGetProgramInfoLog(Program, sizeof log, nullptr, log);
        why += std::string("overlay link: ") + log;
        glDeleteProgram(Program);
        Program = 0;
        return false;
    }
    glGenVertexArrays(1, &Vao);
    glGenSamplers(1, &Sampler);
    glSamplerParameteri(Sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(Sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(Sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(Sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return true;
}

void Overlay::Begin(int dw, int dh)
{
    W = dw > 0 ? dw : 1;
    H = dh > 0 ? dh : 1;
    glViewport(0, 0, W, H);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(Program);
    glBindVertexArray(Vao);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(Program, "uTex"), 0);
}

void Overlay::Image(unsigned tex, float tw, float th, const Rect& src, const Rect& dst, float a)
{
    if (!Program || !tex || tw <= 0 || th <= 0 || a <= 0.0f) return;
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(Program, "uMode"), 0);
    glUniform1f(glGetUniformLocation(Program, "uAlpha"), a);
    glUniform4f(glGetUniformLocation(Program, "uDst"), dst.x / W * 2 - 1, 1 - dst.y / H * 2, (dst.x + dst.w) / W * 2 - 1,
                1 - (dst.y + dst.h) / H * 2);
    // (row 0 of the texture is its bottom)
    glUniform4f(glGetUniformLocation(Program, "uSrc"), src.x / tw, 1 - src.y / th, (src.x + src.w) / tw, 1 - (src.y + src.h) / th);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Overlay::Box(const Rect& dst, float radius, const float fill[4], float border, const float edge[4])
{
    if (!Program) return;
    glUniform1i(glGetUniformLocation(Program, "uMode"), 1);
    glUniform4f(glGetUniformLocation(Program, "uDst"), dst.x / W * 2 - 1, 1 - dst.y / H * 2, (dst.x + dst.w) / W * 2 - 1,
                1 - (dst.y + dst.h) / H * 2);
    glUniform4f(glGetUniformLocation(Program, "uSrc"), 0, 0, 1, 1);
    glUniform4f(glGetUniformLocation(Program, "uRect"), dst.x, H - dst.y - dst.h, dst.w, dst.h);
    glUniform1f(glGetUniformLocation(Program, "uRadius"), radius < dst.w / 2 && radius < dst.h / 2 ? radius : (dst.w < dst.h ? dst.w : dst.h) / 2);
    glUniform1f(glGetUniformLocation(Program, "uBorder"), border);
    glUniform4f(glGetUniformLocation(Program, "uFill"), fill[0], fill[1], fill[2], fill[3]);
    glUniform4f(glGetUniformLocation(Program, "uEdge"), edge[0], edge[1], edge[2], edge[3]);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Overlay::Backdrop(unsigned tex, float aspect)
{
    if (!Program || !tex) return;
    glBindTexture(GL_TEXTURE_2D, tex);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindSampler(0, Sampler);
    glDisable(GL_BLEND);
    const float seen = aspect * H / W;      // how much of its height the window has room for
    glUniform1i(glGetUniformLocation(Program, "uMode"), 2);
    glUniform1f(glGetUniformLocation(Program, "uAlpha"), 0.42f);
    glUniform4f(glGetUniformLocation(Program, "uDst"), -1, 1, 1, -1);
    glUniform4f(glGetUniformLocation(Program, "uSrc"), 0, 0.5f + seen / 2, 1, 0.5f - seen / 2);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glEnable(GL_BLEND);
    glBindSampler(0, 0);
}

void Overlay::End()
{
    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}
}
