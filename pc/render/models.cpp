// Models drawn in place of the DS's (models.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "models.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "PC/Values.hpp"
#include "frontend/glad/glad.h"

namespace render
{
namespace
{
const uint32_t kVersion = 2;                    // (1 had no colors at its corners)
const int kMaxBones = 128;
const float kJump = 48.0f / 128.0f;             // (as in scene3d.cpp)
enum { FlagCut = 1 };
enum { FlagLit = 0x100, FlagShines = 0x200, FlagAround = 0x400, FlagStar = 0x800 };       // (the shader's)
const uint32_t kInPipe = 0x80000000;            // PC_LOOK_PIPE (decomp/include/PC/View.hpp)
const uint32_t kStarVariant = 3;                // of a character: invincible (PC_playerLook)
const int kUnit = 10;                           // the first texture unit; those before it are GL3D's

const char* kVertex = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexture;
layout(location = 3) in uvec4 aBones;
layout(location = 4) in vec4 aWeights;
layout(location = 5) in vec4 aColor;
layout(std140) uniform Skeleton { vec4 rows[384]; };
uniform mat4 projection;
uniform vec4 viewport;          // how large, and where its middle is
uniform bool wBuffer;
out vec3 normal;
out vec2 place;
out vec3 shade;
out float depth;
uniform vec4 seen;
out float inside;
invariant gl_Position;
void main()
{
    vec4 at = vec4(aPosition, 1.0);
    vec3 p = vec3(0.0), n = vec3(0.0);
    for (int i = 0; i < 4; i++)
    {
        int b = int(aBones[i]) * 3;
        p += aWeights[i] * vec3(dot(rows[b], at), dot(rows[b + 1], at), dot(rows[b + 2], at));
        n += aWeights[i] * vec3(dot(rows[b].xyz, aNormal), dot(rows[b + 1].xyz, aNormal), dot(rows[b + 2].xyz, aNormal));
    }
    normal = n;
    place = aTexture;
    shade = aColor.rgb;
    inside = dot(seen, vec4(p, 1.0));
    vec4 c = projection * vec4(p, 1.0);
    depth = c.w / 4096.0;
    c.xy = c.xy * viewport.xy + c.w * viewport.zw;
    c.y = -c.y;                                                 // (the first row is the top one)
    c.z = wBuffer ? 0.0 : c.z - c.w / 16384.0;                  // (what the DS's Z buffer has is a little nearer)
    gl_Position = c;
}
)";

const char* kFragment = R"(#version 330 core
in vec3 normal;
in vec2 place;
in vec3 shade;
in float depth;
uniform sampler2D picture, light, shine, around;
uniform vec4 tint;
uniform uint flags;
uniform float alpha;
uniform vec4 attributes;
uniform bool wBuffer;
uniform vec3 star[32];
in float inside;
layout(location = 0) out vec4 oColor;
layout(location = 1) out vec4 oAttributes;
void main()
{
    if (inside < 0.0) discard;
    vec4 c = texture(picture, place);
    if ((flags & 1u) != 0u && c.a < 0.5) discard;
    vec3 n = normalize(normal);
    vec2 s = vec2(n.x, -n.y) * 0.5 + 0.5;
    vec3 color = c.rgb * tint.rgb * shade;
    if ((flags & 0x100u) != 0u) color *= texture(light, s).rgb;
    vec3 gloss = vec3(0.0);
    if ((flags & 0x200u) != 0u) gloss += texture(shine, s).rgb;
    if ((flags & 0x400u) != 0u) gloss += texture(around, s).rgb;
    color = clamp(color + gloss * c.a, 0.0, 1.0);
    if ((flags & 0x800u) != 0u)                                 // (the DS's own is all of these colors)
        color = mix(color, max(color.r, max(color.g, color.b)) * star[int(s.y * 31.0)], 0.6);
    oColor = vec4(color.bgr, alpha);                            // (as the DS's 3D picture is kept)
    oAttributes = attributes;
    gl_FragDepth = wBuffer ? depth : gl_FragCoord.z;
}
)";

struct Reader
{
    const uint8_t *at, *end;
    bool good = true;
    template <typename T> T Get()
    {
        T v{};
        Copy(&v, sizeof v);
        return v;
    }
    void Copy(void* to, size_t n)
    {
        if ((size_t)(end - at) < n) { good = false; memset(to, 0, n); return; }
        memcpy(to, at, n);
        at += n;
    }
    const uint8_t* Skip(size_t n)
    {
        if ((size_t)(end - at) < n) { good = false; return nullptr; }
        const uint8_t* p = at;
        at += n;
        return p;
    }
};

