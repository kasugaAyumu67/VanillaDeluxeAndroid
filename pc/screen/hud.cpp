// Where a level's HUD and the world map's counters are and what they look like (hud.h).
//
// Sizes are in units of 1/720 of the screen's height, those of New Super Mario Bros. U Deluxe's layouts (GameScene, PaZanki_02),
// which say where its lives, star coins, coins, score and time are to each other; the pieces' places on the DS's screens were
// measured on its picture.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "hud.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "game_host.h"
#include "state.h"

namespace nsmb
{
namespace
{
using render::HudPiece;

const uint32_t kBG1 = 2;                                // (HudPiece::layers)
const float kUnit = 192.0f / 720.0f;                    // in DS pixels

struct Source
{
    const char* key;
    const char* name;
    int place;                              // the default
    float height;                           // the room it takes in a stack
};
const Source kSources[PC_HUD_PIECE_COUNT] = {           // (as PCHudPiece)
    {"coins", "Coins", HudTopLeft, 46},
    {"time", "Time", HudTopRight, 56},
    {"progress", "Progress", HudBottomLeft, 0},         // (as wide as there is room: Layout::strip)
    {"lives", "Lives", HudTopLeft, 61},
    {"score", "Score", HudTopRight, 56},
    {"star_coins", "Star coins", HudTopLeft, 54},
    {"item", "Stored item", HudBottomRight, 95},
};
// From the screen's top down, whatever is in one place.
const int kOrder[PC_HUD_PIECE_COUNT] = {PC_HUD_PROGRESS, PC_HUD_LIVES, PC_HUD_STAR_COINS, PC_HUD_COINS, PC_HUD_TIME, PC_HUD_SCORE, PC_HUD_ITEM};
const char* const kPlaces[HudPlaceCount] = {"top-left", "top", "top-right", "bottom-left", "bottom", "bottom-right"};
const float kTop = 28, kLeft = 52, kRight = 75, kGap = 4, kScoreGap = 46;
const float kItemMargin = 40, kStripMargin = 14;
const float kMegaMeterHeight = 82;                      // of the game's own, at the top's middle
const float kMegaMeterTop = 2, kMegaMeterBottom = 20, kMegaMeterWidth = 119;    // (in DS pixels)

// The sheet's cells (tools/elements/hud.py).
enum SheetCell { White = 0, Gold = 10, Times = 20, Mario, Luigi, Coin, Clock, StarCoin, StarPlace, Flag, LuigiFlag, Boss, Slash, Star };
const float kCell = 64, kCellPixels = 256;
const int kSheetAcross = 8;

// One of the character's own pictures in place of the sheet's.
void Own(HudPiece& p, int which)
{
    p.kind = HudPiece::Sheet;
    p.face = which;
    p.sx = p.sy = 0.0f;
    p.sw = p.sh = (float)render::Models::kFace;
}

const float kStarWidth = 46;                            // a star coin in its cell, in units
const float kDigit = 25.6f, kGoldDigit = 23.04f, kSpaced = 27.6f;       // from one digit to the next

// The strip on the DS's lower screen: its panel, and in it the line from the start to the end.
const float kPanelX = 7, kPanelY = 38, kPanelW = 242, kPanelH = 55;
const float kStartX = 20, kStripWidth = 212;
const uint32_t kNavy = 0x293194, kSand = 0xFFAD5A, kPanel = 0xB5B5B5, kPanelEdge = 0x404040, kDisc = 0xFBFBFB, kRing = 0x38BA79, kRim = 0x007130;

// The stored item's circle: its two rings together, and the outer one, of its width.
const float kRingWidth = 0.082f, kRimWidth = 0.03f;

std::string Get(const std::map<std::string, std::string>& settings, const std::string& key, const char* def)
{
    const auto it = settings.find("hud." + key);
    return it == settings.end() ? def : it->second;
}

struct Layout
{
    const HudState& now;
    float unit;                             // in DS pixels, with the player's size
    float strip;                            // of a pixel of the DS's strip, in units
    std::vector<HudPiece> out;
    float ox = 0, oy = 0;                   // where the piece being drawn is, in DS pixels

    HudPiece& Add(HudPiece::Kind kind, float x, float y, float w, float h)
    {
        HudPiece p;
        p.kind = kind;
        p.x = ox + x * unit;
        p.y = oy + y * unit;
        p.w = w * unit;
        p.h = h * unit;
        out.push_back(p);
        return out.back();
    }
    // A picture of the sheet's around a place.
    HudPiece& Picture(int cell, float x, float y, float size = 1.0f)
    {
        const float w = kCell * size;
        HudPiece& p = Add(HudPiece::Sheet, x - w / 2, y - w / 2, w, w);
        p.sx = (cell % kSheetAcross) * kCellPixels;
        p.sy = (cell / kSheetAcross) * kCellPixels;
        p.sw = p.sh = kCellPixels;
        return p;
    }
    // A part of one of the DS's screens around a place: k units to its pixel.
    HudPiece& Screen(int piece, int screen, float sx, float sy, float sw, float sh, float x, float y, float k)
    {
        HudPiece& p = Add(HudPiece::Screen, x - sw * k / 2, y - sh * k / 2, sw * k, sh * k);
        p.screen = screen;
        p.piece = piece;
        // (the game has moved what is right of the middle to the wide screen's end: PC_hudX)
        p.sx = sx + (screen == 0 && sx > 128.0f ? now.extra : 0.0f);
        p.sy = sy;
        p.sw = sw;
        p.sh = sh;
        return p;
    }
    // border: how wide its edge is, in units.
    HudPiece& Box(float x, float y, float w, float h, uint32_t color, float border = 0, uint32_t edge = 0)
    {
        HudPiece& p = Add(HudPiece::Box, x, y, w, h);
        p.color = color;
        p.border = border * unit;
        p.edge = edge;
        return p;
    }
    HudPiece& Circle(float x, float y, float across, uint32_t color, float border, uint32_t edge, float opacity)
    {
        HudPiece& p = Box(x - across / 2, y - across / 2, across, across, color, border, edge);
        p.radius = p.h / 2;
        p.sprites = opacity;
        return p;
    }

    float Width(int piece) const
    {
        switch (piece)
        {
        case PC_HUD_COINS: return 47 + 2 * kGoldDigit;
        case PC_HUD_TIME: return 124;
        case PC_HUD_PROGRESS: return kPanelW * strip;
        case PC_HUD_LIVES: return 62 + (now.lives > 9 ? 2 : 1) * kDigit;
        case PC_HUD_SCORE: return 8 * kSpaced + kDigit;
        case PC_HUD_STAR_COINS: return 141;
        default: return kSources[piece].height;
        }
    }
    float Height(int piece) const { return piece == PC_HUD_PROGRESS ? kPanelH * strip : kSources[piece].height; }

