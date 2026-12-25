// Replumbed: New Super Mario Bros. (DS) for the PC, from its decompiled source.
//
// This is the program: the window, input, sound, saves, the log and the test modes. The game itself (src/ and pc/game,
// compiled by tools/pc/build.py) is inside it and runs as the ARM9 of melonDS (host/game_host.h), which is the rest of the
// DS. The game's pictures, sounds and levels come from the player's own ROM.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include <SDL.h>
#include <zlib.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <climits>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#include <psapi.h>
#else
#include <csignal>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "NDS.h"
#include "NDSCart.h"
#include "GPU3D_Soft.h"
#include "SPI_Firmware.h"
#include "Args.h"
extern "C" {
#include "sha1/sha1.h"
}

#include "build_info.h"
#include "character.h"
#include "crash.h"
#include "hd.h"
#include "host.h"
#include "log.h"
#include "game_host.h"
#include "in_memory.h"
#include "state.h"
#include "extra.h"
#include "PC/Achievements.hpp"
#include "PC/Link.hpp"
#include "PC/Values.hpp"
#include "bottom.h"
#include "buttons.h"
#include "hud.h"
#include "overlay.h"
#include "achievements.h"
#include "controls.h"
#include "discord.h"
#include "hotkeys.h"
#include "level.h"
#include "level_layer.h"
#include "link.h"
#include "retro.h"
#include "rewind.h"
#include "savestate.h"
#include "ui.h"
#include "update.h"
#include "title.h"
#include "files.h"
#include "minigames.h"
#include "widescreen.h"
#include "capture.h"
#include "gl_renderer.h"
#include "frontend/glad/glad.h"

using namespace melonDS;

// Laptops with two GPUs: the fast one, please (NVIDIA's and AMD's drivers look for these).
#ifdef _WIN32
extern "C"
{
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

namespace host
{
std::string UserDir = "user";
std::atomic<bool> StopRequested{false};
bool CoreDebugLog = false;
std::atomic<bool> SaveWritesBlocked{false};
std::atomic<bool> Blowing{false};
std::atomic<int> playerChosen{0};        // on the file select: 0 Mario, 1 Luigi, or one of the characters (settings.ini [game] player)
std::atomic<int> characterCount{0};      // of user/characters
}

namespace
{
render::Capture* theCapture = nullptr;   // the played console's picture capture
bool replaying = false;                  // the game plays frames again, to go back through them (the game's thread)

// What the crash report says about the game (crash.cpp): set as the game runs.
long crashFrame = 0;
const char* crashScene = "";
std::string CrashState()
{
    char buf[256];
    snprintf(buf, sizeof buf, "frame %ld, %s", crashFrame, crashScene);
    return buf;
}

// ---------------------------------------------------------------- options

// ---------------------------------------------------------------- the screen

// One screen: the top one (the bottom screen is not shown), but for the menus the game draws on
// the bottom screen (the title's game and file select, options, Mario vs. Luigi, the minigames),
// which take its place while they are up. Its shape (display.aspect): the window's (auto), or
// 4:3 (the DS's), 16:9 or 21:9; in levels the game draws a view that wide (screen/widescreen.cpp).
float AspectWidth(const std::string& aspect)   // the view's width in DS pixels; 0: the window's
{
    if (aspect == "4:3") return 256.0f;
    if (aspect == "16:10") return 192.0f * 16.0f / 10.0f;      // (tests: the Steam Deck's)
    if (aspect == "16:9") return 192.0f * 16.0f / 9.0f;
    if (aspect == "21:9") return 448.0f;
    return 0.0f;
}

struct Options
{
    std::string rom;
    bool headless = false;      // no window, no input, no sound: tests
    bool hidden = false;        // the real window, hidden, with no input and no sound: tests of presentation
    bool mute = false;
    long frames = -1;           // stop after this many frames (-1: until closed)
    std::set<long> shotAt;      // frames to capture (the game's two screens, nothing else)
    std::string shotDir = "test/shots";
    int scale = 2;
    bool fullscreen = false;
    std::string userDir;
    bool scaleGiven = false;
    bool testCrash = false;     // crash on purpose (a test of the crash report)
    bool glTest = false;        // draw every frame with the GPU renderer too and compare it with melonDS's
    bool glHi3D = false;        // in --gl-test, the GPU's 3D layer (not comparable pixel for pixel)
    bool noGameThread = false;  // drawing between frames: the game on the main thread too
    int glScale = 1;
    // The picture's frame rate: 0 the display's (frames drawn between the game's), -1 the game's
    // own (no frames between: 59.83, or 60 paced by the display), or a number of frames a second.
    int fps = 0;
    bool fpsGiven = false;
    std::string aspect;         // display.aspect / --aspect: auto, 4:3, 16:9, 21:9
    std::string menuButtons;    // input.menu_buttons / --menu-buttons: auto, original
    std::string titleSkip;      // --title-skip on|off (tests): the title goes straight to the Mario game
    bool levelLayer = true;     // --level-layer on|off (tests): a level's terrain drawn from the whole level's map
    uint32_t testPlace = 0;
    int testWorld = 0, testLevel = 0, testArea = 0;   // --test-level W-L[-A] (tests): every level loaded is this one
    bool log3DBlinks = false;   // --log-3d-blinks (tests): log 3D models missing from a frame but in the ones around it
    bool logTileChanges = false;   // --log-tile-changes (tests): log the level's tiles that change
    bool hold3D = true;         // --hold-3d on|off (tests): render::GLRenderer::Hold3D
    int tileColumns = 28;       // --tile-columns N (tests): nsmb::SetTileColumns
    long resetAt = -1;          // --reset-at F (tests): the DS is switched off and on before frame F
    std::vector<u32> peek;      // (tests) addresses whose 32-bit values go into the log
    std::set<long> dumpRam;     // (tests) frames after which main RAM is saved (ram_FRAME.bin in --shot-dir)
    long peekEvery = 60;
    long peekFrom = 0;
    struct Poke { u32 addr, value; long from, to; };
    struct Touch { long frame; bool down; int x, y; };
    std::vector<Touch> touch;   // --touch FRAME:X-Y,FRAME:-,... (tests): the lower screen touched from a frame on, or let go
    std::vector<Poke> poke;     // (tests) written before every frame from its frame on (each --poke its own)
    long pictureLog = 0;        // (tests) log this many pictures' timing from --picture-log-from on
    long pictureLogFrom = 0;
    int checkBetween = 0;       // --check-between N (tests): CheckBetween, from N odd pixels on
    std::string textures;       // --textures FILE|off (tests): this texture pack, whatever the settings say
    std::string elements;       // --elements FILE|off: likewise, the pack of the coins, the blocks and the HUD
    std::string character;      // --character FILE: this one in Mario's place (tests)
    std::string models;         // --models FILE|off: this model pack instead of the settings' (tests)
    std::string scenes;         // --scenes FILE|off: these backgrounds instead of the settings' (tests)
    std::string soundOut;       // --sound-out FILE (tests): the game's sound, 16 bits, two channels, as made
    double perfEvery = 30.0;    // --perf-every S: seconds between the "perf:" lines (tests)
    long modelsReport = 0;      // --models-report N: every N frames, where the models are and where the DS's would be (tests)
    std::string textureDump;    // --texture-dump DIR: the game's pictures the pack does not have go there (tools/textures)
    bool dsHud = false;         // --ds-hud (tests): a level's HUD where the game has it
    bool shotBetween = false;   // with --shot-at: also the pictures between the shot frame and the one before
    // --input: from each frame on, these DS keys are held (tests). Empty: the player's input.
    std::vector<std::pair<long, u32>> script;
    bool launcher = false;      // --launcher: the launcher, even when it is set to be skipped
    bool update = false;        // --update: the launcher, which installs the newest version if there is a newer one
    bool play = false;          // --play: the game at once, without the launcher
    int loadState = 0;          // --load-state N: the game starts from save state slot N
    // --state-script "F:save:N,F:load:N" (tests): save or load a state before frame F
    struct StateStep { long frame; bool save; int slot; };
    std::vector<StateStep> stateScript;
    // --rewind-script "F:N,F:N" (tests): after frame F the rewind button is held for N pictures
    struct RewindStep { long frame; int pictures; };
    std::vector<RewindStep> rewindScript;
    int linkPort = 0;           // --link-port (tests)
    std::string linkService;    // --link-service (tests)
    bool linkDirect = false;    // --link-direct (tests)
    bool linkLan = false;       // --link-lan (tests)
    std::string linkWay;        // --link-way (tests)
    int linkLag = 0, linkJitter = 0, linkLoss = 0;      // --link-faults MS:MS:PERCENT (tests): of what goes to other consoles
    std::string uiShots;        // --ui-shots DIR (tests): pictures of the launcher's pages (and the menu's)
    long uiShotAt = -1;         // --ui-shot-at F: the in-game menu's pages at frame F (else the launcher's only)
    // --ui-script "P:key Down,P:pad a,P:shot name,..." (tests): keys and a made-up controller's buttons before the window's pass P
    // (down for 3 passes; "hold a": to the end or "release a"), the mouse ("move X:Y", "click X:Y" in thousandths of the window, "wheel N"), the window's picture after
    // the pass (DIR/name.png of --ui-shots), or "quit".
    struct UiStep { long pass; std::string verb, arg; };
    std::vector<UiStep> uiScript;
};

// "120:A,130:-,400:START,600:A+RIGHT": keys held from each frame on ("-" releases all).
bool ParseScript(const std::string& text, std::vector<std::pair<long, u32>>& out)
{
    static const char* const names[] = {"A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L", "X", "Y", "ITEM"};
    size_t p = 0;
    while (p < text.size())
    {
        size_t c = text.find(',', p);
        std::string item = text.substr(p, c == std::string::npos ? std::string::npos : c - p);
        size_t colon = item.find(':');
        if (colon == std::string::npos) return false;
        long frame = atol(item.substr(0, colon).c_str());
        u32 keys = 0;
        std::string list = item.substr(colon + 1);
        size_t q = 0;
        while (q < list.size() && list != "-")
        {
            size_t plus = list.find('+', q);
            std::string k = list.substr(q, plus == std::string::npos ? std::string::npos : plus - q);
            int found = -1;
            for (int i = 0; i < 13; i++)
                if (k == names[i]) found = i;
            if (found < 0) return false;
            keys |= 1u << found;
            if (plus == std::string::npos) break;
            q = plus + 1;
        }
        out.push_back({frame, keys});
        if (c == std::string::npos) break;
        p = c + 1;
    }
    std::sort(out.begin(), out.end());
    return true;
}

bool WriteScreensPng(const std::string& path, const std::vector<u32>& top, const std::vector<u32>& bottom, int topW,
                     int bottomW, int h);

// (tests) --check-between: a picture halfway between two frames can only show what one of them has at that place or near it.
// What does not is a model that shattered, a hole in one, something that flew to another's place.
void CheckBetween(render::GLRenderer& gl, const render::Frame& now, int least, const std::string& dir, long frame)
{
    static render::Frame before;
    static std::vector<u32> pictureBefore;
    static int widthBefore = 0, saved = 0;
    const float scale = 2.0f;
    const int reach = 8;            // pixels of the picture: 4 of the DS's
    std::vector<u32> half, picture;
    const bool follows = before.number && before.number + 1 == now.number;
    if (follows)
    {
        gl.Upload(before, now);
        if (int differ = gl.DifferFromDS())
            fprintf(stderr, "test: error: frame %ld: %d 3D polygons are not as melonDS makes them\n", frame, differ);
        gl.Draw(scale, 0.5f);
        gl.Read(0, half);
        gl.Draw(scale, 1.0f);
    }
    else
    {
        gl.Upload(now);
        gl.Draw(scale, 1.0f);
    }
    gl.Read(0, picture);
    const int w = gl.Width(0), h = (int)picture.size() / std::max(1, w);
    if (follows && w == widthBefore && picture.size() == pictureBefore.size())
    {
        // The least and most of each color within reach, in both frames.
        const size_t n = picture.size();
        std::vector<uint8_t> odd(n, 0), lo(n), hi(n), a(n), b(n);
        for (int c = 0; c < 24; c += 8)
        {
            for (size_t i = 0; i < n; i++)
            {
                const uint8_t p = picture[i] >> c, q = pictureBefore[i] >> c;
                lo[i] = std::min(p, q);
                hi[i] = std::max(p, q);
            }
            for (int pass = 0; pass < 2; pass++)
            {
                a = lo;
                b = hi;
                const int step = pass ? w : 1;
                for (int d = -reach; d <= reach; d++)
                {
                    const ptrdiff_t off = (ptrdiff_t)d * step;
                    const size_t from = off < 0 ? (size_t)-off : 0, to = off > 0 ? n - (size_t)off : n;
                    for (size_t i = from; i < to; i++)
                    {
                        lo[i] = std::min(lo[i], a[i + off]);
                        hi[i] = std::max(hi[i], b[i + off]);
                    }
                }
            }
            for (size_t i = 0; i < n; i++)
            {
                const int v = half[i] >> c & 0xFF;
                odd[i] |= v + 24 < lo[i] || v > hi[i] + 24;
            }
        }
        int count = 0, x0 = w, y0 = h, x1 = 0, y1 = 0;
        for (size_t i = 0; i < n; i++)
            if (odd[i])
            {
                const int x = (int)(i % w), y = (int)(i / w);
                count++;
                x0 = std::min(x0, x); x1 = std::max(x1, x);
                y0 = std::min(y0, y); y1 = std::max(y1, y);
            }
        if (count >= least)
        {
            fprintf(stderr, "test: between frames %ld and %ld: %d odd pixels, %d,%d - %d,%d\n", frame - 1, frame, count, x0, y0, x1, y1);
            if (saved < 60)
            {
                std::vector<u32> all(n * 3);
                std::copy(pictureBefore.begin(), pictureBefore.end(), all.begin());
                std::copy(half.begin(), half.end(), all.begin() + (ptrdiff_t)n);
                std::copy(picture.begin(), picture.end(), all.begin() + (ptrdiff_t)n * 2);
                char name[80];
                snprintf(name, sizeof name, "/odd_%06ld_%d.png", frame, count);
                WriteScreensPng(dir + name, all, {}, w, 0, h * 3);
                snprintf(name, sizeof name, "/odd_%06ld.txt", frame);
                gl.DumpPairs(dir + name);
                saved++;
            }
        }
    }
    before = now;
    pictureBefore = std::move(picture);
    widthBefore = w;
}

void Usage()
{
    fprintf(stderr,
        "usage: replumbed [rom.nds] [options]\n"
        "  --headless         no window, no input, no sound (tests)\n"
        "  --hidden           a hidden window, no input, no sound (tests of the window path)\n"
        "  --mute             no sound\n"
        "  --frames N         stop after N frames\n"
        "  --shot-at A,B,...  save the screens at these frames (PNG, in --shot-dir)\n"
        "  --shot-dir DIR     where --shot-at writes (default test/shots)\n"
        "  --sound-out FILE   (tests) also write the game's sound here: 16 bits, two channels\n"
        "  --peek A,B[@F]     (tests) log the 32-bit values at these addresses (hex) every\n"
        "                     --peek-every N frames (default 60), from frame F on\n"
        "  --poke A=V[@F[-G]] (tests) write these 32-bit values (hex) before every frame, from frame F\n"
        "                     (up to frame G)\n"
        "                     (each --poke its own F)\n"
        "  --aspect A         the screen's shape: auto (the window's), 4:3 (the DS's), 16:9 or 21:9;\n"
        "                     wider than 4:3, levels show more of the stage (tests: 4:3 unless given)\n"
        "  --title-skip on|off  (tests) the title screen waits for any button, then shows the Mario\n"
        "                     game's file select (on; off with --input: the game's own first menu)\n"
        "  --test-level W-L-A (tests) every level the game loads is world W's level L, area A (a script that\n"
        "                     enters 1-1 plays that one)\n"
        "  --tile-columns N   (tests) the terrain that is 3D (pipes) is drawn in strips of N columns (4-28)\n"
        "  --reset-at F       (tests) the DS is switched off and on before frame F\n"
        "  --hold-3d on|off   (tests) terrain tiles the game draws in 3D (pipes) and stops drawing a frame\n"
        "                     before what replaces them, drawn that frame too (on), or as on a DS (off)\n"
        "  --log-tile-changes (tests) log the level's tiles that change\n"
        "  --log-3d-blinks    (tests) log 3D models (polygons by texture) missing from one or two frames\n"
        "                     but in the frames around them\n"
        "  --level-layer on|off  (tests) a level's terrain drawn from the whole level's tile map (on),\n"
        "                     or from the DS's 512-pixel BG map (off)\n"

        "  --menu-buttons M   auto: on controllers other than Nintendo's, A (Cross) accepts and B\n"
        "                     (Circle) goes back in menus; original: the DS's layout everywhere\n"
        "  --shot-between     with --shot-at and the window's GPU renderer: also save the pictures\n"
        "                     drawn between each shot frame and the one before (and the 3D pairs)\n"
        "  --check-between N  (tests, with the window's GPU renderer) log each picture halfway between two\n"
        "                     frames that has N or more pixels unlike anything near them in either, and\n"
        "                     save the first 60 in --shot-dir (the frame before, halfway, the frame)\n"
        "  --scale N          window size, in multiples of the DS screens (default 2)\n"
        "  --fullscreen       borderless fullscreen\n"
        "  --user DIR         the user folder (default: user/ beside the program)\n"
        "  --input SCRIPT     hold keys from given frames on: \"120:A,130:-,400:START+RIGHT\" (tests)\n"
        "  --gl-test          also draw every frame with the GPU renderer (a hidden window) and,\n"
        "                     at --gl-scale 1, compare it with melonDS's picture pixel for pixel\n"
        "  --gl-scale N       the GPU renderer's scale in --gl-test (default 1)\n"
        "  --fps N|native     the picture's frame rate: N frames a second, drawn between the game's\n"
        "                     frames (default: the display's refresh rate); native: the game's own\n"
        "  --no-game-thread   drawing between frames, run the game on the main thread (it has a\n"
        "                     thread of its own otherwise)\n"
        "  --launcher         show the launcher (also when it is set to be skipped)\n"
        "  --play             start the game at once, without the launcher\n"
        "  --load-state N     start the game from save state slot N (1-8)\n"
        "  --state-script S   (tests) \"F:save:N,F:load:N\": save or load slot N before frame F\n"
        "  --link-port N      (tests) the first UDP port of the link's in place of 29531\n"
        "  --match-poke A=V@N (tests) write this 32-bit value (hex) at the Nth frame of a match, the same one for both players\n"
        "  --link-way local|online (tests) without asking\n"
        "  --link-service URL (tests) another room service, --link-direct: without its relay\n"
        "  --link-lan         (tests) looks for players in the whole network, as a normal run does, not only on this computer\n"
        "  --link-code FILE   (tests) the host writes its room's code there, who joins reads it\n"
        "  --link-log FILE    (tests) writes where all that is in a level is, for each frame of a match\n"
        "  --link-faults A:B:C  (tests) what goes to other consoles is A ms late, up to B more, and C % of it is lost\n"
        "  --rewind-script S  (tests) \"F:N,F:N\": after frame F rewind for N pictures\n"
        "  --ui-script S      (tests, with --hidden) \"P:key Down,P:pad a,P:shot name,P:quit\": input for the window's pass P\n"
        "  --ui-shots DIR     (tests, with --hidden) save the launcher's pages as pictures in DIR, then stop\n"
        "                     (with --ui-shot-at F: the game starts, and the menu's pages at frame F)\n"
        "  --help             this list\n");
}

// ---------------------------------------------------------------- files

std::string ProgramDir()
{
    char* base = SDL_GetBasePath();
    std::string dir = base ? base : "./";
    if (base) SDL_free(base);
    while (dir.size() > 1 && (dir.back() == '/' || dir.back() == '\\')) dir.pop_back();
#ifndef _WIN32
    // An AppImage's folder, not the one it is mounted at.
    if (const char* appimage = getenv("APPIMAGE"))
    {
        std::string a = appimage;
        size_t slash = a.find_last_of('/');
        if (slash != std::string::npos) dir = a.substr(0, slash);
    }
#endif
    return dir;
}

void MakeDirs(const std::string& path)
{
    std::string p;
    for (size_t i = 0; i < path.size(); i++)
    {
        p += path[i];
        if ((path[i] == '/' || path[i] == '\\') && p.size() > 1 && p[p.size() - 2] != ':')
        {
#ifdef _WIN32
            _mkdir(p.c_str());
#else
            mkdir(p.c_str(), 0777);
#endif
        }
    }
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0777);
#endif
}

bool ReadFile(const std::string& path, std::vector<u8>& out)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len < 0) { fclose(f); return false; }
    out.resize((size_t)len);
    bool ok = fread(out.data(), 1, out.size(), f) == out.size();
    fclose(f);
    return ok;
}

bool WriteFileAtomic(const std::string& path, const u8* data, size_t len)
{
    std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(data, 1, len, f) == len;
    ok = fclose(f) == 0 && ok;
    if (!ok) { remove(tmp.c_str()); return false; }
#ifdef _WIN32
    return MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(tmp.c_str(), path.c_str()) == 0;
#endif
}

std::string Sha1Hex(const u8* data, size_t len)
{
    SHA1_CTX ctx;
    SHA1Init(&ctx);
    const size_t step = 1 << 20;
    for (size_t off = 0; off < len; off += step)
        SHA1Update(&ctx, data + off, (uint32_t)std::min(step, len - off));
    unsigned char digest[20];
    SHA1Final(digest, &ctx);
    char hex[41];
    for (int i = 0; i < 20; i++) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
    return hex;
}

// The GPU renderer's screens as a PNG: both, top above bottom, when they have the same width;
// the top one alone when it is wider (a wide view).
bool WriteScreensPng(const std::string& path, const std::vector<u32>& top, const std::vector<u32>& bottom, int topW,
                     int bottomW, int h);