struct Corner { float position[3], normal[3], uv[2]; uint8_t bones[4], weights[4], color[4]; };

unsigned Compile(std::string& why)
{
    unsigned program = glCreateProgram();
    for (auto [kind, text] : {std::pair{GL_VERTEX_SHADER, kVertex}, std::pair{GL_FRAGMENT_SHADER, kFragment}})
    {
        unsigned s = glCreateShader(kind);
        glShaderSource(s, 1, &text, nullptr);
        glCompileShader(s);
        int fine = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &fine);
        if (!fine)
        {
            char log[1024] = "";
            glGetShaderInfoLog(s, sizeof log, nullptr, log);
            why = std::string("the graphics driver does not take the shader: ") + log;
        }
        glAttachShader(program, s);
        glDeleteShader(s);
    }
    int fine = 0;
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &fine);
    if (fine) return program;
    glDeleteProgram(program);
    if (why.empty()) why = "the graphics driver does not take the shader";
    return 0;
}

// 3 x 4 matrices, by rows.
void Multiply(const float* a, const float* b, float* out)
{
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0.0f);
}

void Apply(const float* m, const float* p, float* out)
{
    for (int r = 0; r < 3; r++) out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}

// One that takes pivot to place.
void SetMove(float* m, const float* pivot, const float* place)
{
    for (int r = 0; r < 3; r++) m[r * 4 + 3] = place[r] - (m[r * 4] * pivot[0] + m[r * 4 + 1] * pivot[1] + m[r * 4 + 2] * pivot[2]);
}

// The DS's matrices are for rows of numbers, 1.0 is 4096.
void FromDS(const melonDS::s32* m, float* out)
{
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++) out[r * 4 + c] = m[c * 4 + r] / 4096.0f;
}

float Length(const float* m, int column)
{
    return std::sqrt(m[column] * m[column] + m[4 + column] * m[4 + column] + m[8 + column] * m[8 + column]);
}

uint64_t KeyOf(bool own, uint32_t key) { return (uint64_t)own << 32 | key; }
}