    void Draw(int piece)
    {
        if (piece == PC_HUD_PROGRESS) DrawStrip();
        else if (piece == PC_HUD_ITEM) DrawItem();
        else if (now.sheet) DrawCounter(piece);
        else DrawOwn(piece);
    }

    // As New Super Mario Bros. U Deluxe has them.
    void DrawCounter(int piece)
    {
        switch (piece)
        {
        case PC_HUD_LIVES:
            Picture(now.luigi ? Luigi : Mario, 24, 31);
            Picture(Times, 53, 39);
            if (now.lives > 9) Picture(White + now.lives / 10 % 10, 62 + kDigit * 0.5f, 39);
            Picture(White + now.lives % 10, 62 + kDigit * (now.lives > 9 ? 1.5f : 0.5f), 39);
            break;
        case PC_HUD_STAR_COINS:
            for (int i = 0; i < 3; i++)
            {
                const HudState::Star& c = now.star[i];
                if (c.there) Picture(StarCoin, 24 + 47.0f * i, 27, c.scale).light = c.bright ? 0.5f : 0.0f;
                else Picture(StarPlace, 24 + 47.0f * i, 27);
            }
            break;
        case PC_HUD_COINS:
            Picture(Coin, 24, 23);
            Picture(Gold + now.coins / 10 % 10, 47 + kGoldDigit * 0.5f, 26);
            Picture(Gold + now.coins % 10, 47 + kGoldDigit * 1.5f, 26);
            break;
        case PC_HUD_TIME:
        case PC_HUD_SCORE:
        {
            if (piece == PC_HUD_TIME) Picture(Clock, 17, 28);
            const int digits = piece == PC_HUD_TIME ? 3 : 9;
            const float last = Width(piece) - kDigit / 2;
            for (int i = digits - 1; i >= 0; i--)
            {
                int left = piece == PC_HUD_TIME ? now.time : now.score;
                for (int k = 0; k < i; k++) left /= 10;
                Picture(White + left % 10, last - i * kSpaced, 28);
            }
            break;
        }
        }
    }

    // The same with the DS's own pictures.
    void DrawOwn(int piece)
    {
        switch (piece)
        {
        case PC_HUD_LIVES:
            Screen(piece, 1, 178, 9, 18, 22, 24, 31, 2.2f);
            Screen(piece, 1, 199, 13, 14, 14, 54, 39, 1.6f);
            if (now.lives > 9) Screen(piece, 1, 216, 12, 9, 16, 77, 39, 2.2f);
            Screen(piece, 1, 225, 12, 10, 16, now.lives > 9 ? 98.0f : 78.0f, 39, 2.2f);
            break;
        case PC_HUD_STAR_COINS:
            for (int i = 0; i < 3; i++)
            {
                const float x = 24 + 47.0f * i;
                Circle(x, 27, 46, 0x002973, 2.5f, 0xA59C84, 0.7f);
                if (now.star[i].there) Screen(piece, 1, 25.5f + 44.25f * i, 144.0f - 6.0f * i, 44, 44, x, 27, 1.4f);
            }
            break;
        case PC_HUD_COINS:
            Screen(piece, 0, 15, 2, 12, 14, 24, 23, 2.8f);
            Screen(piece, 0, 42, 2, 17, 15, 68, 24, 2.5f);
            break;
        case PC_HUD_TIME: Screen(piece, 0, 201, 0, 43, 18, 66, 28, 2.6f); break;
        case PC_HUD_SCORE:
            // (its digits climb there)
            for (int i = 7; i >= 0; i--) Screen(piece, 1, 130.0f - 8 * i, 110.0f + i, 9, 16, Width(piece) - 11 - i * 19.0f, 28, 2.2f);
            break;
        }
    }

    // A white disc in two rings, and what is in it. (Nothing hides less of the level.)
    void DrawItem()
    {
        const float h = kSources[PC_HUD_ITEM].height, k = h / 64, show = now.item ? 1.0f : 0.6f;
        HudPiece& disc = Circle(h / 2, h / 2, h, kDisc, h * kRingWidth, kRing, show);
        disc.rim = h * kRimWidth * unit;
        disc.rimColor = kRim;
        Screen(PC_HUD_ITEM, 1, 183, 119, 66, 66, h / 2, h / 2, k).sprites = show;
    }