// A PNG of the two screens, top above bottom (pixels as melonDS gives them: B, G, R, A).
bool WritePng(const std::string& path, const u32* top, const u32* bottom, int sw, int sh)
{
    // (each screen sw x sh; top above bottom)
    const int w = sw, h = sh * 2;
    std::vector<u8> raw;
    raw.reserve((size_t)(w * 3 + 1) * h);
    for (int y = 0; y < h; y++)
    {
        raw.push_back(0);
        const u32* row = y < sh ? top + (size_t)y * sw : bottom + (size_t)(y - sh) * sw;
        for (int x = 0; x < w; x++)
        {
            u32 p = row[x];
            raw.push_back((p >> 16) & 0xFF);
            raw.push_back((p >> 8) & 0xFF);
            raw.push_back(p & 0xFF);
        }
    }
    uLongf zlen = compressBound((uLong)raw.size());
    std::vector<u8> z(zlen);
    if (compress2(z.data(), &zlen, raw.data(), (uLong)raw.size(), 6) != Z_OK) return false;
    z.resize(zlen);
    std::vector<u8> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    auto chunk = [&](const char* type, const std::vector<u8>& body) {
        u32 n = (u32)body.size();
        u8 len[4] = {(u8)(n >> 24), (u8)(n >> 16), (u8)(n >> 8), (u8)n};
        png.insert(png.end(), len, len + 4);
        size_t start = png.size();
        png.insert(png.end(), type, type + 4);
        png.insert(png.end(), body.begin(), body.end());
        u32 crc = (u32)crc32(0, png.data() + start, (uInt)(png.size() - start));
        u8 c[4] = {(u8)(crc >> 24), (u8)(crc >> 16), (u8)(crc >> 8), (u8)crc};
        png.insert(png.end(), c, c + 4);
    };
    std::vector<u8> ihdr = {0, 0, (u8)(w >> 8), (u8)w, 0, 0, (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0};
    chunk("IHDR", ihdr);
    chunk("IDAT", z);
    chunk("IEND", {});
    return WriteFileAtomic(path, png.data(), png.size());
}

// ---------------------------------------------------------------- settings

// user/settings.ini: "[section]" then "key=value" lines. Only what differs from the defaults is
// written, so the log's copy of the file at the start lists exactly what the player changed.
using Settings = std::map<std::string, std::string>;   // "section.key" -> value

std::string AbsolutePath(const std::string& p)
{
#ifdef _WIN32
    char buf[MAX_PATH * 4];
    if (_fullpath(buf, p.c_str(), sizeof buf)) return buf;
#else
    if (char* r = realpath(p.c_str(), nullptr)) { std::string out = r; free(r); return out; }
#endif
    return p;
}

// The files and folders that were chosen: one in the program's folder is kept from there on, so that the folder can be moved.
bool IsPlace(const std::string& setting)
{
    return setting == "game.rom" || setting == "game.deluxe" || setting == "game.wii" || setting == "game.wii_textures";
}

std::string KeptPlace(const std::string& path)
{
    const std::string base = AbsolutePath(ProgramDir());
    const size_t n = base.size();
    if (path.size() < n + 2 || (path[n] != '/' && path[n] != '\\')) return path;
#ifdef _WIN32
    if (_strnicmp(path.c_str(), base.c_str(), n)) return path;
#else
    if (path.compare(0, n, base)) return path;
#endif
    return path.substr(n + 1);
}

std::string PlaceFrom(const std::string& kept)
{
    const std::filesystem::path p = std::filesystem::u8path(kept);
    return kept.empty() || p.has_root_directory() || p.has_root_name() ? kept : AbsolutePath(AbsolutePath(ProgramDir()) + "/" + kept);
}

Settings LoadSettings(const std::string& path)
{
    Settings s;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return s;
    char line[1024];
    std::string section;
    while (fgets(line, sizeof line, f))
    {
        std::string l = line;
        while (!l.empty() && (l.back() == '\n' || l.back() == '\r' || l.back() == ' ')) l.pop_back();
        size_t a = l.find_first_not_of(" \t");
        if (a == std::string::npos || l[a] == ';' || l[a] == '#') continue;
        l = l.substr(a);
        if (l[0] == '[') { section = l.substr(1, l.find(']') - 1); continue; }
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string key = l.substr(0, eq), value = l.substr(eq + 1);
        while (!key.empty() && key.back() == ' ') key.pop_back();
        while (!value.empty() && value[0] == ' ') value.erase(0, 1);
        s[section + "." + key] = IsPlace(section + "." + key) ? PlaceFrom(value) : value;
    }
    fclose(f);
    return s;
}

bool SaveSettings(const std::string& path, const Settings& s)
{
    std::string text = "; Replumbed: only settings that differ from the defaults are here.\n";
    std::string section = "\x01";
    for (const auto& [name, value] : s)
    {
        size_t dot = name.find('.');
        std::string sec = name.substr(0, dot), key = name.substr(dot + 1);
        if (sec != section) { text += "\n[" + sec + "]\n"; section = sec; }
        text += key + "=" + (IsPlace(name) ? KeptPlace(value) : value) + "\n";
    }
    return WriteFileAtomic(path, (const u8*)text.data(), text.size());
}

bool WriteScreensPng(const std::string& path, const std::vector<u32>& top, const std::vector<u32>& bottom, int topW,
                     int bottomW, int h)
{
    if (topW == bottomW) return WritePng(path, top.data(), bottom.data(), topW, h);
    return WritePng(path, top.data(), top.data() + (size_t)topW * (h / 2), topW, h / 2);   // (an odd last row is left out)
}

bool WritePng(const std::string& path, const u32* top, const u32* bottom, int sw, int sh);

// (tests) The window's picture as drawn so far (its back buffer) into a PNG.
bool SaveWindowPng(const std::string& path, int dw, int dh)
{
    std::vector<u32> px((size_t)dw * dh), rows((size_t)dw * dh);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, dw, dh, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
    for (int y = 0; y < dh; y++) memcpy(&rows[(size_t)y * dw], &px[(size_t)(dh - 1 - y) * dw], (size_t)dw * 4);
    const bool ok = WritePng(path, rows.data(), rows.data() + (size_t)dw * (dh / 2), dw, dh / 2);
    fprintf(stderr, "test: %s %s (the window, %dx%d)\n", ok ? "saved" : "error: could not save", path.c_str(), dw, dh);
    return ok;
}

// A save state's picture: the screen as last drawn (a framebuffer of w x h), made smaller on the
// GPU by halves (each step averages 2x2 pixels) to at most 400 pixels wide, then read back.
std::vector<u32> GrabThumb(GLuint srcFbo, int w, int h, int& outW, int& outH)
{
    std::vector<u32> out;
    if (!srcFbo || w <= 0 || h <= 0) return out;
    GLint drawWas = 0, readWas = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawWas);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readWas);
    std::vector<GLuint> fbos, texs;
    auto target = [&](int tw, int th) {
        GLuint tex = 0, fbo = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        texs.push_back(tex);
        fbos.push_back(fbo);
        return fbo;
    };
    GLuint src = srcFbo;
    const int finalW = std::min(w, 400), finalH = std::max(1, (int)std::lround((double)h * finalW / w));
    while (w > finalW * 2)
    {
        const int nw = w / 2, nh = std::max(1, h / 2);
        const GLuint dst = target(nw, nh);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, src);
        glBlitFramebuffer(0, 0, w, h, 0, 0, nw, nh, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        src = dst;
        w = nw;
        h = nh;
    }
    const GLuint dst = target(finalW, finalH);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, src);
    glBlitFramebuffer(0, 0, w, h, 0, 0, finalW, finalH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, dst);
    std::vector<u32> px((size_t)finalW * finalH);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, finalW, finalH, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
    out.resize(px.size());
    for (int y = 0; y < finalH; y++)   // (GL's rows from the bottom)
        memcpy(&out[(size_t)y * finalW], &px[(size_t)(finalH - 1 - y) * finalW], (size_t)finalW * 4);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)drawWas);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)readWas);
    glDeleteFramebuffers((GLsizei)fbos.size(), fbos.data());
    glDeleteTextures((GLsizei)texs.size(), texs.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    outW = finalW;
    outH = finalH;
    return out;
}

// ---------------------------------------------------------------- the save file

// The game writes its save memory a few bytes at a time; the file is written by a thread
// of its own, a second after the last change, so the game never waits for the disk.
class SaveWriter
{
public:
    void Start(const std::string& path)
    {
        Path = path;
        Thread = std::thread([this] { Run(); });
    }
    void Written(const u8* data, u32 len)
    {
        std::lock_guard<std::mutex> lock(M);
        Data.assign(data, data + len);
        Dirty = true;
        Last = std::chrono::steady_clock::now();
        CV.notify_one();
    }
    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(M);
            Quit = true;
            CV.notify_one();
        }
        if (Thread.joinable()) Thread.join();
    }

private:
    void Run()
    {
        std::unique_lock<std::mutex> lock(M);
        for (;;)
        {
            CV.wait_for(lock, std::chrono::milliseconds(250));
            if (Dirty && (Quit || std::chrono::steady_clock::now() - Last > std::chrono::seconds(1)))
            {
                std::vector<u8> copy = Data;
                Dirty = false;
                lock.unlock();
                bool ok = WriteFileAtomic(Path, copy.data(), copy.size());
                fprintf(stderr, ok ? "save: wrote the save file (%zu bytes)\n" : "save: error: could not write %zu bytes to the save file\n",
                        copy.size());
                lock.lock();
            }
            if (Quit && !Dirty) return;
        }
    }
    std::string Path;
    std::thread Thread;
    std::mutex M;
    std::condition_variable CV;
    std::vector<u8> Data;
    bool Dirty = false, Quit = false;
    std::chrono::steady_clock::time_point Last;
};
SaveWriter saveWriter;

// ---------------------------------------------------------------- input

enum DsKey { KeyA, KeyB, KeySelect, KeyStart, KeyRight, KeyLeft, KeyUp, KeyDown, KeyR, KeyL, KeyX, KeyY };

struct Input
{
    std::set<SDL_Scancode> held;    // the keyboard's keys (controls.h: what each does)
    std::set<SDL_Scancode> tapped;  // the ones that went down since the last picture, up again or not
    bool touching = false;
    int touchX = 0, touchY = 0;
};

// A controller made by Nintendo: its A is the right button, as on the DS, so its layout is the
// DS's in menus too.
bool NintendoPad(SDL_GameController* pad)
{
    switch (SDL_GameControllerGetType(pad))
    {
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return true;
    default: return false;
    }
}

std::string PadDescription(SDL_GameController* pad, int index)
{
    char guid[64];
    SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(index), guid, sizeof guid);
    const char* name = SDL_GameControllerName(pad);
    const char* kind = "unknown type";
    switch (SDL_GameControllerGetType(pad))
    {
    case SDL_CONTROLLER_TYPE_XBOX360: kind = "Xbox 360"; break;
    case SDL_CONTROLLER_TYPE_XBOXONE: kind = "Xbox One/Series"; break;
    case SDL_CONTROLLER_TYPE_PS3: kind = "PlayStation 3"; break;
    case SDL_CONTROLLER_TYPE_PS4: kind = "PlayStation 4"; break;
    case SDL_CONTROLLER_TYPE_PS5: kind = "PlayStation 5"; break;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO: kind = "Nintendo Switch Pro"; break;
    case SDL_CONTROLLER_TYPE_VIRTUAL: kind = "virtual (Steam Input or similar)"; break;
    default: break;
    }
    char buf[400];
    snprintf(buf, sizeof buf, "%s (%s layout, VID %04X PID %04X, guid %s%s)", name ? name : "?", kind,
             SDL_GameControllerGetVendor(pad), SDL_GameControllerGetProduct(pad), guid,
             SDL_GameControllerHasSensor(pad, SDL_SENSOR_GYRO) ? ", has a gyro" : "");
    return buf;
}

// ---------------------------------------------------------------- the PC

void LogPc()
{
    fprintf(stderr, "pc: CPU: %d logical cores, %s%s%s, %d MB RAM\n", SDL_GetCPUCount(),
            SDL_HasAVX2() ? "AVX2" : "no AVX2", SDL_HasAVX() ? ", AVX" : "", SDL_HasSSE41() ? ", SSE4.1" : "",
            SDL_GetSystemRAM());
#ifdef _WIN32
    {
        char name[128] = "";
        DWORD size = sizeof name;
        if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString",
                         RRF_RT_REG_SZ, nullptr, name, &size) == ERROR_SUCCESS)
        {
            std::string n = name;
            while (!n.empty() && n.back() == ' ') n.pop_back();
            fprintf(stderr, "pc: CPU model: %s\n", n.c_str());
        }
        MEMORYSTATUSEX mem{};
        mem.dwLength = sizeof mem;
        if (GlobalMemoryStatusEx(&mem))
            fprintf(stderr, "pc: RAM: %llu MB total, %llu MB free\n", (unsigned long long)(mem.ullTotalPhys >> 20),
                    (unsigned long long)(mem.ullAvailPhys >> 20));
    }
#else
    if (FILE* f = fopen("/proc/cpuinfo", "r"))
    {
        char line[256];
        while (fgets(line, sizeof line, f))
            if (!strncmp(line, "model name", 10))
            {
                const char* v = strchr(line, ':');
                if (v) { std::string n = v + 2; n.erase(n.find_last_not_of("\r\n ") + 1); fprintf(stderr, "pc: CPU model: %s\n", n.c_str()); }
                break;
            }
        fclose(f);
    }
#endif
}

// ---------------------------------------------------------------- frame pacing

double Now()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void SleepUntil(double t)
{
    for (;;)
    {
        double left = t - Now();
        if (left <= 0) return;
        if (left > 0.002) SDL_Delay((Uint32)((left - 0.0015) * 1000));
        else std::this_thread::yield();
    }
}

// The DS's own frame rate: 33.513982 MHz / (355 * 263 dots * 6 cycles).
const double kDsFps = 33513982.0 / (6.0 * 355.0 * 263.0);

// ---------------------------------------------------------------- where the game is

// ---------------------------------------------------------------- the console

// Switches the DS on: its clock, and the start of the game. realClock: the computer's time.
void SwitchOn(NDS& nds, const std::string& romPath, bool realClock, u32 parameter)
{
    nds.Reset();
    if (realClock)
    {
        time_t now = time(nullptr);
        struct tm tm = *localtime(&now);
        nds.RTC.SetDateTime(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    }
    nds.SetupDirectBoot(romPath);
    game::Start(parameter);
}

// A DS with the game inserted, switched on (melonDS's free BIOS and a generated firmware).
std::unique_ptr<NDS> MakeConsole(const std::vector<u8>& rom, const std::vector<u8>* save, const std::string& romPath,
                                 bool realClock)
{
    NDSArgs args;
    args.JIT = std::nullopt;
    args.OutputSampleRate = 48000.0;
    args.Interpolation = AudioInterpolation::Cubic;
    auto nds = std::make_unique<NDS>(std::move(args), nullptr);
    game::Attach(*nds);
    if (auto* soft = dynamic_cast<SoftRenderer*>(&nds->GPU.GetRenderer3D())) soft->SetThreaded(true, nds->GPU);
    // The 2D picture goes through the capture (melonDS's software renderer inside it), for the GPU renderer.
    {
        auto cap = std::make_unique<render::Capture>(nds->GPU);
        theCapture = cap.get();
        cap->SetFinish([](render::Frame& f) {
            nsmb::MarkMapCounters(f);
            nsmb::MarkStartCard(f);
            nsmb::MarkWindow(f);
            if (nsmb::HudLate()) f.hudDrawn &= ~(1u << PC_HUD_IN_PLAY);
        });
        nds->GPU.SetRenderer2D(std::move(cap));
        // The 3D scenes too (melonDS's threaded software 3D renderer inside), for the GPU's 3D layer.
        auto soft3d = std::make_unique<SoftRenderer>();
        SoftRenderer* softPtr = soft3d.get();
        auto cap3d = std::make_unique<render::Capture3D>(std::move(soft3d));
        theCapture->SetCapture3D(cap3d.get());
        nds->GPU.SetRenderer3D(std::move(cap3d));
        softPtr->SetThreaded(true, nds->GPU);
    }
    NDSCart::NDSCartArgs cartArgs{};
    if (save)
    {
        cartArgs.SRAM = std::make_unique<u8[]>(save->size());
        memcpy(cartArgs.SRAM.get(), save->data(), save->size());
        cartArgs.SRAMLength = (u32)save->size();
    }
    auto romCopy = std::make_unique<u8[]>(rom.size());
    memcpy(romCopy.get(), rom.data(), rom.size());
    auto cart = NDSCart::ParseROM(std::move(romCopy), (u32)rom.size(), nullptr, std::move(cartArgs));
    if (!cart) return nullptr;
    nds->SetNDSCart(std::move(cart));
    SwitchOn(*nds, romPath, realClock, 0);
    return nds;
}

}   // namespace

void host::SaveWritten(const uint8_t* data, uint32_t len, uint32_t, uint32_t, void*)
{
    if (!host::SaveWritesBlocked) saveWriter.Written(data, len);
}

// How to play together: the game asks (PC_LINK_ASK) until there is an answer, and doesn't when a state is loaded meanwhile.
std::atomic<double> askedAt{-1.0};
std::atomic<uint32_t> askedFor{0}, askAnswer{PC_LINK_WAITING};
double backUntil = -1.0;                // B is held for the game: out of its screen for joining a room
bool wayGiven = false;                  // --link-way: without asking
FILE* linkLog = nullptr;        // --link-log
std::string linkCode;           // --link-code
struct MatchPoke { uint32_t address, value; long step; };
std::vector<MatchPoke> matchPokes;      // --match-poke

// What the game asks of the link to other consoles, on its own thread.
// What the game's screens for connecting say (VSConnectScene.cpp: TextID), in a few words.
const char* ConnectText(uint32_t message)
{
    switch (message)
    {
    case 3: return "Waiting for Luigi...";
    case 4: return "Looking for Mario...";
    case 5: return "Luigi is here! Play a game?";
    case 6: return "Mario is here! Play a game?";
    case 7: return "Luigi has left.";
    case 8: return "Mario has left.";
    case 9: return "Please wait...";
    case PC_MESSAGE_INTERRUPTED: return "The connection was lost.";
    default: return "";
    }
}

// (tests) The room's code from the host's program to the other's.
void PassCode()
{
    static std::string last;
    const together::OnlineView v = together::OnlineNow();
    if (v.phase == together::OnlineView::Waiting && v.code != last)
    {
        std::ofstream(linkCode) << (last = v.code);
    }
    else if (v.phase == together::OnlineView::AskCode)
    {
        std::string code;
        std::ifstream(linkCode) >> code;
        if (code != last && together::EnterCode(code)) last = code;
    }
}

uint32_t LinkCall(PCLinkCall call, uint32_t a, uint32_t b)
{
    if (!linkCode.empty()) PassCode();
    switch (call)
    {
    case PC_LINK_HOST:
    {
        const PCLinkGame& g = game::At<PCLinkGame>(a);
        return together::Host(g.game, g.info, (int)std::min<uint32_t>(g.size, PC_LINK_INFO_SIZE), (int)g.most);
    }
    case PC_LINK_LOOK: return together::Look(a);
    case PC_LINK_HOSTS:
    {
        together::Found found[together::kHosts];
        together::Hosts(found);
        PCLinkHost* to = &game::At<PCLinkHost>(a);
        for (int i = 0; i < PC_LINK_HOST_COUNT; i++)
        {
            to[i] = PCLinkHost();
            to[i].size = found[i].there ? (uint32_t)std::max(1, found[i].size) : 0;
            memcpy(to[i].id, found[i].id, sizeof found[i].id);
            memcpy(to[i].info, found[i].info, sizeof to[i].info);
        }
        return 0;
    }
    case PC_LINK_CONNECT:
    {
        const int r = together::Connect((int)a);
        return r < 0 ? 2 : (uint32_t)r;
    }
    case PC_LINK_CLOSE_ENTRY: together::CloseEntry(); return 0;
    case PC_LINK_STEP:
    {
        static const uint32_t sum = game::Symbol("PC_matchSum");
        const uint32_t came = (uint32_t)together::Step((const uint8_t*)(uintptr_t)a, (uint8_t(*)[together::kPacket])(uintptr_t)b, game::At<uint32_t>(sum));
        static long step = 0;
        if (came && game::At<uint32_t>(sum))
        {
            for (const MatchPoke& k : matchPokes)
                if (k.step == step) game::At<uint32_t>(k.address) = k.value;
            step++;
        }
        if (came && linkLog && game::At<uint32_t>(sum))
        {
            static const uint32_t count = game::Symbol("PC_matchPartCount"), parts = game::Symbol("PC_matchParts");
            fprintf(linkLog, "%ld %08X\n", step - 1, game::At<uint32_t>(sum));
            for (uint32_t i = 0; i < game::At<uint32_t>(count); i++)
            {
                const PCMatchPart& p = (&game::At<PCMatchPart>(parts))[i];
                fprintf(linkLog, " %u:%u %.2f %.2f\n", p.guid, p.id, p.x / 4096.0, p.y / 4096.0);
            }
        }
        return came;
    }
    case PC_LINK_ONLINE: return together::GetWay() == together::Way::Online;
    case PC_LINK_ASK:
        if (wayGiven) return PC_LINK_CHOSEN;
        askedFor = a;
        askedAt = Now();
        return askAnswer.exchange(PC_LINK_WAITING);
    case PC_LINK_END: together::End(); return 0;
    case PC_LINK_NUMBER: return (uint32_t)together::Me();
    case PC_LINK_FAILED: return together::Failed();
    case PC_LINK_QUALITY: return (uint32_t)together::Quality();
    }
    return 0;
}

// From the game back to the start screen: the program starts again with it. The first one stays, without a window, until the last
// one ends: whatever started it (Steam) sees the game running.
// update: it loads and installs the newer version first. (After that the program's file is the new one.)
int StartAgain(char** argv, bool update)
{
#ifdef _WIN32
    const DWORD kAgain = 77, kAgainToUpdate = 78;       // (what the ones after the first end with, for the next)
    DWORD code = update ? kAgainToUpdate : kAgain;
    if (GetEnvironmentVariableW(L"NSMB_STARTED_AGAIN", nullptr, 0)) return (int)code;
    SetEnvironmentVariableW(L"NSMB_STARTED_AGAIN", L"1");
    while (code == kAgain || code == kAgainToUpdate)
    {
        std::wstring command = std::wstring(GetCommandLineW()) + L" --launcher" + (code == kAgainToUpdate ? L" --update" : L"");
        STARTUPINFOW si{};
        si.cb = sizeof si;
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return 1;
        AllowSetForegroundWindow(pi.dwProcessId);
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    return (int)code;
#else
    // (the same process, so whatever started it goes on seeing it)
    std::vector<char*> args;
    for (char** a = argv; *a; a++)
        if (strcmp(*a, "--launcher") && strcmp(*a, "--update")) args.push_back(*a);
    args.push_back((char*)"--launcher");
    if (update) args.push_back((char*)"--update");
    args.push_back(nullptr);
    if (DIR* d = opendir("/proc/self/fd"))
    {
        std::vector<int> open;
        while (dirent* e = readdir(d)) open.push_back(atoi(e->d_name));
        const int own = dirfd(d);
        for (int f : open)
            if (f > 2 && f != own) fcntl(f, F_SETFD, FD_CLOEXEC);
        closedir(d);
    }
    log_give_back();
    if (const char* image = getenv("APPIMAGE")) execv(image, args.data());
    execv("/proc/self/exe", args.data());
    return 1;
#endif
}

int main(int argc, char** argv)
{
    // First of all: the DS's own addresses, before anything else gets them.
    std::string noRoom;
    game::Reserve(noRoom);
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);           // (a connection that closes is an error where it is used, not the program's end)
    const long inMemory = KeepInMemory();
#endif
#ifdef _WIN32
    {
        // A window program (no console opens with it). Started from a console with options and no
        // redirection (--help, --setup), what it prints goes to that console.
        HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
        if (argc > 1 && (h == NULL || h == INVALID_HANDLE_VALUE) && AttachConsole(ATTACH_PARENT_PROCESS))
        {
            freopen("CONOUT$", "w", stdout);
            freopen("CONOUT$", "w", stderr);
        }
    }
#endif
    Options opt;
    for (int i = 1; i < argc; i++)
    {
        std::string a = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) { fprintf(stderr, "%s needs a value\n", a.c_str()); exit(2); }
            return argv[++i];
        };
        if (a == "--headless") { opt.headless = true; opt.mute = true; }
        else if (a == "--hidden") { opt.hidden = true; opt.mute = true; }
        else if (a == "--mute") opt.mute = true;
        else if (a == "--frames") opt.frames = atol(next().c_str());
        else if (a == "--shot-at")
        {
            std::string list = next();
            for (size_t p = 0; p < list.size();)
            {
                size_t c = list.find(',', p);
                opt.shotAt.insert(atol(list.substr(p, c - p).c_str()));
                if (c == std::string::npos) break;
                p = c + 1;
            }
        }
        else if (a == "--shot-dir") opt.shotDir = next();
        else if (a == "--scale") { opt.scale = std::max(1, atoi(next().c_str())); opt.scaleGiven = true; }
        else if (a == "--test-crash") opt.testCrash = true;
        else if (a == "--gl-test") opt.glTest = true;
        else if (a == "--shot-between") opt.shotBetween = true;
        else if (a == "--ds-hud") opt.dsHud = true;
        else if (a == "--textures") opt.textures = next();
        else if (a == "--elements") opt.elements = next();
        else if (a == "--texture-dump") opt.textureDump = next();
        else if (a == "--character") opt.character = next();
        else if (a == "--models") opt.models = next();
        else if (a == "--scenes") opt.scenes = next();
        else if (a == "--sound-out") opt.soundOut = next();
        else if (a == "--perf-every") opt.perfEvery = std::max(1.0, atof(next().c_str()));
        else if (a == "--models-report") opt.modelsReport = atol(next().c_str());
        else if (a == "--check-between") opt.checkBetween = std::max(1, atoi(next().c_str()));
        else if (a == "--picture-log") { opt.pictureLog = atol(next().c_str()); opt.pictureLogFrom = atol(next().c_str()); }
        else if (a == "--peek" || a == "--poke")
        {
            // A,B,... or A=V,B=V,... (hex), optionally @FRAME: from that frame on (pokes: @FROM-TO, up to TO)
            std::string v = next();
            long from = 0, to = LONG_MAX;
            const size_t at = v.find('@');
            if (at != std::string::npos)
            {
                from = atol(v.c_str() + at + 1);
                const size_t dash = v.find('-', at);
                if (dash != std::string::npos) to = atol(v.c_str() + dash + 1);
                v = v.substr(0, at);
            }
            size_t p = 0;
            while (p < v.size())
            {
                size_t comma = v.find(',', p);
                if (comma == std::string::npos) comma = v.size();
                const std::string item = v.substr(p, comma - p);
                const size_t eq = item.find('=');
                const u32 addr = (u32)strtoul(item.substr(0, eq).c_str(), nullptr, 16);
                if (a == "--peek") opt.peek.push_back(addr);
                else if (eq != std::string::npos) opt.poke.push_back({addr, (u32)strtoul(item.substr(eq + 1).c_str(), nullptr, 16), from, to});
                p = comma + 1;
            }
            if (a == "--peek") opt.peekFrom = from;
        }
        else if (a == "--touch")
        {
            const std::string v = next();
            for (size_t p = 0; p < v.size();)
            {
                const size_t e = std::min(v.find(',', p), v.size());
                Options::Touch s{};
                s.down = sscanf(v.substr(p, e - p).c_str(), "%ld:%d-%d", &s.frame, &s.x, &s.y) == 3;
                opt.touch.push_back(s);
                p = e + 1;
            }
        }
        else if (a == "--aspect") opt.aspect = next();
        else if (a == "--menu-buttons") opt.menuButtons = next();
        else if (a == "--title-skip") opt.titleSkip = next();
        else if (a == "--level-layer") opt.levelLayer = next() != "off";

        else if (a == "--log-3d-blinks") opt.log3DBlinks = true;
        else if (a == "--log-tile-changes") opt.logTileChanges = true;
        else if (a == "--hold-3d") opt.hold3D = next() != "off";
        else if (a == "--tile-columns") opt.tileColumns = atoi(next().c_str());
        else if (a == "--reset-at") opt.resetAt = atol(next().c_str());
        else if (a == "--test-level")
        {
            const std::string v = next();
            const size_t dash = v.find('-');
            opt.testWorld = atoi(v.c_str());
            opt.testLevel = dash == std::string::npos ? 1 : atoi(v.c_str() + dash + 1);
            const size_t second = dash == std::string::npos ? dash : v.find('-', dash + 1);
            opt.testArea = second == std::string::npos ? 0 : atoi(v.c_str() + second + 1);
            const size_t at = v.find('@'), comma = v.find(',');         // ...@X,Y: it starts there, in pixels
            if (at != std::string::npos && comma != std::string::npos) opt.testPlace = (uint32_t)atoi(v.c_str() + at + 1) << 16 | (atoi(v.c_str() + comma + 1) & 0xFFFF);
        }
        else if (a == "--dump-ram")
        {
            std::string v = next();
            for (size_t p = 0; p < v.size();)
            {
                size_t comma = v.find(',', p);
                if (comma == std::string::npos) comma = v.size();
                opt.dumpRam.insert(atol(v.substr(p, comma - p).c_str()));
                p = comma + 1;
            }
        }
        else if (a == "--peek-every") opt.peekEvery = std::max(1L, atol(next().c_str()));
        else if (a == "--fps") { std::string v = next(); opt.fps = v == "native" ? -1 : std::max(0, atoi(v.c_str())); opt.fpsGiven = true; }
        else if (a == "--gl-hi3d") opt.glHi3D = true;
        else if (a == "--no-game-thread") opt.noGameThread = true;
        else if (a == "--gl-scale") opt.glScale = std::max(1, atoi(next().c_str()));
        else if (a == "--fullscreen") opt.fullscreen = true;
        else if (a == "--user") opt.userDir = next();
        else if (a == "--input")
        {
            if (!ParseScript(next(), opt.script)) { fprintf(stderr, "--input: could not read the script\n"); return 2; }
        }
        else if (a == "--launcher") opt.launcher = true;
        else if (a == "--update") opt.launcher = opt.update = true;
        else if (a == "--ui-shots") opt.uiShots = next();
        else if (a == "--ui-script")
        {
            const std::string text = next();
            for (size_t p = 0; p < text.size();)
            {
                size_t e = text.find(',', p);
                if (e == std::string::npos) e = text.size();
                const std::string item = text.substr(p, e - p);
                const size_t colon = item.find(':'), space = item.find(' ');
                Options::UiStep st{atol(item.c_str()), item.substr(colon + 1, space == std::string::npos ? space : space - colon - 1),
                                   space == std::string::npos ? "" : item.substr(space + 1)};
                opt.uiScript.push_back(st);
                p = e + 1;
            }
        }
        else if (a == "--ui-shot-at") opt.uiShotAt = atol(next().c_str());
        else if (a == "--play") opt.play = true;
        else if (a == "--load-state") { opt.loadState = std::clamp(atoi(next().c_str()), 1, states::kSlots); opt.play = true; }
        else if (a == "--state-script")
        {
            const std::string v = next();
            for (size_t p = 0; p < v.size();)
            {
                size_t comma = v.find(',', p);
                if (comma == std::string::npos) comma = v.size();
                const std::string item = v.substr(p, comma - p);
                long f = 0;
                char op[8] = "";
                int slot = 0;
                if (sscanf(item.c_str(), "%ld:%7[a-z]:%d", &f, op, &slot) != 3 || (strcmp(op, "save") && strcmp(op, "load")))
                {
                    fprintf(stderr, "--state-script: could not read \"%s\"\n", item.c_str());
                    return 2;
                }
                opt.stateScript.push_back({f, !strcmp(op, "save"), std::clamp(slot, 1, states::kSlots)});
                p = comma + 1;
            }
        }
        else if (a == "--link-port") opt.linkPort = atoi(next().c_str());
        else if (a == "--link-service") opt.linkService = next();
        else if (a == "--link-direct") opt.linkDirect = true;
        else if (a == "--link-lan") opt.linkLan = true;
        else if (a == "--link-way") opt.linkWay = next();
        else if (a == "--link-code") linkCode = next();
        else if (a == "--match-poke")
        {
            MatchPoke k{};
            const std::string v = next();
            if (sscanf(v.c_str(), "%x=%x@%ld", &k.address, &k.value, &k.step) == 3) matchPokes.push_back(k);
        }
        else if (a == "--link-log") linkLog = fopen(next().c_str(), "w");
        else if (a == "--link-faults") sscanf(next().c_str(), "%d:%d:%d", &opt.linkLag, &opt.linkJitter, &opt.linkLoss);
        else if (a == "--rewind-script")
        {
            const std::string v = next();
            for (size_t p = 0; p < v.size();)
            {
                size_t comma = v.find(',', p);
                if (comma == std::string::npos) comma = v.size();
                Options::RewindStep st{};
                if (sscanf(v.substr(p, comma - p).c_str(), "%ld:%d", &st.frame, &st.pictures) == 2) opt.rewindScript.push_back(st);
                p = comma + 1;
            }
        }
        else if (a == "--help" || a == "-h") { Usage(); return 0; }
        else if (!a.empty() && a[0] == '-') { fprintf(stderr, "unknown option %s\n", a.c_str()); Usage(); return 2; }
        else opt.rom = a;
    }

    // Portable: everything the program writes is in user/ beside it, or in the folder that RecompLauncher keeps for it.
    const char* const launchersData = getenv("RECOMPLAUNCHER_DATA");
    host::UserDir = !opt.userDir.empty() ? opt.userDir : launchersData && *launchersData ? launchersData : ProgramDir() + "/user";
    if (const char* mode = getenv("RECOMPLAUNCHER_MODE"); mode && !strcmp(mode, "bigpicture")) opt.fullscreen = true;
    MakeDirs(host::UserDir);
    log_start((host::UserDir + "/logs").c_str());
    log_start_lines();
    crash::Install(CrashState);
    fprintf(stderr, "start: the user folder (saves, settings, logs): %s\n", host::UserDir.c_str());
    {
        const std::string test = host::UserDir + "/write_test";
        FILE* f = fopen(test.c_str(), "wb");
        if (f) fclose(f), remove(test.c_str());
        else
        {
            fprintf(stderr, "start: error: the user folder can't be written to: %s\n", strerror(errno));
            log_finish("nowhere to save");
            if (!opt.headless && !opt.hidden)
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Replumbed", ("Nothing can be saved in this folder:\n" + host::UserDir +
                                         "\n\nMove Replumbed to a folder that you can write to.").c_str(), nullptr);
            return 1;
        }
    }
    LogPc();