bool Models::Open(const std::string& path, bool enemies, bool objects, std::string& why)
{
    Close();
    std::vector<uint8_t> data;
    {
#ifdef _WIN32
        std::ifstream in(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
#else
        std::ifstream in(path, std::ios::binary | std::ios::ate);
#endif
        if (!in) { why = "it cannot be read"; return false; }
        data.resize((size_t)in.tellg());
        in.seekg(0);
        in.read((char*)data.data(), (std::streamsize)data.size());
    }
    Reader in{data.data(), data.data() + data.size()};
    const uint8_t* magic = in.Skip(8);
    if (!magic || memcmp(magic, "NSMBMODL", 8)) { why = "it is not a model pack"; return false; }
    const uint32_t version = in.Get<uint32_t>();
    if (version != kVersion && version != 1) { why = "it was made for another version of this program; make it again"; return false; }
    const uint32_t textures = in.Get<uint32_t>(), models = in.Get<uint32_t>(), bindings = in.Get<uint32_t>();

    Program = Compile(why);
    if (!Program) return false;
    float anisotropy = 1.0f;
    glGetFloatv(0x84FF, &anisotropy);           // GL_MAX_TEXTURE_MAX_ANISOTROPY
    while (glGetError() != GL_NO_ERROR) {}
    for (uint32_t i = 0; i < textures && in.good; i++)
    {
        static const GLenum kinds[8] = {GL_RGBA8, 0x83F1, 0x83F2, 0x83F3, 0x8DBB, 0x8DBD, 0, 0x8E8C};       // BC1-5 and 7
        const uint32_t format = in.Get<uint32_t>() & 7, w = in.Get<uint32_t>(), h = in.Get<uint32_t>(), mips = in.Get<uint32_t>();
        uint8_t channels[4];
        in.Copy(channels, 4);
        unsigned name = 0;
        glGenTextures(1, &name);
        glBindTexture(GL_TEXTURE_2D, name);
        Textures.push_back(name);
        for (uint32_t m = 0; m < mips && in.good; m++)
        {
            const uint32_t size = in.Get<uint32_t>();
            const uint8_t* p = in.Skip(size);
            if (!p) break;
            const int mw = std::max(1u, w >> m), mh = std::max(1u, h >> m);
            if (format == 0) glTexImage2D(GL_TEXTURE_2D, (int)m, GL_RGBA8, mw, mh, 0, GL_RGBA, GL_UNSIGNED_BYTE, p);
            else glCompressedTexImage2D(GL_TEXTURE_2D, (int)m, kinds[format], mw, mh, 0, (GLsizei)size, p);
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (int)mips - 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (anisotropy > 1.0f) glTexParameterf(GL_TEXTURE_2D, 0x84FE, std::min(8.0f, anisotropy));
        int swizzle[4];
        for (int c = 0; c < 4; c++)
            swizzle[c] = channels[c] == 0 ? GL_ZERO : channels[c] == 1 ? GL_ONE : channels[c] < 6 ? GL_RED + channels[c] - 2 : GL_ONE;
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
    }
    std::vector<Corner> corners;
    std::vector<uint32_t> index;
    for (uint32_t i = 0; i < models && in.good; i++)
    {
        Model& m = List.emplace_back();
        char name[32];
        in.Copy(name, 32);
        name[31] = 0;
        m.name = name;
        uint32_t n[7];
        in.Copy(n, sizeof n);
        if (n[0] > (uint32_t)kMaxBones || n[1] > 64 || n[2] > 64 || n[3] > 32) { in.good = false; break; }
        m.bones.resize(n[0]);
        for (Bone& b : m.bones)
        {
            in.Copy(&b, sizeof b);
            if (b.parent >= (int)(&b - m.bones.data()) || b.follows >= (int)n[0] || b.and_ >= (int)n[0] || b.joint >= (int)n[1] || b.before >= (int)n[1]) in.good = false;
        }
        m.joints.resize(n[1]);
        for (auto& j : m.joints) in.Copy(j.data(), sizeof j);
        m.materials.resize(n[2]);
        for (Material& t : m.materials)
        {
            in.Copy(&t, sizeof t);
            for (int x : {t.texture, t.light, t.shine, t.around, t.looks[0], t.looks[1], t.looks[2], t.looks[3]})
                if (x >= (int)Textures.size()) in.good = false;
        }
        m.ranges.resize(n[3]);
        for (Range& r : m.ranges)
        {
            in.Copy(&r, sizeof r);
            if (r.material >= n[2] || (uint64_t)r.first + r.count > n[5]) in.good = false;
        }
        m.firstVertex = (uint32_t)corners.size();
        m.firstIndex = (uint32_t)index.size();
        const size_t each = version == 1 ? offsetof(Corner, color) : sizeof(Corner);
        const uint8_t* v = in.Skip((size_t)n[4] * each);
        const uint8_t* x = in.Skip((size_t)n[5] * 4);
        if (!v || !x) break;
        corners.resize(corners.size() + n[4]);
        for (uint32_t k = 0; k < n[4]; k++)
        {
            Corner& c = corners[m.firstVertex + k];
            memset(c.color, 255, sizeof c.color);
            memcpy(&c, v + k * each, each);
        }
        index.resize(index.size() + n[5]);
        memcpy(index.data() + m.firstIndex, x, (size_t)n[5] * 4);
        for (uint32_t k = m.firstIndex; k < index.size(); k++)
            if (index[k] >= n[4]) in.good = false;
        for (uint32_t k = 0; k < n[4]; k += std::max(1u, n[4] / 200))
        {
            const Corner& c = corners[m.firstVertex + k];
            m.points.insert(m.points.end(), c.position, c.position + 3);
            m.pointBones.push_back(c.bones[0]);
        }
        for (uint32_t k = 0; k < n[6] && in.good; k++)
        {
            Motion& t = m.motions.emplace_back();
            t.number = in.Get<uint32_t>();
            t.laps = std::max(1u, in.Get<uint32_t>());
            t.mask = in.Get<uint32_t>();
            t.frames = in.Get<uint32_t>();
            if (!t.frames || t.frames > 4096) { in.good = false; break; }
            t.matrices.resize((size_t)t.frames * n[0] * 12);
            in.Copy(t.matrices.data(), t.matrices.size() * 4);
        }
    }
    for (uint32_t i = 0; i < bindings && in.good; i++)
    {
        const uint32_t use = in.Get<uint32_t>(), key = in.Get<uint32_t>(), model = in.Get<uint32_t>();
        const bool own = use == 1;          // (0 an enemy, 1 one that the DS has flat pictures of, 2 an object)
        if (use == 3 && model < Textures.size()) { FaceTexture = Textures[model]; continue; }      // (a character's head)
        if (use == 4 && model < Textures.size()) { FlagTexture = Textures[model]; continue; }
        if (model >= List.size() || use > 3) { in.good = false; break; }
        if (!(use == 2 ? objects : enemies)) continue;
        Bindings[KeyOf(own, key)] = (int)model;
        if (own && key < PC_MODEL_COUNT && !List[model].motions.empty()) Pictures |= 1u << key;
    }
    if (!in.good)
    {
        why = "it is damaged";
        Close();
        return false;
    }

    glGenVertexArrays(1, &Vao);
    glGenBuffers(1, &Vertices);
    glGenBuffers(1, &Indices);
    glGenBuffers(1, &BoneBuffer);
    glBindVertexArray(Vao);
    glBindBuffer(GL_ARRAY_BUFFER, Vertices);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(corners.size() * sizeof(Corner)), corners.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Indices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(index.size() * 4), index.data(), GL_STATIC_DRAW);
    for (int a = 0; a < 6; a++) glEnableVertexAttribArray(a);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Corner), (void*)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Corner), (void*)12);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Corner), (void*)24);
    glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, sizeof(Corner), (void*)32);
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Corner), (void*)36);
    glVertexAttribPointer(5, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Corner), (void*)40);
    glBindVertexArray(0);
    glBindBuffer(GL_UNIFORM_BUFFER, BoneBuffer);
    glBufferData(GL_UNIFORM_BUFFER, kMaxBones * 48, nullptr, GL_STREAM_DRAW);
    glUseProgram(Program);
    static const char* const pictures[4] = {"picture", "light", "shine", "around"};
    for (int i = 0; i < 4; i++) glUniform1i(glGetUniformLocation(Program, pictures[i]), kUnit + i);
    glUniformBlockBinding(Program, glGetUniformBlockIndex(Program, "Skeleton"), 5);
    UProjection = glGetUniformLocation(Program, "projection");
    UViewport = glGetUniformLocation(Program, "viewport");
    UTint = glGetUniformLocation(Program, "tint");
    UFlags = glGetUniformLocation(Program, "flags");
    UAlpha = glGetUniformLocation(Program, "alpha");
    UAttributes = glGetUniformLocation(Program, "attributes");
    UWBuffer = glGetUniformLocation(Program, "wBuffer");
    UStar = glGetUniformLocation(Program, "star");
    USeen = glGetUniformLocation(Program, "seen");
    glUseProgram(0);
    if (const GLenum error = glGetError())
    {
        why = "the graphics driver does not take it (error " + std::to_string(error) + ")";
        Close();
        return false;
    }
    return true;
}