    void DrawStrip()
    {
        const float k = strip;
        const auto box = [&](float x, float y, float w, float h, uint32_t color, float border = 0, uint32_t edge = 0) -> HudPiece& {
            return Box((x - kPanelX) * k, (y - kPanelY) * k, w * k, h * k, color, border * k, edge);
        };
        HudPiece& panel = box(kPanelX, kPanelY, kPanelW, kPanelH, kPanel, 1.2f, kPanelEdge);
        panel.sprites = 0.55f;
        panel.radius = 7 * k * unit;

        box(24, 83, 202, 2, kNavy);
        for (int x = 25; x < 222; x += 4) box((float)x, 82, 1, 4, kNavy);
        box(16, 80, 8, 8, 0xFFFFFF, 1, kNavy);
        const auto picture = [&](int cell, float x, float y, float across) { Picture(cell, (x - kPanelX) * k, (y - kPanelY) * k, across * k / 62); };
        if (now.boss && now.sheet) picture(Boss, 232, 78, 18);
        else if (now.boss) Screen(PC_HUD_PROGRESS, 1, 224, 72, 17, 18, (232.5f - kPanelX) * k, (81 - kPanelY) * k, k).layers = kBG1;
        else
        {
            static const struct { float x, y, w, h; uint32_t color; } kCastle[] = {
                {225, 67, 2, 1, kNavy}, {228, 67, 2, 1, kNavy}, {231, 67, 2, 1, kNavy}, {234, 67, 2, 1, kNavy}, {237, 67, 2, 1, kNavy},
                {225, 68, 14, 4, kNavy}, {226, 68, 12, 3, kSand},
                {227, 68, 1, 1, kNavy}, {230, 68, 1, 1, kNavy}, {233, 68, 1, 1, kNavy}, {236, 68, 1, 1, kNavy},
                {226, 72, 12, 4, kNavy}, {227, 72, 10, 4, kSand}, {228, 74, 2, 2, kNavy}, {231, 74, 2, 2, kNavy}, {234, 74, 2, 2, kNavy},
                {224, 76, 16, 3, kNavy}, {225, 77, 14, 1, kSand},
                {225, 79, 14, 8, kNavy}, {226, 79, 12, 7, kSand}, {230, 81, 4, 6, kNavy},
            };
            for (const auto& c : kCastle) box(c.x, c.y, c.w, c.h, c.color);
        }

        const float w = kPanelW * k, h = kPanelH * k;
        if (!now.sheet)
        {
            if (!now.ownFlag) Screen(PC_HUD_FLAG, 1, kPanelX, kPanelY, kPanelW, kPanelH, w / 2, h / 2, k);
            if (!now.face) Screen(PC_HUD_PROGRESS, 1, kPanelX, kPanelY, kPanelW, kPanelH, w / 2, h / 2, k);
        }
        if ((now.sheet || now.ownFlag) && now.drawn >> PC_HUD_FLAG & 1)
        {
            const float x = kStartX + kStripWidth * now.flag, up = now.flagUp;
            box(x - 1.3f, 50 - up, 2.6f, 33, 0xFFFFFF, 0.7f, 0x000000);
            picture(now.luigi ? LuigiFlag : Flag, x + 7.5f, 57 - up, 16);
            if (now.ownFlag) Own(out.back(), HudPiece::OwnFlag);
        }
        if (now.head && (now.sheet || now.face))
        {
            const float x = kStartX + kStripWidth * now.progress;
            HudPiece& arrow = Add(HudPiece::Arrow, (x - 8 - kPanelX) * k, (66 - kPanelY) * k, 16 * k, 15 * k);
            arrow.color = 0xF7E300;
            arrow.border = 1.2f * k * unit;
            picture(now.luigi ? Luigi : Mario, x, 54, 22.5f);
        }
    }
};
}

HudSettings::HudSettings()
{
    for (int i = 0; i < PC_HUD_PIECE_COUNT; i++) place[i] = kSources[i].place;
}

const char* HudPieceName(int piece) { return kSources[piece].name; }
const char* HudPieceKey(int piece) { return kSources[piece].key; }
int HudDefaultPlace(int piece) { return kSources[piece].place; }
int HudOrder(int n) { return kOrder[n]; }
const char* HudPlaceKey(int place) { return place < 0 || place >= HudPlaceCount ? "hidden" : kPlaces[place]; }

HudSettings ReadHudSettings(const std::map<std::string, std::string>& settings)
{
    HudSettings s;
    s.show = Get(settings, "show", "1") == "1";
    s.within169 = Get(settings, "within_16_9", "0") == "1";
    s.scale = std::clamp(atoi(Get(settings, "size", "100").c_str()), 50, 200) / 100.0f;
    s.opacity = std::clamp(atoi(Get(settings, "opacity", "100").c_str()), 10, 100) / 100.0f;
    for (int i = 0; i < PC_HUD_PIECE_COUNT; i++)
    {
        const std::string v = Get(settings, kSources[i].key, HudPlaceKey(kSources[i].place));
        if (v == "hidden") s.place[i] = HudHidden;
        for (int p = 0; p < HudPlaceCount; p++)
            if (v == kPlaces[p]) s.place[i] = p;
    }
    return s;
}

void GiveFace(std::vector<HudPiece>& pieces)
{
    for (HudPiece& p : pieces)
    {
        const bool sheet = p.kind == HudPiece::Sheet && p.sx == (Mario % kSheetAcross) * kCellPixels && p.sy == (Mario / kSheetAcross) * kCellPixels;
        // (the DS's own in the counter, and beside the files)
        const bool own = p.kind == HudPiece::Screen && ((p.piece == PC_HUD_LIVES && p.sx == 178 && p.sw == 18) || p.piece == PC_HUD_HEAD);
        if (!sheet && !own) continue;
        if (own)
        {
            const float across = std::max(p.w, p.h);
            p.x += (p.w - across) / 2, p.y += (p.h - across) / 2, p.w = p.h = across;
        }
        Own(p, HudPiece::OwnHead);
    }
}

HudState ReadHudState(const render::Frame* before, const render::Frame& frame, float alpha)
{
    const auto value = [](const render::Frame& f, int v) { return f.hudValues[v - PC_OUT_HUD_COINS]; };
    HudState h;
    h.drawn = frame.hudDrawn;
    h.match = frame.match;
    h.vs = h.vsBefore = frame.matchHud;
    if (before && before->match && before->number + 1 == frame.number) h.vsBefore = before->matchHud;
    h.alpha = alpha;
    h.coins = (int)value(frame, PC_OUT_HUD_COINS);
    h.time = (int)value(frame, PC_OUT_HUD_TIME);
    h.lives = (int)(value(frame, PC_OUT_HUD_LIVES) & 0xFFFF);
    h.luigi = value(frame, PC_OUT_HUD_LIVES) >> 16 & 1;
    h.score = (int)value(frame, PC_OUT_HUD_SCORE);
    for (int i = 0; i < 3; i++)
    {
        const uint32_t v = value(frame, PC_OUT_HUD_STAR_COINS) >> 10 * i & 0x3FF;
        h.star[i] = {(v & 0x100) != 0, (v & 0x200) != 0, (v & 0xFF) / 128.0f};
    }
    const uint32_t p = value(frame, PC_OUT_HUD_PROGRESS);
    h.progress = (p & 0xFFFF) / 4096.0f;
    h.head = p >> 16 & 1;
    h.boss = p >> 17 & 1;
    const uint32_t f = value(frame, PC_OUT_HUD_FLAG);
    h.flag = (f & 0xFFFF) / 4096.0f;
    h.flagUp = (float)(f >> 16);
    if (before && before->hud && before->number + 1 == frame.number)
    {
        const float from = (value(*before, PC_OUT_HUD_PROGRESS) & 0xFFFF) / 4096.0f;
        if (std::fabs(h.progress - from) < 0.02f) h.progress = from + (h.progress - from) * alpha;     // (else through a pipe)
    }
    return h;
}

bool OnMapFrame(const render::Frame& frame) { return frame.hudDrawn >> PC_HUD_MAP_CIRCLE & 1; }

namespace
{
// The owners MarkMapCounters gives, after PCHudPiece's (only this program knows them).
enum MapPiece { MapStar = 64, MapCoin = 67, MapTimes, MapDigits };

struct MapSprite
{
    bool there = false;
    int tile = 0;
    float x = 0, y = 0, w = 0, h = 0;       // on the DS's screen
    float scale = 1.0f;
};

MapSprite ReadSprite(const uint16_t* oam, int i)
{
    static const uint8_t kW[12] = {8, 16, 32, 64, 16, 32, 32, 64, 8, 8, 16, 32}, kH[12] = {8, 16, 32, 64, 8, 8, 16, 32, 16, 32, 32, 64};
    const uint16_t a0 = oam[i * 4], a1 = oam[i * 4 + 1];
    MapSprite s;
    const int shape = a0 >> 14, twice = (a0 & 0x300) == 0x300 ? 2 : 1;
    if (shape == 3 || (a0 & 0x300) == 0x200) return s;
    s.there = true;
    s.tile = (oam[i * 4 + 2] & 0x3FF) | (oam[i * 4 + 2] >> 12) << 12;      // and its palette
    const int size = shape * 4 + (a1 >> 14), x = a1 & 0x1FF;
    s.w = kW[size];
    s.h = kH[size];
    s.x = (float)(x >= 448 ? x - 512 : x) + s.w * (twice - 1) / 2;
    s.y = (float)(a0 & 0xFF) + s.h * (twice - 1) / 2;
    if (a0 & 0x100)
    {
        const int across = (int16_t)oam[(a1 >> 9 & 31) * 16 + 3];
        s.scale = across > 0 ? 256.0f / across : 0.0f;
    }
    return s;
}

struct MapState
{
    MapSprite star[3], coin, times;
    float digitsScale = 1.0f;
    std::vector<int> digits;                // from the left
    float digitsX = 0, digitsY = 0;         // where the first is
};

MapState ReadMap(const render::Frame& frame)
{
    MapState m;
    const render::EngineState& e = frame.engine[0];
    std::vector<MapSprite> digits;
    for (int i = 0; i < 128; i++)
    {
        const int piece = (int)(e.owners[i].owner - PC_OWNER_HUD);
        if (piece < MapStar || piece > MapDigits) continue;
        MapSprite s = ReadSprite((const uint16_t*)e.oam, i);
        s.tile = (int)e.owners[i].picture;
        if (piece < MapCoin) m.star[piece - MapStar] = s;
        else if (piece == MapCoin) m.coin = s;
        else if (piece == MapDigits) digits.push_back(s);
        else if (!m.times.there || s.x < m.times.x) m.times = s;
    }
    // (each of them is there twice, the second time as its shadow)
    std::stable_sort(digits.begin(), digits.end(), [](const MapSprite& a, const MapSprite& b) { return a.x < b.x; });
    for (size_t i = 0; i < digits.size(); i += 2) m.digits.push_back(digits[i].tile);
    if (!digits.empty())
    {
        m.digitsScale = digits[0].scale;
        m.digitsX = digits[0].x;
        m.digitsY = digits[0].y;
    }
    return m;
}
}

void MarkMapCounters(render::Frame& frame)
{
    if (!frame.hud || !OnMapFrame(frame)) return;
    // The game's pictures of them (WorldMapPictures), each with its palette, and about where it draws them. (Their tiles come after
    // others': the circle's first is its 59th.)
    const int kFound = 2 << 12 | 41, kMissing = 2 << 12 | 88, kCoin = 2 << 12 | 42, kTimes = 58, kSpent = 1 << 12 | 46;
    const int kCircle = 59;
    render::EngineState& e = frame.engine[0];
    MapSprite sprites[128];
    int first = 0x400;
    for (int i = 0; i < 128; i++)
    {
        sprites[i] = ReadSprite((const uint16_t*)e.oam, i);
        if (sprites[i].there && e.owners[i].owner == (PC_OWNER_HUD | PC_HUD_MAP_CIRCLE)) first = std::min(first, (sprites[i].tile & 0x3FF) - kCircle);
    }
    if (first < 0 || first == 0x400) return;
    bool counter = true;                    // (else the words for "all of them are spent")
    for (MapSprite& s : sprites)
    {
        s.tile -= first;
        if (s.there && s.tile == kSpent) counter = false;
    }
    for (int i = 0; i < 128; i++)
    {
        const MapSprite& s = sprites[i];
        if (!s.there || e.owners[i].owner >= PC_OWNER_HUD) continue;
        int piece = 0;
        if ((s.tile == kFound || s.tile == kMissing) && s.y < 40 && s.x < 70) piece = MapStar + std::clamp((int)std::lround((s.x - 25) / 15), 0, 2);
        else if (!counter || s.y < 140 || s.x > 90) continue;
        else if (s.tile == kCoin && s.w == 32) piece = MapCoin;
        else if (s.tile == kTimes && s.w == 16) piece = MapTimes;
        else if (s.tile >= 0 && s.tile <= 9 && s.w == 8 && s.h == 16) piece = MapDigits;
        if (piece) e.owners[i] = {PC_OWNER_HUD | (uint32_t)piece, 0, 0, (uint32_t)s.tile};
    }
}

std::vector<HudPiece> LayoutMap(const render::Frame* before, const render::Frame& frame, float alpha, bool sheet)
{
    const HudState none;
    Layout l{none, kUnit, 1.0f, {}};

    MapState now = ReadMap(frame);
    if (before && before->number + 1 == frame.number)
    {
        const MapState was = ReadMap(*before);
        const auto between = [&](float from, float& to) { to = from + (to - from) * alpha; };
        if (was.coin.there && now.coin.there) between(was.coin.scale, now.coin.scale);
        if (was.times.there && now.times.there) between(was.times.scale, now.times.scale);
        if (!was.digits.empty() && !now.digits.empty()) between(was.digitsScale, now.digitsScale);
    }
    const auto own = [&](int piece, float sx, float sy, float sw, float sh, float x, float y, float size) {
        HudPiece p;
        p.screen = 0;
        p.piece = piece;
        p.sx = sx, p.sy = sy, p.sw = sw, p.sh = sh;
        p.w = sw * size, p.h = sh * size;
        p.x = x - p.w / 2, p.y = y - p.h / 2;
        l.out.push_back(p);
    };

    // The level's star coins, as wide together as its name above them (8 to 70).
    for (int i = 0; i < 3; i++)
    {
        const MapSprite& s = now.star[i];
        if (!s.there) continue;
        const float across = 19.6f, x = 8 + across / 2 + i * (62 - across) / 2, y = 32.5f;
        if (sheet) l.Picture((s.tile & 0x3FF) == 41 ? StarCoin : StarPlace, x / kUnit, y / kUnit, across / kUnit / kStarWidth);
        else own(MapStar + i, s.x, s.y, s.w, s.h, x, y, across / 15);
    }

    // How many there are to spend: close together as a level's counters are.
    if (now.coin.there)
    {
        const float x = 19, y = now.coin.y + now.coin.h / 2;
        if (sheet) l.Picture(StarCoin, x / kUnit, y / kUnit, 20.5f * now.coin.scale / kUnit / kStarWidth);
        else own(MapCoin, now.coin.x - 8, now.coin.y - 8, 48, 48, x, y, 1);
    }
    const float k = 1.4f, y = now.coin.y + now.coin.h / 2 + 1, after = 31;
    if (now.times.there)
    {
        const float x = after + 9.0f * k * kUnit;
        if (sheet) l.Picture(Times, x / kUnit, y / kUnit, k * now.times.scale);
        else own(MapTimes, now.times.x, now.times.y, 17, 17, x, y, 1);
    }
    for (size_t i = 0; i < now.digits.size(); i++)
    {
        const float x = after + (18.0f + kDigit * (i + 0.5f)) * k * kUnit;
        if (sheet) l.Picture(White + now.digits[i], x / kUnit, y / kUnit, k * now.digitsScale);
        else own(MapDigits, now.digitsX + 8.0f * i, now.digitsY, 9, 17, x, y, 1);
    }

    // The stored item, 30% smaller than the DS's and as far from the corner. (The circle's sprites are 48 by 48 pixels, the circle
    // in them is 38 across.)
    float left = 1e9f, top = 1e9f;
    const render::EngineState& e = frame.engine[0];
    for (int i = 0; i < 128; i++)
    {
        if (e.owners[i].owner != (PC_OWNER_HUD | PC_HUD_MAP_CIRCLE)) continue;
        const MapSprite s = ReadSprite((const uint16_t*)e.oam, i);
        left = std::min(left, s.x);
        top = std::min(top, s.y);
    }
    if (left > 1000.0f) return l.out;
    const float smaller = 0.7f, across = 38 * smaller;
    HudPiece circle;
    circle.kind = HudPiece::Box;
    circle.x = left + 43 - across;
    circle.y = top + 43 - across;
    circle.w = circle.h = across;
    circle.radius = across / 2;
    circle.color = kDisc;
    circle.border = across * kRingWidth;
    circle.edge = kRing;
    circle.rim = across * kRimWidth;
    circle.rimColor = kRim;
    l.out.push_back(circle);
    own(PC_HUD_MAP_ITEM, left, top, 48, 48, left + 43 - across / 2, top + 43 - across / 2, smaller);
    return l.out;
}

namespace
{
const uint32_t kCardLives = 80;                         // the owner MarkStartCard gives, after WindowPiece's
}

bool OnStartCard(const render::Frame& frame)
{
    for (const game::SpriteOwner& o : frame.engine[0].owners)
        if (o.owner == (PC_OWNER_HUD | kCardLives)) return true;
    return false;
}

void MarkStartCard(render::Frame& frame)
{
    if (!frame.hud || game::Var<uint16_t>("_ZN5Scene14currentSceneIDE") != (uint16_t)Scene::StageIntro) return;
    // StageIntroScene's marioLivesPicture and luigiLivesPicture: 24 pixels right of the head's first sprite is the times sign, the
    // digits' tiles come 41 before that one's.
    render::EngineState& e = frame.engine[0];
    MapSprite sprites[128];
    for (int i = 0; i < 128; i++) sprites[i] = ReadSprite((const uint16_t*)e.oam, i);
    for (const MapSprite& head : sprites)
        for (const MapSprite& times : sprites)
        {
            const int sort = (head.tile & 0x3FF) - (times.tile & 0x3FF), first = (times.tile & 0x3FF) - 41;
            if (!head.there || !times.there || (sort != 1 && sort != 5) || times.x != head.x + 24 || times.y != head.y + 4 || times.w != 16 || times.h != 16) continue;
            int lives = 0;
            for (const int x : {43, 52})
                for (const MapSprite& s : sprites)
                    if (const int digit = (s.tile & 0x3FF) - first; s.there && s.x == head.x + x && s.y == times.y && digit >= 0 && digit <= 9) lives = lives * 10 + digit;
            for (int i = 0; i < 128; i++)
            {
                const MapSprite& s = sprites[i];
                if (s.there && s.x >= head.x && s.x <= head.x + 52 && s.y >= head.y && s.y <= head.y + 16)
                    e.owners[i] = {PC_OWNER_HUD | kCardLives, (int16_t)(head.x + 30), (int16_t)(head.y + 12), (uint32_t)lives | (sort == 5 ? 0x10000u : 0u)};
            }
            return;
        }
}

std::vector<HudPiece> LayoutStartCard(const render::Frame& frame)
{
    HudState now;
    now.sheet = true;
    float x = 0, y = 0;
    for (const game::SpriteOwner& o : frame.engine[0].owners)
        if (o.owner == (PC_OWNER_HUD | kCardLives))
        {
            now.lives = (int)(o.picture & 0xFFFF);
            now.luigi = o.picture >> 16 & 1;
            x = o.x + frame.topShift, y = o.y;
        }
    // The level's counter, its head as large as the DS's, all of it where the DS has it.
    Layout l{now, 24.0f / 62.0f, 1.0f, {}};
    l.ox = x - l.Width(PC_HUD_LIVES) * l.unit / 2;
    l.oy = y - 31 * l.unit;
    l.Draw(PC_HUD_LIVES);
    return std::move(l.out);
}

namespace
{
// The owners MarkWindow gives, after MapPiece's.
enum WindowPiece { WindowBox = 72, WindowText, WindowArrowLeft, WindowArrowRight, WindowButton };
const float kWindowY = 96.0f;                           // its middle
const int kTextTile = 0x3A3;                            // the texts' first tile (TextBox.cpp: RIGHT_OPTION_VRAM), to the last one

struct Window
{
    bool there = false, text = false;
    float middle = 128.0f, scale = 1.0f;
    MapSprite arrow[2], button;
};

Window ReadWindow(const render::Frame& frame)
{
    Window w;
    const render::EngineState& e = frame.engine[0];
    for (int i = 0; i < 128; i++)
    {
        const int piece = (int)(e.owners[i].owner - PC_OWNER_HUD);
        if (piece < WindowBox || piece > WindowButton) continue;
        const MapSprite s = ReadSprite((const uint16_t*)e.oam, i);
        w.middle = e.owners[i].x;
        if (piece == WindowBox) w.there = true, w.scale = s.scale;
        else if (piece == WindowText) w.text = true;
        else if (piece == WindowButton) w.button = s;
        else w.arrow[piece - WindowArrowLeft] = s;
    }
    return w;
}
}

void MarkWindow(render::Frame& frame)
{
    if (!frame.hud) return;
    render::EngineState& e = frame.engine[0];
    // TextBox draws its sprites around the screen's middle: the window's 28 all at one place, 32 pixels large, the texts' in the
    // last ones of the sprites' tiles, the arrows and the A button at theirs.
    MapSprite sprites[128];
    int found[128] = {}, boxes = 0, middle = 0;
    for (int i = 0; i < 128; i++)
    {
        const game::SpriteOwner& o = e.owners[i];
        const MapSprite& s = sprites[i] = ReadSprite((const uint16_t*)e.oam, i);
        if (!s.there || o.owner >= PC_OWNER_HUD || s.tile >> 12) continue;
        if (o.y == (int)kWindowY && o.x >= 128 && s.w == 32 && s.h == 32) found[i] = WindowBox, boxes++, middle = o.x;
        else if (s.tile >= kTextTile && o.y >= 0x30 && o.y <= 0x7E) found[i] = WindowText;
    }
    if (boxes && boxes != 28) return;
    for (int i = 0; i < 128 && !middle; i++)        // (64 pixels high: of the text; 16: of an answer below it)
        if (found[i] == WindowText && sprites[i].h == 64) middle = e.owners[i].x + 112;
    // The arrows, on both sides of a line or of an answer. (They are there a frame before the text is.)
    const int center = middle ? middle : 128 + (int)std::lround((frame.topWidth - 256.0f) / 2.0f);
    for (int i = 0; i < 128; i++)
    {
        const auto arrow = [&](int k, bool right) {
            const game::SpriteOwner& o = e.owners[k];
            return sprites[k].there && !found[k] && o.owner < PC_OWNER_HUD && sprites[k].tile >> 12 == 0 && sprites[k].w == 8 && sprites[k].h == 16 &&
                   o.y >= 0x37 && o.y <= 0x90 && ((((const uint16_t*)e.oam)[k * 4 + 1] & 0x1000) != 0) == right;
        };
        if (!arrow(i, false)) continue;
        for (int k = 0; k < 128; k++)
        {
            const int both = e.owners[i].x + e.owners[k].x - 2 * center;
            if (e.owners[k].y != e.owners[i].y || (both && std::abs(both) != 2 * 48) || !arrow(k, true)) continue;
            found[i] = WindowArrowLeft, found[k] = WindowArrowRight;
            middle = center;
            break;
        }
    }
    if (!middle) return;
    for (int i = 0; i < 128; i++)
    {
        game::SpriteOwner& o = e.owners[i];
        const MapSprite& s = sprites[i];
        if (s.there && !found[i] && o.owner < PC_OWNER_HUD && s.tile >> 12 == 0 && s.w == 16 && s.h == 16 && o.y == 0x87 && o.x == middle + 0x5C)
            found[i] = WindowButton;
        // (picture: a number that is the same in every frame)
        if (found[i]) o = {PC_OWNER_HUD | (uint32_t)found[i], (int16_t)middle, 0, found[i] == WindowText ? (uint32_t)s.tile : (uint32_t)i};
    }
}

std::vector<HudPiece> LayoutWindow(const render::Frame* before, const render::Frame& frame, float alpha, bool ownTexts)
{
    std::vector<HudPiece> out;
    const Window now = ReadWindow(frame);
    if (now.there)
    {
        // As the map's, which is a model: 230 by 114 pixels.
        float scale = now.scale;
        if (before && before->number + 1 == frame.number)
        {
            const Window was = ReadWindow(*before);
            const float from = was.there ? was.scale : 0.0f;
            scale = from + (scale - from) * alpha;
        }
        HudPiece p;
        p.kind = HudPiece::Box;
        p.w = 230 * scale, p.h = 114 * scale;
        p.x = now.middle - p.w / 2, p.y = kWindowY - p.h / 2;
        p.radius = 6.5f * scale;
        p.border = 2.2f * scale;
        p.color = 0x000000, p.edge = 0xFFFFFF;
        p.sprites = 0.58f;
        out.push_back(p);
    }
    const auto own = [&](int piece, float x, float y, float w, float h, float aside) {
        HudPiece p;
        p.screen = 0;
        p.piece = piece;
        p.sx = x, p.sy = y, p.sw = p.w = w, p.sh = p.h = h;
        p.x = x + aside, p.y = y;
        out.push_back(p);
    };
    if (now.text) own(WindowText, now.middle - 112, kWindowY - 48, 224, 96, 0);
    for (int i = 0; i < 2; i++)
    {
        const MapSprite& s = now.arrow[i];
        if (!s.there || !now.text) continue;
        // (further out, where the line between them is wider)
        const float text = i ? s.x - now.middle : now.middle - s.x - s.w;
        const float aside = ownTexts ? std::min(std::fabs(text) * 0.12f, 3.5f) : 0.0f;
        own(WindowArrowLeft + i, s.x, s.y, s.w, s.h, i ? aside : -aside);
    }
    if (now.button.there) own(WindowButton, now.button.x, now.button.y, now.button.w, now.button.h, 0);
    return out;
}

namespace
{
// Mario vs. Luigi: Mario's stars and lives on the left, Luigi's on the right, the coins between them, the strip with both players
// and the big star, the item in store, and after a game the button to go on. The strip is as on the DS's lower screen, in its pixels.
const float kVsPanelX = 9, kVsPanelY = 4, kVsPanelW = 239, kVsPanelH = 88, kVsLineY = 48, kVsStartX = 23.5f, kVsWidth = 209;

struct MatchLayout : Layout
{
    float Place(int player) const
    {
        const float to = now.vs.players[player] / 4096.0f, from = now.vsBefore.players[player] / 4096.0f;
        return kVsStartX + kVsWidth * (now.vs.players[player] >= 0 && now.vsBefore.players[player] >= 0 && std::fabs(to - from) < 0.02f ? from + (to - from) * now.alpha : to);
    }

