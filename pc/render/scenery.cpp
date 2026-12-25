// See scenery.h.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "scenery.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "frontend/glad/glad.h"
#include "scenery_shaders.h"

namespace render
{
namespace
{
const uint32_t kVersion = 2;
const size_t kKept = 3;                 // scenes in memory: a level has a few areas, one after the other
const float kDistance = 714.6f;         // the camera is this far in front of the level and sees 20 degrees
const float kZoom = 5.6712818f;
const float kNear = 100.0f, kFar = 250000.0f;
const uint32_t kMostJoints = 8;         // of a part: scenery_shaders.h
const float kCut = 96.0f;               // pixels in one frame: the player is somewhere else

struct Reader
{
    const uint8_t* data;
    size_t size, at = 0;
    bool good = true;
    const uint8_t* Skip(size_t n)
    {
        if (!good || n > size - at) return good = false, nullptr;
        const uint8_t* p = data + at;
        at += n;
        return p;
    }
    void Copy(void* to, size_t n)
    {
        if (const uint8_t* p = Skip(n)) memcpy(to, p, n);
        else memset(to, 0, n);
    }
    template <class T> T Get()
    {
        T v{};
        Copy(&v, sizeof v);
        return v;
    }
    // A count of things of this size that are still to come.
    uint32_t Some(size_t each)
    {
        const uint32_t n = Get<uint32_t>();
        if (n > (size - at) / each) good = false;
        return good ? n : 0;
    }
};

bool ReadFile(const std::string& path, uint64_t at, uint64_t size, std::vector<uint8_t>& out)
{
    std::ifstream f(std::filesystem::u8path(path), std::ios::binary);
    if (!f) return false;
    out.resize((size_t)size);
    return f.seekg((std::streamoff)at) && f.read((char*)out.data(), (std::streamsize)out.size());
}

// What a curve of even steps has at a time.
void Sample(const float* values, size_t steps, int each, uint32_t frames, double time, float* out)
{
    const double at = frames ? std::fmod(time, (double)frames) / frames * (double)(steps - 1) : 0.0;
    const size_t i = std::min((size_t)at, steps - 2);
    const float t = (float)(at - (double)i);
    for (int k = 0; k < each; k++) out[k] = values[i * each + k] + (values[(i + 1) * each + k] - values[i * each + k]) * t;
}
}

bool Scenery::Open(const std::string& path, std::string& why)
{
    Close();
    std::ifstream f(std::filesystem::u8path(path), std::ios::binary);
    if (!f)
    {
        why = "it could not be opened";
        return false;
    }
    std::vector<uint8_t> head(1 << 20);
    f.read((char*)head.data(), (std::streamsize)head.size());
    head.resize((size_t)f.gcount());
    if (head.size() < 24 || memcmp(head.data(), "NSMBSCEN", 8) != 0)
    {
        why = "it is not a pack of backgrounds";
        return false;
    }
    Reader in{head.data(), head.size(), 8};
    if (in.Get<uint32_t>() != kVersion)
    {
        why = "it was made for another version of the program: make it again";
        return false;
    }
    const uint32_t looks = in.Get<uint32_t>(), places = in.Get<uint32_t>(), scenes = in.Get<uint32_t>();
    if (looks > 4096 || places > 4096 || scenes > 1024) in.good = false;
    for (uint32_t i = 0; i < looks && in.good; i++)
    {
        Look l{};
        l.cut = in.Get<uint32_t>() != 0;
        l.fog = (int)std::min(in.Get<uint32_t>(), 2u);
        const uint32_t n = in.Some(1);
        if (const uint8_t* p = in.Skip((n + 3) & ~3u)) l.code.assign((const char*)p, n);
        Looks.push_back(std::move(l));
    }
    for (uint32_t i = 0; i < places && in.good; i++)
    {
        Place p{};
        in.Copy(&p, sizeof p);
        if (p.scene >= scenes) in.good = false;
        Places.push_back(p);
    }
    for (uint32_t i = 0; i < scenes && in.good; i++)
    {
        char name[32];
        in.Copy(name, 32);
        name[31] = 0;
        Entry e{name, in.Get<uint32_t>(), 0};
        e.size = in.Get<uint32_t>();
        Entries.push_back(std::move(e));
    }
    if (!in.good || Places.empty())
    {
        Close();
        why = "it is not whole";
        return false;
    }
    Broken.assign(Entries.size(), 0);
    Path = path;
    return true;
}

void Scenery::Close()
{
    for (auto& s : Loaded) Drop(*s);
    Loaded.clear();
    for (Look& l : Looks)
        if (l.program) glDeleteProgram(l.program);
    Looks.clear();
    Places.clear();
    Entries.clear();
    Broken.clear();
    Current = nullptr;
    for (unsigned* t : {&Out})
        if (*t) glDeleteTextures(1, t), *t = 0;
    for (unsigned* b : {&ColorBuffer, &DepthBuffer})
        if (*b) glDeleteRenderbuffers(1, b), *b = 0;
    for (unsigned* b : {&Fbo, &OutFbo})
        if (*b) glDeleteFramebuffers(1, b), *b = 0;
    W = H = 0;
    LastFrame = ~0ull;
    Shown = -1;
}

void Scenery::Drop(Scene& s)
{
    if (!s.textures.empty()) glDeleteTextures((GLsizei)s.textures.size(), s.textures.data());
    if (s.vertices) glDeleteBuffers(1, &s.vertices);
    if (s.indices) glDeleteBuffers(1, &s.indices);
    if (s.vao) glDeleteVertexArrays(1, &s.vao);
    s.textures.clear();
    s.vertices = s.indices = s.vao = 0;
}

bool Scenery::Compile(Look& l, std::string& why)
{
    if (l.program) return true;
    std::string fragment = kSceneryFragment;
    const size_t at = fragment.find("LOOK\n");
    fragment.replace(at, 4, l.code);
    const char* sources[2] = {kSceneryVertex, fragment.c_str()};
    unsigned shaders[2] = {glCreateShader(GL_VERTEX_SHADER), glCreateShader(GL_FRAGMENT_SHADER)};
    const unsigned program = glCreateProgram();
    char log[512] = "";
    int ok = 1;
    for (int i = 0; i < 2; i++)
    {
        glShaderSource(shaders[i], 1, &sources[i], nullptr);
        glCompileShader(shaders[i]);
        int good = 0;
        glGetShaderiv(shaders[i], GL_COMPILE_STATUS, &good);
        if (!good && ok) glGetShaderInfoLog(shaders[i], sizeof log, nullptr, log);
        ok = ok && good;
        glAttachShader(program, shaders[i]);
    }
    if (ok)
    {
        glLinkProgram(program);
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) glGetProgramInfoLog(program, sizeof log, nullptr, log);
    }
    for (unsigned s : shaders) glDeleteShader(s);
    if (!ok)
    {
        glDeleteProgram(program);
        why = std::string("the graphics driver does not take one of its shaders: ") + log;
        return false;
    }
    l.program = program;
    auto find = [&](const char* name) { return glGetUniformLocation(program, name); };
    l.view = find("view"), l.place = find("place"), l.eye = find("eye"), l.moves = find("moves"), l.bends = find("bends");
    static const char* const names[7] = {"mat0", "tev0", "tev1", "tev2", "k0", "k1", "k3"};
    for (int i = 0; i < 7; i++) l.colors[i] = find(names[i]);
    l.ref = find("ref"), l.fogColor = find("fogColor"), l.fogReach = find("fogReach");
    glUseProgram(program);
    const int units[6] = {0, 1, 2, 3, 4, 5};
    glUniform1iv(find("picture"), 6, units);
    glUseProgram(0);
    return true;
}