void Models::Close()
{
    if (!Textures.empty()) glDeleteTextures((GLsizei)Textures.size(), Textures.data());
    for (unsigned* b : {&Vertices, &Indices, &BoneBuffer})
    {
        if (*b) glDeleteBuffers(1, b);
        *b = 0;
    }
    if (Vao) glDeleteVertexArrays(1, &Vao);
    if (Program) glDeleteProgram(Program);
    Vao = Program = 0;
    Textures.clear();
    List.clear();
    Bindings.clear();
    Pictures = 0;
    FaceTexture = FlagTexture = 0;
    Now.clear();
    Before.clear();
    Gone.clear();
    Clocks.clear();
    NowNumber = ~0ull;
}

// With the joints of the DS's model.
void Models::Place(const Model& m, const Frame3D& f, const melonDS::SentModel& s, Thing& t) const
{
    float base[12], joints[64][12];
    bool there[64] = {};
    FromDS(s.Base, base);
    for (uint32_t i = 0; i < s.JointCount; i++)
    {
        const melonDS::SentJoint& j = f.Joints[s.FirstJoint + i];
        if (j.Node >= m.joints.size()) continue;
        float at[12];
        FromDS(j.Matrix, at);
        Multiply(at, m.joints[j.Node].data(), joints[j.Node]);
        there[j.Node] = true;
    }
    t.bones.assign(m.bones.size() * 12, 0.0f);
    // (twice: some go along with a later one)
    for (size_t k = 0; k < m.bones.size() * 2; k++)
    {
        const size_t i = k % m.bones.size();
        const Bone& b = m.bones[i];
        float* out = &t.bones[i * 12];
        const float* parent = b.parent >= 0 ? &t.bones[(size_t)b.parent * 12] : nullptr;
        const bool moves = b.joint >= 0 && there[b.joint];
        if (b.follows >= 0 || (!moves && b.before != -2 && parent))
        {
            memcpy(out, b.follows >= 0 ? &t.bones[(size_t)b.follows * 12] : parent, 48);
            if (b.follows >= 0 && b.and_ >= 0)          // halfway between two
                for (int c = 0; c < 12; c++) out[c] = (out[c] + t.bones[(size_t)b.and_ * 12 + c]) * 0.5f;
            continue;
        }
        const float* with = moves ? joints[b.joint] : base;
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                out[r * 4 + c] = with[r * 4] * b.linear[c] + with[r * 4 + 1] * b.linear[3 + c] + with[r * 4 + 2] * b.linear[6 + c];
        float place[3];
        Apply(with, b.place, place);
        if (b.before >= 0 && parent && there[b.before])
        {
            // It hangs on its parent, and moves away from there as far as the DS's joint does.
            float was[3], hangs[3];
            Apply(joints[b.before], b.place, was);
            Apply(parent, b.pivot, hangs);
            for (int c = 0; c < 3; c++) place[c] += hangs[c] - was[c];
        }
        SetMove(out, b.pivot, place);
    }
}