    void DrawMatchStrip()
    {
        const float k = strip;
        const auto box = [&](float x, float y, float w, float h, uint32_t color, float border = 0, uint32_t edge = 0) -> HudPiece& {
            return Box((x - kVsPanelX) * k, (y - kVsPanelY) * k, w * k, h * k, color, border * k, edge);
        };
        HudPiece& panel = box(kVsPanelX, kVsPanelY, kVsPanelW, kVsPanelH, kPanel, 1.2f, kPanelEdge);
        panel.sprites = 0.55f;
        panel.radius = 7 * k * unit;
        box(18, kVsLineY - 1, 220, 2, kNavy);
        for (int x = 21; x < 237; x += 4) box((float)x, kVsLineY - 2, 1, 4, kNavy);
        box(17, kVsLineY - 8, 2, 16, kNavy);
        box(237, kVsLineY - 8, 2, 16, kNavy);
        const float slid = 256.0f * now.vs.away / 4096.0f;
        if (!now.sheet)
        {
            Screen(PC_HUD_PROGRESS, 1, kVsPanelX, kVsPanelY - slid, kVsPanelW, kVsPanelH, kVsPanelW * k / 2, kVsPanelH * k / 2, k);
            return;
        }
        const auto picture = [&](int cell, float x, float y, float across) { Picture(cell, (x - kVsPanelX) * k, (y - kVsPanelY) * k, across * k / 62); };
        for (int i = 1; i >= 0; i--)
        {
            if (now.vs.players[i] < 0) continue;
            const float x = Place(i);
            HudPiece& arrow = Add(HudPiece::Arrow, (x - 8 - kVsPanelX) * k, ((i ? kVsLineY + 1.5f : kVsLineY - 16.5f) - kVsPanelY) * k, 16 * k, 15 * k);
            arrow.color = 0xF7E300;
            arrow.border = 1.2f * k * unit;
            arrow.up = i == 1;
            picture(i ? Luigi : Mario, x, i ? 77 : 19, 22.5f);
        }
        for (int i = 19; i >= 0; i--)
            if (now.vs.bigStars[i] >= 0)
                picture(SheetCell::Star, kVsStartX + kVsWidth * now.vs.bigStars[i] / 4096.0f, kVsLineY, 26 * (i ? 1.0f : now.vs.bigStarSize / 4096.0f) * 62 / kStarWidth);
    }