Scenery::Scene* Scenery::Load(int number, std::string& why)
{
    for (auto& s : Loaded)
        if (s->number == number)
        {
            s->used = ++Uses;
            return s.get();
        }
    std::vector<uint8_t> data;
    if (!ReadFile(Path, Entries[number].at, Entries[number].size, data))
    {
        why = "it could not be read";
        return nullptr;
    }
    Reader in{data.data(), data.size()};
    auto s = std::make_unique<Scene>();
    s->number = number;
    s->used = ++Uses;
    in.Copy(s->x, 8);
    s->y = in.Get<float>(), s->tall = in.Get<float>(), s->up = in.Get<float>(), s->most = in.Get<float>();
    s->lift = in.Get<float>(), s->wide = in.Get<float>();
    in.Copy(s->empty, 12);
    for (Fog& f : s->fogs)
    {
        f.on = in.Get<uint32_t>() != 0;
        f.start = in.Get<float>(), f.reach = in.Get<float>();
        in.Copy(f.color, 12);
    }
    uint32_t n[7];
    in.Copy(n, sizeof n);
    if (n[0] > 1024 || n[1] > 4096 || n[2] > 65536 || n[3] > 65536 || n[4] > 65536 || n[5] > data.size() / 44 || n[6] > data.size() / 4) in.good = false;
    float anisotropy = 0.0f;
    glGetFloatv(0x84FF, &anisotropy);
    while (glGetError() != GL_NO_ERROR) {}
    glActiveTexture(GL_TEXTURE0);
    for (uint32_t i = 0; i < n[0] && in.good; i++)
    {
        static const GLenum kinds[8] = {GL_RGBA8, 0x83F1, 0x83F2, 0x83F3, 0x8DBB, 0x8DBD, 0x8DBE, 0x8E8C};       // BC1-5, 5 with signs, 7
        const uint32_t format = in.Get<uint32_t>() & 7, w = in.Get<uint32_t>(), h = in.Get<uint32_t>(), mips = in.Get<uint32_t>();
        uint8_t channels[4];
        in.Copy(channels, 4);
        unsigned name = 0;
        glGenTextures(1, &name);
        glBindTexture(GL_TEXTURE_2D, name);
        s->textures.push_back(name);
        for (uint32_t m = 0; m < mips && in.good; m++)
        {
            const uint32_t size = in.Get<uint32_t>();
            const uint8_t* p = in.Skip(((size_t)size + 3) & ~(size_t)3);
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
    for (uint32_t i = 0; i < n[1] && in.good; i++)
    {
        Material m;
        in.Copy(&m.look, 4);
        in.Copy(m.pictures, sizeof m.pictures);
        in.Copy(m.wraps, sizeof m.wraps);
        m.blend = in.Get<uint32_t>(), m.write = in.Get<uint32_t>(), m.faces = in.Get<uint32_t>(), m.test = in.Get<uint32_t>();
        in.Copy(m.numbers, sizeof m.numbers);
        for (int& p : m.pictures)
            if (p >= (int)n[0]) p = -1;
        if (m.look >= (int)Looks.size()) in.good = false;
        s->materials.push_back(m);
    }
    for (uint32_t i = 0; i < n[2] && in.good; i++)
    {
        Track t;
        t.material = in.Get<uint32_t>(), t.number = in.Get<uint32_t>(), t.frames = in.Get<uint32_t>();
        t.values.resize(in.Some(4));
        in.Copy(t.values.data(), t.values.size() * 4);
        if (t.material >= n[1] || t.number >= 69 || t.values.size() < 2) in.good = false;
        s->tracks.push_back(std::move(t));
    }
    for (uint32_t i = 0; i < n[3] && in.good; i++)
    {
        Joint j;
        j.frames = in.Get<uint32_t>();
        const uint32_t steps = in.Some(48);
        j.matrices.resize((size_t)steps * 12);
        in.Copy(j.matrices.data(), j.matrices.size() * 4);
        if (steps < 2) in.good = false;
        s->joints.push_back(std::move(j));
    }
    for (uint32_t i = 0; i < n[4] && in.good; i++)
    {
        Part p;
        p.material = in.Get<uint32_t>(), p.joint = in.Get<int>(), p.joints = in.Get<uint32_t>(), p.first = in.Get<uint32_t>(), p.count = in.Get<uint32_t>();
        if (p.material >= n[1] || p.joints < 1 || p.joints > kMostJoints || p.joint >= (int)n[3] || (p.joint >= 0 && p.joint + p.joints > n[3]) || p.first > n[6] || p.count > n[6] - p.first || s->materials[p.material].look < 0) in.good = false;
        s->parts.push_back(p);
    }
    const uint8_t* corners = in.Skip((size_t)n[5] * 44);
    const uint8_t* index = in.Skip((size_t)n[6] * 4);
    if (in.good)
    {
        glGenVertexArrays(1, &s->vao);
        glGenBuffers(1, &s->vertices);
        glGenBuffers(1, &s->indices);
        glBindVertexArray(s->vao);
        glBindBuffer(GL_ARRAY_BUFFER, s->vertices);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)n[5] * 44, corners, GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s->indices);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)n[6] * 4, index, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 44, (void*)0);
        glVertexAttribPointer(1, 3, GL_BYTE, GL_TRUE, 44, (void*)12);
        glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, 44, (void*)16);
        for (int k = 0; k < 3; k++) glVertexAttribPointer(3 + k, 2, GL_FLOAT, GL_FALSE, 44, (void*)(uintptr_t)(20 + 8 * k));
        glVertexAttribPointer(6, 1, GL_BYTE, GL_FALSE, 44, (void*)15);
        for (int k = 0; k < 7; k++) glEnableVertexAttribArray(k);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        for (const Part& p : s->parts)
            if (!Compile(Looks[s->materials[p.material].look], why))
            {
                Drop(*s);
                return nullptr;
            }
    }
    const GLenum error = glGetError();
    if (!in.good || error)
    {
        Drop(*s);
        why = !in.good ? "it is not whole" : "the graphics driver does not take it (error " + std::to_string(error) + ")";
        return nullptr;
    }
    if (Loaded.size() >= kKept)
    {
        auto oldest = std::min_element(Loaded.begin(), Loaded.end(), [](const auto& a, const auto& b) { return a->used < b->used; });
        Drop(**oldest);
        Loaded.erase(oldest);
    }
    Loaded.push_back(std::move(s));
    return Loaded.back().get();
}