// With a motion of its own.
void Models::Move(const Model& m, const melonDS::SentModel& s, Thing& t, bool clocks)
{
    const Motion* motion = &m.motions[0];
    for (const Motion& k : m.motions)
        if (k.number == s.Motion) motion = &k;
    const float time = std::clamp((float)s.Time / 4096.0f, 0.0f, 1.0f);
    uint32_t lap = s.Owner % motion->laps;
    const uint64_t who = (uint64_t)s.Owner << 32 | s.Part;
    if (auto it = Clocks.find(who); it != Clocks.end() && it->second.motion == s.Motion)
        lap = (it->second.lap + (s.Time + 2048 < it->second.time ? 1 : 0)) % motion->laps;
    if (clocks) ClocksNext[who] = {s.Motion, s.Time, lap};
    const float at = (lap + time) / motion->laps * (float)(motion->frames - 1);
    const uint32_t a = std::min((uint32_t)at, motion->frames - 1), b = std::min(a + 1, motion->frames - 1);
    const float part = at - (float)a;
    const float *p = &motion->matrices[(size_t)a * m.bones.size() * 12], *q = &motion->matrices[(size_t)b * m.bones.size() * 12];
    float base[12], mid[12];
    FromDS(s.Base, base);
    t.bones.resize(m.bones.size() * 12);
    for (size_t i = 0; i < m.bones.size(); i++)
    {
        for (int k = 0; k < 12; k++) mid[k] = p[i * 12 + k] + (q[i * 12 + k] - p[i * 12 + k]) * part;
        Multiply(base, mid, &t.bones[i * 12]);
    }
    t.mask = motion->mask;
}

// Nothing of it is seen past the pipe's mouth.
void Models::InPipe(const melonDS::SentModel& s, Thing& t)
{
    enum { Below = 1, Right, Above, Left };
    const uint32_t side = s.Variant >> 24 & 7;
    if (std::fabs(t.projection[5]) < 1e-9f) return;
    const float pixel = 2.0f / 192.0f / t.projection[5] * t.projection[15];
    float base[12];
    FromDS(s.Base, base);
    const int c = side == Below || side == Above ? 1 : 0;
    const float away = (float)(int16_t)(s.Variant >> 4) / 16.0f * pixel, way = side == Below || side == Left ? 1.0f : -1.0f;
    for (float& v : t.seen) v = 0.0f;
    t.seen[c] = way;
    t.seen[3] = -way * (base[c * 4 + 3] + away);
    // (down a little faster than Mario: it may be taller)
    if (side == Below && away > 0.0f)
        for (size_t i = 7; i < t.bones.size(); i += 12) t.bones[i] -= away * 0.15f;
}