    // One player's stars and lives, from the screen's side (at ox) inward.
    void DrawSide(int player)
    {
        const float way = player ? -1.0f : 1.0f;
        if (!now.sheet)
        {
            // (both rows are 80 pixels wide at most)
            const float k = 1 / kUnit;
            Screen(PC_HUD_STAR_COINS, 0, player ? 172 : 0, 0, 84, 18, way * 42 * k, 9 * k, k);
            Screen(PC_HUD_LIVES, 0, player ? 172 : 0, 15, 84, 18, way * 42 * k, 26 * k, k);
            return;
        }
        float x = 24;
        if (now.vs.endless)
        {
            Picture(player ? Luigi : Mario, way * x, 27);
            x += 50;
        }
        const int (&size)[6] = now.vs.stars[player];
        if (size[0])
        {
            Picture(SheetCell::Star, way * (x + 6), 25, 1.3f * size[0] / 4096.0f);
            x += 54;
        }
        for (int i = 0; i < 5; i++)
            if (size[1 + i]) Picture(SheetCell::Star, way * (x + 40.0f * i) + now.vs.starMoves[player][1 + i] / 16.0f * 40.0f, 27, 0.85f * size[1 + i] / 4096.0f);
        for (int i = 0; i < 5; i++)
            if (now.vs.lives[player] >> i & 1) Picture(player ? Luigi : Mario, way * (24 + 40.0f * i), 76, 0.68f);
    }