#ifndef _WIN32
    if (inMemory) fprintf(stderr, "start: %ld kB of the program copied into its own memory (the AppImage's files can go before it does)\n", inMemory);
#endif
    if (!noRoom.empty())
    {
        fprintf(stderr, "start: error: %s\n", noRoom.c_str());
        log_finish("no room for the DS's memory");
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Replumbed",
                                 "The addresses that the game needs in memory are taken by another program that loads into this one "
                                 "(an overlay or an antivirus program, for example). Start the game again; the log in user/logs says more.", nullptr);
        return 1;
    }

    // Settings: the file's values, then the command line's over them. The launcher's and the menu's
    // changes go into the same map and are saved as they are made (only what differs from the
    // defaults is written).
    const std::string settingsPath = host::UserDir + "/settings.ini";
    Settings settings = LoadSettings(settingsPath);
    log_settings_file(settingsPath.c_str());
    auto setting = [&](const char* key, const char* def = "") {
        auto it = settings.find(key);
        return it == settings.end() ? std::string(def) : it->second;
    };
    auto saveSettings = [&]() {
        if (!SaveSettings(settingsPath, settings)) fprintf(stderr, "settings: error: could not save %s\n", settingsPath.c_str());
    };
    const bool testRun = opt.headless || opt.hidden || !opt.script.empty();
    const bool romFromCommandLine = !opt.rom.empty();
    if (opt.rom.empty()) opt.rom = setting("game.rom");
    if (!opt.scaleGiven && settings.count("display.scale"))
    {
        opt.scale = std::max(1, atoi(setting("display.scale").c_str()));
        opt.scaleGiven = true;
    }
    const bool aspectGiven = !opt.aspect.empty(), menuButtonsGiven = !opt.menuButtons.empty(), fullscreenGiven = opt.fullscreen;
    std::atomic<bool> soundMuted{false};   // audio.mute: the sound device stays open, silent
    std::atomic<int> soundVolume{100};     // audio.volume, percent
    bool vsyncWanted = true;               // display.vsync
    // (again after the launcher, whose settings the game starts with)
    auto applySettings = [&]() {
        if (!fullscreenGiven) opt.fullscreen = setting("display.fullscreen") == "1";
        // The screen's shape: the setting, or the window's; tests keep the DS's own unless told.
        if (!aspectGiven) opt.aspect = setting("display.aspect", testRun ? "4:3" : "auto");
        if (opt.aspect != "auto" && AspectWidth(opt.aspect) == 0.0f)
        {
            fprintf(stderr, "settings: warning: aspect %s: not auto, 4:3, 16:9 or 21:9 (32:9 is not done yet); auto instead\n",
                    opt.aspect.c_str());
            opt.aspect = "auto";
        }
        if (!menuButtonsGiven) opt.menuButtons = setting("input.menu_buttons", "auto");
        // display.fps: the picture's frame rate (a number, or native: the game's own 59.83); without it,
        // the display's refresh rate.
        if (!opt.fpsGiven && settings.count("display.fps"))
            opt.fps = setting("display.fps") == "native" ? -1 : std::max(0, atoi(setting("display.fps").c_str()));
        vsyncWanted = setting("display.vsync", "1") != "0";
        soundMuted = setting("audio.mute") == "1";
        soundVolume = std::clamp(atoi(setting("audio.volume", "100").c_str()), 0, 100);
    };
    applySettings();
    hotkeys::Load(settings);
    controls::Load(settings);
    achievements::Setup(host::UserDir);
    together::Setup linkSetup;
    linkSetup.program = game::Program();
    linkSetup.loopback = testRun && !opt.linkLan;
    linkSetup.port = opt.linkPort;
    linkSetup.service = opt.linkService;
    linkSetup.direct = opt.linkDirect;
    linkSetup.lagMs = opt.linkLag, linkSetup.jitterMs = opt.linkJitter, linkSetup.lossPercent = opt.linkLoss;
    together::Begin(linkSetup);
    wayGiven = !opt.linkWay.empty();
    together::SetWay(opt.linkWay == "online" ? together::Way::Online : together::Way::Local);
    game::OnEvent([](uint32_t event, uint32_t a, uint32_t b, uint32_t c) -> uint32_t {
        if (event == PC_EVENT_LINK) return LinkCall((PCLinkCall)a, b, c);
        if (replaying) return 0;        // (it did all of that the first time)
        if (event == PC_EVENT_ACHIEVEMENT) achievements::FromGame(a);
        else if (event == PC_EVENT_CHARACTER)
        {
            const int all = 2 + host::characterCount;
            host::playerChosen = (host::playerChosen + (int)a + all) % all;
            game::SetValue(PC_LUIGI, host::playerChosen == 1);
        }
        return 0;
    });
    achievements::SetOn(setting("achievements.on", "1") == "1");
    retro::Start(host::UserDir, NSMB_VERSION, testRun);
    discord::Start("v" NSMB_VERSION NSMB_PLAYTEST, testRun, setting("discord.status", "1") == "1");
    // (RecompLauncher updates what it starts; a test looks for a newer version only when it brings its own list of them)
    const bool updates = !getenv("RECOMPLAUNCHER") && (!testRun || getenv("NSMB_UPDATE_LIST"));
    if (updates) update::Start(ProgramDir(), NSMB_VERSION);
    if (updates && (opt.update || setting("update.check", "1") == "1")) update::Check();
    if (opt.testCrash) fprintf(stderr, "test: --test-crash: the program will crash on purpose after 60 frames\n");

    if (getenv("SDL_AUDIO_DRIVER") && !strcmp(getenv("SDL_AUDIO_DRIVER"), "dummy")) opt.mute = true;
    Uint32 sdlFlags = SDL_INIT_TIMER | SDL_INIT_EVENTS;
    if (!opt.headless) sdlFlags |= SDL_INIT_VIDEO;
    if (!opt.headless && !opt.hidden) sdlFlags |= SDL_INIT_GAMECONTROLLER;
    if (opt.hidden && !opt.uiScript.empty())
    {
        // (a test's made-up controller, and none of the real ones)
        for (const char* driver : {"SDL_JOYSTICK_HIDAPI", "SDL_JOYSTICK_RAWINPUT", "SDL_JOYSTICK_WGI", "SDL_XINPUT_ENABLED", "SDL_DIRECTINPUT_ENABLED"})
            SDL_SetHint(driver, "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        sdlFlags |= SDL_INIT_GAMECONTROLLER;
    }
    if (!opt.mute) sdlFlags |= SDL_INIT_AUDIO;
    // Real pixels on scaled Windows desktops (otherwise Windows stretches the window and it looks soft).
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
    // Controllers' buttons by position (SDL's A is the bottom one on every controller, Nintendo's too).
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    if (SDL_Init(sdlFlags) != 0)
    {
        fprintf(stderr, "start: error: SDL did not start: %s\n", SDL_GetError());
        log_finish("SDL did not start");
        return 1;
    }
    {
        SDL_version v;
        SDL_GetVersion(&v);
        fprintf(stderr, "start: SDL %d.%d.%d, %s%s\n", v.major, v.minor, v.patch,
                opt.headless ? "headless (no window, no input, no sound)" : "windowed", opt.mute && !opt.headless ? ", muted" : "");
    }

    // ---- the window (first: the launcher is drawn in it, then the game)
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    SDL_GLContext playContext = nullptr;
    std::unique_ptr<render::GLRenderer> playGL;
    std::unique_ptr<render::Overlay> overlay;   // the world's overview panel, the star coins and stored item
    bool vsync = false;
    SDL_RendererInfo ri{};
    std::vector<SDL_GameController*> pads;
    // Controllers come and go (SDL's events): opened here, for the game, the menu and the shortcuts.
    auto padAdded = [&](int index) {
        if (opt.hidden && !SDL_JoystickIsVirtual(index)) return;
        SDL_GameController* p = SDL_GameControllerOpen(index);
        if (!p) return;
        pads.push_back(p);
        fprintf(stderr, "input: controller connected: %s; in menus %s\n", PadDescription(p, index).c_str(),
                opt.menuButtons == "original" || NintendoPad(p)
                    ? "the DS's layout (the right button accepts, the bottom one goes back)"
                    : "the bottom button (A, Cross) accepts and the right one (B, Circle) goes back");
    };
    auto padRemoved = [&](SDL_JoystickID id) -> SDL_GameController* {
        for (size_t i = 0; i < pads.size(); i++)
            if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[i])) == id)
            {
                SDL_GameController* p = pads[i];
                fprintf(stderr, "input: controller removed: %s\n", SDL_GameControllerName(p));
                SDL_GameControllerClose(p);
                pads.erase(pads.begin() + (ptrdiff_t)i);
                return p;
            }
        return nullptr;
    };
    auto setFullscreen = [&](bool on) {
        if (!window) return;
        SDL_SetWindowFullscreen(window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
        fprintf(stderr, "display: %s\n", on ? "borderless fullscreen" : "a window");
    };
    if (!opt.headless)
    {
        if (!opt.scaleGiven)
        {
            SDL_Rect usable{};
            if (SDL_GetDisplayUsableBounds(0, &usable) == 0 && usable.h > 0)
                opt.scale = std::max(1, (int)(usable.h * 0.8) / 192);
        }
        Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_OPENGL;
        if (opt.hidden) flags |= SDL_WINDOW_HIDDEN;
        if (opt.fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        const std::string windowTitle = std::string("Replumbed v") + NSMB_VERSION + NSMB_PLAYTEST;
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        window = SDL_CreateWindow(windowTitle.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  (int)std::lround((AspectWidth(opt.aspect) > 0 ? AspectWidth(opt.aspect) : 192.0f * 16.0f / 9.0f) * opt.scale),
                                  192 * opt.scale, flags);
        if (!window) { fprintf(stderr, "display: error: no window: %s\n", SDL_GetError()); log_finish("no window"); return 1; }
        // The picture: the GPU renderer (OpenGL 3.3), drawn at the window's size; without it, melonDS's
        // own picture through SDL's renderer.
        std::string glWhy;
        playContext = SDL_GL_CreateContext(window);
        if (playContext && gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
        {
            playGL = std::make_unique<render::GLRenderer>();
            if (!playGL->Init(glWhy)) playGL.reset();
            else
            {
                playGL->SetHold3D(opt.hold3D, opt.logTileChanges);
                overlay = std::make_unique<render::Overlay>();
                std::string why;
                if (!overlay->Init(why))
                {
                    fprintf(stderr, "gpu: error: the overlay did not start (no world overview, star coins or stored item): %s\n",
                            why.c_str());
                    overlay.reset();
                }
            }
        }
        else glWhy = std::string("no OpenGL 3.3 context: ") + SDL_GetError();
        if (playGL)
        {
            vsync = SDL_GL_SetSwapInterval(opt.textureDump.empty() ? 1 : 0) == 0 && opt.textureDump.empty();
            ri.name = "OpenGL (the GPU renderer)";
            fprintf(stderr, "gpu: %s, %s, OpenGL %s\n", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER),
                    (const char*)glGetString(GL_VERSION));
            // NVIDIA's driver hands its work to a thread of its own once a program has drawn enough, and all stood still for a third of
            // a second then: at the first world map. It doesn't for a program that wants to be told of errors at once.
            if (const char* vendor = (const char*)glGetString(GL_VENDOR); vendor && strstr(vendor, "NVIDIA"))
            {
                glEnable(0x92E0);           // GL_DEBUG_OUTPUT
                glEnable(0x8242);           // GL_DEBUG_OUTPUT_SYNCHRONOUS
                while (glGetError() != GL_NO_ERROR) {}
            }
            // The launcher and the menu (not for tests: they never take input).
            if (!opt.hidden || !opt.uiShots.empty() || !opt.uiScript.empty()) ui::Init(window, playContext);
        }
        else
        {
            fprintf(stderr, "display: error: the GPU renderer did not start (%s): melonDS's picture is shown instead\n",
                    glWhy.c_str());
            if (playContext) { SDL_GL_DeleteContext(playContext); playContext = nullptr; }
            renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
            vsync = renderer != nullptr;
            if (!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
            SDL_GetRendererInfo(renderer, &ri);
        }
    }
    // The packs by name: the textures in user/textures, the elements (coins, blocks, items, the HUD) in user/elements, the models
    // in user/models, the backgrounds in user/scenes. Those to play as in user/characters.
    std::vector<std::string> texturePacks, elementPacks, modelPacks, scenePacks, characters;
    auto findPacks = [&]() {
        const auto find = [](const char* folder, const char* kind) {
            std::vector<std::string> names;
            std::error_code none;
            for (const auto& e : std::filesystem::directory_iterator(std::filesystem::u8path(host::UserDir + "/" + folder), none))
                if (e.path().extension() == kind) names.push_back(e.path().stem().u8string());
            std::sort(names.begin(), names.end());
            return names;
        };
        texturePacks = find("textures", ".nsmbhd");
        elementPacks = find("elements", ".nsmbhd");
        modelPacks = find("models", ".nsmbmodels");
        scenePacks = find("scenes", ".nsmbscenes");
        characters = find("characters", ".nsmbcharacter");
        host::characterCount = (int)characters.size();
    };
    findPacks();
    // (the menu's lettering is in it, whether its elements are shown or not)
    auto menuElements = [&]() -> std::string {
        if (!opt.elements.empty() && opt.elements != "off") return opt.elements;
        const std::string want = setting("display.elements", "auto");
        for (const std::string& p : elementPacks)
            if (want == "auto" || want == "off" || want == p) return host::UserDir + "/elements/" + p + ".nsmbhd";
        return {};
    };
    ui::UseElements(menuElements());
    const std::string versionText = std::string("v") + NSMB_VERSION + NSMB_PLAYTEST;
    const std::string kUsaSha1 = "a22713711b5cd58dfbafc9688dadea66c59888ce";
    // Save states (user/states): the launcher shows them too (it takes only the USA ROM; the game's
    // own ROM is set again once it is read).
    states::Setup(host::UserDir, kUsaSha1, versionText);

    // ---- the launcher
    // When the program is started on its own: the ROM, save states, the settings, and Play. Not for tests or --play, nor when
    // it is set to be skipped (launcher.skip) and there is a ROM.
    auto romProblem = [&](const std::string& path) -> std::string {
        if (path.empty()) return "No ROM chosen yet.";
        std::vector<u8> data;
        if (!ReadFile(path, data) || data.size() < 0x200) return "The ROM could not be read.";
        const std::string sha = Sha1Hex(data.data(), data.size());
        if (sha == kUsaSha1) return {};
        char t[13] = {}, c[5] = {};
        memcpy(t, data.data(), 12);
        memcpy(c, data.data() + 12, 4);
        for (char& ch : t) if (ch && (ch < 32 || ch > 126)) ch = '?';
        for (char& ch : c) if (ch && (ch < 32 || ch > 126)) ch = '?';
        return std::string("This is not New Super Mario Bros. (USA): it is ") + t + " (" + c + "), SHA-1 " + sha + ".";
    };
    // The HD graphics from Deluxe (hd.h): made while the start screen or the game goes on. whenReady: they are there, and nothing may
    // have the old ones open until they have their place.
    const std::string kHdMade = std::to_string(hd::kMaker), kHdFailed = "failed " + kHdMade;
    std::string hdProblem = setting("game.deluxe_made") == kHdFailed ? "The HD graphics could not be made." : "";
    const bool canMakeHd = !testRun || !opt.uiScript.empty() ? hd::CanMake(ProgramDir()) : false;
    auto makeHd = [&](const std::string& rom, const std::string& folder) {
        const std::string files = hd::GameFiles(folder), wii = setting("game.wii").empty() ? "" : hd::WiiFiles(setting("game.wii"));
        if (setting("game.wii_textures").empty())               // (none was chosen: the one that Dolphin uses)
            if (const std::string own = hd::DolphinsTextures(); !own.empty()) settings["game.wii_textures"] = own;
        const std::string pack = setting("game.wii_textures").empty() ? "" : hd::WiiTextures(setting("game.wii_textures"));
        hdProblem = files.empty() ? "Its files are not there." : hd::Start(ProgramDir(), rom, files, wii, pack, host::UserDir) ? "" : "They could not be made.";
        if (!hdProblem.empty()) fprintf(stderr, "hd: error: %s (%s)\n", hdProblem.c_str(), folder.c_str());
    };
    auto hdEnded = [&](const std::function<void()>& close) {
        std::string problem;
        if (!hd::Ended(problem)) return false;
        if (hd::MakesCharacter())
        {
            if (problem.empty() && !hd::Take(host::UserDir)) problem = "It could not be put in its place.";
            const std::string name = hd::Character();
            fprintf(stderr, "hd: %s\n", problem.empty() ? ("the character is ready: " + name).c_str() : ("error: " + problem).c_str());
            if (problem.empty()) settings["game.player"] = name, saveSettings();
            findPacks();
            ui::Toast(problem.empty() ? name + ": ready" : problem, problem.empty() ? 3.5 : 8.0);
            return true;
        }
        if (problem.empty())
        {
            close();
            if (!hd::Take(host::UserDir)) problem = "The packs could not be put in their place.";
        }
        hdProblem = problem;
        settings["game.deluxe_made"] = problem.empty() ? kHdMade : kHdFailed;       // (it is tried again when the folder is chosen again)
        fprintf(stderr, "hd: %s\n", problem.empty() ? "the packs are ready" : ("error: " + problem).c_str());
        saveSettings();
        findPacks();
        ui::Toast("HD graphics: " + (problem.empty() ? "ready" : problem), problem.empty() ? 3.5 : 8.0);
        return true;
    };
    int startSlot = opt.loadState;   // a save state the game starts from (--load-state, the launcher)
    bool showLauncher = ui::Ready() && (opt.launcher || (!testRun && !opt.play)) && !opt.glTest;
    long uiPass = 0;
    std::vector<std::pair<long, Options::UiStep>> uiHeld;   // (until which pass)
    if (!opt.uiScript.empty() && SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0) < 0)
        fprintf(stderr, "test: no made-up controller: %s\n", SDL_GetError());
    auto uiScriptInput = [&](const Options::UiStep& st, bool down) {
        if (st.verb == "key")
        {
            SDL_Event e{};
            e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
            e.key.windowID = SDL_GetWindowID(window);
            e.key.state = down ? SDL_PRESSED : SDL_RELEASED;
            e.key.keysym.scancode = SDL_GetScancodeFromName(st.arg.c_str());
            e.key.keysym.sym = SDL_GetKeyFromScancode(e.key.keysym.scancode);
            SDL_PushEvent(&e);
        }
        else if (st.verb == "type")
        {
            SDL_Event e{};
            e.type = SDL_TEXTINPUT;
            e.text.windowID = SDL_GetWindowID(window);
            snprintf(e.text.text, sizeof e.text.text, "%s", st.arg.c_str());
            if (down) SDL_PushEvent(&e);
        }
        else if (st.verb == "move" || st.verb == "click" || st.verb == "wheel")
        {
            // (X:Y in thousandths of the window; the wheel's lines)
            SDL_Event e{};
            int x = 0, y = 0, w = 0, h = 0;
            SDL_GetWindowSize(window, &w, &h);
            if (st.verb == "wheel")
            {
                if (!down) return;
                e.type = SDL_MOUSEWHEEL;
                e.wheel.windowID = SDL_GetWindowID(window);
                e.wheel.y = atoi(st.arg.c_str());
                e.wheel.preciseY = (float)e.wheel.y;
                SDL_PushEvent(&e);
                return;
            }
            sscanf(st.arg.c_str(), "%d:%d", &x, &y);
            x = x * w / 1000, y = y * h / 1000;
            e.type = SDL_MOUSEMOTION;
            e.motion.windowID = SDL_GetWindowID(window);
            e.motion.x = x, e.motion.y = y;
            SDL_PushEvent(&e);
            if (st.verb == "move") return;
            e = {};
            e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
            e.button.windowID = SDL_GetWindowID(window);
            e.button.button = SDL_BUTTON_LEFT;
            e.button.state = down ? SDL_PRESSED : SDL_RELEASED;
            e.button.clicks = 1;
            e.button.x = x, e.button.y = y;
            SDL_PushEvent(&e);
        }
        else if (pads.empty()) return;
        else if (st.verb == "tap")
        {
            // (down and up again before the picture)
            for (int now = 1; down && now >= 0; now--)
            {
                SDL_JoystickSetVirtualButton(SDL_GameControllerGetJoystick(pads[0]), SDL_GameControllerGetButtonFromString(st.arg.c_str()), (Uint8)now);
                SDL_JoystickUpdate();
            }
        }
        else if (const SDL_GameControllerAxis axis = SDL_GameControllerGetAxisFromString(st.arg.c_str()); axis != SDL_CONTROLLER_AXIS_INVALID)
            SDL_JoystickSetVirtualAxis(SDL_GameControllerGetJoystick(pads[0]), axis, down ? 32767 : axis >= SDL_CONTROLLER_AXIS_TRIGGERLEFT ? -32768 : 0);
        else
            SDL_JoystickSetVirtualButton(SDL_GameControllerGetJoystick(pads[0]), SDL_GameControllerGetButtonFromString(st.arg.c_str()), down);
    };
    // Before a pass's events, and after its picture is drawn (false: the script ends the program).
    auto uiScriptBefore = [&] {
        if (opt.uiScript.empty()) return;
        uiPass++;
        for (size_t i = 0; i < uiHeld.size();)
            if (uiHeld[i].first <= uiPass) uiScriptInput(uiHeld[i].second, false), uiHeld.erase(uiHeld.begin() + (ptrdiff_t)i);
            else i++;
        for (const Options::UiStep& st : opt.uiScript)
        {
            if (st.pass != uiPass || st.verb == "shot" || st.verb == "quit") continue;
            uiScriptInput(st, st.verb != "release");
            if (st.verb != "hold" && st.verb != "release") uiHeld.push_back({uiPass + 3, st});
        }
    };
    auto uiScriptAfter = [&](int dw, int dh) {
        for (const Options::UiStep& st : opt.uiScript)
        {
            if (st.pass != uiPass) continue;
            if (st.verb == "shot")
            {
                MakeDirs(opt.uiShots);
                SaveWindowPng(opt.uiShots + "/" + st.arg + ".png", dw, dh);
            }
            if (st.verb == "quit") return false;
        }
        return true;
    };
    const bool uiPages = !opt.uiShots.empty() && opt.uiScript.empty();
    if (uiPages) showLauncher = ui::Ready();   // (tests: the launcher's pages, then the game or the end)
    int uiShotPass = 0;
    if (showLauncher && !opt.launcher && setting("launcher.skip") == "1")
    {
        if (romProblem(opt.rom).empty())
        {
            showLauncher = false;
            fprintf(stderr, "start: the launcher is skipped (launcher.skip): the game starts at once\n");
        }
        else fprintf(stderr, "start: the launcher is set to be skipped, but there is no ROM to play: the launcher\n");
    }
    if (showLauncher)
    {
        fprintf(stderr, "start: the launcher\n");
        ui::Model m;
        const auto packsOf = [&](ui::Model& to) {
            to.texturePacks = texturePacks;
            to.elementPacks = elementPacks;
            to.modelPacks = modelPacks;
            to.scenePacks = scenePacks;
            to.characters = characters;
            to.hdMade = !elementPacks.empty() && !modelPacks.empty() && !scenePacks.empty();
        };
        packsOf(m);
        m.canMakeHd = canMakeHd;
        m.updates = updates;
        m.programDir = ProgramDir();
        m.deluxe = setting("game.deluxe");
        m.wii = setting("game.wii");
        m.wiiTextures = setting("game.wii_textures");
        m.settings = &settings;
        m.version = versionText;
        m.userDir = AbsolutePath(host::UserDir);
        m.romPath = opt.rom;
        m.romProblem = romProblem(m.romPath);
        if (!m.romProblem.empty())
        {
            // A ROM beside the program or in the user folder.
            for (const std::string& dir : {ProgramDir(), host::UserDir})
            {
#ifdef _WIN32
                WIN32_FIND_DATAA fd;
                HANDLE h = FindFirstFileA((dir + "\\*.nds").c_str(), &fd);
                if (h == INVALID_HANDLE_VALUE) continue;
                do
                {
                    const std::string path = AbsolutePath(dir + "/" + fd.cFileName);
                    if (fd.nFileSizeLow < (8u << 20) && fd.nFileSizeHigh == 0) continue;
                    if (romProblem(path).empty() && m.romProblem.size())
                    {
                        m.romPath = path;
                        m.romProblem.clear();
                    }
                } while (FindNextFileA(h, &fd));
                FindClose(h);
#else
                if (DIR* d = opendir(dir.c_str()))
                {
                    while (dirent* de = readdir(d))
                    {
                        const std::string n = de->d_name;
                        if (n.size() < 5 || n.substr(n.size() - 4) != ".nds") continue;
                        const std::string path = AbsolutePath(dir + "/" + n);
                        if (romProblem(path).empty() && m.romProblem.size())
                        {
                            m.romPath = path;
                            m.romProblem.clear();
                        }
                    }
                    closedir(d);
                }
#endif
                if (m.romProblem.empty())
                {
                    fprintf(stderr, "start: found the ROM %s\n", m.romPath.c_str());
                    settings["game.rom"] = m.romPath;
                    saveSettings();
                    break;
                }
            }
        }
        auto chooseRom = [&](const std::string& path) {
            if (path.empty()) return;
            const std::string why = romProblem(path);
            fprintf(stderr, "start: the ROM chosen: %s%s%s\n", path.c_str(), why.empty() ? "" : ": ", why.c_str());
            if (!why.empty())
            {
                ui::Toast(why, 6.0);
                return;
            }
            m.romPath = AbsolutePath(path);
            m.romProblem.clear();
            settings["game.rom"] = m.romPath;
            saveSettings();
            ui::Toast("New Super Mario Bros. (USA): ready");
        };
        auto chooseDeluxe = [&](const std::string& path) {
            fprintf(stderr, "start: Deluxe's folder chosen: %s\n", path.c_str());
            m.deluxe = AbsolutePath(path);
            settings["game.deluxe"] = m.deluxe;
            settings.erase("game.deluxe_made");
            saveSettings();
            if (m.romProblem.empty()) makeHd(m.romPath, m.deluxe);
        };
        // (the Wii game's or its textures')
        auto chooseWii = [&](const char* name, std::string& shown, const std::string& path) {
            fprintf(stderr, "start: a folder chosen for %s: %s\n", name, path.c_str());
            hd::Stop();
            hdProblem.clear();
            shown = AbsolutePath(path);
            settings[name] = shown;
            settings.erase("game.deluxe_made");         // (hdDue: they are made again, with it)
            saveSettings();
        };
        // (HD graphics that are being made are begun again after it: hdDue)
        auto addCharacter = [&](const std::string& path) {
            hd::Stop();
            if (!hd::StartCharacter(ProgramDir(), m.romPath, AbsolutePath(path), host::UserDir)) ui::Toast("It could not be made.", 6.0);
        };
        const auto makesCharacter = [] { return hd::Running() && hd::MakesCharacter(); };
        // (chosen before the ROM, with another Wii folder, or made by another version)
        auto hdDue = [&]() {
            return canMakeHd && m.romProblem.empty() && !m.deluxe.empty() && !hd::Running() && !update::Busy() && hdProblem.empty()
                && setting("game.deluxe_made") != kHdMade;
        };
        ui::Open(true);
        if (uiPages) ui::ShowPage(0);
        discord::Show("Start screen", "");
        bool play = false, quitLauncher = false, updateAsked = opt.update;
        while ((!play || makesCharacter()) && !quitLauncher && update::Now().state != update::State::Installed)
        {
            SDL_Event e;
            uiScriptBefore();
            while (SDL_PollEvent(&e))
            {
                ui::Event(e);
                switch (e.type)
                {
                case SDL_QUIT: quitLauncher = true; break;
                case SDL_DROPFILE:
                {
                    std::error_code none;
                    if (hd::IsCharacter(e.drop.file) && canMakeHd && m.romProblem.empty()) addCharacter(e.drop.file);
                    else if (!std::filesystem::is_directory(std::filesystem::u8path(e.drop.file), none)) chooseRom(e.drop.file);
                    else if (canMakeHd && !hd::GameFiles(e.drop.file).empty()) chooseDeluxe(e.drop.file);
                    else if (canMakeHd && !hd::WiiFiles(e.drop.file).empty()) chooseWii("game.wii", m.wii, e.drop.file);
                    else if (canMakeHd && !hd::WiiTextures(e.drop.file).empty()) chooseWii("game.wii_textures", m.wiiTextures, e.drop.file);
                    SDL_free(e.drop.file);
                    break;
                }
                case SDL_CONTROLLERDEVICEADDED: padAdded(e.cdevice.which); break;
                case SDL_CONTROLLERDEVICEREMOVED: padRemoved(e.cdevice.which); break;
                case SDL_KEYDOWN:
                    if (!e.key.repeat && (e.key.keysym.scancode == SDL_SCANCODE_F11 ||
                                          (e.key.keysym.scancode == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT))))
                    {
                        const bool on = setting("display.fullscreen") != "1";
                        if (on) settings["display.fullscreen"] = "1";
                        else settings.erase("display.fullscreen");
                        saveSettings();
                        setFullscreen(on);
                    }
                    break;
                default: break;
                }
            }
            m.pads = pads;
            hotkeys::Tick(pads, true, Now(), true);     // (a shortcut being changed)
            {
                SDL_DisplayMode dm{};
                if (SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(window), &dm) == 0)
                {
                    m.displayHz = dm.refresh_rate > 0 ? dm.refresh_rate : 60;
                    m.displayInfo = std::to_string(dm.w) + "x" + std::to_string(dm.h) + " at " + std::to_string(m.displayHz) + " Hz";
                }
            }
            int dw = 0, dh = 0;
            SDL_GL_GetDrawableSize(window, &dw, &dh);
            if (hdEnded([] { ui::UseElements(""); }))
            {
                packsOf(m);
                ui::UseElements(menuElements());
            }
            if (hdDue()) makeHd(m.romPath, m.deluxe);
            m.wiiTextures = setting("game.wii_textures");
            m.makesCharacter = makesCharacter();
            m.hdProgress = hd::Running() && !m.makesCharacter ? hd::Progress() : -1.0f;
            m.deluxeProblem = hdProblem;
            m.update = update::Now();
            if (updateAsked && m.update.state != update::State::None && !m.makesCharacter)
            {
                updateAsked = false;
                hd::Stop();             // (its files are replaced too)
                ui::ShowUpdate();
                update::Install();
            }
            ui::Frame(m, dw, dh, Now());
            for (const ui::Request& r : ui::Take())
                switch (r.act)
                {
                case ui::Act::Play:
                case ui::Act::PlayFromState:
                    startSlot = r.act == ui::Act::PlayFromState ? r.slot : 0;
                    play = true;
                    break;
                case ui::Act::UseRom: chooseRom(r.key); break;
                case ui::Act::UseDeluxe: chooseDeluxe(r.key); break;
                case ui::Act::UseWii: chooseWii("game.wii", m.wii, r.key); break;
                case ui::Act::UseWiiTextures: chooseWii("game.wii_textures", m.wiiTextures, r.key); break;
                case ui::Act::AddCharacter: addCharacter(r.key); break;
                case ui::Act::StopHd:
                    hd::Stop();
                    settings.erase("game.deluxe");
                    saveSettings();
                    m.deluxe.clear();
                    break;
                case ui::Act::Update: updateAsked = true; break;
                case ui::Act::StopUpdate:
                    updateAsked = false;
                    update::Stop();
                    break;
                case ui::Act::Quit: quitLauncher = true; break;
                case ui::Act::OpenUserFolder: ui::OpenFolder(host::UserDir); break;
                case ui::Act::SettingChanged:
                    saveSettings();
                    fprintf(stderr, "settings: changed in the launcher: %s -> %s\n", r.key.c_str(), setting(r.key.c_str(), "(the default)").c_str());
                    if (r.key == "display.fullscreen") setFullscreen(setting("display.fullscreen") == "1");
                    if (r.key == "display.elements") ui::UseElements(menuElements());
                    if (r.key == "update.check" && updates && setting("update.check", "1") == "1") update::Check();
                    if (r.key == "achievements.on") achievements::SetOn(setting("achievements.on", "1") == "1");
                    if (r.key == "discord.status") discord::SetOn(setting("discord.status", "1") == "1");
                    break;
                default: break;
                }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, dw, dh);
            glClearColor(0.063f, 0.071f, 0.086f, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            ui::Render();
            if (!uiScriptAfter(dw, dh)) quitLauncher = true;
            if (uiPages)
            {
                // (tests) Each page for 20 pictures, then its picture.
                const int page = uiShotPass / 20;
                if (uiShotPass % 20 == 19)
                {
                    MakeDirs(opt.uiShots);
                    SaveWindowPng(opt.uiShots + "/launcher_page" + std::to_string(page) + ".png", dw, dh);
                }
                uiShotPass++;
                if (uiShotPass % 20 == 0) ui::ShowPage(uiShotPass / 20);
                if (uiShotPass == 20 * ui::PageCount())
                {
                    if (opt.uiShotAt >= 0 && m.romProblem.empty()) { play = true; uiShotPass = 0; }
                    else quitLauncher = true;
                }
            }
            SDL_GL_SwapWindow(window);
            if (!vsync) SDL_Delay(8);
        }
        ui::Close();
        update::Finish();
        const bool updated = update::Now().state == update::State::Installed;
        if (!play || updated)
        {
            hd::Stop();
            ui::Shutdown();
            for (SDL_GameController* p : pads) SDL_GameControllerClose(p);
            overlay.reset();
            if (playGL) playGL.reset();
            if (playContext) SDL_GL_DeleteContext(playContext);
            if (window) SDL_DestroyWindow(window);
            SDL_Quit();
            states::FinishWrites();
            discord::Finish();
            log_finish(updated ? "the new version starts" : "closed in the launcher");
            return updated && !quitLauncher ? StartAgain(argv, false) : 0;
        }
        opt.rom = m.romPath;
        applySettings();
        fprintf(stderr, "start: Play%s\n", startSlot ? (" from save state slot " + std::to_string(startSlot)).c_str() : "");
    }

    // ---- the ROM
    if (opt.rom.empty())
    {
        fprintf(stderr, "start: error: no ROM given\n");
        Usage();
        log_finish("no ROM");
        return 2;
    }
    std::vector<u8> rom;
    if (!ReadFile(opt.rom, rom) || rom.size() < 0x200)
    {
        fprintf(stderr, "game: error: could not read the ROM %s\n", opt.rom.c_str());
        log_finish("no ROM");
        return 1;
    }
    if (romFromCommandLine && !testRun && setting("game.rom") != AbsolutePath(opt.rom))
    {
        // Remembered, so later starts (a Steam shortcut) need no arguments.
        settings["game.rom"] = AbsolutePath(opt.rom);
        fprintf(stderr, "settings: changed: [game] rom -> %s (%s)\n", settings["game.rom"].c_str(),
                SaveSettings(settingsPath, settings) ? "saved" : "error: could not save the settings");
    }
    char title[13] = {}, code[5] = {};
    memcpy(title, rom.data(), 12);
    memcpy(code, rom.data() + 12, 4);
    const std::string romSha1 = Sha1Hex(rom.data(), rom.size());
    fprintf(stderr, "game: %s (%s), revision %u, %zu MB, sha1 %s%s\n", title, code, rom[0x1E], rom.size() >> 20,
            romSha1.c_str(), romSha1 == "a22713711b5cd58dfbafc9688dadea66c59888ce" ? " (New Super Mario Bros., USA, as expected)" : "");

    // ---- the game
    {
        std::string why;
        if (!game::Load("", rom.data(), rom.size(), why))
        {
            fprintf(stderr, "game: error: %s\n", why.c_str());
            log_finish("the game could not be loaded");
            if (!testRun) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Replumbed", ("The game could not be started: " + why + ".").c_str(), nullptr);
            return 1;
        }
    }

    // ---- the console
    MakeDirs(host::UserDir + "/saves");
    const std::string savePath = host::UserDir + "/saves/" + std::string(code) + ".sav";
    std::vector<u8> save;
    const bool haveSave = ReadFile(savePath, save) && !save.empty();
    fprintf(stderr, "save: %s\n", haveSave ? ("the save file, " + std::to_string(save.size()) + " bytes").c_str()
                                           : "no save file yet (a new game)");
    // The view's width follows the setting or the window (4:3: the game as it is on the DS).
    nsmb::Enable(opt.aspect != "4:3");
    nsmb::SetTileColumns(opt.tileColumns);
    if (opt.testWorld > 0) nsmb::SetTestLevel(opt.testWorld, opt.testLevel, opt.testArea);
    if (opt.testPlace) game::SetValue(PC_TEST_PLACE, opt.testPlace);
    if (AspectWidth(opt.aspect) > 0.0f) nsmb::SetViewWidth(AspectWidth(opt.aspect));
    // Tests keep the console's clock at its own start (2000-01-01) so that runs can be compared;
    // play gives it the computer's time.
    auto nds = MakeConsole(rom, haveSave ? &save : nullptr, opt.rom, !testRun);
    if (!nds)
    {
        fprintf(stderr, "game: error: melonDS could not read the ROM\n");
        log_finish("bad ROM");
        return 1;
    }
    saveWriter.Start(savePath);
    // Save states: user/states, for this ROM and this build.
    states::Setup(host::UserDir, romSha1, versionText);
    // Any button on the title screen goes to the Mario game's file select (scripted tests keep the
    // game's own menus unless --title-skip on).
    nsmb::SetTitleSkip(opt.titleSkip.empty() ? opt.script.empty() : opt.titleSkip == "on");
    fprintf(stderr, "display: one screen (the bottom one only for the game's menus there), %s\n",
            opt.aspect == "auto" ? "the window's shape" : opt.aspect.c_str());
    nds->Start();
    fprintf(stderr, "game: started (direct boot, melonDS's free BIOS, generated firmware%s)\n",
            testRun ? ", the console's clock at 2000-01-01 for a repeatable test" : "");

    // --gl-test: the GPU renderer in a hidden window (it never takes the focus or reads input).
    SDL_Window* glWindow = nullptr;
    SDL_GLContext glContext = nullptr;
    std::unique_ptr<render::GLRenderer> gl;
    render::Frame glFrame;
    struct GLStats
    {
        long compared = 0, same = 0, fallback = 0, differ = 0;
        std::string ranges;      // the frames that differ, as ranges
        long runFrom = -1, runTo = -1;
        void Differ(long f)
        {
            if (f == runTo + 1 && runFrom >= 0) { runTo = f; return; }
            Flush();
            runFrom = runTo = f;
        }
        void Flush()
        {
            if (runFrom < 0 || ranges.size() > 600) return;
            ranges += (ranges.empty() ? "" : ", ") + std::to_string(runFrom);
            if (runTo > runFrom) ranges += "-" + std::to_string(runTo);
            runFrom = -1;
        }
    } glStats[2];
    int glShotsLeft = 3;
    if (opt.glTest)
    {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
        {
            fprintf(stderr, "test: error: no video for --gl-test: %s\n", SDL_GetError());
            log_finish("no video");
            return 1;
        }
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        glWindow = SDL_CreateWindow("Replumbed gl test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 64, 64,
                                    SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        glContext = glWindow ? SDL_GL_CreateContext(glWindow) : nullptr;
        std::string why;
        if (!glContext || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
            why = std::string("no OpenGL 3.3 context: ") + SDL_GetError();
        else
        {
            fprintf(stderr, "gpu: %s, %s, OpenGL %s\n", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER),
                    (const char*)glGetString(GL_VERSION));
            gl = std::make_unique<render::GLRenderer>();
            if (!gl->Init(why)) gl.reset();
            else gl->SetHigh3D(opt.glHi3D);
        }
        if (!gl)
        {
            fprintf(stderr, "test: error: the GPU renderer did not start: %s\n", why.c_str());
            log_finish("no GPU renderer");
            return 1;
        }
        MakeDirs(opt.shotDir);
        fprintf(stderr, "test: drawing every frame with the GPU renderer at scale %d%s\n", opt.glScale,
                opt.glScale == 1 ? ", compared with melonDS's picture" : "");
    }

    // ---- the picture's pace and the sound
    render::Frame playFrame;
    // Where the screens are in the window (drawable pixels, from the top): for the mouse.
    // (botWide, botShift: the bottom screen's width in DS pixels and its picture's place, when it is
    // drawn wide: a menu of the title screen's in the middle of a wide screen)
    std::vector<render::HudPiece> tapPieces;     // of the bottom screen's, over the top one: the mouse can press them
    struct { int topX, topY, botX, botY, w, h, dw, dh; float botWide, botShift; } screenLayout = {0, 0, 0, 0, 0, 0, 1, 1, 256.0f, 0.0f};
    // The world's overview panel (screen/bottom.h): how far it is in (0 out of sight, 1 in place,
    // moving in 0.24 s), its place in the window (drawable pixels) and whether the mouse touches it.
    double panelIn = 0.0, panelClock = 0.0;
    render::Rect panelRect;
    bool panelTouch = false;
    nsmb::MinigamePointer pointer;     // (screen/minigames.h)
    bool rightMouse = false;
    std::string layoutShown;           // the last layout line logged
    double pictureClock = 0;           // the time the picture being drawn is shown at (see the main loop)
    int eventCount = 0;                // this picture's window events (for the slow line)
    double eventPollTime = 0, slowestEventTime = 0;
    Uint32 slowestEventType = 0;
    struct PadState { bool menu = false; u32 held = 0; };
    std::map<SDL_GameController*, PadState> padStates;
    std::string layoutPending;         // the layout now, logged once it holds for half a second
    double layoutSince = 0;
    // Pacing: when the display's refresh rate is a multiple of 60 Hz, each DS frame is shown for
    // a whole number of refreshes and V-Sync sets the pace (the game then runs at 60.0 frames a
    // second instead of the DS's 59.83, and the sound is made 0.3% slower to match); at other
    // rates a timer keeps the DS's own rate.
    int presentsPerFrame = 0;   // 0: timer pacing
    bool between = false;       // the picture drawn between game frames, at targetFps
    int targetFps = 60;
    bool vsyncOn = false;
    int displayHz = 60;
    std::string displayInfo;
    if (window)
    {
        if (playGL && !vsyncWanted && vsync)
        {
            // display.vsync off: a timer paces the pictures.
            SDL_GL_SetSwapInterval(0);
            vsync = false;
        }
        SDL_DisplayMode dm{};
        SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(window), &dm);
        displayHz = dm.refresh_rate > 0 ? dm.refresh_rate : 60;
        displayInfo = std::to_string(dm.w) + "x" + std::to_string(dm.h) + " at " + std::to_string(displayHz) + " Hz";
        std::string pacing;
        if (playGL && opt.fps != -1)
        {
            // The game runs at its own 59.83 frames a second on the clock; the picture is drawn at
            // the target rate, each frame between the game's last two.
            between = true;
            targetFps = opt.fps > 0 ? opt.fps : displayHz;
            if (std::abs(targetFps - displayHz) > 1 && vsync)
            {
                SDL_GL_SetSwapInterval(0);
                vsync = false;
            }
            pacing = std::to_string(targetFps) + " frames a second drawn between the game's 59.83 (" +
                     (vsync ? "V-Sync" : "a timer") + ")";
        }
        else
        {
            const int k = (dm.refresh_rate + 30) / 60;
            if (vsync && k >= 1 && std::abs(dm.refresh_rate - 60 * k) <= 1) presentsPerFrame = k;
            pacing = presentsPerFrame ? "V-Sync, each frame shown " + std::to_string(k) + " refresh" + (k > 1 ? "es" : "") +
                                            ", 60 frames a second"
                                      : "a timer at the DS's 59.83 frames a second";
        }
        int ww = 0, wh = 0;
        SDL_GetWindowSize(window, &ww, &wh);
        fprintf(stderr, "display: %dx%d at %d Hz, window %dx%d%s, renderer %s, V-Sync %s%s, pacing: %s\n", dm.w, dm.h,
                dm.refresh_rate, ww, wh, opt.fullscreen ? " (borderless fullscreen)" : "",
                ri.name ? ri.name : "?", vsync ? "on" : "off", vsyncWanted ? "" : " (the setting)", pacing.c_str());
        vsyncOn = vsync;
        if (renderer)
        {
            SDL_RenderSetLogicalSize(renderer, 256, 384);
            SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
            SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 256, 384);
        }
        if (presentsPerFrame) nds->SPU.SetOutputSampleRate(48000.0 * kDsFps / 60.0);
    }
    SDL_AudioDeviceID audio = 0;
    if (!opt.mute)
    {
        SDL_AudioSpec want{}, have{};
        want.freq = 48000;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 512;
        audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
        if (audio)
        {
            fprintf(stderr, "audio: %s, %d Hz, %d channels, %d-sample buffer%s, volume %d%%\n", SDL_GetCurrentAudioDriver(), have.freq,
                    have.channels, have.samples, soundMuted ? ", muted (the setting)" : "", soundVolume.load());
            SDL_PauseAudioDevice(audio, 0);
        }
        else fprintf(stderr, "audio: error: no sound device: %s\n", SDL_GetError());
    }
    else fprintf(stderr, "audio: muted\n");

    // ---- the loop
    Input in;
    std::vector<s16> sound(4096 * 2);
    FILE* soundOut = opt.soundOut.empty() ? nullptr : fopen(opt.soundOut.c_str(), "wb");
    long frame = 0;
    double next = Now();
    double perfStart = Now(), perfWorst = 0, lastFrameEnd = Now();
    char worstWhy[200] = "";   // where the worst picture's time went (ms)
    long perfFrames = 0;
    bool quit = false, gameFailed = false;
    bool toStart = false;         // (quit: to the start screen)
    bool toUpdate = false;        // (... for the newer version)
    // Drawing between game frames: the clock's start, the game frames run, the last two frames.
    std::atomic<double> gameStart{0};
    std::atomic<long> gameDone{0}, perfGameFrames{0};
    long perfPaired3D = 0, perfUnpaired3D = 0;
    render::Frame prevFrame, curFrame;
    std::string lastScene;
    nsmb::Place lastPlace;
    uint64_t censusSeen[2] = {0, 0};
    double vsyncCheckStart = Now();
    if (!opt.shotAt.empty()) MakeDirs(opt.shotDir);
    // Where each frame's time goes, for the perf and slow lines.
    double sumRun = 0, sumPresent = 0, maxRun = 0;
    // The GPU's time for each picture (timer queries, read four pictures later so nothing waits).
    GLuint gpuQueries[4] = {};
    bool gpuQueryUsed[4] = {};
    int gpuQueryNext = 0;
    double sumGpu = 0, maxGpu = 0;
    long gpuSamples = 0;
    int slowThisMinute = 0;
    double slowMinute = Now();
    // One game frame: input, the console (and the comparison console), the tests, the log's state
    // lines, the shots and the sound; false: stop (the comparison found a difference, or the frames
    // given ran). Run by the main loop, or, when the picture is drawn between game frames in play, by
    // a thread of its own (below), so that a slow game frame never holds up a picture. (Tests that
    // draw with OpenGL inside a game frame, take shots or compare keep it on the main thread.)
    const bool threaded = between && !opt.noGameThread && opt.shotAt.empty() && !gl;
    u32 autosavesSeen = 0;              // (the game's thread)
    Buttons liveKeys;                             // the player's input, from the main thread
    std::atomic<u32> liveTouch{0};
    std::atomic<bool> liveClick{false};           // a mouse button went down (any button counts on the title)
    nsmb::GameState lastState;                    // after the last game frame (the game's thread)
    render::LevelLayer levelLayer;                // a level's terrain, read after each frame (the game's thread)
    // (given to the frames a frame later: a tile the game changes in its level map reaches the DS's
    // BG map in the next frame, a ? block hit vanished a frame early)
    render::LevelLayer levelLayerShown;
    render::Backdrop backdropShown;
    std::atomic<bool> gameMenu{false};            // the game is in a menu (the controller's A and B follow menus)
    uint16_t lastSceneId = 0xFFFF;
    bool lastPaused = false;
    std::atomic<long> frameMirror{0};             // the game frame count, for the main thread to read
    long windowShot = -1;                         // (tests) save the next window picture as this frame's
    std::mutex sceneLock, perfLock;
    double tInput = 0, tRun = 0;
    const u32* top = nullptr;
    const u32* bottom = nullptr;
    bool newFrame = false, gameStopped = false;
    bool lookChanged = false;           // by a pack: what is shown has to be drawn anew, also while the game is paused
    // Save states: asked for by the main thread (the menu, the shortcuts, the keys) or the test
    // script, carried out on the game's thread between two frames; its messages go to the menu.
    struct StateAsk
    {
        bool save = false;
        int slot = 0;
        states::Extra extra;
    };
    std::mutex stateLock;
    std::atomic<bool> stateAsked{false};
    StateAsk stateAsk;
    std::vector<std::string> gameMessages;
    size_t stateScriptNext = 0;
    std::atomic<bool> gamePaused{false};   // the menu is open: the game waits
    std::atomic<bool> levelPaused{false};  // the game's own pause menu is
    std::atomic<bool> cutNext{false};      // the next frame is not drawn from the one before it (a state was loaded)
    auto gameMessage = [&](const std::string& text) {
        std::lock_guard<std::mutex> l(stateLock);
        gameMessages.push_back(text);
    };
    auto doState = [&](StateAsk a) {
        // Between two frames melonDS's 3D thread has drawn (or is drawing) the next frame's 3D, from
        // the scene captured at line 215. A save only reads, as that thread does: nothing to do. A
        // load replaces the scene: the thread is stopped and emptied first (it waits for a drawing
        // still going), and the loaded scene is captured and drawn again after, as at line 215.
        render::Capture3D* cap3d = dynamic_cast<render::Capture3D*>(&nds->GPU.GetRenderer3D());
        SoftRenderer* soft3d = cap3d ? dynamic_cast<SoftRenderer*>(&cap3d->Inner()) : nullptr;
        const double t0 = Now();
        std::string scene;
        {
            std::lock_guard<std::mutex> lock(sceneLock);
            scene = lastScene;
        }
        if (a.save)
        {
            if (a.extra.thumb.empty())
            {
                // (no picture from the window: melonDS's own, of the screen shown)
                const u32* px = nds->GPU.Framebuffer[nds->GPU.FrontBuffer][lastState.bottomMenu ? 1 : 0].get();
                if (px)
                {
                    a.extra.thumb.assign(px, px + 256 * 192);
                    a.extra.thumbW = 256;
                    a.extra.thumbH = 192;
                }
            }
            if (a.extra.where.empty()) a.extra.where = scene;
            a.extra.modules = nsmb::SaveExtra();
            const std::string why = states::Save(*nds, a.slot, std::move(a.extra));
            if (why.empty())
                fprintf(stderr, "states: saved slot %d at frame %ld (%s), the game waited %.1f ms\n", a.slot, frame, scene.c_str(),
                        (Now() - t0) * 1000.0);
            else fprintf(stderr, "states: error: slot %d not saved: %s\n", a.slot, why.c_str());
            gameMessage(why.empty() ? "Saved to slot " + std::to_string(a.slot) : why);
            return;
        }
        std::vector<u8> modules;
        std::string when;
        past::Clear();
        if (soft3d) soft3d->SetupRenderThread(nds->GPU);
        const std::string why = states::Load(*nds, a.slot, modules, &when);
        if (cap3d) cap3d->RenderFrame(nds->GPU);   // (the console's scene now: loaded, or as it was)
        if (!why.empty())
        {
            fprintf(stderr, "states: slot %d not loaded: %s\n", a.slot, why.c_str());
            gameMessage(why);
            return;
        }
        if (!nsmb::LoadExtra(modules))
            fprintf(stderr, "states: warning: slot %d: the game modules' records could not be read (they start over)\n", a.slot);
        // What the program keeps about the game's memory: as the state has it now.
        lastState = nsmb::ReadState();
        if (nsmb::TitleHoldsLogo()) lastState.bottomMenu = false;
        nsmb::BottomAfterFrame(lastState);
        gameMenu = lastState.menu;
        autosavesSeen = game::GetValue(PC_OUT_AUTOSAVES);
        levelLayer.bg = -1;
        levelLayerShown.bg = -1;
        cutNext = true;
        achievements::StateLoaded();
        if (audio) SDL_ClearQueuedAudio(audio);
        fprintf(stderr, "states: loaded slot %d (saved %s) at frame %ld, %s (%u), %.1f ms\n", a.slot, when.c_str(), frame,
                nsmb::SceneName(lastState.scene), (unsigned)lastState.scene, (Now() - t0) * 1000.0);
        gameMessage("Loaded slot " + std::to_string(a.slot) + " (" + when + ")");
    };
    // Before each game frame, on the game's thread (also while the menu holds the game).
    auto serviceStates = [&]() {
        if (startSlot)
        {
            const int slot = startSlot;
            startSlot = 0;
            StateAsk a;
            a.slot = slot;
            doState(std::move(a));
        }
        while (stateScriptNext < opt.stateScript.size() && opt.stateScript[stateScriptNext].frame <= frame)
        {
            const Options::StateStep& st = opt.stateScript[stateScriptNext++];
            StateAsk a;
            a.save = st.save;
            a.slot = st.slot;
            fprintf(stderr, "test: state script: %s slot %d before frame %ld\n", st.save ? "save" : "load", st.slot, frame + 1);
            doState(std::move(a));
        }
        StateAsk a;
        {
            std::lock_guard<std::mutex> l(stateLock);
            if (!stateAsked) return;
            a = std::move(stateAsk);
            stateAsked = false;
        }
        doState(std::move(a));
    };
    // What goes with the picture of the frame that the console has just made (logs: say what changed).
    auto showFrame = [&](const nsmb::GameState& gs, bool logs) {
        if (!theCapture) return;
        theCapture->SetTopWidth(nsmb::FrameViewWidth());
        theCapture->SetGameWidth(nsmb::FrameGameWidth());
        theCapture->SetTopShift(nsmb::FrameShift());
        theCapture->SetNarrowLayers(nsmb::NarrowLayers());
        // In a level: its whole terrain for the renderer (screen/level.cpp).
        const bool inLevel = gs.scene == (uint16_t)nsmb::Scene::Stage && !gs.stopped;
        const int wasBG = levelLayer.bg;
        static render::LevelLayer lastRead;
        if (opt.logTileChanges && levelLayer.bg >= 0) lastRead = levelLayer;
        if (!(opt.levelLayer && inLevel && nsmb::ReadLevelLayer(levelLayer))) levelLayer.bg = -1;
        if (logs && opt.logTileChanges && levelLayer.bg >= 0 && lastRead.bg >= 0 &&
            lastRead.chunks.size() == levelLayer.chunks.size() &&
            !memcmp(lastRead.chunkTable, levelLayer.chunkTable, sizeof levelLayer.chunkTable))
        {
            // (tests) every tile changed since the frame before: where (pixels), old and new
            // tile numbers and the first BG map entry each is drawn with
            int logged = 0;
            for (int place = 0; place < 512 && logged < 16; place++)
            {
                const size_t c = levelLayer.chunkTable[place];
                for (int k = 0; k < 256 && logged < 16; k++)
                {
                    const uint16_t was = lastRead.chunks[c * 256 + k], now = levelLayer.chunks[c * 256 + k];
                    if (was == now) continue;
                    auto entry = [&](const render::LevelLayer& l, uint16_t t) {
                        return (size_t)t * 4 + 3 < l.entries.size() ? (uint64_t)l.entries[(size_t)t * 4] << 48 | (uint64_t)l.entries[(size_t)t * 4 + 1] << 32 | (uint64_t)l.entries[(size_t)t * 4 + 2] << 16 | l.entries[(size_t)t * 4 + 3] : ~0ull;
                    };
                    fprintf(stderr, "test: tile changed at (%d, %d): %03X -> %03X (entries %016llX -> %016llX), frame %ld\n",
                            (place % 32) * 256 + (k % 16) * 16, (place / 32) * 256 + (k / 16) * 16, was, now,
                            (unsigned long long)entry(lastRead, was), (unsigned long long)entry(levelLayer, now), frame + 1);
                    logged++;
                }
            }
        }
        if (logs && (levelLayer.bg >= 0) != (wasBG >= 0))
        {
            if (levelLayer.bg >= 0)
                fprintf(stderr, "render: the level's terrain (BG%d) drawn from the whole level: %zu chunks, %zu tiles%s, frame %ld\n",
                        levelLayer.bg, levelLayer.chunks.size() / 256, levelLayer.entries.size() / 4,
                        levelLayer.loopMask != 0xFFFF ? ", a level that loops" : "", frame + 1);
            else if (inLevel)
                fprintf(stderr, "render: the level's terrain drawn from the DS's map, frame %ld\n", frame + 1);
        }
        // (the one read after the frame before, unless a level ended or began: then this one)
        if (levelLayer.bg < 0 || levelLayerShown.bg < 0) levelLayerShown = levelLayer;
        theCapture->SetLevelLayer(levelLayerShown);
        render::Backdrop backdrop;
        if (inLevel) nsmb::ReadBackdrop(backdrop);
        else if (gs.scene == (uint16_t)nsmb::Scene::TitleScreen && !gs.bottomMenu) nsmb::ReadTitleBackdrop(backdrop, nsmb::FrameViewWidth());
        if (backdrop.back < 0 || backdropShown.back < 0) backdropShown = backdrop;
        theCapture->SetBackdrop(backdropShown);
        backdropShown = backdrop;
        levelLayerShown = levelLayer;
        theCapture->SetBottomFocus(gs.bottomMenu);
        theCapture->SetBothScreens(gs.bothScreens, gs.touchBack);
        theCapture->SetHud(inLevel || gs.scene == (uint16_t)nsmb::Scene::Worldmap || gs.scene == (uint16_t)nsmb::Scene::StageIntro || gs.titleMenu == 1 || gs.scene == (uint16_t)nsmb::Scene::VSConnect || gs.scene == (uint16_t)nsmb::Scene::VSResults);
    };
    past::Input playedInput{0, 0};        // what the last frame was played with
    auto runGameFrame = [&]() -> bool
    {
            u32 keys = liveKeys.Next();
            u32 touch = liveTouch.load();
            if (!opt.script.empty())
            {
                keys = 0;
                for (const auto& step : opt.script)
                    if (step.first <= frame) keys = step.second;
            }
            if (!opt.touch.empty())
            {
                touch = 0;
                for (const auto& step : opt.touch)
                    if (step.frame <= frame) touch = step.down ? 0x80000000u | (u32)(step.x & 0xFF) << 8 | (u32)(step.y & 0xFF) : 0u;
            }
            // The title screen: any button goes to the file select (screen/title.cpp).
            keys = nsmb::TitleKeys(lastState, keys, (touch & 0x80000000u) != 0, liveClick.exchange(false));
            if (!nsmb::TitleTouch()) touch = 0;
            // Select: the world's overview on the map, the stored item in a level (screen/bottom.h).
            keys = nsmb::BottomKeys(lastState, keys, touch);
            nds->SetKeyMask(~keys & 0xFFF);
            if (touch & 0x80000000u) nds->TouchScreen((u16)((touch >> 8) & 0xFF), (u16)(touch & 0xFF));
            else nds->ReleaseScreen();
            const double frameInput = Now();
            if (!threaded) tInput = frameInput;
            for (const Options::Poke& k : opt.poke)
                if (frame >= k.from && frame <= k.to)
                {
                    // (0C000000 and on: the game's stacks and what is behind them, which the console doesn't have)
                    if (k.addr >> 24 == 0x0C) game::At<u32>(k.addr) = k.value;
                    else nds->ARM9Write32(k.addr, k.value);
                }
            u32 resetParameter = 0;
            if (game::ResetWanted(resetParameter) || frame + 1 == opt.resetAt)
            {
                fprintf(stderr, "game: starts again (parameter %08X), frame %ld\n", resetParameter, frame + 1);
                past::Clear();
                SwitchOn(*nds, opt.rom, !testRun, resetParameter);
                nds->Start();
            }
            nds->RunFrame();
            playedInput = {keys, touch};
            if (!game::Stopped().empty())
            {
                fprintf(stderr, "game: error: it stopped: %s, frame %ld\n", game::Stopped().c_str(), frame + 1);
                gameFailed = true;
                return false;
            }
            if (opt.dumpRam.count(frame + 1))
            {
                MakeDirs(opt.shotDir);
                char name[64];
                snprintf(name, sizeof name, "/ram_%06ld.bin", frame + 1);
                WriteFileAtomic(opt.shotDir + name, nds->MainRAM, nds->MainRAMMask + 1);
            }
            {
                {
                    // The 3D engine keeps four times what a DS holds (2048 polygons, 6144 vertices a frame:
                    // a DS leaves out what comes after, and the wider view sends more). A frame past the
                    // DS's limit is logged (each new most), and one past this program's (its polygon or
                    // vertex RAM full: those objects are missing from the picture).
                    const melonDS::GPU3D& g3 = nds->GPU.GPU3D;
                    static u32 mostPolys = 2048, mostVerts = 6144;
                    static int pastDSLines = 0;
                    if ((g3.RenderNumPolygons > mostPolys || g3.RenderNumVertices > mostVerts) && pastDSLines < 8)
                    {
                        const bool first = mostPolys == 2048 && mostVerts == 6144;
                        mostPolys = std::max(mostPolys, g3.RenderNumPolygons);
                        mostVerts = std::max(mostVerts, g3.RenderNumVertices);
                        fprintf(stderr, "render: %s, all drawn: %u polygons, %u vertices, frame %ld%s\n",
                                first ? "a frame with more 3D than a DS holds (2048 polygons, 6144 vertices)" : "the most 3D yet",
                                g3.RenderNumPolygons, g3.RenderNumVertices, frame + 1, ++pastDSLines == 8 ? " (not logged again)" : "");
                    }
                    static uint64_t droppedPolys = 0, droppedFrames = 0;
                    static long lastDropLine = -1000;
                    if (g3.RenderDroppedPolygons)
                    {
                        droppedPolys += g3.RenderDroppedPolygons;
                        droppedFrames++;
                        if (frame + 1 - lastDropLine >= 60)
                        {
                            fprintf(stderr, "render: the 3D engine was full (%u polygons, %u vertices): %llu polygons left out in %llu frames (the last: %u kept, %u vertices), frame %ld\n",
                                    melonDS::GPU3D::MaxPolygons, melonDS::GPU3D::MaxVertices, (unsigned long long)droppedPolys,
                                    (unsigned long long)droppedFrames, g3.RenderNumPolygons, g3.RenderNumVertices, frame + 1);
                            droppedPolys = droppedFrames = 0;
                            lastDropLine = frame + 1;
                        }
                    }
                }
                if (opt.log3DBlinks)
                {
                    // (tests) The 3D scene's polygons by texture, the last few frames: a texture with
                    // polygons before and after but none in one or two frames between blinked.
                    static std::vector<std::map<u32, int>> hist;
                    const melonDS::GPU3D& g3 = nds->GPU.GPU3D;
                    std::map<u32, int> h;
                    for (u32 i = 0; i < g3.RenderNumPolygons; i++)
                    {
                        const melonDS::Polygon* q = g3.RenderPolygonRAM[i];
                        if (q && (q->TexParam & 0x1C000000)) h[q->TexParam ^ (q->TexPalette << 3)]++;
                    }
                    static u32 maxPolys = 0, maxVerts = 0;
                    maxPolys = std::max(maxPolys, g3.RenderNumPolygons);
                    maxVerts = std::max(maxVerts, g3.RenderNumVertices);
                    if ((frame + 1) % 60 == 0)
                    {
                        fprintf(stderr, "test: 3D, the last second: at most %u polygons, %u vertices, frame %ld\n", maxPolys, maxVerts, frame + 1);
                        maxPolys = maxVerts = 0;
                    }
                    hist.push_back(std::move(h));
                    if (hist.size() > 4) hist.erase(hist.begin());
                    if (hist.size() == 4)
                        for (const auto& [tex, n] : hist[3])
                        {
                            // (a dip: fewer polygons with this texture for one or two frames than before and after)
                            auto at = [&](int k) { auto it = hist[k].find(tex); return it == hist[k].end() ? 0 : it->second; };
                            const int dip1 = std::min(at(1), n) - at(2);
                            const int dip2 = std::min(at(0), n) - std::max(at(1), at(2));
                            if (dip1 >= 3 || dip2 >= 3)
                                fprintf(stderr, "test: 3D blink: texture %08X: %d, %d, %d, %d polygons, frame %ld (%u polygons, %u vertices, %u dropped)\n",
                                        tex, at(0), at(1), at(2), n, frame, g3.RenderNumPolygons, g3.RenderNumVertices,
                                        g3.RenderDroppedPolygons);
                        }
                }
                nsmb::GameState gs = nsmb::ReadState();
                // (the title screen shown while it waits for a button, not the game's menu below it)
                nsmb::TitleAfterFrame(gs);
                lastState = gs;
                nsmb::BottomAfterFrame(gs);
                gameMenu = gs.menu;
                if (const u32 saves = game::GetValue(PC_OUT_AUTOSAVES); saves != autosavesSeen)
                {
                    autosavesSeen = saves;
                    fprintf(stderr, "save: the game saved by itself, on the map after a level, frame %ld\n", frame + 1);
                    gameMessage("Game saved");
                }
                // Levels and the world map show the wide view.
                nsmb::AfterFrame(gs);
                if (gs.scene != lastSceneId)
                {
                    fprintf(stderr, "state: scene: %s (%u), frame %ld" "\n", nsmb::SceneName(gs.scene), (unsigned)gs.scene, frame + 1);
                    lastSceneId = gs.scene;
                }
                if (gs.paused != lastPaused)
                {
                    fprintf(stderr, "state: the pause menu %s, frame %ld\n", gs.paused ? "opened" : "closed", frame + 1);
                    levelPaused = lastPaused = gs.paused;
                }
                showFrame(gs, true);
            }
            if (!opt.peek.empty() && frame + 1 >= opt.peekFrom && (frame + 1) % opt.peekEvery == 0)
            {
                std::string line;
                char item[32];
                for (u32 addr : opt.peek)
                {
                    snprintf(item, sizeof item, " %08X=%08X", addr, addr >> 24 == 0x0C ? game::At<u32>(addr) : nds->ARM9Read32(addr));
                    line += item;
                }
                fprintf(stderr, "test: peek frame %ld:%s\n", frame + 1, line.c_str());
            }
            frame++;
            crashFrame = frame;
            frameMirror = frame;
            if (gl && theCapture && theCapture->Latest(glFrame))
            {
                SDL_GL_MakeCurrent(glWindow, glContext);
                gl->Upload(glFrame);
                gl->Draw(opt.glScale);
                if (opt.glScale == 1)
                {
                    // The GPU renderer against melonDS's picture, pixel for pixel.
                    std::vector<u32> ours[2];
                    gl->Read(0, ours[0]);
                    gl->Read(1, ours[1]);
                    for (int sc = 0; sc < 2; sc++)
                    {
                        GLStats& st = glStats[sc];
                        st.compared++;
                        if (gl->Fallback(sc)) { st.fallback++; continue; }
                        const std::vector<u32>& ref = glFrame.soft[sc];
                        long diff = 0, first = -1;
                        for (int i = 0; i < 256 * 192; i++)
                            if (ours[sc][i] != ref[i]) { if (first < 0) first = i; diff++; }
                        if (!diff) { st.same++; continue; }
                        st.Differ(frame);
                        if (++st.differ <= 10)
                            fprintf(stderr, "test: gl: frame %ld, %s screen: %ld pixels differ, first at (%ld,%ld): GPU %08X, "
                                    "melonDS %08X (%s)\n", frame, sc ? "bottom" : "top", diff, first % 256, first / 256,
                                    ours[sc][first], ref[first], lastScene.c_str());
                        if (glShotsLeft > 0)
                        {
                            glShotsLeft--;
                            char name[96];
                            snprintf(name, sizeof name, "/gl_%06ld_gpu.png", frame);
                            WritePng(opt.shotDir + name, ours[0].data(), ours[1].data(), 256, 192);
                            snprintf(name, sizeof name, "/gl_%06ld_melonds.png", frame);
                            WritePng(opt.shotDir + name, glFrame.soft[0].data(), glFrame.soft[1].data(), 256, 192);
                        }
                    }
                }
            }
            if (opt.testCrash && frame == 60) *(volatile int*)(uintptr_t)16 = 0;
            if (frame % 15 == 0)
            {
                // Where the game is, for the lines of the log that say it.
                const std::string scene = nsmb::SceneName(lastState.scene);
                if (scene != lastScene)
                {
                    std::lock_guard<std::mutex> lock(sceneLock);
                    lastScene = scene;
                    crashScene = nsmb::SceneName(lastState.scene);
                }
                if (const nsmb::Place place = nsmb::PlaceNow(lastState); place.name != lastPlace.name || place.more != lastPlace.more)
                {
                    std::lock_guard<std::mutex> lock(sceneLock);
                    lastPlace = place;
                    fprintf(stderr, "state: place: %s%s%s, frame %ld\n", place.name.c_str(), place.more.empty() ? "" : ", ", place.more.c_str(), frame);
                }
                if (theCapture)
                {
                    // The census: each 2D feature the game uses, the first time it does, and where.
                    for (int e = 0; e < 2; e++)
                    {
                        const uint64_t f = theCapture->TakeFeatures(e), added = f & ~censusSeen[e];
                        if (added)
                            fprintf(stderr, "render: engine %c first used: %s (%s)\n", e ? 'B' : 'A',
                                    render::FeatureNames(added).c_str(), scene.c_str());
                        censusSeen[e] |= f;
                    }
                }
            }
            const int fb = nds->GPU.FrontBuffer;
            top = nds->GPU.Framebuffer[fb][0].get();
            bottom = nds->GPU.Framebuffer[fb][1].get();
            if (opt.checkBetween && playGL && theCapture && theCapture->Latest(playFrame))
            {
                SDL_GL_MakeCurrent(window, playContext);
                CheckBetween(*playGL, playFrame, opt.checkBetween, opt.shotDir, frame);
            }
            if (opt.shotAt.count(frame) && top && bottom)
            {
                char name[64];
                snprintf(name, sizeof name, "/frame_%06ld.png", frame);
                bool ok = WritePng(opt.shotDir + name, top, bottom, 256, 192);
                fprintf(stderr, "test: %s %s%s\n", ok ? "saved" : "error: could not save", opt.shotDir.c_str(), name);
                if (theCapture && theCapture->Latest(playFrame))
                {
                    // (tests) The top screen's layers on its middle line: which BGs, their control and scroll.
                    const render::EngineState& es = playFrame.engine[playFrame.engineAOnTop ? 0 : 1];
                    const render::LineState& ls = es.lines[96];
                    fprintf(stderr, "test: frame %ld, the top screen (engine %c), line 96: DISPCNT %08X, BG0-3 control %04X %04X %04X %04X, "
                            "X scroll %u %u %u %u, blend %04X, window 0 x %u-%u\n", frame, playFrame.engineAOnTop ? 'A' : 'B', ls.dispCnt,
                            ls.bgCnt[0], ls.bgCnt[1], ls.bgCnt[2], ls.bgCnt[3], ls.bgXPos[0], ls.bgXPos[1], ls.bgXPos[2], ls.bgXPos[3],
                            ls.blendCnt, ls.win0[0], ls.win0[1]);
                    // (tests) The 3D scene's size against the DS's polygon (2048) and vertex (6144) RAM.
                    const render::Frame3D& f3 = playFrame.three;
                    size_t verts = 0;
                    for (u32 i = 0; i < f3.RenderNumPolygons && i < f3.Polys.size(); i++) verts += f3.Polys[i].NumVertices;
                    fprintf(stderr, "test: frame %ld, 3D: %u polygons, %zu vertices%s\n", frame, f3.RenderNumPolygons, verts,
                            (f3.RenderDispCnt & (1u << 13)) ? ", the polygon or vertex RAM was full" : "");
                    fprintf(stderr, "test: frame %ld, BG2 and BG3 reference points (8.8, line 96): %d,%d %d,%d\n", frame,
                            ls.bgXRef[0], ls.bgYRef[0], ls.bgXRef[1], ls.bgYRef[1]);
                }
                if (playGL && theCapture && theCapture->Latest(playFrame))
                {
                    // What the GPU renderer draws in the window, at the window's size.
                    SDL_GL_MakeCurrent(window, playContext);
                    int dw = 0, dh = 0;
                    SDL_GL_GetDrawableSize(window, &dw, &dh);
                    playGL->Upload(playFrame);
                    playGL->Draw(std::max(0.25f, std::min(dw / 256.0f, dh / 384.0f)));
                    std::vector<u32> hi[2];
                    playGL->Read(0, hi[0]);
                    playGL->Read(1, hi[1]);
                    snprintf(name, sizeof name, "/frame_%06ld_gpu.png", frame);
                    ok = WriteScreensPng(opt.shotDir + name, hi[0], hi[1], playGL->Width(0), playGL->Width(1), playGL->Height());
                    fprintf(stderr, "test: %s %s%s (%dx%d a screen%s)\n", ok ? "saved" : "error: could not save", opt.shotDir.c_str(),
                            name, playGL->Width(0), playGL->Height(), playGL->Width(0) != playGL->Width(1) ? ", the top one" : "");
                    windowShot = frame;
                    if (opt.shotBetween && between && curFrame.number && curFrame.number + 1 == playFrame.number)
                    {
                        // The pictures between the last frame (curFrame, not yet replaced) and this one.
                        // At 0 the picture must be the last frame's own, but for what changed in the
                        // frame itself (animated tiles, new objects) and what could not be paired.
                        const float sc = std::max(0.25f, std::min(dw / 256.0f, dh / 384.0f));
                        std::vector<u32> before[2], at[2];
                        playGL->Upload(curFrame, curFrame);
                        playGL->Draw(sc, 1.0f);
                        playGL->Read(0, before[0]);
                        playGL->Read(1, before[1]);
                        playGL->Upload(curFrame, playFrame);
                        if (int differ = playGL->DifferFromDS())
                            fprintf(stderr, "test: error: %d 3D polygons are not as melonDS makes them\n", differ);
                        {
                            char dump[64];
                            snprintf(dump, sizeof dump, "/frame_%06ld_pairs.txt", frame);
                            playGL->DumpPairs(opt.shotDir + dump);
                        }
                        for (int a = 0; a <= 4; a++)
                        {
                            playGL->Draw(sc, a / 4.0f);
                            playGL->Read(0, at[0]);
                            playGL->Read(1, at[1]);
                            snprintf(name, sizeof name, "/frame_%06ld_a%03d.png", frame, a * 25);
                            WriteScreensPng(opt.shotDir + name, at[0], at[1], playGL->Width(0), playGL->Width(1), playGL->Height());
                            if (a == 0)
                            {
                                long diff = 0;
                                for (int s2 = 0; s2 < 2; s2++)
                                    for (size_t i = 0; i < at[s2].size(); i++) diff += at[s2][i] != before[s2][i];
                                fprintf(stderr, "test: between frames %ld and %ld: at 0, %ld of %zu pixels differ from frame %ld's own "
                                        "picture; 3D polygons paired %d, not paired %d\n", frame - 1, frame, diff,
                                        at[0].size() * 2, frame - 1, playGL->Paired3D(), playGL->Unpaired3D());
                            }
                        }
                    }
                }
            }

            const double frameRun = Now();
            if (!threaded) tRun = frameRun;
            int avail = nds->SPU.GetOutputSize();
            while (avail > 0)
            {
                int n = nds->SPU.ReadOutput(sound.data(), std::min(avail, (int)sound.size() / 2));
                if (n <= 0) break;
                if (soundOut)
                {
                    fwrite(sound.data(), 4, (size_t)n, soundOut);
                    fflush(soundOut);
                }
                if (audio && !soundMuted && SDL_GetQueuedAudioSize(audio) < 48000 * 4 / 8)   // at most 125 ms queued
                {
                    const int vol = soundVolume.load();
                    if (vol < 100)
                        for (int i = 0; i < n * 2; i++) sound[(size_t)i] = (s16)(sound[(size_t)i] * vol / 100);
                    SDL_QueueAudio(audio, sound.data(), (Uint32)n * 4);
                }
                avail -= n;
            }
            perfGameFrames++;
            {
                std::lock_guard<std::mutex> lock(perfLock);
                sumRun += frameRun - frameInput;
                maxRun = std::max(maxRun, frameRun - frameInput);
            }
            if (opt.frames >= 0 && frame >= opt.frames) return false;
            return true;
    };
    // ---- rewinding (rewind.h), on the game's thread. A state from every few frames is put back and the frames after it are played
    // again; their pictures are shown from the last to the first, while the ones before them are made.
    struct Past
    {
        long number = 0;
        render::Frame frame;
    };
    struct
    {
        bool on = false, moved = false;     // moved: the console is not where it was
        bool atEnd = false;                 // there is nothing older
        int held = 0;                       // pictures shown since it began
        long at = 0;                        // the frame whose picture is shown
        std::deque<std::unique_ptr<Past>> showing, coming, spare;
        long from = 0, next = 1, last = 0;  // coming: played from the state after frame `from`, next is to be played, up to last
        double began = 0;
        long beganAt = 0;
        uint64_t shown = 1ull << 40;        // the numbers that the pictures get: one after the other, for the ones drawn between them
    } back;
    std::atomic<bool> rewindOn{setting("game.rewind", "1") == "1"}, rewindHeld{false};
    std::atomic<float> rewindLeft{-1.0f};   // seconds (-1: not rewinding)
    // What the player goes back through: the main game, not the title, the minigames or Mario vs. Luigi.
    auto canRewind = [&](const nsmb::GameState& gs) {
        static const u32 vsMode = game::Symbol("_ZN4Game6vsModeE");
        switch ((nsmb::Scene)gs.scene)
        {
        case nsmb::Scene::Stage: case nsmb::Scene::Save: case nsmb::Scene::World: case nsmb::Scene::Worldmap: case nsmb::Scene::Ending:
        case nsmb::Scene::StageIntro: case nsmb::Scene::GameOver: return !gs.bothScreens && game::At<u32>(vsMode) == 0;
        default: return false;
        }
    };
    std::map<long, uLong> pastSums;         // (tests) of the game's memory after each frame
    auto memorySum = [&]() {
        // (less the program's own stack, which is remembered in it)
        const u32 at = game::Symbol("PC_hostStack") - 0x02000000, end = at + 8;
        return crc32(crc32(0, nds->MainRAM, at), nds->MainRAM + end, nds->MainRAMMask + 1 - end);
    };
    // After a frame of play, when its picture has been handed on.
    auto rememberFrame = [&]() {
        if (!rewindOn || !canRewind(lastState))
        {
            if (past::Newest()) past::Clear();
            return;
        }
        const long number = past::Played(playedInput);
        if (!opt.rewindScript.empty()) pastSums[number] = memorySum();
        if (past::Due(number)) past::Keep(*nds, number, nsmb::SaveExtra());
    };
    auto playAgain = [&](long number) {
        const past::Input was = past::InputOf(number);
        nds->SetKeyMask(~was.keys & 0xFFF);
        if (was.touch & 0x80000000u) nds->TouchScreen((u16)((was.touch >> 8) & 0xFF), (u16)(was.touch & 0xFF));
        else nds->ReleaseScreen();
        host::SaveWritesBlocked = replaying = true;
        nds->RunFrame();
        host::SaveWritesBlocked = replaying = false;
        const nsmb::GameState gs = nsmb::ReadState();
        nsmb::BottomAfterFrame(gs);
        nsmb::AfterFrame(gs);
        showFrame(gs, false);
        while (nds->SPU.GetOutputSize() > 0 && nds->SPU.ReadOutput(sound.data(), (int)sound.size() / 2) > 0) {}
        return gs;
    };
    // The console as it was after frame `at` or one before it: which (-1: there is none).
    auto putBack = [&](long at) {
        render::Capture3D* cap3d = dynamic_cast<render::Capture3D*>(&nds->GPU.GetRenderer3D());
        SoftRenderer* soft3d = cap3d ? dynamic_cast<SoftRenderer*>(&cap3d->Inner()) : nullptr;
        const long first = past::Oldest();
        if (first < 0 || first > at) return -1L;
        std::vector<u8> modules;
        if (soft3d) soft3d->SetupRenderThread(nds->GPU);        // (as for a save state, above)
        const long from = past::GoBack(*nds, at, modules);
        if (cap3d) cap3d->RenderFrame(nds->GPU);
        if (from < 0) return from;
        back.moved = true;
        nsmb::LoadExtra(modules);
        levelLayer.bg = levelLayerShown.bg = -1;
        return from;
    };
    // The pictures up to frame `last`. The first two after a state lack 3D: a frame shows the scene that the game drew in the one
    // before it, and a part of the one it draws after a state was drawn before that.
    const long kLacking = 2;
    auto beginPast = [&](long last) {
        back.from = putBack(last - kLacking - 1);
        back.next = back.from + 1;
        back.last = last;
        if (back.from < 0) back.next = last + 1, back.atEnd = true;
    };
    auto makePast = [&](long frames) {
        for (; frames > 0 && back.next <= back.last; frames--, back.next++)
        {
            playAgain(back.next);
            if (back.next <= back.from + kLacking || !theCapture) continue;
            std::unique_ptr<Past> p;
            if (back.spare.empty()) p = std::make_unique<Past>();
            else p = std::move(back.spare.back()), back.spare.pop_back();
            p->number = back.next;
            // (not one whose 3D is still from before the state: the game does not draw a scene in every frame while it loads)
            const bool good = theCapture->Latest(p->frame) && (p->frame.three.whole || !(p->frame.features[0] & render::F_3D));
            (good ? back.coming : back.spare).push_back(std::move(p));
        }
    };
    // One picture back (two after three seconds) into out; false: there is no older one.
    auto rewindStep = [&](render::Frame& out) {
        if (!back.on)
        {
            back.on = true;
            back.moved = back.atEnd = false;
            back.held = 0;
            back.shown++;
            back.beganAt = back.at = past::Newest();
            back.began = Now();
            if (audio) SDL_ClearQueuedAudio(audio);
            beginPast(back.at - 1);
        }
        const int steps = back.held++ > 180 ? 2 : 1;
        bool got = false;
        for (int i = 0; i < steps; i++)
        {
            while (back.showing.empty())
            {
                makePast(back.last);
                std::swap(back.showing, back.coming);
                if (back.atEnd) break;
                beginPast(back.from + kLacking);
            }
            if (back.showing.empty()) break;
            std::unique_ptr<Past> p = std::move(back.showing.back());
            back.showing.pop_back();
            back.at = p->number;
            std::swap(out, p->frame);
            back.spare.push_back(std::move(p));
            got = true;
        }
        if (got) out.number = ++back.shown;
        const long left = back.last + 1 - back.next, turns = std::max<long>(1, (long)back.showing.size() / steps);
        makePast((left + turns - 1) / turns);
        rewindLeft = (float)(std::max(0L, back.at - std::max(0L, past::Oldest() + kLacking + 1)) / kDsFps);
        return got;
    };
    // The button is let go: the game goes on after the frame shown last.
    auto rewindEnd = [&]() {
        if (!back.on) return;
        const double t0 = Now();
        rewindLeft = -1.0f;
        if (back.moved)
        {
            const long from = putBack(back.at - kLacking);
            if (from < 0) fprintf(stderr, "rewind: error: there is nothing to go on from (frame %ld)\n", frame);
            for (long n = from + 1; from >= 0 && n <= back.at; n++)
            {
                lastState = playAgain(n);
                if (past::Due(n)) past::Keep(*nds, n, nsmb::SaveExtra());
            }
            if (!opt.rewindScript.empty())
            {
                if (!opt.shotDir.empty() && pastSums[back.at] != memorySum())
                    MakeDirs(opt.shotDir), WriteFileAtomic(opt.shotDir + "/again_" + std::to_string(back.at) + ".bin", nds->MainRAM, nds->MainRAMMask + 1);
                fprintf(stderr, "test: rewind: frame %ld was reached from %ld again, its memory %s\n", back.at, from,
                        pastSums[back.at] == memorySum() ? "the same" : "error: another");
            }
            past::Forget(back.at);
            gameMenu = lastState.menu;
            autosavesSeen = game::GetValue(PC_OUT_AUTOSAVES);
        }
        back.on = false;
        for (auto* list : {&back.showing, &back.coming})
            for (; !list->empty(); list->pop_back()) back.spare.push_back(std::move(list->back()));
        const past::Numbers n = past::Report();
        fprintf(stderr, "rewind: %.1f s back in %.1f s, the game goes on after %.0f ms, frame %ld (%s); %d states in %.1f MB, each kept in %.1f ms, "
                "packed in %.1f ms, put back in %.1f ms\n", (back.beganAt - back.at) / kDsFps, t0 - back.began, (Now() - t0) * 1000.0, frame,
                nsmb::SceneName(lastState.scene), n.states, n.bytes / 1048576.0, n.keep, n.pack, n.back);
    };
    size_t rewindScriptNext = 0;
    int rewindScriptLeft = 0;
    // Whether the next picture is one from before.
    auto rewindWanted = [&]() {
        if (rewindScriptNext < opt.rewindScript.size() && !back.on && opt.rewindScript[rewindScriptNext].frame <= frame)
            rewindScriptLeft = opt.rewindScript[rewindScriptNext++].pictures;
        if (rewindScriptLeft > 0) return rewindScriptLeft--, true;
        return rewindHeld.load() && !gamePaused.load() && rewindOn.load() && canRewind(lastState) && !together::Open();
    };
    auto sceneNow = [&]() {
        std::lock_guard<std::mutex> lock(sceneLock);
        return lastScene;
    };

    // The menu over the game (F1, Esc, Back + Start): the game waits while it is open.
    u32 blockedKeys = 0;          // after the menu: what is held stays up for the game until let go
    bool blockKeys = false;
    GLuint shownFbo = 0;          // the screen last drawn (for a save state's picture)
    int shownW = 0, shownH = 0;
    auto setMenu = [&](bool openIt, const char* by) {
        if (!ui::Ready() || openIt == ui::IsOpen()) return;
        if (openIt)
        {
            ui::Open(false);
            const bool goesOn = together::Together();       // (the others' games do)
            gamePaused = !goesOn;
            in = Input();
            if (audio && !goesOn) SDL_ClearQueuedAudio(audio);
            fprintf(stderr, "menu: opened (%s), the game %s (frame %ld, %s)\n", by, goesOn ? "goes on, with other players in it" : "waits",
                    frameMirror.load(), sceneNow().c_str());
        }
        else
        {
            ui::Close();
            gamePaused = false;
            blockKeys = true;
            fprintf(stderr, "menu: closed (%s), the game goes on (frame %ld)\n", by, frameMirror.load());
        }
    };
    auto askState = [&](bool save, int slot) {
        if (together::Open())
        {
            // (the others can't go back with it)
            fprintf(stderr, "states: not while there is a link to other players\n");
            ui::Toast(save ? "Can't save a state while connected" : "Can't load a state while connected");
            return;
        }
        StateAsk a;
        a.save = save;
        a.slot = slot;
        if (save)
        {
            a.extra.where = sceneNow();
            if (playGL && shownFbo) a.extra.thumb = GrabThumb(shownFbo, shownW, shownH, a.extra.thumbW, a.extra.thumbH);
        }
        fprintf(stderr, "states: %s slot %d asked for (frame %ld)\n", save ? "saving to" : "loading", slot, frameMirror.load());
        std::lock_guard<std::mutex> l(stateLock);
        stateAsk = std::move(a);
        stateAsked = true;
    };
    auto changeSlot = [&](int d) {
        const int slot = (ui::Slot() - 1 + d + states::kSlots) % states::kSlots + 1;
        ui::SetSlot(slot);
        const states::Info info = states::ReadInfo(slot);
        ui::Toast("Slot " + std::to_string(slot) + (info.used ? ": " + info.when : ": empty"));
    };
    auto toggleFullscreen = [&]() {
        const bool on = setting("display.fullscreen") != "1";
        if (on) settings["display.fullscreen"] = "1";
        else settings.erase("display.fullscreen");
        saveSettings();
        setFullscreen(on);
    };
    // The HUD of a level (screen/hud.h): in pieces on the one screen (--ds-hud, a test: as the game has it).
    nsmb::HudSettings hudSettings = nsmb::ReadHudSettings(settings);
    const bool hudApart = !opt.dsHud && playGL;
    game::SetValue(PC_HUD_PIECES, hudApart ? 1 : 0);
    game::SetValue(PC_AUTOSAVE, setting("game.autosave", "1") == "1" ? 1 : 0);
    // Who plays, as the player chose beside the files last.
    auto playerName = [&](int who) { return who == 0 ? std::string() : who == 1 ? "luigi" : characters[(size_t)who - 2]; };
    for (int who = 1 + (int)characters.size(); who > 0 && !host::playerChosen; who--)
        if (setting("game.player") == playerName(who)) host::playerChosen = who;
    game::SetValue(PC_LUIGI, host::playerChosen == 1);
    // The words that a level is won with, with the name of the character that plays in Mario's place (character.h); their large pictures
    // are one more in the packs.
    character::ClearWords clearWords;
    {
        std::string why;
        auto* cart = nds->GetNDSCart();
        if (!cart || !clearWords.Open(const_cast<u8*>(cart->GetROM()), cart->GetROMLength(), why)) fprintf(stderr, "character: error: \"Mario Clear\" can't be changed: %s\n", why.c_str());
    }
    auto addClearWords = [&]() {
        const character::Words& w = clearWords.Now();
        if (w.pixels.empty() || !playGL || !playGL->Textures().IsOpen()) return;
        int left = 0;
        for (int wide : {64, 64, 64, 32})
        {
            std::vector<uint8_t> px;
            for (int y = 0; y < w.kHeight; y++) px.insert(px.end(), &w.pixels[(size_t)y * w.kWidth + left], &w.pixels[(size_t)y * w.kWidth + left] + wide);
            render::HdTextures::Coloring colorings[3];
            for (int i = 0; i < 3; i++) colorings[i] = {w.palettes[i].data(), w.looks[i].rgba.data() + (size_t)left * w.kFiner * 4};
            playGL->Textures().AddSprite(px.data(), wide, w.kHeight, colorings, 3, (size_t)w.kWidth * w.kFiner);
            left += wide;
        }
    };
    // The texture pack (render/hdtex.h): user/textures/NAME.nsmbhd, the first there is unless the settings say which or none.
    auto applyTextures = [&]() {
        if (!playGL) return;
        SDL_GL_MakeCurrent(window, playContext);
        const std::string want = setting("display.textures", "auto");
        std::string file = opt.textures, name = opt.textures;
        if (file.empty() && want != "off")
        {
            for (const std::string& p : texturePacks)
                if (want == "auto" || want == p) { name = p; file = host::UserDir + "/textures/" + p + ".nsmbhd"; break; }
            if (file.empty() && want != "auto") fprintf(stderr, "textures: error: there is no pack \"%s\" in user/textures\n", want.c_str());
        }
        if (file == "off") file.clear();
        // The elements' pictures go before the textures', or before the game's own: user/elements/NAME.nsmbhd, likewise.
        const std::string wantElements = setting("display.elements", "auto");
        std::string elements = opt.elements, elementsName = opt.elements;
        if (elements.empty() && wantElements != "off")
        {
            for (const std::string& p : elementPacks)
                if (wantElements == "auto" || wantElements == p) { elementsName = p; elements = host::UserDir + "/elements/" + p + ".nsmbhd"; break; }
            if (elements.empty() && wantElements != "auto")
                fprintf(stderr, "elements: error: there is no pack \"%s\" in user/elements\n", wantElements.c_str());
        }
        if (elements == "off") elements.clear();
        std::string why;
        playGL->Textures().Close();
        const double t = Now();
        const bool both = !file.empty() && !elements.empty();
        auto open = [&](const std::string& textures, const std::string& other) {
            return playGL->SetHd(true, why) && playGL->Textures().Open(textures, other, setting("display.textures_in_memory") == "1", why);
        };
        if (!file.empty() || !elements.empty())
        {
            if (!open(file, elements))
            {
                fprintf(stderr, "textures: error: \"%s\" is not used: %s\n", both ? (name + "\" with \"" + elementsName).c_str() : file.empty() ? elementsName.c_str() : name.c_str(), why.c_str());
                // (one of the two may still be good)
                const bool one = both && open(file, ""), other = both && !one && open("", elements);
                if (!one) file.clear();
                if (!other) elements.clear();
            }
        }
        if (file.empty() && elements.empty()) playGL->SetHd(false, why);
        lookChanged = true;
        addClearWords();
        fprintf(stderr, "textures: %s\n", file.empty() ? "the game's own" : ("\"" + name + "\"").c_str());
        fprintf(stderr, "elements: %s (both opened in %.0f ms)\n", elements.empty() ? "the game's own" : ("\"" + elementsName + "\"").c_str(), (Now() - t) * 1000.0);
    };
    if (playGL) playGL->Textures().SetDump(opt.textureDump);
    applyTextures();
    if (playGL && hd::Running() && !playGL->HdActive())     // (the packs come during play: its shader is compiled now, not then)
    {
        std::string why;
        playGL->SetHd(true, why);
        playGL->SetHd(false, why);
    }
    // The model pack (render/models.h): user/models/NAME.nsmbmodels, likewise.
    auto applyModels = [&]() {
        if (!playGL) return;
        SDL_GL_MakeCurrent(window, playContext);
        const std::string want = setting("display.models", "auto");
        std::string file = opt.models, name = opt.models;
        // (what goes with the coins, blocks and HUD is in the same pack: they need it with the DS's enemies as well)
        const bool enemies = !file.empty() || want != "off", objects = playGL->Textures().HasElements();
        if (file.empty() && (enemies || objects))
        {
            for (const std::string& p : modelPacks)
                if (want == "auto" || want == "off" || want == p) { name = p; file = host::UserDir + "/models/" + p + ".nsmbmodels"; break; }
            if (file.empty() && want != "auto" && want != "off") fprintf(stderr, "models: error: there is no pack \"%s\" in user/models\n", want.c_str());
        }
        std::string why;
        const double t = Now();
        playGL->OtherModels().Close();
        if (file.empty() || file == "off" || !playGL->High3DActive()) fprintf(stderr, "models: the game's own\n");
        else if (!playGL->OtherModels().Open(file, enemies, objects, why)) fprintf(stderr, "models: error: \"%s\" is not used: %s\n", name.c_str(), why.c_str());
        else fprintf(stderr, "models: \"%s\" (%s; %d models, opened in %.0f ms)\n", name.c_str(),
                     !objects ? "enemies" : !enemies ? "objects" : "enemies and objects", playGL->OtherModels().Count(), (Now() - t) * 1000.0);
        game::SetValue(PC_MODELS, playGL->ModelsForTheGame());
        lookChanged = true;
    };
    applyModels();
    // The character that plays in Mario's place: user/characters/NAME.nsmbcharacter.
    auto applyCharacter = [&]() {
        if (!playGL) return;
        SDL_GL_MakeCurrent(window, playContext);
        const int who = host::playerChosen;
        const std::string file = !opt.character.empty() ? opt.character : who < 2 ? "" : host::UserDir + "/characters/" + playerName(who) + ".nsmbcharacter";
        std::string why;
        const double t = Now();
        const bool had = playGL->Character().IsOpen();
        playGL->Character().Close();
        if (file.empty() || !playGL->High3DActive()) { if (had) fprintf(stderr, "character: the game's own\n"); }
        else if (!playGL->Character().Open(file, true, true, why)) fprintf(stderr, "character: error: \"%s\" is not used: %s\n", playerName(who).c_str(), why.c_str());
        else fprintf(stderr, "character: \"%s\" (opened in %.0f ms)\n", who < 2 ? file.c_str() : playerName(who).c_str(), (Now() - t) * 1000.0);
        const bool plays = playGL->Character().IsOpen();
        const character::Parts parts = plays ? character::Read(file) : character::Parts();
        nds->SPU.SetSwaps(parts.sounds);
        game::SetValue(PC_OWN_JUMP, parts.sounds && parts.jumps);
        const std::string called = !plays ? "" : who >= 2 && opt.character.empty() ? playerName(who) : std::filesystem::u8path(file).stem().u8string();
        if (!clearWords.Set(called, parts.color, why)) fprintf(stderr, "character: \"Mario Clear\" stays: %s\n", why.c_str());
        addClearWords();
        if (plays) fprintf(stderr, "character: %s, %s\n", parts.sounds ? "sounds of its own" : "Mario's voice", playGL->Character().Flag() ? "a flag of its own" : "Mario's flag");
        game::SetValue(PC_MODELS, playGL->ModelsForTheGame());
        lookChanged = true;
    };
    applyCharacter();
    // The backgrounds (render/scenery.h): user/scenes/NAME.nsmbscenes, likewise.
    auto applyScenes = [&]() {
        if (!playGL) return;
        SDL_GL_MakeCurrent(window, playContext);
        const std::string want = setting("display.scenes", "auto");
        std::string file = opt.scenes, name = opt.scenes;
        if (file.empty() && want != "off")
        {
            for (const std::string& p : scenePacks)
                if (want == "auto" || want == p) { name = p; file = host::UserDir + "/scenes/" + p + ".nsmbscenes"; break; }
            if (file.empty() && want != "auto") fprintf(stderr, "backgrounds: error: there is no pack \"%s\" in user/scenes\n", want.c_str());
        }
        std::string why;
        playGL->Backgrounds().Close();
        if (file.empty() || file == "off") fprintf(stderr, "backgrounds: the game's own\n");
        else if (!playGL->Backgrounds().Open(file, why)) fprintf(stderr, "backgrounds: error: \"%s\" is not used: %s\n", name.c_str(), why.c_str());
        else fprintf(stderr, "backgrounds: \"%s\" (%d)\n", name.c_str(), playGL->Backgrounds().Count());
        lookChanged = true;
    };
    applyScenes();
    // HD graphics (the packs) or the game's own, at once: both stay ready.
    auto applyLook = [&]() {
        if (!playGL) return;
        const bool hd = setting("display.hd", "1") == "1";
        playGL->SetOriginal(!hd);
        game::SetValue(PC_MODELS, playGL->ModelsForTheGame());
        lookChanged = true;
        fprintf(stderr, "graphics: %s\n", hd ? "HD (the packs in use)" : "the game's own (HD graphics are off)");
    };
    applyLook();
    // HD graphics on and off: the left stick's click, or Shift + F1 (what Steam's controller layout for DS games makes of that
    // click). A click that arrives as both counts once.
    double lookAt = -1.0;
    const char* lookBy = "";
    auto switchLook = [&](const char* by) {
        const double now = Now();
        if (now - lookAt < 0.3 && strcmp(by, lookBy)) return;
        lookAt = now, lookBy = by;
        fprintf(stderr, "input: HD graphics on/off (%s)\n", by);
        if (setting("display.hd", "1") == "1") settings["display.hd"] = "0";
        else settings.erase("display.hd");
        saveSettings();
        applyLook();
    };
    // F1 opens and closes the menu, with Shift it is the switch above. Steam sends the two keys one after the other, so F1
    // alone waits a moment for the other.
    const double kF1Waits = 0.05;
    double f1At = -1.0;             // when it went down (-1: it isn't waiting)
    bool shiftHeld = false;
    auto shiftDown = [&]() {
#ifdef _WIN32
        return shiftHeld || (!opt.hidden && (GetAsyncKeyState(VK_SHIFT) & 0x8000));
#else
        return shiftHeld || (!opt.hidden && (SDL_GetModState() & KMOD_SHIFT));
#endif
    };
    auto applyLive = [&](const std::string& key) {
        saveSettings();
        fprintf(stderr, "settings: changed in the menu: %s -> %s\n", key.c_str(), setting(key.c_str(), "(the default)").c_str());
        if (key == "display.aspect" && !aspectGiven)
        {
            const std::string a = setting("display.aspect", "auto");
            opt.aspect = a;
            nsmb::Enable(a != "4:3");
            if (AspectWidth(a) > 0.0f) nsmb::SetViewWidth(AspectWidth(a));
        }
        else if (key == "display.fullscreen") setFullscreen(setting("display.fullscreen") == "1");
        else if (key == "discord.status") discord::SetOn(setting("discord.status", "1") == "1");
        else if (key == "audio.volume") soundVolume = std::clamp(atoi(setting("audio.volume", "100").c_str()), 0, 100);
        else if (key == "audio.mute")
        {
            soundMuted = setting("audio.mute") == "1";
            if (soundMuted && audio) SDL_ClearQueuedAudio(audio);
        }
        else if (key == "display.textures" || key == "display.textures_in_memory" || key == "display.elements")
        {
            const bool had = playGL && playGL->Textures().HasElements();
            applyTextures();
            ui::UseElements(menuElements());
            if (playGL && had != playGL->Textures().HasElements()) applyModels();
        }
        else if (key == "display.models") applyModels();
        else if (key == "game.player")          // (what plays is changed below, as for the choice beside the files)
        {
            const std::string name = setting("game.player");
            const auto it = std::find(characters.begin(), characters.end(), name);
            host::playerChosen = it != characters.end() ? 2 + (int)(it - characters.begin()) : name == "luigi" ? 1 : 0;
            game::SetValue(PC_LUIGI, host::playerChosen == 1);
        }
        else if (key == "display.scenes") applyScenes();
        else if (key == "display.hd") applyLook();
        else if (key == "achievements.on") achievements::SetOn(setting("achievements.on", "1") == "1");
        else if (key == "game.rewind") rewindOn = setting("game.rewind", "1") == "1";
        else if (key == "game.autosave") game::SetValue(PC_AUTOSAVE, setting("game.autosave", "1") == "1" ? 1 : 0);
        else if (key.compare(0, 4, "hud.") == 0) hudSettings = nsmb::ReadHudSettings(settings);
        else if (key == "input.menu_buttons" && !menuButtonsGiven) opt.menuButtons = setting("input.menu_buttons", "auto");
    };
    std::string playing = playerName(host::playerChosen);
    retro::SetPlaying(true);
    ui::Model uiModel;
    uiModel.texturePacks = texturePacks;
    uiModel.elementPacks = elementPacks;
    uiModel.modelPacks = modelPacks;
    uiModel.scenePacks = scenePacks;
    uiModel.characters = characters;
    uiModel.settings = &settings;
    uiModel.inGame = true;
    uiModel.version = versionText;
    uiModel.displayInfo = displayInfo;
    uiModel.displayHz = displayHz;
    uiModel.romPath = opt.rom;

    // The game's thread (drawing between frames, in play): each game frame starts a little before the
    // clock shows it (by about the time a game frame takes, plus a margin, so it is ready in time) and
    // goes to the main thread through a ring of the last three; the main thread draws between the two
    // the clock says are due, and only draws.
    struct Handed
    {
        render::Frame frame;
        long number = -1;
        bool cut = false;   // the first frame after a state was loaded: not drawn from the one before
    };
    std::mutex handLock;
    std::unique_ptr<Handed[]> hand(new Handed[3]);
    std::atomic<long> handNewest{0};   // the newest game frame handed over (1, 2, ...)
    std::atomic<double> gameLead{0};   // how far ahead of the picture the game runs (seconds)
    long shown = 0;                    // the game frame the picture moves toward (curFrame)
    long perfHeld = 0;                 // pictures that waited for the game's thread
    std::atomic<bool> gameQuit{false}, gameEnded{false};
    std::thread gameThread;
    if (threaded)
    {
        fprintf(stderr, "display: the game runs on a thread of its own, a little ahead of the picture; the main thread draws\n");
        gameStart = Now();
        gameThread = std::thread([&] {
            long done = 0;
            double lead = 0.010;
            int slowCount = 0;
            double slowSince = Now();
            render::Frame work;
            for (;;)
            {
                if (gameQuit.load()) break;
                if (back.on && (gamePaused.load() || stateAsked || !rewindHeld.load()) && rewindScriptLeft <= 0) rewindEnd();
                serviceStates();
                if (gamePaused.load())
                {
                    // (the menu is open; the clock lets the time go when it closes)
                    SleepUntil(Now() + 0.002);
                    continue;
                }
                const double now = Now(), start = gameStart.load() + (done + 1) / kDsFps - lead;
                if (now < start)
                {
                    SleepUntil(std::min(start, now + 0.002));
                    continue;
                }
                // Over 4 frames behind (a long load, the window dragged): the clock lets the time go.
                if (now - start > 4 / kDsFps) gameStart = now + lead - (done + 1) / kDsFps;
                const double t0 = Now();
                const bool older = rewindWanted();
                if (older) liveKeys.Forget();
                if (older && !rewindStep(work))
                {
                    SleepUntil(now + 1.0 / kDsFps);     // (as far back as it goes)
                    continue;
                }
                if (!older) rewindEnd();
                if (!older && !runGameFrame())
                {
                    gameEnded = true;
                    break;
                }
                done++;
                const double waited = together::Waited();   // (for the others: that is not the time a frame takes)
                gameStart = gameStart.load() + together::Later();
                if (theCapture && (older || theCapture->Latest(work)))
                {
                    std::lock_guard<std::mutex> lock(handLock);
                    std::swap(hand[done % 3].frame, work);
                    hand[done % 3].number = done;
                    hand[done % 3].cut = cutNext.exchange(false);
                }
                handNewest = done;
                gameDone = done;
                const double took = std::max(0.0, Now() - t0 - waited);
                if (!older) rememberFrame();
                lead = std::min(1.0 / kDsFps, std::max(lead * 0.998, took + 0.003));
                gameLead = lead;
                if (took > 0.1 && frameMirror.load() > 2)
                {
                    if (t0 - slowSince > 60.0) { slowSince = t0; slowCount = 0; }
                    if (++slowCount <= 10)
                        fprintf(stderr, "slow: game frame %ld took %.0f ms on the game's thread (%s)\n", frameMirror.load(),
                                took * 1000.0, sceneNow().c_str());
                }
            }
        });
    }
    while (!quit && !host::StopRequested)
    {
        const double tStart = Now();
        if (!opt.headless)
        {
            SDL_Event e;
            // (for the slow line: how long SDL took to hand the events over, and the slowest one handled)
            eventCount = 0;
            eventPollTime = slowestEventTime = 0;
            slowestEventType = 0;
            uiScriptBefore();
            double polled = Now();
            while (SDL_PollEvent(&e))
            {
                const double got = Now();
                eventPollTime += got - polled;
                eventCount++;
                struct EventTimer
                {
                    double start;
                    Uint32 type;
                    double& slowest;
                    Uint32& slowestType;
                    double& polledAt;
                    ~EventTimer()
                    {
                        polledAt = Now();
                        if (polledAt - start > slowest) { slowest = polledAt - start; slowestType = type; }
                    }
                } timer{got, e.type, slowestEventTime, slowestEventType, polled};
                const bool menuTook = ui::Event(e);   // (the menu's, while it is open)
                switch (e.type)
                {
                case SDL_QUIT: quit = true; break;
                case SDL_KEYDOWN:
                case SDL_KEYUP:
                {
                    const SDL_Scancode sc = e.key.keysym.scancode;
                    const bool press = e.type == SDL_KEYDOWN && !e.key.repeat && (!opt.hidden || !opt.uiScript.empty());
                    if (sc == SDL_SCANCODE_LSHIFT || sc == SDL_SCANCODE_RSHIFT) shiftHeld = e.type == SDL_KEYDOWN;
                    if (press && ui::Ready() && (sc == SDL_SCANCODE_F1 || (shiftHeld && f1At >= 0.0)))
                    {
                        if (shiftDown()) f1At = -1.0, switchLook("Shift + F1");
                        else f1At = Now();      // (the menu, below)
                        break;
                    }
                    if (press && sc == SDL_SCANCODE_ESCAPE)
                    {
                        // The menu; without one (no GPU renderer), Esc closes the program as before.
                        if (!ui::Ready()) quit = true;
                        else setMenu(true, "Esc");      // (Esc in the menu is its own Back)
                        break;
                    }
                    if (press && (sc == SDL_SCANCODE_F11 || (sc == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT))))
                    {
                        toggleFullscreen();
                        break;
                    }
                    if (press && ui::Ready() && !ui::IsOpen() && (sc == SDL_SCANCODE_F5 || sc == SDL_SCANCODE_F7 || sc == SDL_SCANCODE_F6))
                    {
                        if (sc == SDL_SCANCODE_F6) changeSlot((e.key.keysym.mod & KMOD_SHIFT) ? -1 : 1);
                        else askState(sc == SDL_SCANCODE_F5, ui::Slot());
                        break;
                    }
                    if (menuTook || ui::IsOpen() || ui::Asks()) break;
                    if (e.key.keysym.scancode == SDL_SCANCODE_F8 && e.type == SDL_KEYDOWN && !e.key.repeat && !opt.hidden)
                    {
                        // A marker for bug reports: the moment and where the game was.
                        fprintf(stderr, "marker: F8 at frame %ld, %s, ARM9 at %08X\n", frameMirror.load(),
                                sceneNow().empty() ? "?" : sceneNow().c_str(), nds->ARM9.R[15]);
                        break;
                    }
                    if (e.type == SDL_KEYDOWN) in.held.insert(sc), in.tapped.insert(sc);
                    else in.held.erase(sc);
                    break;
                }
                case SDL_CONTROLLERBUTTONDOWN: hotkeys::WentDown(e.cbutton.which, e.cbutton.button); break;
                case SDL_CONTROLLERDEVICEADDED: padAdded(e.cdevice.which); break;
                case SDL_CONTROLLERDEVICEREMOVED:
                    if (SDL_GameController* gone = padRemoved(e.cdevice.which)) padStates.erase(gone);
                    break;
                case SDL_DROPFILE: SDL_free(e.drop.file); break;
                case SDL_MOUSEBUTTONDOWN:
                case SDL_MOUSEMOTION:
                case SDL_MOUSEBUTTONUP:
                {
                    if (menuTook || ui::IsOpen() || ui::Asks()) break;
                    if (e.type == SDL_MOUSEBUTTONDOWN) liveClick = true;
                    pointer.Hide();
                    if (e.type != SDL_MOUSEMOTION && e.button.button == SDL_BUTTON_RIGHT)
                    {
                        rightMouse = e.type == SDL_MOUSEBUTTONDOWN;
                        break;
                    }
                    int x = e.type == SDL_MOUSEMOTION ? e.motion.x : e.button.x;
                    int y = e.type == SDL_MOUSEMOTION ? e.motion.y : e.button.y;
                    bool down = e.type == SDL_MOUSEBUTTONDOWN ? true : e.type == SDL_MOUSEBUTTONUP ? false
                              : (e.motion.state & SDL_BUTTON_LMASK) != 0;
                    if (playGL && screenLayout.w > 0)
                    {
                        // Window points to drawable pixels, then into the bottom screen.
                        int ww = 1, wh = 1;
                        SDL_GetWindowSize(window, &ww, &wh);
                        const float px = x * (float)screenLayout.dw / ww, py = y * (float)screenLayout.dh / wh;
                        if (!tapPieces.empty())
                        {
                            // (buttons of the bottom screen's over the top one)
                            const float k = (float)screenLayout.h / 192.0f, tx = (px - screenLayout.topX) / k, ty = (py - screenLayout.topY) / k;
                            in.touching = false;
                            for (const render::HudPiece& p : tapPieces)
                                if (down && tx >= p.x && tx < p.x + p.w && ty >= p.y && ty < p.y + p.h)
                                {
                                    in.touching = true;
                                    in.touchX = std::clamp((int)(p.sx + (tx - p.x) * p.sw / p.w), 0, 255);
                                    in.touchY = std::clamp((int)(p.sy + (ty - p.y) * p.sh / p.h), 0, 191);
                                }
                            break;
                        }
                        if (panelTouch)
                        {
                            // (the world's overview panel, in place: the bottom screen there)
                            in.touching = down && panelRect.Contains(px, py);
                            in.touchX = std::clamp((int)((px - panelRect.x) * 256.0f / panelRect.w), 0, 255);
                            in.touchY = std::clamp((int)((py - panelRect.y) * 192.0f / panelRect.h), 0, 191);
                            break;
                        }
                        float sx = (px - screenLayout.botX) * screenLayout.botWide / screenLayout.w - screenLayout.botShift;
                        float sy = (py - screenLayout.botY) * 192.0f / screenLayout.h;
                        in.touching = down && sx >= 0 && sx < 256 && sy >= 0 && sy < 192;
                        if (in.touching && playGL->Shown() && playGL->HudFrame()) nsmb::FilesTouch(*playGL->Shown(), sx, sy);
                        in.touchX = std::clamp((int)sx, 0, 255);
                        in.touchY = std::clamp((int)sy, 0, 191);
                        break;
                    }
                    in.touching = down && y >= 192;
                    in.touchX = std::clamp(x, 0, 255);
                    in.touchY = std::clamp(y - 192, 0, 191);
                    break;
                }
                default: break;
                }
            }
            eventPollTime += Now() - polled;   // (the last call, which found none)
            if (opt.hidden && opt.uiScript.empty()) in = Input();   // tests never read the keyboard or mouse
            // (the game's list of the palettes for them, whose last two are theirs once they have flashed; a save state has its own)
            if (uint8_t* rows = &game::Var<uint8_t>("_ZN7StageFX23stageClearMarioPalettesE"); rows[9] != clearWords.Row())
                rows[8] = rows[9] = (uint8_t)clearWords.Row();
            // On the player's Discord profile (discord.h).
            nsmb::Place place;
            {
                std::lock_guard<std::mutex> lock(sceneLock);
                place = lastPlace;
            }
            if (place.name.rfind("World ", 0) == 0 && place.more.empty())
            {
                const int who = host::playerChosen;
                place.more = gamePaused.load() || levelPaused.load() ? "Paused" : "Playing as " + (who == 0 ? "Mario" : who == 1 ? "Luigi" : playerName(who));
            }
            else if ((place.name == "Mario vs. Luigi" || place.name == "Vs. Battle") && together::Together())
                place.more = together::GetWay() == together::Way::Online ? "Online" : "In the same network";
            if (!place.name.empty()) discord::Show(place.name, place.more);
            if (ui::Ready())
            {
                if (f1At >= 0.0 && (shiftDown() || Now() - f1At > kF1Waits))
                {
                    f1At = -1.0;
                    if (shiftDown()) switchLook("Shift + F1");
                    else setMenu(!ui::IsOpen(), "F1");
                }
                for (int a : hotkeys::Tick(pads, ui::IsOpen(), Now()))
                    switch (a)
                    {
                    case hotkeys::SaveState: askState(true, ui::Slot()); break;
                    case hotkeys::LoadState: askState(false, ui::Slot()); break;
                    case hotkeys::NextSlot: changeSlot(1); break;
                    case hotkeys::PrevSlot: changeSlot(-1); break;
                    case hotkeys::Menu: setMenu(!ui::IsOpen(), "the shortcut"); break;
                    case hotkeys::Look: switchLook("the shortcut"); break;
                    default: break;
                    }
                std::vector<std::string> messages;
                {
                    std::lock_guard<std::mutex> l(stateLock);
                    messages.swap(gameMessages);
                }
                for (const std::string& text : messages) ui::Toast(text);
                if (const std::string name = playerName(host::playerChosen); name != playing)
                {
                    playing = name;
                    if (name.empty()) settings.erase("game.player");
                    else settings["game.player"] = name;
                    fprintf(stderr, "settings: changed: [game] player -> %s\n", name.empty() ? "mario" : name.c_str());
                    saveSettings();
                    applyCharacter();
                }
                for (int a : achievements::TakeNew())
                    if (setting("achievements.popups", "1") == "1") ui::Award(a), achievements::Chime();
                retro::SetWhere(sceneNow());
                // The menu's picture for this pass (drawn over the game's when the screens are shown),
                // and the player's choices in it.
                uiModel.where = sceneNow();
                uiModel.pads = pads;
                uiModel.rewind = rewindLeft.load();
                uiModel.ask = Now() - askedAt < 0.5 ? askedFor == PC_LINK_FOR_MINIGAMES ? "Vs. Battle" : "Mario Vs. Luigi" : "";
                uiModel.online = together::OnlineNow();
                if (uiModel.update.state == update::State::None && (uiModel.update = update::Now()).state == update::State::Found
                    && setting("update.told") != uiModel.update.version)
                {
                    settings["update.told"] = uiModel.update.version;
                    saveSettings();
                    ui::Toast("Replumbed " + uiModel.update.version + " is out", 5.0);
                }
                if (hdEnded([&] {
                        ui::UseElements("");
                        if (!playGL) return;
                        SDL_GL_MakeCurrent(window, playContext);
                        playGL->Textures().Close();
                        playGL->OtherModels().Close();
                        playGL->Backgrounds().Close();
                    }))
                {
                    uiModel.texturePacks = texturePacks;
                    uiModel.elementPacks = elementPacks;
                    uiModel.modelPacks = modelPacks;
                    uiModel.scenePacks = scenePacks;
                    uiModel.characters = characters;
                    applyTextures();
                    ui::UseElements(menuElements());
                    applyModels();
                    applyScenes();
                    applyLook();
                }
                int udw = 0, udh = 0;
                SDL_GL_GetDrawableSize(window, &udw, &udh);
                ui::Frame(uiModel, udw, udh, Now());
                for (const ui::Request& r : ui::Take())
                    switch (r.act)
                    {
                    case ui::Act::Resume: setMenu(false, "in it"); break;
                    case ui::Act::PlayTogether:
                        if (r.slot) together::SetWay(r.slot == 2 ? together::Way::Online : together::Way::Local);
                        fprintf(stderr, "input: play together: %s\n", r.slot == 2 ? "online" : r.slot ? "on the local network" : "not after all");
                        askAnswer = r.slot ? PC_LINK_CHOSEN : PC_LINK_BACK;
                        break;
                    case ui::Act::EnterCode: together::EnterCode(r.key); break;
                    case ui::Act::LeaveCode: backUntil = Now() + 0.1; break;
                    case ui::Act::Quit: quit = true; break;
                    case ui::Act::QuitToStart: quit = toStart = true; break;
                    case ui::Act::Update: quit = toStart = toUpdate = true; break;
                    case ui::Act::SaveState: askState(true, r.slot); break;
                    case ui::Act::LoadState:
                        askState(false, r.slot);
                        setMenu(false, "a state is loaded");
                        break;
                    case ui::Act::OpenUserFolder: ui::OpenFolder(host::UserDir); break;
                    case ui::Act::SettingChanged: applyLive(r.key); break;
                    default: break;
                    }
            }
        }
        const double tEvents = Now();
        // The game frames this pass runs: one (tests; pacing by the game's frames), or, when the
        // picture is drawn between game frames, as many as the clock says are due (0 or 1 a pass at
        // 144 frames a second; up to 4 to catch up, after which the clock lets the time go).
        int steps = 1;
        if (between && !threaded)
        {
            const double now = Now();
            if (gameStart == 0) gameStart = now - 1.0 / kDsFps;
            long due = (long)((now - gameStart) * kDsFps);
            if (due - gameDone > 4)
            {
                gameStart = now - (gameDone + 1) / kDsFps;
                due = gameDone + 1;
            }
            steps = (int)std::max(0L, due - gameDone);
        }
        if (uiPages && opt.uiShotAt >= 0 && frameMirror.load() >= opt.uiShotAt && !ui::IsOpen() && uiShotPass == 0)
        {
            uiShotPass = 0;
            askState(true, 2);   // (a state with the window's picture, shown on the states page)
            ui::SetSlot(2);
            setMenu(true, "a test");
            ui::ShowPage(0);
        }
        if (gamePaused.load())
        {
            steps = 0;
            if (!threaded) rewindEnd(), serviceStates();
        }
        tInput = tRun = tStart;
        // The time this picture is shown at, for what it shows: a picture is shown a refresh after
        // the last one, but drawing it does not start at the same moment each time (with V-Sync the
        // driver lets the program draw a picture or two ahead, then holds it back), so the clock at
        // drawing would move the pictures unevenly (two nearly alike, then a jump). Each picture
        // is one refresh later, pulled gently toward the clock (so it never drifts away from it).
        if (between)
        {
            const double now = Now();
            if (pictureClock == 0 || std::fabs(pictureClock - now) > 0.1) pictureClock = now;
            else
            {
                pictureClock += 1.0 / targetFps;
                pictureClock += 0.02 * (now - pictureClock);
            }
        }
        if (!threaded) top = bottom = nullptr;
        newFrame = false;
        {
            // (a tap that began and ended since the last picture counts for this one)
            in.tapped.insert(in.held.begin(), in.held.end());
            u32 k = controls::KeyBits(in.tapped);
            in.tapped.clear();
            float stickX = 0.0f, stickY = 0.0f;
            for (SDL_GameController* p : pads)
            {
                // In menus the bottom button accepts on controllers other than Nintendo's (SDL's buttons
                // are by position here: SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS off). A button held
                // when a menu ends or begins counts as up until it is let go (the button that chose a
                // level does not jump in it); not the directions.
                const bool menu = gameMenu.load();
                const u32 now = controls::PadBits(p, 0.05f, menu, opt.menuButtons == "original" || NintendoPad(p));
                PadState& st = padStates[p];
                if (menu != st.menu)
                {
                    st.held = now & ~((1u << KeyRight) | (1u << KeyLeft) | (1u << KeyUp) | (1u << KeyDown));
                    st.menu = menu;
                }
                st.held &= now;
                if (hotkeys::Muted(p)) continue;
                k |= now & ~st.held;
                for (const auto axis : {SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_RIGHTX})
                {
                    stickX += SDL_GameControllerGetAxis(p, axis) / 32767.0f;
                    stickY += SDL_GameControllerGetAxis(p, (SDL_GameControllerAxis)(axis + 1)) / 32767.0f;
                }
            }
            hotkeys::PictureDone();
            if (hotkeys::SelectTapped(Now())) k |= controls::BackBits();
            rewindHeld = !ui::IsOpen() && (hotkeys::Holding(hotkeys::Rewind) || (in.held.count(SDL_SCANCODE_R) && !controls::KeyBits({SDL_SCANCODE_R})));
            if (ui::IsOpen() || ui::Asks()) k = 0, stickX = stickY = 0.0f, rightMouse = false, blockKeys = true;
            if (blockKeys)
            {
                // (just after the menu: the button that closed it does not press anything in the game)
                blockedKeys = k;
                blockKeys = false;
            }
            blockedKeys &= k;
            k &= ~blockedKeys;
            const bool minigames = playGL && playGL->Both();
            pointer.Update(minigames, minigames && playGL->Shown()->touchBack, Now(), k, stickX, stickY);
            host::Blowing = minigames && (pointer.Blows() || rightMouse);
            if (Now() < backUntil) k = 1 << 1;
            liveKeys.Set(k);
            if (ui::IsOpen() || ui::Asks()) liveKeys.Forget();
            if (pointer.Touches()) liveTouch = 0x80000000u | (u32)pointer.X() << 8 | (u32)pointer.Y();
            else liveTouch = in.touching && !ui::IsOpen() && !ui::Asks() ? (0x80000000u | ((u32)in.touchX << 8) | (u32)in.touchY) : 0u;
        }
        for (int step = 0; step < steps && !threaded; step++)
        {
            if (stateAsked) rewindEnd();
            serviceStates();
            render::Frame before;
            const bool older = rewindWanted();
            if (older) liveKeys.Forget();
            if (older && !rewindStep(before))
            {
                gameDone++;
                continue;
            }
            if (!older)
            {
                rewindEnd();
                if (!runGameFrame()) { gameStopped = true; break; }
                if (between) gameStart = gameStart.load() + together::Later();
                rememberFrame();
            }
            if (!between && theCapture && (older || theCapture->Latest(before))) std::swap(playFrame, before), newFrame = true;
            if (between)
            {
                // The last two game frames, for the pictures drawn between them.
                gameDone++;
                if (theCapture)
                {
                    std::swap(prevFrame, curFrame);
                    if (older) std::swap(curFrame, before), newFrame = true;
                    else newFrame = theCapture->Latest(curFrame) || newFrame;
                    if (cutNext.exchange(false)) prevFrame = curFrame;
                }
            }
        }
        if (threaded)
        {
            // The game frame the clock says is due, and the one before it (the picture moves from one
            // to the other), as far as the game's thread has run; when it is late, the newest it has.
            const long want = std::min((long)((pictureClock - gameStart.load()) * kDsFps), handNewest.load());
            if (want > shown)
            {
                std::lock_guard<std::mutex> lock(handLock);
                const Handed& h = hand[want % 3];
                if (h.number == want)
                {
                    if (want == shown + 1) std::swap(prevFrame, curFrame);
                    else
                    {
                        const Handed& b = hand[(want - 1) % 3];
                        prevFrame = b.number == want - 1 ? b.frame : h.frame;
                    }
                    curFrame = h.frame;
                    if (h.cut) prevFrame = h.frame;
                    shown = want;
                    newFrame = true;
                }
            }
        }
        if (gameStopped || (threaded && gameEnded.load())) break;
        const double tHanded = Now();
        double tDrawn = tHanded, tUploaded = tHanded;

        if (renderer && !threaded && top && bottom)
        {
            void* pixels;
            int pitch;
            if (SDL_LockTexture(texture, nullptr, &pixels, &pitch) == 0)
            {
                for (int y = 0; y < 192; y++)
                {
                    memcpy((u8*)pixels + y * pitch, top + y * 256, 256 * 4);
                    memcpy((u8*)pixels + (y + 192) * pitch, bottom + y * 256, 256 * 4);
                }
                SDL_UnlockTexture(texture);
            }
            for (int i = 0; i < std::max(1, presentsPerFrame); i++)
            {
                SDL_RenderClear(renderer);
                SDL_RenderCopy(renderer, texture, nullptr, nullptr);
                SDL_RenderPresent(renderer);
            }
        }
        if (playGL && theCapture)
        {
            // The GPU renderer draws both screens at the size they have in the window.
            SDL_GL_MakeCurrent(window, playContext);
            float alpha = 1.0f;
            if (between)
            {
                // Between the last two game frames, one game frame behind the clock.
                if (newFrame || (lookChanged && curFrame.number)) playGL->Upload(prevFrame, curFrame);
                lookChanged = false;
                if (newFrame && opt.modelsReport > 0 && curFrame.number % opt.modelsReport == 0) playGL->OtherModels().Report(), playGL->Character().Report();
                tUploaded = Now();
                const double at = (pictureClock - gameStart.load()) * kDsFps - (double)(threaded ? shown : gameDone.load());
                if (threaded && at > 1.0) perfHeld++;
                alpha = (float)std::clamp(at, 0.0, 1.0);
                if (opt.pictureLog > 0 && frameMirror.load() >= opt.pictureLogFrom)
                {
                    // (tests) each picture: when it was drawn, the game frame it moves toward, alpha
                    opt.pictureLog--;
                    fprintf(stderr, "test: picture for %.3f ms (drawn at %.3f), game frame %ld (newest %ld), alpha %.3f, new %d, capture %llu/%llu\n",
                            pictureClock * 1000.0, Now() * 1000.0, threaded ? shown : gameDone.load(), threaded ? handNewest.load() : gameDone.load(), alpha,
                            newFrame ? 1 : 0, (unsigned long long)prevFrame.number, (unsigned long long)curFrame.number);
                }
            }
            else if (newFrame || (lookChanged && playFrame.number))
            {
                playGL->Upload(playFrame);
                lookChanged = false;
                if (opt.modelsReport > 0 && playFrame.number % opt.modelsReport == 0) playGL->OtherModels().Report(), playGL->Character().Report();
            }
            int dw = 0, dh = 0;
            SDL_GL_GetDrawableSize(window, &dw, &dh);
            // The view's width: the setting's, or the window's shape (taken by the game's next frame).
            if (opt.aspect == "auto" && dw > 0 && dh > 0) nsmb::SetViewWidth(192.0f * dw / dh);
            const int focus = playGL->Focus();
            const bool both = playGL->Both();       // (the minigames: one above the other)
            const float scale = std::max(0.25f, std::min(dw / (focus || both ? 256.0f : playGL->TopWidth()), dh / (both ? 384.0f : 192.0f)));
            if (!gpuQueries[0]) glGenQueries(4, gpuQueries);
            const int qi = gpuQueryNext;
            gpuQueryNext = (gpuQueryNext + 1) % 4;
            if (gpuQueryUsed[qi])
            {
                GLint ready = 0;
                glGetQueryObjectiv(gpuQueries[qi], GL_QUERY_RESULT_AVAILABLE, &ready);
                if (ready)
                {
                    GLuint64 ns = 0;
                    glGetQueryObjectui64v(gpuQueries[qi], GL_QUERY_RESULT, &ns);
                    sumGpu += ns * 1e-9;
                    maxGpu = std::max(maxGpu, ns * 1e-9);
                    gpuSamples++;
                }
            }
            glBeginQuery(GL_TIME_ELAPSED, gpuQueries[qi]);
            // In a level: its HUD where the player wants it. (On the map: its counters and the stored item.)
            {
                // (a level's start card is put together from the sheet, or it stays as the game has it)
                const bool card = playGL->HudFrame() && nsmb::OnStartCard(*playGL->Shown());
                const bool on = card ? playGL->HasHudSheet() : hudApart && playGL->HudFrame();
                std::vector<render::HudPiece> pieces;
                const bool face = playGL->Character().Face() && !game::Var<uint8_t>("_ZN4Game9luigiModeE");
                const bool map = on && nsmb::OnMapFrame(*playGL->Shown()), files = on && nsmb::OnFilesFrame(*playGL->Shown());
                if (files) pieces = nsmb::LayoutFiles(playGL->ShownBefore(), *playGL->Shown(), alpha, playGL->WideScreen() == 1 ? playGL->Shift() : 0.0f);
                else if (card && on) pieces = nsmb::LayoutStartCard(*playGL->Shown());
                else if (map) pieces = nsmb::LayoutMap(playGL->ShownBefore(), *playGL->Shown(), alpha, playGL->HasHudSheet());
                else if (on)
                {
                    nsmb::HudState now = nsmb::ReadHudState(playGL->ShownBefore(), *playGL->Shown(), alpha);
                    now.item = nsmb::StoredItem() != 0;
                    now.sheet = playGL->HasHudSheet();
                    now.face = face;
                    now.ownFlag = face && playGL->Character().Flag();
                    now.extra = std::round(std::max(0.0f, playGL->TopWidth() - 256.0f));
                    pieces = nsmb::LayoutHud(hudSettings, now, playGL->TopWidth(), playGL->HudAway(alpha));
                    game::SetValue(PC_HUD_METER_DROP, (uint32_t)nsmb::MegaMeterDrop(hudSettings, now, playGL->TopWidth()));
                }
                if (!map && !files && !card)
                    for (render::HudPiece& p : pieces) p.sprites *= hudSettings.opacity, p.ground *= hudSettings.opacity;
                if (on && !files)
                    for (render::HudPiece& p : nsmb::LayoutWindow(playGL->ShownBefore(), *playGL->Shown(), alpha, playGL->HasHudSheet()))
                        pieces.push_back(p);
                if (playGL->Focus() == 1 && !files) pieces.clear();     // (they are the upper screen's)
                if (on)
                {
                    tapPieces = nsmb::LayoutResults(*playGL->Shown(), playGL->TopWidth());
                    pieces.insert(pieces.end(), tapPieces.begin(), tapPieces.end());
                }
                else tapPieces.clear();
                if (on && !playGL->HasHudSheet())
                    for (render::HudPiece& p : nsmb::LayoutMessage(*playGL->Shown(), playGL->TopWidth())) pieces.push_back(p);
                // (Luigi's is told from Mario's only in a pack's pictures)
                if (playGL->Character().Face() && (files ? host::playerChosen != 1 : playGL->HasHudSheet() || face))
                    nsmb::GiveFace(pieces);
                playGL->SetHud(on, std::move(pieces));
            }
            playGL->Draw(scale, alpha);
            glEndQuery(GL_TIME_ELAPSED);
            gpuQueryUsed[qi] = true;
            tDrawn = Now();
            perfPaired3D += playGL->Paired3D();
            perfUnpaired3D += playGL->Unpaired3D();
            // Each screen's place (from the top); a screen not shown is far outside.
            const int sw[2] = {playGL->Width(0), playGL->Width(1)}, h = playGL->Height();
            const int w = sw[1];   // (the bottom screen's: for the mouse)
            int sx[2], sy[2];
            bool shown[2] = {both || focus == 0, both || focus == 1};
            sx[0] = (dw - sw[0]) / 2;
            sx[1] = (dw - sw[1]) / 2;
            sy[0] = sy[1] = (dh - h) / 2;
            if (both) sy[0] = dh / 2 - h, sy[1] = dh / 2;
            for (int sc = 0; sc < 2; sc++)
                if (!shown[sc]) sx[sc] = sy[sc] = -1000000;
            shownFbo = playGL->ScreenFbo(focus);
            shownW = sw[focus];
            shownH = h;
            uiModel.prompt = shown[0] ? nsmb::TitlePromptNow() : nsmb::TitlePrompt::None;
            uiModel.looksForOther = playGL->Shown() && (playGL->Shown()->message == 3 || playGL->Shown()->message == 4 || playGL->Shown()->message == PC_MESSAGE_GATHERING);
            uiModel.lost = playGL->HasHudSheet() && playGL->Shown() && playGL->Shown()->message == PC_MESSAGE_INTERRUPTED;
            uiModel.message = uiModel.lost ? ConnectText(PC_MESSAGE_INTERRUPTED) : playGL->HasHudSheet() && playGL->Shown() && playGL->HudFrame() && (playGL->Shown()->hudDrawn >> PC_HUD_MESSAGE & 1) ? ConnectText(playGL->Shown()->message) : "";
            if (uiModel.prompt == nsmb::TitlePrompt::Waiting && playGL->Shown())
            {
                // (not before the title has come out of the black)
                const render::Frame& f = *playGL->Shown();
                const render::LineState& line = f.engine[f.engineAOnTop ? 0 : 1].lines[96];
                if ((line.masterBright >> 14 == 2 && (line.masterBright & 31)) || ((line.blendCnt >> 6 & 3) == 3 && line.evy))
                    uiModel.prompt = nsmb::TitlePrompt::None;
            }
            uiModel.pictureX = dw * 0.5f;
            uiModel.pictureY = (float)sy[both ? 0 : focus];
            uiModel.twoPictures = both;
            uiModel.pictureH = (float)h;
            const bool botWide = playGL->WideScreen() == 1;
            screenLayout = {sx[0], sy[0], sx[1], sy[1], w, h, dw, dh, botWide ? playGL->TopWidth() : 256.0f,
                            botWide ? playGL->Shift() : 0.0f};
            {
                // The layout in the log once it holds for half a second (not every step of a resize).
                char line[160];
                snprintf(line, sizeof line, "the %s screen, %dx%d in %dx%d (%.2f:1)", both ? "top and the bottom (minigames), each" : focus ? "bottom (a menu of the game's)" : "top",
                         sw[focus], h, dw, dh, sw[focus] / (double)std::max(1, h));
                if (layoutPending != line)
                {
                    layoutPending = line;
                    layoutSince = Now();
                }
                else if (layoutShown != line && Now() - layoutSince > 0.5)
                {
                    layoutShown = line;
                    fprintf(stderr, "display: %s\n", line);
                }
            }
            {
                // The world's overview panel moves in or out (0.24 s; screen/bottom.h).
                const double now = Now();
                const double dt = panelClock > 0 ? std::min(now - panelClock, 0.1) : 0.0;
                panelClock = now;
                const bool want = nsmb::MapPanelOpen() && shown[0];
                panelIn = std::clamp(panelIn + (want ? dt : -dt) / 0.24, 0.0, 1.0);
                panelTouch = want && panelIn >= 1.0;
            }
            for (int i = 0; i < std::max(1, presentsPerFrame); i++)
            {
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
                glViewport(0, 0, dw, dh);
                glClearColor(0, 0, 0, 1);
                glClear(GL_COLOR_BUFFER_BIT);
                if (both && overlay)
                {
                    overlay->Begin(dw, dh);
                    overlay->Backdrop(playGL->Screen(0), sw[0] / (float)std::max(1, h));
                    overlay->End();
                }
                for (int sc = 0; sc < 2; sc++)
                {
                    if (!shown[sc]) continue;
                    const int yb = dh - (sy[sc] + h);   // (GL counts from the bottom)
                    glBindFramebuffer(GL_READ_FRAMEBUFFER, playGL->ScreenFbo(sc));
                    glBlitFramebuffer(0, 0, sw[sc], h, sx[sc], yb, sx[sc] + sw[sc], yb + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
                    // The bars beside a 4:3 picture whose edge is one color on each line: that color
                    // carried on (the white around the Nintendo logo), not black.
                    if (both) continue;
                    if (sx[sc] > 0 && playGL->FillBar(sc, 0))
                        glBlitFramebuffer(0, 0, 1, h, 0, yb, sx[sc], yb + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
                    if (sx[sc] + sw[sc] < dw && playGL->FillBar(sc, 1))
                        glBlitFramebuffer(sw[sc] - 1, 0, sw[sc], h, sx[sc] + sw[sc], yb, dw, yb + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
                }
                glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
                if (overlay && shown[0])
                {
                    overlay->Begin(dw, dh);
                    // On the world map: its overview (the bottom screen) on a panel that rises from below.
                    if (panelIn > 0.0)
                    {
                        const float t = (float)(panelIn * panelIn * (3.0 - 2.0 * panelIn));
                        const float scrim[4] = {0.0f, 0.02f, 0.08f, 0.55f * t}, none[4] = {0, 0, 0, 0};
                        overlay->Box({0, 0, (float)dw, (float)dh}, 0.0f, scrim, 0.0f, none);
                        const float ph = dh * 0.80f * (0.94f + 0.06f * t), pw = ph * 4.0f / 3.0f;
                        const float px = (dw - pw) / 2, py = (dh - ph) / 2 + (1.0f - t) * dh * 0.65f, m = dh * 0.014f;
                        const float fill[4] = {0.07f, 0.11f, 0.24f, 0.96f * t}, rim[4] = {0.99f, 0.74f, 0.08f, t};
                        overlay->Box({px - m, py - m, pw + 2 * m, ph + 2 * m}, m * 1.6f, fill, m * 0.45f, rim);
                        overlay->Image(playGL->Screen(1), 256.0f, 192.0f, {0, 0, 256, 192}, {px, py, pw, ph}, t);
                        panelRect = {px, py, pw, ph};
                        // (the cursor on its worlds: it breathes)
                        if (nsmb::MapBox at; nsmb::MapCursor(at))
                        {
                            const float s = pw / 256.0f, g = (2.0f + 0.8f * (float)sin(Now() * 5.0)) * s;
                            const float down = 5.0f;        // (the arrow over the player's world stays in sight)
                            const render::Rect r = {px + at.x * s - g, py + (at.y + down) * s - g, at.w * s + 2 * g, (at.h - down) * s + 2 * g};
                            const float dark[4] = {0.07f, 0.11f, 0.24f, t};
                            overlay->Box({r.x - s, r.y - s, r.w + 2 * s, r.h + 2 * s}, 7 * s, none, 3.6f * s, dark);
                            overlay->Box(r, 6 * s, none, 1.6f * s, rim);
                        }
                    }
                    if (both) pointer.Draw(*overlay, {(float)sx[1], (float)sy[1], (float)w, (float)h}, Now());
                    overlay->End();
                }
                if (windowShot >= 0 && i == 0)
                {
                    // (tests) The whole window as drawn, screens in their layout.
                    std::vector<u32> px((size_t)dw * dh), rows((size_t)dw * dh);
                    glReadBuffer(GL_BACK);
                    glReadPixels(0, 0, dw, dh, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
                    for (int y = 0; y < dh; y++) memcpy(&rows[(size_t)y * dw], &px[(size_t)(dh - 1 - y) * dw], (size_t)dw * 4);
                    char name[64];
                    snprintf(name, sizeof name, "/frame_%06ld_window.png", windowShot);
                    const bool ok = WritePng(opt.shotDir + name, rows.data(), rows.data() + (size_t)dw * (dh / 2), dw, dh / 2);
                    fprintf(stderr, "test: %s %s%s (the window, %dx%d)\n", ok ? "saved" : "error: could not save",
                            opt.shotDir.c_str(), name, dw, dh);
                    windowShot = -1;
                }
                ui::Render();
                if (i == 0 && !uiScriptAfter(dw, dh)) quit = true;
                if (uiPages && opt.uiShotAt >= 0 && ui::IsOpen() && i == 0)
                {
                    const int page = uiShotPass / 20;
                    if (uiShotPass % 20 == 19) SaveWindowPng(opt.uiShots + "/menu_page" + std::to_string(page) + ".png", dw, dh);
                    uiShotPass++;
                    if (uiShotPass % 20 == 0) ui::ShowPage(uiShotPass / 20);
                    if (uiShotPass == 20 * ui::PageCount()) quit = true;
                }
                SDL_GL_SwapWindow(window);
            }
        }

        const double end = Now();
        const double interval = end - lastFrameEnd;
        char worstNow[200];
        snprintf(worstNow, sizeof worstNow, "pacing wait %.1f, window and input %.1f, %s %.1f, sending it to the GPU %.1f, drawing %.1f, swap %.1f",
                 (tStart - lastFrameEnd) * 1000.0, (tEvents - tStart) * 1000.0, threaded ? "taking the game's frame" : "the game frames",
                 (tHanded - tEvents) * 1000.0, (tUploaded - tHanded) * 1000.0, (tDrawn - tUploaded) * 1000.0, (end - tDrawn) * 1000.0);
        if (interval > perfWorst)
        {
            perfWorst = interval;
            snprintf(worstWhy, sizeof worstWhy, "%s", worstNow);
        }
        sumPresent += end - tRun;
        // A frame that took over 100 ms (a visible hitch): where its time went, at most 10 a minute.
        if (!opt.headless && frameMirror.load() > 2 && interval > 0.1)
        {
            if (end - slowMinute > 60.0) { slowMinute = end; slowThisMinute = 0; }
            if (++slowThisMinute <= 10)
                fprintf(stderr, "slow: frame %ld, a picture took %.0f ms: %s; window events %d (SDL handing them over %.1f ms, "
                        "the slowest handled: type 0x%X, %.1f ms) (%s)\n", frameMirror.load(), interval * 1000.0, worstNow,
                        eventCount, eventPollTime * 1000.0, (unsigned)slowestEventType, slowestEventTime * 1000.0, sceneNow().c_str());
        }
        lastFrameEnd = end;
        perfFrames++;
        if (end - perfStart >= opt.perfEvery)
        {
            static game::Counters before{};
            const game::Counters now = game::GetCounters();
            size_t ramMB = 0;
#ifdef _WIN32
            PROCESS_MEMORY_COUNTERS pmc{};
            if (K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc)) ramMB = pmc.WorkingSetSize >> 20;
#else
            if (FILE* f = fopen("/proc/self/statm", "r"))
            {
                unsigned long pages = 0, rss = 0;
                if (fscanf(f, "%lu %lu", &pages, &rss) == 2) ramMB = (size_t)rss * (size_t)sysconf(_SC_PAGESIZE) >> 20;
                fclose(f);
            }
#endif
            double runSum, runMax;
            {
                std::lock_guard<std::mutex> lock(perfLock);
                runSum = sumRun;
                runMax = maxRun;
                sumRun = maxRun = 0;
            }
            const long gameFrames = perfGameFrames.exchange(0);
            char gpuInfo[128] = "";
            if (gpuSamples)
                snprintf(gpuInfo, sizeof gpuInfo, "; the GPU renderer %.2f ms a picture (worst %.1f) at %dx%d a screen",
                         sumGpu / gpuSamples * 1000.0, maxGpu * 1000.0, playGL ? playGL->Width() : 0, playGL ? playGL->Height() : 0);
            sumGpu = maxGpu = 0;
            gpuSamples = 0;
            char betweenInfo[256] = "";
            if (between)
            {
                int n = snprintf(betweenInfo, sizeof betweenInfo, "; 3D polygons drawn between frames %.0f%% (%.0f a picture)",
                                 perfPaired3D + perfUnpaired3D ? 100.0 * perfPaired3D / (perfPaired3D + perfUnpaired3D) : 0.0,
                                 (double)(perfPaired3D + perfUnpaired3D) / std::max(1L, perfFrames));
                if (threaded && n > 0 && n < (int)sizeof betweenInfo)
                    snprintf(betweenInfo + n, sizeof betweenInfo - n, "; the game %.1f ms ahead of the picture, %ld pictures waited for it",
                             gameLead.load() * 1000.0, perfHeld);
                perfHeld = 0;
            }
            fprintf(stderr, "perf: %.1f FPS (the game %.1f), worst picture %.1f ms (%s); the console %.2f ms a game frame (worst %.1f), "
                    "sound and display (with the wait for V-Sync) %.2f ms a picture%s%s; RAM %zu MB; the game's turns %.0f, "
                    "hardware reads %.0f and writes %.0f, slow accesses %.1f a game frame (%s)\n",
                    perfFrames / (end - perfStart), gameFrames / (end - perfStart), perfWorst * 1000.0, worstWhy,
                    runSum / std::max(1L, gameFrames) * 1000.0, runMax * 1000.0, sumPresent / perfFrames * 1000.0, gpuInfo, betweenInfo,
                    ramMB, (double)(now.switches - before.switches) / std::max(1L, gameFrames),
                    (double)(now.reads - before.reads) / std::max(1L, gameFrames),
                    (double)(now.writes - before.writes) / std::max(1L, gameFrames),
                    (double)(now.faults - before.faults) / std::max(1L, gameFrames), sceneNow().c_str());
            if (playGL && playGL->HdActive()) fprintf(stderr, "textures: %s\n", playGL->Textures().Report().c_str());
            before = now;
            perfStart = end;
            perfWorst = 0;
            perfFrames = 0;
            perfPaired3D = perfUnpaired3D = 0;
            sumPresent = 0;
        }

        if (presentsPerFrame && frame % 120 == 0 && frame >= 240)
        {
            // V-Sync that does not wait (forced off by the driver) runs the game too fast; a window
            // Windows throttles (hidden, covered) too slow. Either way a timer paces instead.
            const double fps = 120.0 / (Now() - vsyncCheckStart);
            if (fps > 63.0 || fps < 56.0)
            {
                fprintf(stderr, "display: V-Sync does not hold the pace (%.1f frames a second): a timer paces from here on\n", fps);
                presentsPerFrame = 0;
                nds->SPU.SetOutputSampleRate(48000.0);
                next = Now();
            }
        }
        if (!threaded && frame % 120 == 0) vsyncCheckStart = Now();
        if (between)
        {
            // V-Sync paces the pictures; without it, a timer at the target rate.
            if (!vsyncOn)
            {
                next += 1.0 / targetFps;
                if (next < Now() - 0.1) next = Now();
                SleepUntil(next);
            }
        }
        else if (!opt.headless && !presentsPerFrame && opt.textureDump.empty())   // (a dump: as fast as it goes)
        {
            next += 1.0 / kDsFps;
            if (next < Now() - 0.1) next = Now();
            SleepUntil(next);
        }
    }
    gameQuit = true;
    if (gameThread.joinable()) gameThread.join();
    together::Finish();
    past::Stop();
    const char* how = gameFailed ? "the game stopped" : toStart ? "back to the start screen" : host::StopRequested ? "the console stopped itself"
                    : quit ? "the window was closed" : "the frames given ran";
    if (const std::string slow = game::FaultPlaces(8); !slow.empty())
        fprintf(stderr, "game: slow accesses to the DS's hardware, the most frequent: %s\n", slow.c_str());
    states::FinishWrites();
    discord::Finish();
    hd::Stop();
    nds->Stop();
    saveWriter.Stop();
    ui::Shutdown();
    for (SDL_GameController* p : pads) SDL_GameControllerClose(p);
    if (audio) SDL_CloseAudioDevice(audio);
    if (playGL)
    {
        SDL_GL_MakeCurrent(window, playContext);
        if (gpuQueries[0]) glDeleteQueries(4, gpuQueries);
        overlay.reset();
        if (playGL->HdActive()) fprintf(stderr, "textures: %s\n", playGL->Textures().Report().c_str());
        playGL.reset();
    }
    if (playContext) SDL_GL_DeleteContext(playContext);
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    if (gl)
    {
        for (int sc = 0; sc < 2; sc++)
            fprintf(stderr, "test: gl: %s screen: %ld frames, %ld the same as melonDS's, %ld different, %ld shown by melonDS "
                    "(a feature the GPU renderer does not draw yet)\n", sc ? "bottom" : "top", glStats[sc].compared,
                    glStats[sc].same, glStats[sc].differ, glStats[sc].fallback);
        for (int sc = 0; sc < 2; sc++)
        {
            glStats[sc].Flush();
            if (!glStats[sc].ranges.empty())
                fprintf(stderr, "test: gl: %s screen: the frames that differ: %s\n", sc ? "bottom" : "top", glStats[sc].ranges.c_str());
        }
        gl.reset();
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(glWindow);
    }
    nds.reset();
    SDL_Quit();
    log_finish(how);
    if (toStart) return StartAgain(argv, toUpdate);
    return gameFailed ? 3 : 0;
}