void Models::Find(const Frame3D& f, std::vector<Thing>& out, bool clocks)
{
    out.clear();
    ClocksNext.clear();
    for (const melonDS::SentModel& s : f.Models)
    {
        auto it = Bindings.find(KeyOf(s.Own, s.Key));
        // (what the game hides has no polygons)
        if (it == Bindings.end() || (!s.Own && (s.End <= s.First || s.End > f.Sent.size()))) continue;
        if (s.FirstJoint + s.JointCount > f.Joints.size()) continue;
        if (Above && Above->IsOpen() && Above->Bindings.count(KeyOf(s.Own, s.Key))) continue;
        const Model& m = List[it->second];
        Thing& t = out.emplace_back();
        t.model = it->second;
        t.owner = s.Owner;
        t.part = s.Part;
        t.key = s.Key;
        t.own = s.Own;
        t.variant = s.Variant & kInPipe ? s.Variant & 3u : std::min(s.Variant, 3u);
        t.mask = ~0u;
        t.attributes = s.Own ? 0x3E1F0000 : f.Sent[s.First].Attr;
        t.wBuffer = s.WBuffer;
        t.first = s.First;
        t.end = s.End;
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++) t.projection[r * 4 + c] = s.Projection[r * 4 + c] / 4096.0f;     // (columns first, as OpenGL's)
        for (int i = 0; i < 6; i++) t.viewport[i] = (float)s.Viewport[i];
        if (s.Own) Move(m, s, t, clocks);
        else Place(m, f, s, t);
        if (s.Variant & kInPipe) InPipe(s, t);
        float at[3], root[4] = {};
        Apply(t.bones.data(), m.bones[0].pivot, at);
        for (int c = 0; c < 4; c++) root[c] = t.projection[c] * at[0] + t.projection[4 + c] * at[1] + t.projection[8 + c] * at[2] + t.projection[12 + c];
        const float w = std::fabs(root[3]) > 1e-6f ? root[3] : 1.0f;
        t.x = root[0] / w;
        t.y = root[1] / w;
    }
    if (clocks) Clocks.swap(ClocksNext);
}

void Models::Pair(const Frame3D* before, const Frame3D& now, float scrollX, float scrollY)
{
    if (!IsOpen()) return;
    Frame = &now;
    const bool follows = before && before->valid && now.valid && !before->Sent.empty();
    if (follows && NowNumber == before->number) Before.swap(Now);
    else if (follows) Find(*before, Before, false);
    else Before.clear();
    Find(now, Now, true);
    if (Original)
        for (std::vector<Thing>* list : {&Now, &Before})
            list->erase(std::remove_if(list->begin(), list->end(), [](const Thing& t) { return !t.own; }), list->end());
    NowNumber = now.number;
    Gone.assign(now.Sent.size(), 0);
    for (const Thing& t : Now)
        if (!t.own) std::fill(Gone.begin() + t.first, Gone.begin() + t.end, 1);

    std::vector<char> taken(Before.size(), 0);
    for (Thing& t : Now)
    {
        t.partner = -1;
        t.dx = follows ? scrollX / 128.0f : 0.0f;
        t.dy = follows ? -scrollY / 96.0f : 0.0f;
        float nearest = kJump;
        for (size_t i = 0; i < Before.size(); i++)
        {
            const Thing& b = Before[i];
            if (taken[i] || b.owner != t.owner || b.part != t.part || b.model != t.model) continue;
            const float d = std::hypot(t.x - b.x, t.y - b.y);
            if (d <= nearest) nearest = d, t.partner = (int)i;
        }
        if (t.partner >= 0) taken[t.partner] = 1;
    }
}