    void DrawMatchCoins()
    {
        if (!now.sheet)
        {
            // (in the middle of the DS's screen, and so of the wide one: PC_hudX)
            Screen(PC_HUD_COINS, 0, 104, 0, 48, 18, 0, 9 / kUnit, 1 / kUnit).sx = 104 + std::floor(now.extra / 2);
            return;
        }
        const float left = -(47 + 3 * kGoldDigit) / 2;
        Picture(Coin, left + 24, 23);
        const int cells[3] = {Gold + std::clamp(now.vs.coins, 0, 9), Slash, Gold + 8};
        for (int i = 0; i < 3; i++) Picture(cells[i], left + 47 + kGoldDigit * (i + 0.5f), 26);
    }
};

std::vector<HudPiece> LayoutMatch(const HudSettings& s, const HudState& now, float width)
{
    const float unit = kUnit * s.scale;
    const float inset = s.within169 ? std::max(0.0f, (width - 192.0f * 16.0f / 9.0f) / 2.0f) : 0.0f;
    const float across = width - 2 * inset, high = 192.0f / unit;
    MatchLayout l{{now, unit, std::clamp(across * 0.27f - 20.0f, 72.0f, 105.0f) / kPanelW / kUnit, {}}};
    const auto drawn = [&](int piece) { return (now.drawn >> piece & 1) != 0; };
    if (drawn(PC_HUD_STAR_COINS) || drawn(PC_HUD_LIVES))
        for (int i = 0; i < 2; i++)
        {
            l.ox = i ? width - inset - kLeft * unit : inset + kLeft * unit;
            l.oy = kTop * unit;
            l.DrawSide(i);
        }
    if (drawn(PC_HUD_COINS) && s.place[PC_HUD_COINS] >= 0)
    {
        l.ox = width / 2;
        l.oy = kTop * unit;
        l.DrawMatchCoins();
    }
    const float away = now.vs.away / 4096.0f;
    float edge[HudPlaceCount] = {};
    for (int piece : {PC_HUD_ITEM, PC_HUD_PROGRESS})
    {
        const int place = s.place[piece];
        if (place < 0 || !(drawn(piece) || piece == PC_HUD_ITEM) || away >= 1.0f) continue;
        const bool top = place < 3, strip = piece == PC_HUD_PROGRESS;
        const float w = strip ? kVsPanelW * l.strip : l.Width(piece), h = strip ? kVsPanelH * l.strip : l.Height(piece);
        // (at the top it is below the counters)
        if (edge[place] == 0) edge[place] = top ? kTop + 110 : strip ? kStripMargin : kItemMargin;
        const int column = place % 3;
        l.ox = inset + (column == 0 ? kItemMargin * unit : column == 2 ? across - (kItemMargin + w) * unit : (across - w * unit) / 2);
        l.oy = ((top ? edge[place] : high - edge[place] - h) + (top ? -1.0f : 1.0f) * away * 2 * (edge[place] + h + 8)) * unit;
        if (strip) l.DrawMatchStrip();
        else l.DrawItem();
        edge[place] += h + kGap;
    }
    if (drawn(PC_HUD_CONTINUE))
    {
        l.ox = width / 2;
        l.oy = 0;
        const float k = 0.62f / kUnit / s.scale;                // (whatever the HUD's size)
        l.Screen(PC_HUD_CONTINUE, 1, 0, 60, 256, 56, 0, 172 / kUnit / s.scale, k);
    }
    return std::move(l.out);
}
}

std::vector<HudPiece> LayoutResults(const render::Frame& frame, float width)
{
    if (!(frame.hudDrawn >> PC_HUD_RESULT_BUTTONS & 1)) return {};
    std::vector<HudPiece> out;
    const float k = 0.6f, high = 38;
    for (int i = 0; i < 2; i++)
    {
        HudPiece p;
        p.screen = 1;
        p.piece = PC_HUD_RESULT_BUTTONS;
        p.sx = 0, p.sy = 47.0f + 56 * i, p.sw = 256, p.sh = high;
        p.w = p.sw * k, p.h = p.sh * k;
        p.x = (width - p.w) / 2, p.y = (frame.message == PC_MESSAGE_WON ? 1.5f : 146.0f) + 22.5f * i;    // (where "You Win!" or "You Lose" was)
        out.push_back(p);
    }
    return out;
}

std::vector<HudPiece> LayoutMessage(const render::Frame& frame, float width)
{
    if (!(frame.hudDrawn >> PC_HUD_MESSAGE & 1)) return {};
    // The text's two lines are around the middle of its own screen.
    const float w = 216, h = 46, y = 12;
    HudPiece box;
    box.kind = HudPiece::Box;
    box.x = (width - w) / 2, box.y = y, box.w = w, box.h = h;
    box.radius = 5, box.border = 1.6f;
    box.color = 0x000000, box.edge = 0xFFFFFF;
    HudPiece text;
    text.screen = 0;
    text.piece = PC_HUD_MESSAGE;
    text.sx = 128 - w / 2, text.sy = 96 - h / 2, text.sw = w, text.sh = h;
    text.x = box.x, text.y = y, text.w = w, text.h = h;
    return {box, text};
}

namespace
{
// besideMeter: only what isn't at the top's middle, where Mega Mario's meter is.
std::vector<HudPiece> LayoutLevel(const HudSettings& s, const HudState& now, float width, float away, bool besideMeter)
{
    const float unit = kUnit * s.scale;
    const float inset = s.within169 ? std::max(0.0f, (width - 192.0f * 16.0f / 9.0f) / 2.0f) : 0.0f;
    const float across = width - 2 * inset, high = 192.0f / unit;
    Layout l{now, unit, std::clamp(across * 0.27f - 20.0f, 72.0f, 105.0f) / kPanelW / kUnit, {}};

    bool here[PC_HUD_PIECE_COUNT];
    for (int i = 0; i < PC_HUD_PIECE_COUNT; i++) here[i] = s.place[i] >= 0 && (now.drawn >> i & 1);

    // The score beside the time (nearer the middle), where there is room for both.
    const int timePlace = s.place[PC_HUD_TIME];
    bool beside = here[PC_HUD_TIME] && here[PC_HUD_SCORE] && timePlace == s.place[PC_HUD_SCORE] && timePlace % 3 != 1;
    if (beside)
    {
        float middle = 0.0f;                // half of what is at the top's or bottom's middle
        for (int i = 0; i < PC_HUD_PIECE_COUNT; i++)
            if (here[i] && s.place[i] % 3 == 1 && s.place[i] / 3 == timePlace / 3) middle = std::max(middle, l.Width(i) / 2 + kGap);
        beside = (kRight + l.Width(PC_HUD_TIME) + kScoreGap + l.Width(PC_HUD_SCORE) + middle) * unit <= across / 2;
    }

    for (int place = 0; place < HudPlaceCount; place++)
    {
        if (besideMeter && place == HudTop) continue;
        const bool top = place < 3;
        const int column = place % 3;
        float edge = 0;                     // from the screen's top or bottom, in units
        for (int k = 0; k < PC_HUD_PIECE_COUNT; k++)
        {
            const int i = kOrder[top ? k : PC_HUD_PIECE_COUNT - 1 - k];
            if (!here[i] || s.place[i] != place || (beside && i == PC_HUD_SCORE)) continue;
            const bool strip = i == PC_HUD_PROGRESS, item = i == PC_HUD_ITEM;
            if (edge == 0)
            {
                edge = strip ? kStripMargin : item ? kItemMargin : kTop;
                if (place == HudTop && (now.drawn >> PC_HUD_MEGA_METER & 1)) edge += kMegaMeterHeight / s.scale + MegaMeterDrop(s, now, width) / unit;
            }
            const float w = l.Width(i), h = l.Height(i), side = strip || item ? kItemMargin : column == 0 ? kLeft : kRight;
            l.ox = inset + (column == 0 ? side * unit : column == 2 ? across - (side + w) * unit : (across - w * unit) / 2);
            // (all of a stack leaves together: by the way of the one furthest in, and more)
            l.oy = ((top ? edge : high - edge - h) + (top ? -1.0f : 1.0f) * away * (edge + h + 8)) * unit;
            l.Draw(i);
            if (beside && i == PC_HUD_TIME)
            {
                l.ox += (column == 2 ? -(kScoreGap + l.Width(PC_HUD_SCORE)) : w + kScoreGap) * unit;
                l.Draw(PC_HUD_SCORE);
            }
            edge += h + kGap;
        }
    }
    return std::move(l.out);
}
}

std::vector<HudPiece> LayoutHud(const HudSettings& s, const HudState& now, float width, float away)
{
    // (all of it comes and goes with the DS's upper screen's counters)
    if (!s.show || away >= 1.0f || !(now.drawn >> PC_HUD_IN_PLAY & 1)) return {};
    if (now.match) return LayoutMatch(s, now, width);
    return LayoutLevel(s, now, width, away, false);
}

int MegaMeterDrop(const HudSettings& s, HudState now, float width)
{
    if (!s.show || now.match || width <= 256.0f) return 0;      // (4:3: the DS's place, which is between the lives and the time)
    now.drawn |= (1u << PC_HUD_PIECE_COUNT) - 1;                // (there or not at the moment)
    const std::vector<HudPiece> pieces = LayoutLevel(s, now, width, 0.0f, true);
    const float left = (width - kMegaMeterWidth) / 2, right = left + kMegaMeterWidth;
    float drop = 0;
    for (bool moved = true; moved;)
    {
        moved = false;
        for (const HudPiece& p : pieces)
            if (p.x < right && p.x + p.w > left && p.y < kMegaMeterBottom + drop && p.y + p.h > kMegaMeterTop + drop)
                drop = p.y + p.h + 1 - kMegaMeterTop, moved = true;
    }
    return drop < 96.0f ? (int)std::ceil(drop) : 0;
}
}