// From where a scene is seen when the level's picture is there.
Scenery::View Scenery::Look_(const Scene& s, const Backdrop& b)
{
    View v;
    v.x = std::clamp(Offset + Way * Rate, s.x[0], s.x[1]);
    v.y = s.y;
    const float up = std::max(0.0f, b.up);
    if (s.tall > 0) v.y = std::clamp(UpStart + up * UpRate, s.y, s.tall);
    v.shift = s.lift - std::min(up * s.up, s.most);
    return v;
}

void Scenery::Prepare(const Frame& now, bool follows)
{
    const Backdrop& b = now.backdrop;
    Current = nullptr;
    if (!IsOpen() || b.back < 0)
    {
        LastFrame = ~0ull;
        return;
    }
    int number = -1;
    for (const Place& p : Places)
        if (p.back == (uint32_t)b.back && (!p.world || p.world == (uint32_t)b.world) && (!p.level || p.level == (uint32_t)b.level))
        {
            number = (int)p.scene;
            break;
        }
    if (number < 0 || Broken[number]) return;
    std::string why;
    Scene* s = Load(number, why);
    if (!s)
    {
        Broken[number] = 1;
        fprintf(stderr, "backgrounds: error: \"%s\" is not shown: %s\n", Entries[number].name.c_str(), why.c_str());
        return;
    }
    Current = s;
    // The way the camera has gone in the level. Where it goes on at the other end of a level that loops, it goes on here too.
    float step = b.x - LastX;
    if (const int loop = b.loop > 0 ? b.loop : b.repeats; loop > 0) step -= std::round(step / loop) * loop;
    const bool same = LastFrame != ~0ull && now.number - LastFrame <= 2 && std::fabs(step) < kCut && std::fabs(b.up - LastY) < kCut && Shown == number;
    if (now.number != LastFrame || !same)
    {
        if (same) Way += step;
        else
        {
            const float middle = (s->x[0] + s->x[1]) / 2, room = s->x[1] - s->x[0];
            if (b.loop > 0) Rate = 0.5f, Way = 0, Offset = middle;
            else
            {
                Rate = b.width > room ? room / b.width : 1.0f;
                Way = b.x;
                Offset = middle - b.width / 2 * Rate;
            }
            UpRate = s->tall > 0 && b.height > s->tall - s->y ? (s->tall - s->y) / b.height : 1.0f;
            UpStart = s->y;
        }
        LastX = b.x, LastY = b.up;
        const View was = To;
        To = Look_(*s, b);
        To.time = (double)now.number;
        From = same && follows ? was : To;
        LastFrame = now.number;
        if (!same)
        {
            if (Shown != number) fprintf(stderr, "backgrounds: \"%s\" for background %d of %d-%d, the level is %.0f x %.0f, at %.0f, %.0f\n", Entries[number].name.c_str(), b.back, b.world, b.level, b.width, b.height, b.x, b.up);
            Shown = number;
        }
    }
}