void Models::At(float alpha)
{
    Alpha = alpha;
    Bones.clear();
    for (const Thing& t : Now)
    {
        if (t.partner < 0 || alpha >= 1.0f)
        {
            Bones.insert(Bones.end(), t.bones.begin(), t.bones.end());
            continue;
        }
        const Thing& q = Before[t.partner];
        const Model& m = List[t.model];
        for (size_t i = 0; i < m.bones.size(); i++)
        {
            const float *a = &q.bones[i * 12], *b = &t.bones[i * 12];
            float mid[12], place[3];
            for (int k = 0; k < 12; k++) mid[k] = a[k] + (b[k] - a[k]) * alpha;
            Apply(mid, m.bones[i].pivot, place);
            // (halfway of a turn a matrix is smaller than at both ends)
            bool turns = false;
            for (int c = 0; c < 3; c++)
            {
                const float now = Length(mid, c), whole = Length(a, c) + (Length(b, c) - Length(a, c)) * alpha;
                if (now < whole * 0.5f) { turns = whole > 1e-6f; continue; }
                for (int r = 0; r < 3; r++) mid[r * 4 + c] *= whole / now;
            }
            if (turns)
                for (int r = 0; r < 3; r++)
                    for (int c = 0; c < 3; c++) mid[r * 4 + c] = b[r * 4 + c];
            SetMove(mid, m.bones[i].pivot, place);
            Bones.insert(Bones.end(), mid, mid + 12);
        }
    }
}