unsigned Scenery::Draw(int w, int h, float alpha)
{
    if (!Current) return 0;
    const Scene& s = *Current;
    if (w != W || h != H)
    {
        W = w, H = h;
        if (!Fbo)
        {
            glGenFramebuffers(1, &Fbo);
            glGenFramebuffers(1, &OutFbo);
            glGenRenderbuffers(1, &ColorBuffer);
            glGenRenderbuffers(1, &DepthBuffer);
            glGenTextures(1, &Out);
        }
        int most = 0;
        glGetIntegerv(GL_MAX_SAMPLES, &most);
        const int samples = std::min(4, most);
        glBindRenderbuffer(GL_RENDERBUFFER, ColorBuffer);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, w, h);
        glBindRenderbuffer(GL_RENDERBUFFER, DepthBuffer);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, w, h);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, Fbo);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, ColorBuffer);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, DepthBuffer);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, Out);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, OutFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, Out, 0);
    }
    const float x = From.x + (To.x - From.x) * alpha, y = From.y + (To.y - From.y) * alpha, shift = From.shift + (To.shift - From.shift) * alpha;
    const double time = From.time + (To.time - From.time) * alpha;
    const float aspect = (float)w / (float)h, zoom = kZoom * std::max(1.0f, aspect / s.wide);
    // The projection times where the camera is, columns.
    const float zx = zoom / aspect, za = (kFar + kNear) / (kNear - kFar), zb = 2 * kFar * kNear / (kNear - kFar);
    const float view[16] = {zx, 0, 0, 0, 0, zoom, 0, 0, 0, -shift, za, -1, -zx * x, -zoom * y + shift * kDistance, zb - za * kDistance, kDistance};

    glBindFramebuffer(GL_FRAMEBUFFER, Fbo);
    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    glClearDepth(1.0);
    glClearColor(s.empty[0], s.empty[1], s.empty[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(s.vao);
    glBlendEquation(GL_FUNC_ADD);

    std::vector<float> numbers(s.materials.size() * 69);
    for (size_t i = 0; i < s.materials.size(); i++) memcpy(&numbers[i * 69], s.materials[i].numbers, 69 * 4);
    for (const Track& t : s.tracks) Sample(t.values.data(), t.values.size(), 1, t.frames, time, &numbers[t.material * 69 + t.number]);
    std::vector<float> joints(s.joints.size() * 12);
    for (size_t i = 0; i < s.joints.size(); i++) Sample(s.joints[i].matrices.data(), s.joints[i].matrices.size() / 12, 12, s.joints[i].frames, time, &joints[i * 12]);

    for (const Part& p : s.parts)
    {
        const Material& m = s.materials[p.material];
        const Look& l = Looks[m.look];
        const float* v = &numbers[p.material * 69];
        glUseProgram(l.program);
        glUniformMatrix4fv(l.view, 1, GL_FALSE, view);
        static const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        glUniform4fv(l.place, p.joint < 0 ? 3 : 3 * (GLsizei)p.joints, p.joint < 0 ? still : &joints[p.joint * 12]);
        glUniform3f(l.eye, x, y, kDistance);
        if (l.moves >= 0)
        {
            float rows[48] = {};
            for (int i = 0; i < 6; i++)
            {
                const float sx = v[5 * i], sy = v[5 * i + 1], c = std::cos(v[5 * i + 2]), n = std::sin(v[5 * i + 2]), tx = v[5 * i + 3], ty = v[5 * i + 4];
                float* r = rows + 8 * i;
                r[0] = sx * c, r[1] = sx * n, r[2] = sx * (0.5f - 0.5f * c - 0.5f * n - tx);
                r[4] = -sy * n, r[5] = sy * c, r[6] = sy * (0.5f * n - 0.5f * c - 0.5f + ty) + 1.0f;
            }
            glUniform4fv(l.moves, 12, rows);
        }
        if (l.bends >= 0)
        {
            float rows[16] = {};
            for (int i = 0; i < 2; i++)
            {
                const float* q = v + 30 + 5 * i;
                const float c = std::cos(q[2]), n = std::sin(q[2]);
                float* r = rows + 8 * i;
                r[0] = q[0] * c, r[1] = q[0] * n, r[2] = -q[1] * n, r[3] = q[1] * c, r[4] = q[3], r[5] = q[4];
            }
            glUniform4fv(l.bends, 4, rows);
        }
        for (int i = 0; i < 7; i++)
            if (l.colors[i] >= 0) glUniform4fv(l.colors[i], 1, v + 40 + 4 * i);
        glUniform1f(l.ref, l.cut ? v[68] : -1.0f);
        const Fog* f = l.fog ? &s.fogs[l.fog - 1] : nullptr;
        const bool fog = f && f->on;
        glUniform4f(l.fogColor, fog ? f->color[0] : 0, fog ? f->color[1] : 0, fog ? f->color[2] : 0, fog ? 1.0f : 0.0f);
        glUniform2f(l.fogReach, fog ? f->start : 0, fog ? f->reach : 0);
        for (int i = 0; i < 6; i++)
        {
            if (m.pictures[i] < 0) continue;
            static const GLenum wraps[3] = {GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE};
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, s.textures[m.pictures[i]]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wraps[std::min<int>(m.wraps[2 * i], 2)]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wraps[std::min<int>(m.wraps[2 * i + 1], 2)]);
        }
        if (m.faces) glEnable(GL_CULL_FACE), glCullFace(m.faces == 1 ? GL_BACK : GL_FRONT), glFrontFace(GL_CCW);
        else glDisable(GL_CULL_FACE);
        if (m.test) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);
        glDepthMask(m.write ? GL_TRUE : GL_FALSE);
        if (l.cut && !m.blend) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        else glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        if (m.blend)
        {
            static const GLenum how[7][2] = {{GL_ONE, GL_ZERO}, {GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA}, {GL_SRC_ALPHA, GL_ONE},
                                             {GL_ONE, GL_ONE_MINUS_SRC_ALPHA}, {GL_ONE, GL_ONE}, {GL_ONE_MINUS_DST_COLOR, GL_ONE}, {GL_DST_COLOR, GL_ZERO}};
            glEnable(GL_BLEND);
            glBlendFunc(how[m.blend % 7][0], how[m.blend % 7][1]);
        }
        else glDisable(GL_BLEND);
        glDrawElements(GL_TRIANGLES, (GLsizei)p.count, GL_UNSIGNED_INT, (void*)(uintptr_t)(p.first * 4ull));
    }
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, Fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, OutFbo);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return Out;
}
}