void Models::Draw(bool fog)
{
    if (Now.empty()) return;
    glUseProgram(Program);
    glBindVertexArray(Vao);
    glBindBufferBase(GL_UNIFORM_BUFFER, 5, BoneBuffer);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glColorMaski(1, GL_TRUE, GL_TRUE, fog, GL_FALSE);
    glStencilMask(0xFF);
    size_t bone = 0;
    for (const Thing& t : Now)
    {
        const Model& m = List[t.model];
        glBindBuffer(GL_UNIFORM_BUFFER, BoneBuffer);
        glBufferData(GL_UNIFORM_BUFFER, kMaxBones * 48, nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, (GLsizeiptr)(m.bones.size() * 48), &Bones[bone]);
        bone += m.bones.size() * 12;
        const Thing* q = t.partner >= 0 && Alpha < 1.0f ? &Before[t.partner] : nullptr;
        float projection[16];
        for (int i = 0; i < 16; i++) projection[i] = q ? q->projection[i] + (t.projection[i] - q->projection[i]) * Alpha : t.projection[i];
        glUniformMatrix4fv(UProjection, 1, GL_FALSE, projection);
        const float back = q || t.partner >= 0 ? 0.0f : 1.0f - Alpha;
        const float w = t.viewport[4] / 256.0f, h = t.viewport[5] / 192.0f;
        const float x = (t.viewport[0] + t.viewport[4] / 2) / 128.0f - 1.0f, y = 1.0f - (t.viewport[3] + t.viewport[5] / 2) / 96.0f;
        glUniform4f(UViewport, w, h, x - t.dx * back, y - t.dy * back);
        const uint32_t polygon = t.attributes >> 24 & 0x3F, solid = t.attributes >> 16 & 0x1F;
        const float alpha = solid ? (float)solid / 31.0f : 1.0f;
        glUniform4f(UAttributes, (float)polygon / 63.0f, 0.0f, t.attributes >> 15 & 1 ? 1.0f : 0.0f, 1.0f);
        glUniform1i(UWBuffer, t.wBuffer);
        glUniform1f(UAlpha, alpha);
        float seen[4];
        const bool both = q && std::memcmp(q->seen, t.seen, 3 * sizeof(float)) == 0;
        for (int i = 0; i < 4; i++) seen[i] = both ? q->seen[i] + (t.seen[i] - q->seen[i]) * Alpha : t.seen[i];
        glUniform4fv(USeen, 1, seen);
        const bool star = FaceTexture && t.variant == kStarVariant;
        if (star)
        {
            float colors[32][3];
            for (int i = 0; i < 32; i++)
                for (int c = 0; c < 3; c++) colors[i][c] = (float)(Frame->RenderToonTable[i] >> (c * 5) & 31) / 31.0f;
            glUniform3fv(UStar, 32, colors[0]);
        }
        auto ranges = [&]() {
            for (size_t i = 0; i < m.ranges.size(); i++)
            {
                if (i < 32 && !(t.mask >> i & 1)) continue;
                const Range& r = m.ranges[i];
                const Material& k = m.materials[r.material];
                if (k.looks[t.variant] == -2) continue;                 // (it isn't seen in this one)
                uint32_t flags = k.flags | (star ? FlagStar : 0);
                const int own = k.looks[t.variant] >= 0 ? k.looks[t.variant] : k.texture;
                const int pictures[4] = {own, k.light, k.shine, k.around};
                for (int p = 0; p < 4; p++)
                {
                    if (pictures[p] < 0) continue;
                    if (p) flags |= 0x80u << p;
                    glActiveTexture(GL_TEXTURE0 + kUnit + p);
                    glBindTexture(GL_TEXTURE_2D, Textures[pictures[p]]);
                    static const GLenum wraps[3] = {GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE};
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, p ? GL_CLAMP_TO_EDGE : wraps[std::min(k.wrapU, 2u)]);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, p ? GL_CLAMP_TO_EDGE : wraps[std::min(k.wrapV, 2u)]);
                }
                glUniform1ui(UFlags, flags);
                glUniform4fv(UTint, 1, k.tint);
                glDrawElementsBaseVertex(GL_TRIANGLES, (GLsizei)r.count, GL_UNSIGNED_INT, (void*)(uintptr_t)((m.firstIndex + r.first) * 4ull),
                                         (GLint)m.firstVertex);
            }
        };
        if (alpha >= 1.0f)
        {
            glStencilFunc(GL_ALWAYS, (int)polygon, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            ranges();
            continue;
        }
        // One that can be seen through: only its front, over what there is, and as it is where there is nothing.
        glColorMaski(0, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glStencilFunc(GL_ALWAYS, 0, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        ranges();
        glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glStencilFunc(GL_EQUAL, 0xFF, 0xFF);
        ranges();
        glEnable(GL_BLEND);
        glBlendEquationSeparate(GL_FUNC_ADD, GL_MAX);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE);
        glStencilFunc(GL_NOTEQUAL, 0xFF, 0xFF);
        ranges();
        glDisable(GL_BLEND);
        // (what can be seen through and comes after it, a cloud, goes over it and doesn't take its place)
        glColorMaski(0, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glStencilFunc(GL_ALWAYS, (int)(0x40 | polygon), 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        ranges();
        glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
        glColorMaski(1, GL_TRUE, GL_TRUE, fog, GL_FALSE);
    }
}

void Models::Report() const
{
    if (!Frame) return;
    std::string others;
    for (const melonDS::SentModel& s : Frame->Models)
        if (!s.Own && s.End > s.First && !Bindings.count(KeyOf(s.Own, s.Key)))
        {
            char key[16];
            snprintf(key, sizeof key, " %08X", s.Key);
            if (others.find(key) == std::string::npos) others += key;
        }
    if (!others.empty()) fprintf(stderr, "models: frame %llu, the DS's own:%s\n", (unsigned long long)Frame->number, others.c_str());
    for (const Thing& t : Now)
    {
        const Model& m = List[t.model];
        float ds[4] = {1e9f, 1e9f, -1e9f, -1e9f}, ours[4] = {1e9f, 1e9f, -1e9f, -1e9f};
        auto add = [](float* box, float x, float y) {
            box[0] = std::min(box[0], x), box[1] = std::min(box[1], y), box[2] = std::max(box[2], x), box[3] = std::max(box[3], y);
        };
        for (uint32_t i = t.first; i < t.end; i++)
            for (int v = 0; v < Frame->Sent[i].NumVertices; v++)
            {
                const melonDS::s32* p = Frame->Sent[i].Vertices[v].Position;
                if (p[3] > 0) add(ds, (1.0f + (float)p[0] / p[3]) * 128.0f, (1.0f - (float)p[1] / p[3]) * 96.0f);
            }
        for (size_t i = 0; i < m.pointBones.size(); i++)
        {
            float p[3], c[4];
            Apply(&t.bones[(size_t)m.pointBones[i] * 12], &m.points[i * 3], p);
            for (int k = 0; k < 4; k++) c[k] = t.projection[k] * p[0] + t.projection[4 + k] * p[1] + t.projection[8 + k] * p[2] + t.projection[12 + k];
            if (c[3] > 0) add(ours, (1.0f + c[0] / c[3]) * 128.0f, (1.0f - c[1] / c[3]) * 96.0f);
        }
        fprintf(stderr, "models: frame %llu, %s, owner %X part %X, %u polygons, variant %u, alpha %u: the DS's %.0f..%.0f x %.0f..%.0f, "
                "this one %.0f..%.0f x %.0f..%.0f\n", (unsigned long long)Frame->number, m.name.c_str(), t.owner, t.part, t.end - t.first, t.variant,
                t.attributes >> 16 & 31, ds[0], ds[2], ds[1], ds[3], ours[0], ours[2], ours[1], ours[3]);
    }
}
}
