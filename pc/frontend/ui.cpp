// The launcher and the in-game menu (ui.h).
//
// They look as Reluxe's do, the port of New Super Mario Bros. U Deluxe: a dark start screen with one button to play, and settings on
// a green tab bar with rows in that game's lettering, on the start screen and over the game alike (look.h). Everything is drawn here
// with ImGui's draw lists (no ImGui widgets: the rows, their navigation and their look are this file's).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "ui.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#include "frontend/glad/glad.h"

#include "PC/Achievements.hpp"
#include "achievements.h"
#include "controls.h"
#include "discord.h"
#include "game_host.h"
#include "hd.h"
#include "hotkeys.h"
#include "hud.h"
#include "look.h"
#include "retro.h"
#include "savestate.h"

namespace ui
{
namespace
{
namespace menu = look::menu;
namespace start = look::start;

const char* const kSupportUrl = "https://buymeacoffee.com/rengar";

// The program's clock (main.cpp's Now()): seconds.
double Clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

SDL_Window* window = nullptr;
bool ready = false;
bool open = false, launcher = false;
float K = 1.0f, S = 1.0f;           // the settings' scale and the start screen's (1 at 720 lines)
float fontsFor = 0.0f;
float shown = 1.0f;                 // how much of the page being drawn shows (it fades in)

ImU32 C(int rgb, float a = 1.0f) { return look::Faded(look::Color(rgb), a * shown); }
// How far a quick ease goes in this picture (about 90% of the way in a tenth of a second).
float Ease() { return 1.0f - std::exp(-ImGui::GetIO().DeltaTime * 24.0f); }
bool Over(ImVec2 a, ImVec2 b) { return ImGui::IsMouseHoveringRect(a, b, false); }

// The screens: the start screen's own and the settings (in the game only these).
enum class Screen { Start, Files, Mods, Browse, Update, Settings } screen = Screen::Start;

// ---------------------------------------------------------------- input

enum Nav { Up, Down, Left, Right, Accept, Back, TabPrev, TabNext, NavCount };
bool nav[NavCount];
bool navHeld[NavCount];
double navNext[NavCount];
bool padBlocked = false;      // buttons held when the menu opened: nothing until all are let go
int keysSkip = 0;             // the key that opened the menu (Esc) is not also its Back
bool usingPad = false;        // the last input was a controller's
bool cursor = false;          // it was not the mouse's: where the controller or the keyboard is shows
SDL_GameController* hintPad = nullptr;
double lastMouse = -100.0;
bool cursorShown = true;

// The login to RetroAchievements: what is typed so far, and where the next letter goes.
enum class Field { None, User, Password } typing = Field::None;
std::string typedUser, typedPassword;
unsigned loginAsked = 0;              // (retro::Login's number, until its outcome is known)
bool phoneCode = false;               // the code for a phone is shown

bool AcceptIsRight(SDL_GameController* p, const Settings* s)
{
    // On Nintendo's controllers (and with the DS's layout chosen) the right button accepts.
    const SDL_GameControllerType t = SDL_GameControllerGetType(p);
    const bool nin = t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO || t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
                     t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT || t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
    if (nin) return true;
    if (s)
    {
        auto it = s->find("input.menu_buttons");
        if (it != s->end() && it->second == "original") return true;
    }
    return false;
}

void ReadNav(const Model& m, double now)
{
    bool held[NavCount] = {};
    bool any = false;
    for (SDL_GameController* p : m.pads)
    {
        auto b = [&](SDL_GameControllerButton x) { return SDL_GameControllerGetButton(p, x) != 0; };
        const float lx = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        const float ly = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        const bool right = AcceptIsRight(p, m.settings);
        bool h[NavCount] = {};
        h[Up] = b(SDL_CONTROLLER_BUTTON_DPAD_UP) || ly < -0.5f;
        h[Down] = b(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ly > 0.5f;
        h[Left] = b(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || lx < -0.5f;
        h[Right] = b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || lx > 0.5f;
        h[Accept] = b(right ? SDL_CONTROLLER_BUTTON_B : SDL_CONTROLLER_BUTTON_A);
        h[Back] = b(right ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_B);
        h[TabPrev] = b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
        h[TabNext] = b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        for (int i = 0; i < NavCount; i++)
            if (h[i])
            {
                held[i] = true;
                any = true;
                hintPad = p;
            }
    }
    const bool taken = hotkeys::Capturing() || controls::Capturing();   // (the buttons are the new shortcut's, or the action's)
    if (taken) any = padBlocked = true, memset(held, 0, sizeof held);
    if (padBlocked)
    {
        if (!any) padBlocked = false;
        memset(held, 0, sizeof held);
    }
    for (int i = 0; i < NavCount; i++)
    {
        nav[i] = false;
        if (held[i] && !navHeld[i])
        {
            nav[i] = true;
            navNext[i] = now + 0.4;
            usingPad = cursor = true;
        }
        else if (held[i] && i <= Right && now >= navNext[i])
        {
            nav[i] = true;
            navNext[i] = now + 0.075;
        }
        navHeld[i] = held[i];
    }
    if (taken)
    {
        // (only Esc, which cancels it; for a button of the game's it comes through Event)
        if (hotkeys::Capturing() && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) nav[Back] = true;
        return;
    }
    if (typing != Field::None)          // (the keys are the text's: Event)
    {
        for (int i = 0; i < NavCount; i++)
            if (nav[i]) typing = Field::None;
        return;
    }
    if (keysSkip > 0)
    {
        keysSkip--;
        return;
    }
    // The keyboard (through ImGui's events)
    auto key = [&](ImGuiKey k, bool repeat) { return ImGui::IsKeyPressed(k, repeat); };
    bool kb = false;
    auto set = [&](Nav n, bool v) { if (v) { nav[n] = true; kb = true; } };
    set(Up, key(ImGuiKey_UpArrow, true));
    set(Down, key(ImGuiKey_DownArrow, true));
    set(Left, key(ImGuiKey_LeftArrow, true));
    set(Right, key(ImGuiKey_RightArrow, true));
    set(Accept, key(ImGuiKey_Enter, false) || key(ImGuiKey_KeypadEnter, false) || key(ImGuiKey_Space, false));
    set(Back, key(ImGuiKey_Escape, false) || key(ImGuiKey_Backspace, false));     // (F1: the program's own)
    set(TabPrev, key(ImGuiKey_Q, false) || key(ImGuiKey_PageUp, false) || (key(ImGuiKey_Tab, false) && ImGui::GetIO().KeyShift));
    set(TabNext, key(ImGuiKey_E, false) || key(ImGuiKey_PageDown, false) || (key(ImGuiKey_Tab, false) && !ImGui::GetIO().KeyShift));
    if (kb) usingPad = false, cursor = true;
}

// ---------------------------------------------------------------- settings

Settings* settings = nullptr;
std::vector<Request> requests;

std::string Get(const char* key, const char* def = "")
{
    if (!settings) return def;
    auto it = settings->find(key);
    return it == settings->end() ? def : it->second;
}

void Set(const char* key, const std::string& value, const char* def)
{
    if (!settings) return;
    if (value == def) settings->erase(key);
    else (*settings)[key] = value;
    requests.push_back({Act::SettingChanged, 0, key});
}

// ---------------------------------------------------------------- the rows

struct Row
{
    enum Kind { Heading, Button, Switch, Choice, Info, Binding, Text, Award } kind = Button;
    std::string label, value;
    std::string value2;               // Binding: the key (value: the controller's button); Heading: over them
    std::string problem;              // what is wrong with it, under the rows while it is selected
    bool on = false;                  // Switch
    bool changed = false;             // not as it was at first
    bool waiting = false;             // Binding: for the new one; Text: for letters
    int award = 0;                    // Award: which achievement
    std::vector<std::string> lines;   // Award: what it is for
    bool enabled = true;
    std::function<void()> activate;   // accepted (or clicked)
    std::function<void(int)> step;    // left / right
    bool Selectable() const { return kind != Heading && kind != Info; }
};

enum Tab { TabPrelaunch, TabGame, TabStates, TabVideo, TabHud, TabAudio, TabControls, TabMods, TabAwards, TabQuit, TabCount };
const char* const kTabNames[TabCount] = {"Prelaunch", "Gameplay", "Save states", "Video", "HUD", "Audio", "Controls", "Mods", "Achievements", "Quit"};
int tab = TabGame;
int sel[TabCount] = {};
float scrollY[TabCount] = {};
bool onTabs = true;                   // the cursor is on the tab bar, not in the page
int quitAsked = 0;                    // the Quit page: 1 to the start screen, 2 to the desktop, 3 to the start screen for the newer version
double pageSince = 0;                 // when the page came (it slides in)
double changedAt = 0;                 // when a value last changed (its plate pops)
bool bringIntoView = true;

// The program has no Quit page before the game, and no Prelaunch page in it; the start screen has its own for the mods.
bool Shows(int t) { return launcher ? t != TabQuit && t != TabMods : t != TabPrelaunch; }

// The save state slots: what each holds, its picture as a texture.
struct SlotView
{
    states::Info info;
    GLuint tex = 0;
};
SlotView slots[states::kSlots + 1];
uint32_t slotsGen = ~0u;
bool slotsDirty = true;

void RefreshSlots()
{
    const uint32_t g = states::Generation();
    if (!slotsDirty && g == slotsGen) return;
    slotsGen = g;
    slotsDirty = false;
    for (int i = 1; i <= states::kSlots; i++)
    {
        SlotView& v = slots[i];
        v.info = states::ReadInfo(i);
        if (v.info.thumb.empty())
        {
            if (v.tex) { glDeleteTextures(1, &v.tex); v.tex = 0; }
            continue;
        }
        for (uint32_t& px : v.info.thumb) px |= 0xFF000000u;
        if (!v.tex) glGenTextures(1, &v.tex);
        glBindTexture(GL_TEXTURE_2D, v.tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, v.info.thumbW, v.info.thumbH, 0, GL_BGRA, GL_UNSIGNED_BYTE, v.info.thumb.data());
        glBindTexture(GL_TEXTURE_2D, 0);
        v.info.thumb.clear();
        v.info.thumb.shrink_to_fit();
    }
}

int SlotNow()
{
    const int s = atoi(Get("states.slot", "1").c_str());
    return std::clamp(s, 1, states::kSlots);
}

Row Make(Row::Kind k, std::string label, std::string value = {})
{
    Row r;
    r.kind = k;
    r.label = std::move(label);
    r.value = std::move(value);
    return r;
}

Row Action(std::string label, std::function<void()> activate, std::string value = {})
{
    Row r = Make(Row::Button, std::move(label), std::move(value));
    r.activate = std::move(activate);
    return r;
}

Row SwitchRow(const char* label, const char* key, bool def)
{
    Row r = Make(Row::Switch, label);
    r.on = Get(key, def ? "1" : "0") == "1";
    r.changed = r.on != def;
    const std::string k = key;
    const bool on = r.on;
    r.activate = [k, on, def] { Set(k.c_str(), on ? "0" : "1", def ? "1" : "0"); };
    r.step = [k, on, def](int d) { if ((d > 0) != on) Set(k.c_str(), d > 0 ? "1" : "0", def ? "1" : "0"); };
    return r;
}

Row ChoiceRow(const char* label, const char* key, const std::vector<std::pair<std::string, std::string>>& values)
{
    // values: (setting, label); the first is the default
    const std::string now = Get(key, values[0].first.c_str());
    int at = 0;
    for (size_t i = 0; i < values.size(); i++)
        if (values[i].first == now) at = (int)i;
    Row r = Make(Row::Choice, label, values[at].second);
    r.changed = at != 0;
    const std::string k = key, def = values[0].first;
    auto vals = values;
    r.step = [k, def, vals, at](int d) {
        const int n = (int)vals.size();
        Set(k.c_str(), vals[(size_t)((at + d + n) % n)].first, def.c_str());
    };
    r.activate = [r] { r.step(1); };
    return r;
}

// A number from lo to hi, in percent. (Accepted at its end it starts over; left and right stop there.)
Row PercentRow(const char* label, const char* key, int lo, int hi, int by, int def)
{
    const int now = std::clamp(atoi(Get(key, std::to_string(def).c_str()).c_str()), lo, hi);
    Row r = Make(Row::Choice, label, std::to_string(now) + "%");
    r.changed = now != def;
    const std::string k = key;
    const auto set = [k, def](int v) { Set(k.c_str(), std::to_string(v), std::to_string(def).c_str()); };
    r.step = [=](int d) { if (const int v = std::clamp(now + d * by, lo, hi); v != now) set(v); };
    r.activate = [=] { set(now + by > hi ? lo : now + by); };
    return r;
}

std::vector<Row> PrelaunchRows(const Model& m)
{
    std::vector<Row> rows = {Make(Row::Heading, "Start screen"), SwitchRow("Skip the start screen", "launcher.skip", false)};
    if (m.updates) rows.push_back(SwitchRow("Check for updates", "update.check", true));
    rows.push_back(Make(Row::Heading, "Files"));
    rows.push_back(Action("Open the user folder", [] { requests.push_back({Act::OpenUserFolder}); }));
    return rows;
}

std::vector<Row> GameRows(const Model& m)
{
    std::vector<Row> rows = {Make(Row::Heading, "Saving"), SwitchRow("Autosave", "game.autosave", true),
                             Make(Row::Heading, "Play"), SwitchRow("Rewind", "game.rewind", true),
                             Make(Row::Heading, "Discord"), SwitchRow("Discord status", "discord.status", true)};
    if (m.inGame)
    {
        rows.push_back(Make(Row::Heading, "Files"));
        rows.push_back(Action("Open the user folder", [] { requests.push_back({Act::OpenUserFolder}); }));
    }
    return rows;
}

std::vector<Row> StateRows(const Model& m)
{
    RefreshSlots();
    const int slot = SlotNow();
    const states::Info& info = slots[slot].info;
    std::vector<Row> rows = {Make(Row::Heading, "Save states")};
    Row s = Make(Row::Choice, "Slot", std::to_string(slot));
    s.step = [slot](int d) { SetSlot((slot - 1 + d + states::kSlots) % states::kSlots + 1); };
    s.activate = [s] { s.step(1); };
    rows.push_back(s);
    if (m.inGame) rows.push_back(Action("Save state", [slot] { requests.push_back({Act::SaveState, slot}); }));
    Row load = Action(m.inGame ? "Load state" : "Play from this state",
                      [slot, inGame = m.inGame] { requests.push_back({inGame ? Act::LoadState : Act::PlayFromState, slot}); });
    if (info.used && !info.usable) load.problem = info.why;
    load.enabled = info.usable && (m.inGame || (m.romProblem.empty() && !m.romPath.empty()));
    rows.push_back(load);
    return rows;
}

std::vector<Row> VideoRows(const Model& m)
{
    // ("auto": the first pack there is)
    const auto packRow = [](const char* label, const char* key, const std::vector<std::string>& names) {
        std::vector<std::pair<std::string, std::string>> packs = {{"auto", names[0]}, {"off", "Original"}};
        for (size_t i = 1; i < names.size(); i++) packs.push_back({names[i], names[i]});
        return ChoiceRow(label, key, packs);
    };
    std::vector<Row> rows = {Make(Row::Heading, "Display")};
    rows.push_back(ChoiceRow("Aspect ratio", "display.aspect", {{"auto", "Window"}, {"16:9", "16:9"}, {"21:9", "21:9"}, {"4:3", "4:3 (original)"}}));
    rows.push_back(SwitchRow("Fullscreen", "display.fullscreen", false));
    rows.push_back(ChoiceRow("Frame rate", "display.fps",
                             {{"", "Display (" + std::to_string(m.displayHz) + ")"}, {"60", "60"}, {"90", "90"}, {"120", "120"}, {"144", "144"},
                              {"native", "59.8 (original)"}}));
    rows.push_back(SwitchRow("V-Sync", "display.vsync", true));
    if (!m.displayInfo.empty()) rows.push_back(Make(Row::Info, "Screen", m.displayInfo));
    if (m.texturePacks.empty() && m.elementPacks.empty() && m.modelPacks.empty() && m.scenePacks.empty()) return rows;
    rows.push_back(Make(Row::Heading, "Graphics"));
    rows.push_back(SwitchRow("HD graphics", "display.hd", true));
    if (!m.texturePacks.empty())
    {
        rows.push_back(packRow("Textures", "display.textures", m.texturePacks));
        if (Get("display.textures", "auto") != "off") rows.push_back(SwitchRow("Textures in memory", "display.textures_in_memory", false));
    }
    if (!m.elementPacks.empty()) rows.push_back(packRow("Coins, blocks and HUD", "display.elements", m.elementPacks));
    if (!m.modelPacks.empty()) rows.push_back(packRow("Enemies", "display.models", m.modelPacks));
    if (!m.scenePacks.empty()) rows.push_back(packRow("Backgrounds", "display.scenes", m.scenePacks));
    return rows;
}

std::vector<Row> AudioRows(const Model&)
{
    return {Make(Row::Heading, "Sound"), PercentRow("Volume", "audio.volume", 0, 100, 5, 100), SwitchRow("Mute", "audio.mute", false)};
}

std::vector<Row> QuitRows(const Model& m)
{
    std::vector<Row> rows = {Make(Row::Heading, "Quit")};
    if (!quitAsked)
    {
        rows.push_back(Action("Quit to Start Screen", [] { quitAsked = 1; }));
        rows.push_back(Action("Quit to Desktop", [] { quitAsked = 2; }));
        if (m.update.state == update::State::Found) rows.push_back(Action("Update to " + m.update.version, [] { quitAsked = 3; }));
        return rows;
    }
    rows.push_back(Action(quitAsked == 1 ? "Yes, quit to Start Screen" : quitAsked == 2 ? "Yes, quit to Desktop" : "Yes, quit and update",
                          [to = quitAsked] { requests.push_back({to == 1 ? Act::QuitToStart : to == 2 ? Act::Quit : Act::Update}); }));
    rows.push_back(Action("Cancel", [] { quitAsked = 0; }));
    return rows;
}

// ---------------------------------------------------------------- the HUD's page

// The game's view in small: its corners and the middles of its top and bottom, each with the HUD's pieces placed there, and under
// it the ones left out (the way of 3D New Land's menu). A piece is picked up, then put down where it goes.
struct HudGrid
{
    bool active = false;            // the d-pad moves in it
    int piece = 0;                  // the one chosen
    bool carrying = false;
    int target = 0;                 // while carrying: HudPlace, or -1 the tray
} grid;

nsmb::HudSettings HudNow() { return nsmb::ReadHudSettings(settings ? *settings : Settings()); }

void PlacePiece(int piece, int place)
{
    Set((std::string("hud.") + nsmb::HudPieceKey(piece)).c_str(), nsmb::HudPlaceKey(place),
        nsmb::HudPlaceKey(nsmb::HudDefaultPlace(piece)));
}

std::vector<Row> HudRows(const Model&)
{
    std::vector<Row> rows = {Make(Row::Heading, "HUD"), SwitchRow("Show the HUD", "hud.show", true)};
    rows.push_back(PercentRow("Size", "hud.size", 50, 200, 10, 100));
    rows.push_back(PercentRow("Opacity", "hud.opacity", 10, 100, 10, 100));
    rows.push_back(SwitchRow("Within 16:9", "hud.within_16_9", false));
    rows.push_back(Make(Row::Heading, "Places"));
    rows.push_back(Action("Move the pieces", [] { grid.active = true; grid.carrying = false; }));
    rows.push_back(Action("Standard places", [] {
        for (int i = 0; i < PC_HUD_PIECE_COUNT; i++) PlacePiece(i, nsmb::HudDefaultPlace(i));
    }));
    return rows;
}

// A box with round corners that gets another color from the top down (ImGui's own has square ones).
void Shaded(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 top, ImU32 low, float round)
{
    const int first = dl->VtxBuffer.Size;
    dl->AddRectFilled(a, b, top, round);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, first, dl->VtxBuffer.Size, a, ImVec2(a.x, b.y), top, low);
}

// What is chosen in the settings: ink and white around yellow.
void Plate(ImDrawList* dl, ImVec2 a, ImVec2 b, float round, float alpha = 1.0f)
{
    dl->AddRectFilled(ImVec2(a.x - 3 * K, a.y - 3 * K), ImVec2(b.x + 3 * K, b.y + 3 * K), C(menu::kInk, alpha), round + 3 * K);
    dl->AddRectFilled(ImVec2(a.x - 1.5f * K, a.y - 1.5f * K), ImVec2(b.x + 1.5f * K, b.y + 1.5f * K), C(menu::kWhite, alpha), round + 1.5f * K);
    Shaded(dl, a, b, C(menu::kYellow, alpha), C(menu::kYellowLow, alpha), round);
}

// A card beside the rows; returns where its contents begin.
float Card(ImDrawList* dl, ImVec2 a, ImVec2 b)
{
    const float r = 10 * K;
    dl->AddRectFilled(a, b, C(menu::kCard, 0.97f), r);
    dl->AddRectFilled(a, ImVec2(b.x, a.y + 6 * K), C(menu::kGreen), r, ImDrawFlags_RoundCornersTop);
    dl->AddRect(a, b, C(menu::kLine), r, 0, std::max(1.0f, 1.3f * K));
    return a.y + 20 * K;
}

// The HUD's page has it in the card, with its input (the controller's while grid.active; the mouse's always).
void DrawHudGrid(ImDrawList* dl, ImVec2 a, ImVec2 b)
{
    const ImGuiIO& io = ImGui::GetIO();
    const nsmb::HudSettings now = HudNow();
    const float px = 18 * K, gap = 5 * K, chipH = 27 * K, trayH = chipH * 2 + gap * 3;
    const ImVec2 va = a, vb(b.x, std::min(b.y - trayH - 12 * K, a.y + (b.x - a.x) * 0.72f)), ta(a.x, vb.y + 12 * K), tb(b.x, ta.y + trayH);

    // The places, and where each piece's label is in them.
    ImVec2 pa[nsmb::HudPlaceCount + 1], pb[nsmb::HudPlaceCount + 1];    // (the last one: the tray)
    const float vw = vb.x - va.x, pw = (vw - gap * 4) / 3, ph = (vb.y - va.y) * 0.44f;
    for (int p = 0; p < nsmb::HudPlaceCount; p++)
    {
        pa[p] = ImVec2(va.x + gap + (p % 3) * (pw + gap), p < 3 ? va.y + gap : vb.y - gap - ph);
        pb[p] = ImVec2(pa[p].x + pw, pa[p].y + ph);
    }
    pa[nsmb::HudPlaceCount] = ta;
    pb[nsmb::HudPlaceCount] = tb;
    dl->AddRectFilled(va, vb, C(menu::kBackdrop), 7 * K);
    dl->AddRect(va, vb, C(grid.active ? menu::kYellow : menu::kLine), 7 * K, 0, std::max(1.0f, (grid.active ? 2.5f : 1.3f) * K));
    dl->AddRectFilled(ta, tb, C(menu::kRowValue), 7 * K);
    const char* hidden = "Hidden";
    const float hiddenW = look::Measure(px, hidden).x + gap * 5;
    look::Text(dl, px, ImVec2(ta.x + gap * 2.5f, (ta.y + tb.y - px) / 2), C(menu::kDim), hidden);

    ImVec2 ca[PC_HUD_PIECE_COUNT], cb[PC_HUD_PIECE_COUNT];
    int stacked[nsmb::HudPlaceCount] = {}, trayed = 0;
    const float trayW = (tb.x - ta.x - hiddenW - gap * 4) / 4;
    for (int n = 0; n < PC_HUD_PIECE_COUNT; n++)
    {
        const int i = nsmb::HudOrder(n), p = now.place[i];
        if (p < 0)
        {
            ca[i] = ImVec2(ta.x + hiddenW + (trayed % 4) * (trayW + gap), ta.y + gap + (trayed / 4) * (chipH + gap));
            cb[i] = ImVec2(ca[i].x + trayW, ca[i].y + chipH);
            trayed++;
            continue;
        }
        // (a full place: closer together, so that all fit)
        int count = 0;
        for (int k = 0; k < PC_HUD_PIECE_COUNT; k++) count += now.place[k] == p;
        const float step = std::min(chipH + gap, (ph - gap - chipH) / std::max(1, count - 1));
        const float at = gap + (p < 3 ? stacked[p] : count - 1 - stacked[p]) * step;
        stacked[p]++;
        const float y = p < 3 ? pa[p].y + at : pb[p].y - at - chipH;
        ca[i] = ImVec2(pa[p].x + gap, y);
        cb[i] = ImVec2(pb[p].x - gap, y + chipH);
    }

    // The controller and the keyboard: to the nearest piece (or place) that way.
    const auto middle = [](ImVec2 p, ImVec2 q) { return ImVec2((p.x + q.x) / 2, (p.y + q.y) / 2); };
    const auto nearest = [&](ImVec2 from, int dx, int dy, int count, const ImVec2* p, const ImVec2* q, int self) {
        int best = self;
        float least = 1e9f;
        for (int i = 0; i < count; i++)
        {
            if (i == self) continue;
            const ImVec2 m = middle(p[i], q[i]);
            const float along = (m.x - from.x) * dx + (m.y - from.y) * dy;
            const float aside = std::fabs((m.x - from.x) * dy) + std::fabs((m.y - from.y) * dx);
            if (along > 4 * K && along + aside * 2.5f < least) { least = along + aside * 2.5f; best = i; }
        }
        return best;
    };
    if (grid.active)
    {
        const int dx = nav[Right] - nav[Left], dy = nav[Down] - nav[Up];
        if (grid.carrying)
        {
            int at = grid.target < 0 ? nsmb::HudPlaceCount : grid.target;
            if (dx || dy)
            {
                // (the tray is under all three columns: up from it goes to the piece's own)
                if (at == nsmb::HudPlaceCount) at = dy < 0 ? nsmb::HudBottom : at;
                else if (dy > 0 && at >= 3) at = nsmb::HudPlaceCount;
                else if (dy) at = std::clamp(at + dy * 3, 0, nsmb::HudPlaceCount - 1);
                else if (at % 3 + dx >= 0 && at % 3 + dx < 3) at += dx;
                grid.target = at == nsmb::HudPlaceCount ? nsmb::HudHidden : at;
            }
            if (nav[Accept]) { PlacePiece(grid.piece, grid.target); grid.carrying = false; }
            else if (nav[Back]) grid.carrying = false;
        }
        else
        {
            if (dx || dy) grid.piece = nearest(middle(ca[grid.piece], cb[grid.piece]), dx, dy, PC_HUD_PIECE_COUNT, ca, cb, grid.piece);
            if (nav[Accept]) { grid.carrying = true; grid.target = now.place[grid.piece]; }
            else if (nav[Back]) grid.active = false;
        }
    }
    // The mouse: a press picks up; a release elsewhere, or the next press, puts down.
    static ImVec2 pressedAt;
    static bool pressed = false;
    int hotPlace = -2;
    for (int p = 0; p <= nsmb::HudPlaceCount; p++)
        if (Over(pa[p], pb[p])) hotPlace = p == nsmb::HudPlaceCount ? nsmb::HudHidden : p;
    const bool moved = io.MouseDelta.x != 0 || io.MouseDelta.y != 0;
    if (grid.carrying)
    {
        if (hotPlace != -2 && (moved || io.MouseClicked[0])) grid.target = hotPlace;
        const bool dragged = pressed && io.MouseReleased[0] &&
                             std::fabs(io.MousePos.x - pressedAt.x) + std::fabs(io.MousePos.y - pressedAt.y) > 12 * K;
        if ((io.MouseClicked[0] || dragged) && !usingPad)
        {
            if (hotPlace != -2) PlacePiece(grid.piece, hotPlace);
            grid.carrying = false;
            pressed = false;
        }
        if (io.MouseReleased[0]) pressed = false;
    }
    else
        for (int i = PC_HUD_PIECE_COUNT - 1; i >= 0; i--)
            if (Over(ca[i], cb[i]))
            {
                if (moved && grid.active) grid.piece = i;
                if (!io.MouseClicked[0]) break;
                grid.active = grid.carrying = pressed = true;
                grid.piece = i;
                grid.target = now.place[i];
                pressedAt = io.MousePos;
                break;
            }

    for (int p = 0; p <= nsmb::HudPlaceCount; p++)
    {
        const bool chosen = grid.carrying && (grid.target < 0 ? nsmb::HudPlaceCount : grid.target) == p;
        if (grid.carrying) dl->AddRectFilled(pa[p], pb[p], chosen ? C(menu::kGreen) : C(menu::kWhite, 0.06f), 6 * K);
        dl->AddRect(pa[p], pb[p], chosen ? C(menu::kYellow) : C(menu::kLine, 0.8f), 6 * K, 0, std::max(1.0f, (chosen ? 2.5f : 1.0f) * K));
    }
    for (int i = 0; i < PC_HUD_PIECE_COUNT; i++)
    {
        const bool chosen = grid.active && grid.piece == i;
        const float dim = now.show ? 1.0f : 0.45f;
        if (chosen) Plate(dl, ca[i], cb[i], 5 * K, dim);
        else
        {
            dl->AddRectFilled(ca[i], cb[i], C(menu::kRow, dim), 5 * K);
            dl->AddRect(ca[i], cb[i], C(menu::kLine, dim), 5 * K, 0, std::max(1.0f, K));
        }
        const std::string name = look::Fit(px, nsmb::HudPieceName(i), cb[i].x - ca[i].x - 8 * K);
        const ImVec2 z = look::Measure(px, name.c_str());
        look::Text(dl, px, ImVec2((ca[i].x + cb[i].x - z.x) / 2, (ca[i].y + cb[i].y - z.y) / 2), C(chosen ? menu::kInk : menu::kWhite, dim), name.c_str());
    }
}

int bindingColumn = 0;              // the controls page's: 0 the controller's button, 1 the key

std::vector<Row> ControlRows(const Model& m, double now)
{
    std::vector<Row> rows;
    SDL_GameController* pad = hintPad ? hintPad : m.pads.empty() ? nullptr : m.pads[0];
    Row head = Make(Row::Heading, "Buttons", "Controller");
    head.value2 = "Keyboard";
    rows.push_back(head);
    for (int a : controls::Order())
    {
        Row r = Make(Row::Binding, controls::Name(a), controls::PadLabel(a, pad));
        r.value2 = controls::KeyLabel(a);
        if (controls::CaptureAction() == a)
        {
            char left[48];
            snprintf(left, sizeof left, "%s  %d", controls::CapturingKey() ? "Press a key..." : "Press a button...", (int)std::ceil(controls::CaptureLeft(now)));
            (controls::CapturingKey() ? r.value2 : r.value) = left;
            r.waiting = true;
        }
        const bool noPad = m.pads.empty();
        r.activate = [a, noPad] {
            if (bindingColumn == 0 && noPad) Toast("No controller is connected");
            else controls::CaptureStart(a, bindingColumn == 1, Clock());
        };
        r.step = [](int d) { bindingColumn = d < 0 ? 0 : 1; };
        rows.push_back(r);
    }
    rows.push_back(Action("Standard buttons", [] {
        controls::ResetDefaults();
        if (settings) controls::Store(*settings);
        requests.push_back({Act::SettingChanged, 0, "controls"});
        Toast("The standard buttons are back");
    }));
    rows.push_back(Make(Row::Heading, "Menus"));
    rows.push_back(ChoiceRow("Menu buttons", "input.menu_buttons", {{"auto", "A accepts, B goes back"}, {"original", "The DS's places"}}));
    rows.push_back(Make(Row::Heading, "Shortcuts"));
    for (int a = 0; a < hotkeys::Count; a++)
    {
        Row r = Action(hotkeys::Name(a), [a] { hotkeys::CaptureStart(a, Clock()); }, hotkeys::Label(a, pad));
        r.enabled = !m.pads.empty();
        rows.push_back(r);
    }
    rows.push_back(Action("Standard shortcuts", [] {
        hotkeys::ResetDefaults();
        if (settings) hotkeys::Store(*settings);
        requests.push_back({Act::SettingChanged, 0, "hotkeys"});
        Toast("The standard shortcuts are back");
    }));
    rows.push_back(Make(Row::Heading, "Controllers"));
    if (m.pads.empty()) rows.push_back(Make(Row::Info, "Controller", "None connected"));
    for (SDL_GameController* p : m.pads)
    {
        const char* name = SDL_GameControllerName(p);
        rows.push_back(Make(Row::Info, "Controller", name ? name : "?"));
    }
    return rows;
}

// ---------------------------------------------------------------- the achievements' page

void StartLogin()
{
    typing = Field::None;
    if (typedUser.empty() || typedPassword.empty()) return;
    loginAsked = retro::Login(typedUser, typedPassword);
    std::fill(typedPassword.begin(), typedPassword.end(), '\0');
    typedPassword.clear();
}

void Type(Field field)
{
    typing = field;
    if (field != Field::None) SDL_StartTextInput();
}

// A key or letters while one of the login's two is typed.
void TypeEvent(const SDL_Event& e)
{
    std::string& text = typing == Field::User ? typedUser : typedPassword;
    const auto add = [&](const char* from) {
        for (; *from; from++)
            if ((unsigned char)*from >= 0x20 && text.size() < 63) text += *from;
    };
    if (e.type == SDL_TEXTINPUT) add(e.text.text);
    if (e.type != SDL_KEYDOWN) return;
    switch (e.key.keysym.scancode)
    {
    case SDL_SCANCODE_BACKSPACE:
        while (!text.empty() && ((unsigned char)text.back() & 0xC0) == 0x80) text.pop_back();
        if (!text.empty()) text.pop_back();
        break;
    case SDL_SCANCODE_V:
        if (e.key.keysym.mod & KMOD_CTRL)
            if (char* pasted = SDL_GetClipboardText()) add(pasted), SDL_free(pasted);
        break;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_TAB:
    case SDL_SCANCODE_DOWN:
        if (typing == Field::User) Type(Field::Password), sel[TabAwards]++, bringIntoView = true;
        else if (e.key.keysym.scancode != SDL_SCANCODE_TAB && e.key.keysym.scancode != SDL_SCANCODE_DOWN) StartLogin();
        break;
    case SDL_SCANCODE_UP:
        if (typing == Field::Password) Type(Field::User), sel[TabAwards]--, bringIntoView = true;
        break;
    case SDL_SCANCODE_ESCAPE: typing = Field::None; break;
    default: break;
    }
    keysSkip = 2;
}

// Into at most two lines of this width.
std::vector<std::string> Lines(float px, const std::string& text, float w)
{
    if (look::Measure(px, text.c_str()).x <= w) return {text};
    size_t cut = 0;
    for (size_t at = text.find(' '); at != std::string::npos && look::Measure(px, text.substr(0, at).c_str()).x <= w; at = text.find(' ', at + 1)) cut = at;
    if (!cut) return {look::Fit(px, text, w)};
    return {text.substr(0, cut), look::Fit(px, text.substr(cut + 1), w)};
}

const float kAwardText = 19, kAwardLeft = 66, kAwardPoints = 92;      // of an achievement's row: its text, where it begins, the points' room

std::vector<Row> AwardRows(const Model&)
{
    const retro::Status st = retro::Now();
    const achievements::Sum sum = achievements::Total();
    std::vector<Row> rows = {Make(Row::Heading, "Achievements"), SwitchRow("Achievements", "achievements.on", true)};
    if (rows.back().on) rows.push_back(SwitchRow("Pop-ups", "achievements.popups", true));
    rows.push_back(Make(Row::Info, "Earned", std::to_string(sum.earned) + " of " + std::to_string(sum.count)));
    rows.push_back(Make(Row::Info, "Points", std::to_string(sum.points) + " of " + std::to_string(sum.allPoints)));

    if (st.state != retro::State::Unavailable) rows.push_back(Make(Row::Heading, "RetroAchievements"));
    if (st.loggedIn)
    {
        rows.push_back(Make(Row::Info, "Account", st.user));
        if (st.state == retro::State::Offline) rows.push_back(Make(Row::Info, "Connection", "Offline"));
        else if (st.points) rows.push_back(Make(Row::Info, "Casual points", std::to_string(st.points)));
        if (st.waiting) rows.push_back(Make(Row::Info, "Not sent yet", std::to_string(st.waiting)));
        rows.push_back(Action("Log out", [] { retro::Logout(); }));
    }
    else if (st.state != retro::State::Unavailable)
    {
        const bool busy = st.state == retro::State::Working;
        for (const Field f : {Field::User, Field::Password})
        {
            Row r = Make(Row::Text, f == Field::User ? "Username" : "Password", f == Field::User ? typedUser : std::string(typedPassword.size(), '*'));
            r.waiting = typing == f;
            r.enabled = !busy;
            r.problem = st.problem;
            r.activate = [f] { Type(f); };
            rows.push_back(r);
        }
        Row in = Action("Log in", StartLogin, busy ? "Logging in..." : "");
        in.enabled = !busy && !typedUser.empty() && !typedPassword.empty();
        in.problem = st.problem;
        rows.push_back(in);
        Row phone = Action("Log in with your phone", [] { phoneCode = true; retro::PhoneStart(); });
        phone.enabled = !busy;
        rows.push_back(phone);
    }

    static const struct { int first; const char* name; } kGroups[] = {
        {PC_ACH_W1_TOWER, "World 1"}, {PC_ACH_W2_TOWER, "World 2"}, {PC_ACH_W3_TOWER, "World 3"}, {PC_ACH_W4_TOWER, "World 4"},
        {PC_ACH_W5_TOWER, "World 5"}, {PC_ACH_W6_TOWER, "World 6"}, {PC_ACH_W7_TOWER, "World 7"}, {PC_ACH_W8_TOWER, "World 8"},
        {PC_ACH_ALL_EXITS, "The whole game"}, {PC_ACH_RED_HOUSE, "Toad Houses"}, {PC_ACH_MEGA_METER, "In the levels"},
        {PC_ACH_BOWSER_FIRE, "Bosses"}, {PC_ACH_SECRET_2_1, "Secret rooms"}, {PC_ACH_BEACH, "Feats"}};
    const float room = (1208 - 16 - kAwardLeft - kAwardPoints - 14) * K;
    for (int i = 0; i < achievements::Count(); i++)
    {
        for (const auto& g : kGroups)
            if (g.first == i) rows.push_back(Make(Row::Heading, g.name));
        Row r = Make(Row::Award, achievements::Title(i), std::to_string(achievements::Get(i).points));
        r.award = i;
        r.on = achievements::Has(i);
        r.lines = Lines(kAwardText * K, achievements::Text(i), room);
        r.activate = [] {};
        rows.push_back(r);
    }
    return rows;
}

// A gold medal with a star, or the place for one.
void Medal(ImDrawList* dl, ImVec2 c, float r, bool earned)
{
    dl->AddCircleFilled(c, r, C(earned ? menu::kInk : menu::kLine, earned ? 1.0f : 0.8f), 40);
    dl->AddCircleFilled(c, r * 0.9f, C(earned ? menu::kWhite : menu::kRowValue), 40);
    if (earned) dl->AddCircleFilled(c, r * 0.8f, C(menu::kYellowLow), 40), dl->AddCircleFilled(ImVec2(c.x, c.y - r * 0.03f), r * 0.72f, C(menu::kYellow), 40);
    ImVec2 star[10];
    for (int i = 0; i < 10; i++)
    {
        const float a = -1.5708f + 0.62832f * i, d = r * (i % 2 ? 0.27f : 0.6f);
        star[i] = ImVec2(c.x + std::cos(a) * d, c.y + std::sin(a) * d + r * 0.03f);
    }
    const ImU32 color = C(earned ? menu::kWhite : menu::kLine, earned ? 1.0f : 0.8f);
    for (int i = 0; i < 5; i++) dl->AddTriangleFilled(star[(i * 2 + 9) % 10], star[i * 2], star[i * 2 + 1], color);
    ImVec2 inner[5];
    for (int i = 0; i < 5; i++) inner[i] = star[i * 2 + 1];
    dl->AddConvexPolyFilled(inner, 5, color);
}

// The characters that play in Mario's place: one or none.
std::vector<Row> ModRows(const Model& m)
{
    std::vector<Row> r = {Make(Row::Heading, "Characters")};
    if (m.characters.empty()) r.push_back(Make(Row::Info, "None yet"));
    for (const std::string& name : m.characters)
    {
        Row c = Make(Row::Switch, name);
        c.on = Get("game.player") == name;
        c.activate = [name, on = c.on] { Set("game.player", on ? "" : name, ""); };
        c.step = [name, on = c.on](int d) { if ((d > 0) != on) Set("game.player", d > 0 ? name : "", ""); };
        r.push_back(std::move(c));
    }
    return r;
}

std::vector<Row> Rows(const Model& m, double now)
{
    switch (tab)
    {
    case TabPrelaunch: return PrelaunchRows(m);
    case TabGame: return GameRows(m);
    case TabStates: return StateRows(m);
    case TabVideo: return VideoRows(m);
    case TabMods: return ModRows(m);
    case TabHud: return HudRows(m);
    case TabAudio: return AudioRows(m);
    case TabControls: return ControlRows(m, now);
    case TabAwards: return AwardRows(m);
    default: return QuitRows(m);
    }
}

// ---------------------------------------------------------------- the settings

bool Capturing() { return hotkeys::Capturing() || controls::Capturing(); }

void SwitchTab(int t)
{
    if (t != tab) pageSince = Clock();
    tab = t;
    quitAsked = 0;
    bringIntoView = true;
    if (hotkeys::Capturing()) hotkeys::CaptureCancel();
    if (controls::Capturing()) controls::CaptureCancel();
    grid.active = grid.carrying = false;
    typing = Field::None;
}

void StepTab(int d)
{
    int t = tab;
    do t = (t + d + TabCount) % TabCount;
    while (!Shows(t));
    SwitchTab(t);
}

const float kBarHeight = 46;
bool plateThere = false;            // (the open tab's: at once where it belongs, when the settings open)

// The tab bar: green with polka dots, the open tab on a white plate that slides to it.
void DrawTabs(ImDrawList* dl, const Model& m, ImVec2 size)
{
    const float bar = kBarHeight * K, x0 = size.x / 2 - 640 * K, x1 = size.x / 2 + 640 * K;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(size.x, bar), C(menu::kBar));
    dl->PushClipRect(ImVec2(0, 0), ImVec2(size.x, bar), true);
    int line = 0;
    for (float y = 5 * K; y < bar + 4 * K; y += 22 * K * 0.87f, line++)
        for (float x = std::fmod(size.x / 2, 22 * K) - 22 * K + (line % 2) * 11 * K; x < size.x + 4 * K; x += 22 * K)
            dl->AddCircleFilled(ImVec2(x, y), 3.6f * K, C(menu::kDot, 0.6f), 10);
    dl->PopClipRect();
    dl->AddRectFilled(ImVec2(0, bar), ImVec2(size.x, bar + 3 * K), C(menu::kWhite));

    SDL_GameController* pad = hintPad ? hintPad : m.pads.empty() ? nullptr : m.pads[0];
    const std::string left = usingPad ? hotkeys::ButtonName(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, pad) : "Q";
    const std::string right = usingPad ? hotkeys::ButtonName(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, pad) : "E";
    const float capH = 24 * K, capGap = 16 * K, pad_ = 15 * K, gap = 2 * K, ph = 32 * K;
    const float leftW = look::Cap(dl, ImVec2(), capH, left.c_str(), false), rightW = look::Cap(dl, ImVec2(), capH, right.c_str(), false);
    const float room = x1 - x0 - leftW - rightW - capGap * 2 - 24 * K;
    float px = 27 * K, wide = 0;
    for (;; px -= K)                    // (all of them on the bar: smaller words if need be)
    {
        wide = -gap;
        for (int i = 0; i < TabCount; i++)
            if (Shows(i)) wide += look::Measure(px, kTabNames[i]).x + pad_ * 2 + gap;
        if (wide <= room || px <= 16 * K) break;
    }
    float x = (x0 + x1 - wide) / 2;
    const float y = (bar - ph) / 2, capY = (bar - capH) / 2;
    const ImVec2 capA(x - capGap - leftW, capY), capB(x + wide + capGap, capY);
    look::Cap(dl, capA, capH, left.c_str());
    look::Cap(dl, capB, capH, right.c_str());
    const bool click = ImGui::GetIO().MouseClicked[0] && !Capturing();
    if (click && Over(capA, ImVec2(capA.x + leftW, capY + capH))) StepTab(-1);
    if (click && Over(capB, ImVec2(capB.x + rightW, capY + capH))) StepTab(1);

    // For the mouse only: a cross at the bar's end.
    if (!usingPad && cursorShown && !cursor)
    {
        const float r = 13 * K;
        const ImVec2 c(x1 - 27 * K, bar / 2);
        const bool over = Over(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r));
        if (over) dl->AddCircleFilled(c, r, C(menu::kWhite, 0.25f), 32);
        look::DrawIcon(dl, look::Close, c, 17 * K, C(menu::kWhite));
        if (over && click) nav[Back] = true, grid.active = grid.carrying = false;
    }

    float xs[TabCount] = {}, ws[TabCount] = {};
    for (int i = 0; i < TabCount; i++)
    {
        if (!Shows(i)) continue;
        xs[i] = x;
        ws[i] = look::Measure(px, kTabNames[i]).x + pad_ * 2;
        x += ws[i] + gap;
        if (click && Over(ImVec2(xs[i], y), ImVec2(xs[i] + ws[i], y + ph))) SwitchTab(i);
    }
    static float pillX = 0, pillW = 0, pillFor = 0;
    if (!plateThere || pillFor != size.x) pillX = xs[tab], pillW = ws[tab], pillFor = size.x, plateThere = true;
    pillX += (xs[tab] - pillX) * Ease();
    pillW += (ws[tab] - pillW) * Ease();
    dl->AddRectFilled(ImVec2(pillX, y), ImVec2(pillX + pillW, y + ph), C(menu::kWhite), ph / 2);
    for (int i = 0; i < TabCount; i++)
    {
        if (!Shows(i)) continue;
        if (i != tab && Over(ImVec2(xs[i], y), ImVec2(xs[i] + ws[i], y + ph)))
            dl->AddRectFilled(ImVec2(xs[i], y), ImVec2(xs[i] + ws[i], y + ph), C(menu::kWhite, 0.18f), ph / 2);
        const bool onPlate = i == tab && std::fabs(pillX - xs[i]) < ws[i] / 2;
        look::Text(dl, px, ImVec2(xs[i] + pad_, y + (ph - px) / 2), C(onPlate ? menu::kGreen : menu::kWhite), kTabNames[i]);
        if (i == tab && onTabs && cursor)
            dl->AddRectFilled(ImVec2(xs[i] + pad_, y + ph + 3 * K), ImVec2(xs[i] + ws[i] - pad_, y + ph + 7 * K), C(menu::kYellow), 2 * K);
    }
}

void Arrow(ImDrawList* dl, ImVec2 c, float s, int dir, ImU32 color)
{
    dl->AddTriangleFilled(ImVec2(c.x + dir * s, c.y), ImVec2(c.x - dir * s * 0.6f, c.y - s), ImVec2(c.x - dir * s * 0.6f, c.y + s), color);
}

void DrawSettings(ImDrawList* dl, const Model& m, ImVec2 size, double now)
{
    ImGuiIO& io = ImGui::GetIO();
    // Over the game: green, less of it at the right.
    dl->AddRectFilledMultiColor(ImVec2(0, 0), size, C(menu::kBackdrop, launcher ? 1.0f : 0.82f), C(menu::kBackdrop, launcher ? 0.85f : 0.49f),
                                C(menu::kBackdrop, launcher ? 0.85f : 0.49f), C(menu::kBackdrop, launcher ? 1.0f : 0.82f));
    if (nav[TabPrev]) StepTab(-1);
    if (nav[TabNext]) StepTab(1);
    const bool capturing = Capturing();
    if (onTabs && !capturing && (nav[Left] || nav[Right])) StepTab(nav[Left] ? -1 : 1);
    DrawTabs(dl, m, size);

    std::vector<Row> rows = Rows(m, now);
    int& cur = sel[tab];
    const auto selectable = [&](int i) { return i >= 0 && i < (int)rows.size() && rows[(size_t)i].Selectable(); };
    const auto next = [&](int from, int d) {
        for (int i = from + d; i >= 0 && i < (int)rows.size(); i += d)
            if (selectable(i)) return i;
        return -1;
    };
    if (!selectable(cur)) cur = std::max(0, next(-1, 1));
    const bool inGrid = tab == TabHud && grid.active;
    bool entered = false;               // (this press was used up by going to the page or the tabs)
    if (!capturing && !inGrid)
    {
        if (onTabs && (nav[Down] || nav[Accept]))
        {
            cur = std::max(0, next(-1, 1));
            onTabs = false;
            entered = bringIntoView = true;
        }
        else if (!onTabs && nav[Up])
        {
            const int to = next(cur, -1);
            if (to >= 0) cur = to;
            else onTabs = true;
            bringIntoView = true;
        }
        else if (!onTabs && nav[Down])
        {
            const int to = next(cur, 1);
            if (to >= 0) cur = to;
            bringIntoView = true;
        }
    }

    // The page slides in from the right.
    const float slide = std::pow(1.0f - (float)std::clamp((now - pageSince) / 0.16, 0.0, 1.0), 3.0f);
    shown = 1 - slide * 0.8f;
    const float px0 = size.x / 2 - 604 * K + slide * 40 * K, px1 = size.x / 2 + 604 * K + slide * 40 * K;
    const std::string problem = !onTabs && cur < (int)rows.size() ? rows[(size_t)cur].problem : "";
    const float py0 = (kBarHeight + 26) * K, py1 = size.y - (problem.empty() ? 36 : 70) * K;
    const bool beside = tab == TabStates || tab == TabHud;          // (a card beside the rows)
    const float gutter = 16 * K, x = px0 + gutter, w = (beside ? (px1 - px0) * 0.56f : px1 - px0) - gutter;
    const float h = 38 * K, gap = 7 * K, label = 25 * K, value = 23 * K, padX = 18 * K, round = 7 * K;
    const bool table = tab == TabControls;
    const float side = std::max(w * 0.36f, 150 * K), pair = w * 0.56f;      // the values' (with two of them: Binding)

    const auto high = [&](const Row& r) { return r.kind == Row::Award ? (38 + 22 * (float)r.lines.size()) * K : h; };
    const auto across = [&](const Row& r) { return r.kind == Row::Binding ? pair : r.kind == Row::Award ? kAwardPoints * K : side; };
    std::vector<float> ys;
    float y = 0;
    for (size_t i = 0; i < rows.size(); i++)
    {
        const bool heading = rows[i].kind == Row::Heading;
        if (heading && i) y += 15 * K;
        ys.push_back(y);
        y += (heading ? label : high(rows[i])) + gap;
    }
    const float total = y - gap, page = py1 - py0;
    float& scroll = scrollY[tab];
    static float scrollTo[TabCount] = {};
    float& want = scrollTo[tab];
    if (bringIntoView && !rows.empty())
    {
        const bool first = next(cur, -1) < 0;
        const float top = first ? 0 : ys[(size_t)cur] - (cur > 0 && rows[(size_t)cur - 1].kind == Row::Heading ? label + gap : 0) - 4 * K;
        const float bottom = ys[(size_t)cur] + high(rows[(size_t)cur]) + 4 * K;
        if (bottom - want > page) want = bottom - page;
        if (top < want) want = top;
    }
    bringIntoView = false;
    if (io.MouseWheel != 0 && Over(ImVec2(px0, py0), ImVec2(px0 + gutter + w, py1))) want -= io.MouseWheel * (h + gap) * 2;
    want = std::clamp(want, 0.0f, std::max(0.0f, total - page));
    scroll += (want - scroll) * (slide > 0.9f ? 1.0f : Ease());
    if (std::fabs(want - scroll) < 0.5f) scroll = want;

    dl->PushClipRect(ImVec2(px0, py0 - 4 * K), ImVec2(px0 + gutter + w + 8 * K, py1 + 4 * K), true);
    const auto top = [&](size_t i) { return std::floor(py0 + ys[i] - scroll); };
    // The mouse: the row under it is the one selected.
    const bool moved = io.MouseDelta.x != 0 || io.MouseDelta.y != 0, inside = Over(ImVec2(px0, py0), ImVec2(px0 + gutter + w, py1));
    int hovered = -1;
    for (size_t i = 0; i < rows.size(); i++)
        if (inside && !capturing && rows[i].Selectable() && Over(ImVec2(x, top(i)), ImVec2(x + w, top(i) + high(rows[i])))) hovered = (int)i;
    const bool click = io.MouseClicked[0] && !usingPad;
    if (hovered >= 0 && (moved || click) && !grid.carrying)
    {
        cur = hovered;
        onTabs = false;
        cursor = false;
        if (!click || tab != TabHud) grid.active = false;
        if (rows[(size_t)cur].kind == Row::Binding) bindingColumn = io.MousePos.x >= x + w - pair / 2;
    }
    const bool lit = !onTabs && !inGrid && selectable(cur);

    // Under the words: the rows, then the selection, which eases from row to row.
    for (size_t i = 0; i < rows.size(); i++)
    {
        const Row& r = rows[i];
        const ImVec2 a(x, top(i)), b(x + w, a.y + high(r));
        if (r.kind == Row::Heading || b.y < py0 || a.y > py1) continue;
        const float dim = r.enabled ? 1.0f : 0.45f, vx = b.x - across(r);
        dl->AddRectFilled(a, b, C((int)i == hovered && !(lit && (int)i == cur) ? menu::kRowHot : menu::kRow, dim), round);
        dl->AddRectFilled(ImVec2(vx, a.y), b, C(menu::kRowValue, dim), round, ImDrawFlags_RoundCornersRight);
        dl->AddLine(ImVec2(vx, a.y + 1), ImVec2(vx, b.y - 1), C(menu::kLine, 0.8f * dim), std::max(1.0f, K));
        if (r.kind == Row::Binding) dl->AddLine(ImVec2(vx + pair / 2, a.y + 1), ImVec2(vx + pair / 2, b.y - 1), C(menu::kLine, 0.8f * dim), std::max(1.0f, K));
        dl->AddRect(a, b, C(menu::kLine, dim), round, 0, std::max(1.0f, 1.3f * K));
    }
    static float litY = 0, litH = 0, litShown = 0;
    static int litTab = -1;
    if (lit)
    {
        const float tall = high(rows[(size_t)cur]);
        if (litTab != tab || litShown < 0.02f) litY = ys[(size_t)cur], litH = tall;
        litTab = tab;
        litY += (ys[(size_t)cur] - litY) * Ease();
        litH += (tall - litH) * Ease();
    }
    else if (litTab != tab) litShown = 0;
    litShown += ((lit ? 1.0f : 0.0f) - litShown) * Ease();
    if (litShown > 0.02f && cur < (int)rows.size())
    {
        const bool two = rows[(size_t)cur].kind == Row::Binding;
        const float ly = std::floor(py0 + litY - scroll), all = across(rows[(size_t)cur]), one = two ? pair / 2 : all;
        const float vx = x + w - all, plateX = two ? vx + bindingColumn * one : vx;
        dl->AddRectFilled(ImVec2(x, ly), ImVec2(vx, ly + litH), C(menu::kGreen, litShown), round, ImDrawFlags_RoundCornersLeft);
        const float pop = 1 + 0.07f * std::pow(1.0f - (float)std::clamp((now - changedAt) / 0.14, 0.0, 1.0), 2.0f);
        const ImVec2 c(plateX + one / 2, ly + litH / 2), half(one / 2 * pop + K, litH / 2 * pop + K);
        Plate(dl, ImVec2(c.x - half.x, c.y - half.y), ImVec2(c.x + half.x, c.y + half.y), round, litShown);
    }

    // The words.
    const Row* pressed = nullptr;
    int step = 0;
    for (size_t i = 0; i < rows.size(); i++)
    {
        const Row& r = rows[i];
        const float ry = top(i);
        const ImVec2 b(x + w, ry + high(r));
        if (b.y < py0 || ry > py1) continue;
        if (r.kind == Row::Heading)
        {
            look::Text(dl, label, ImVec2(x + 4 * K, ry), C(menu::kYellow), r.label.c_str());
            float end = b.x;
            if (!r.value2.empty())      // (over the two values of the rows under it: Row::Binding)
            {
                end = b.x - pair - 14 * K;
                const float cpx = 21 * K;
                for (int c = 0; c < 2; c++)
                {
                    const char* name = c ? r.value2.c_str() : r.value.c_str();
                    look::Text(dl, cpx, ImVec2(b.x - pair * (0.75f - 0.5f * c) - look::Measure(cpx, name).x / 2, ry + (label - cpx) / 2), C(menu::kYellow), name);
                }
            }
            const float from = x + 18 * K + look::Measure(label, r.label.c_str()).x, ly = ry + label * 0.55f;
            if (from < end) dl->AddLine(ImVec2(from, ly), ImVec2(end, ly), C(menu::kLine, 0.7f), std::max(1.0f, 1.2f * K));
            continue;
        }
        const bool here = lit && (int)i == cur;
        const float dim = r.enabled ? 1.0f : 0.45f, cy = (ry + b.y) / 2, sw = across(r), vx = b.x - sw;
        if (r.kind == Row::Award)
        {
            Medal(dl, ImVec2(x + kAwardLeft * K / 2, cy), 20 * K, r.on);
            const float tx = x + kAwardLeft * K, room = vx - tx - 12 * K, small = kAwardText * K;
            float ty = ry + 5 * K;
            look::Text(dl, label, ImVec2(tx, ty), C(r.on ? menu::kYellow : menu::kWhite), look::Fit(label, r.label, room).c_str());
            ty += label + 2 * K;
            for (const std::string& line : r.lines) look::Text(dl, small, ImVec2(tx, ty), C(here ? menu::kWhite : menu::kDim), line.c_str()), ty += 22 * K;
            look::Text(dl, label, ImVec2(vx + (sw - look::Measure(label, r.value.c_str()).x) / 2, cy - label / 2), C(here ? menu::kInk : r.on ? menu::kYellow : menu::kWhite), r.value.c_str());
            continue;
        }
        if (here) dl->AddCircleFilled(ImVec2(x + 10 * K, cy), 4 * K, C(menu::kYellow, dim), 12);
        look::Text(dl, label, ImVec2(x + padX, cy - label / 2), C(menu::kWhite, dim), look::Fit(label, r.label, vx - x - padX - 12 * K).c_str());
        const ImU32 vc = here ? C(menu::kInk, dim) : C(r.changed ? menu::kYellow : menu::kWhite, dim);
        const auto middle = [&](const std::string& text, float at, float room, ImU32 color) {
            const std::string t = look::Fit(value, text, room);
            look::Text(dl, value, ImVec2(at - look::Measure(value, t.c_str()).x / 2, cy - value / 2), color, t.c_str());
        };
        const ImU32 arrow = here ? C(menu::kInk, dim) : C(menu::kWhite, 0.8f * dim);
        switch (r.kind)
        {
        case Row::Switch:
            for (int s = 0; s < 2; s++)
            {
                const ImVec2 sa(vx + sw * 0.5f * s + 4 * K, ry + 4 * K), sb(vx + sw * 0.5f * (s + 1) - 4 * K, b.y - 4 * K);
                const bool chosen = r.on == (s == 1);
                if (chosen) dl->AddRectFilled(sa, sb, C(here ? menu::kGreen : menu::kGreenDark, dim), 5 * K);
                middle(s ? "On" : "Off", (sa.x + sb.x) / 2, sb.x - sa.x, chosen ? C(menu::kWhite, dim) : here ? C(menu::kInk, 0.55f * dim) : C(menu::kDim, dim));
            }
            break;
        case Row::Choice:
            Arrow(dl, ImVec2(vx + 14 * K, cy), 6 * K, -1, arrow);
            Arrow(dl, ImVec2(b.x - 14 * K, cy), 6 * K, 1, arrow);
            middle(r.value, vx + sw / 2, sw - 52 * K, vc);
            break;
        case Row::Text:
        {
            if (r.waiting) dl->AddRectFilled(ImVec2(vx + 4 * K, ry + 4 * K), ImVec2(b.x - 4 * K, b.y - 4 * K), C(menu::kGreen), 5 * K);
            std::string text = r.value;             // (its end shows)
            while (!text.empty() && look::Measure(value, text.c_str()).x > sw - 36 * K) text.erase(0, 1);
            const float tw = look::Measure(value, text.c_str()).x, tx = vx + (sw - tw) / 2;
            look::Text(dl, value, ImVec2(tx, cy - value / 2), r.waiting ? C(menu::kWhite) : vc, text.c_str());
            if (r.waiting && std::fmod(now, 1.0) < 0.6) dl->AddRectFilled(ImVec2(tx + tw + 2 * K, cy - 11 * K), ImVec2(tx + tw + 4 * K, cy + 11 * K), C(menu::kYellow));
            break;
        }
        case Row::Binding:
            for (int c = 0; c < 2; c++)
            {
                const float at = vx + sw * (0.25f + 0.5f * c);
                const bool chosen = here && bindingColumn == c, waits = r.waiting && controls::CapturingKey() == (c == 1);
                if (waits) dl->AddRectFilled(ImVec2(at - sw / 4 + 4 * K, ry + 4 * K), ImVec2(at + sw / 4 - 4 * K, b.y - 4 * K), C(menu::kGreen), 5 * K);
                middle(c ? r.value2 : r.value, at, sw / 2 - 20 * K, C(waits ? menu::kWhite : chosen ? menu::kInk : menu::kWhite, dim));
            }
            break;
        default:
            if (!r.value.empty()) middle(r.value, vx + sw / 2, sw - 30 * K, here ? vc : C(menu::kDim, dim));
            else if (r.kind == Row::Button) Arrow(dl, ImVec2(b.x - 14 * K, cy), 6 * K, 1, arrow);
            break;
        }
        // A click: on the value's side its arrow or its half there.
        if (click && (int)i == hovered && r.enabled)
        {
            pressed = &r;
            const float at = io.MousePos.x - vx;
            if (r.kind == Row::Choice && at >= 0) step = at < sw * 0.33f ? -1 : 1;
            if (r.kind == Row::Switch && at >= 0) step = at < sw * 0.5f ? -1 : 1;
        }
    }
    dl->PopClipRect();
    // The scroll bar, at the rows' left.
    if (total > page + 1)
    {
        const float t0 = py0 + 4 * K, len = page - 8 * K, vis = page / total, at = t0 + len * (1 - vis) * scroll / (total - page);
        dl->AddRectFilled(ImVec2(px0 + 4 * K, t0), ImVec2(px0 + 7 * K, t0 + len), C(menu::kLine, 0.5f), 2 * K);
        dl->AddRectFilled(ImVec2(px0 + 4 * K, at), ImVec2(px0 + 7 * K, at + len * vis), C(menu::kYellow), 2 * K);
    }
    if (!problem.empty())
        look::Text(dl, 21 * K, ImVec2(x + 4 * K, py1 + 14 * K), C(menu::kYellow), look::Fit(21 * K, problem, px1 - x - 8 * K).c_str());

    // The card beside the rows: where the HUD's pieces are, or the save state in the slot.
    const ImVec2 ca(px0 + gutter + w + 26 * K, py0 + 32 * K), cb(px1, py1);
    const float cp = 22 * K;
    if (tab == TabHud) DrawHudGrid(dl, ImVec2(ca.x + cp, Card(dl, ca, cb)), ImVec2(cb.x - cp, cb.y - cp));
    if (tab == TabStates)
    {
        const SlotView& v = slots[SlotNow()];
        float cy = Card(dl, ca, cb);
        const float cw = cb.x - ca.x - 2 * cp;
        const std::string name = v.info.used ? v.info.when : "Empty";
        look::Text(dl, 28 * K, ImVec2(ca.x + cp, cy), C(menu::kWhite), look::Fit(28 * K, name, cw).c_str());
        cy += 40 * K;
        if (v.tex && v.info.thumbH)
        {
            const float aspect = (float)v.info.thumbW / v.info.thumbH;
            float iw = cw, ih = iw / aspect;
            if (ih > cb.y - cy - 90 * K) ih = cb.y - cy - 90 * K, iw = ih * aspect;
            const ImVec2 ia(ca.x + cp + (cw - iw) / 2, cy), ib(ia.x + iw, ia.y + ih);
            dl->AddImage((ImTextureID)(intptr_t)v.tex, ia, ib, ImVec2(0, 0), ImVec2(1, 1), C(0xFFFFFF));
            dl->AddRect(ia, ib, C(menu::kLine), 0, 0, std::max(1.0f, 1.3f * K));
            cy = ib.y + 14 * K;
        }
        if (v.info.used)
            for (std::string s : {v.info.where, v.info.version})
                if (!s.empty())
                {
                    if (s[0] >= 'a' && s[0] <= 'z' && s != v.info.version) s[0] = (char)(s[0] - 'a' + 'A');
                    look::Text(dl, 21 * K, ImVec2(ca.x + cp, cy), C(menu::kWhite, 0.92f), look::Fit(21 * K, s, cw).c_str());
                    cy += 27 * K;
                }
    }
    shown = 1.0f;

    // What was chosen.
    if (!pressed && lit && !capturing && !entered && rows[(size_t)cur].enabled)
    {
        const Row& r = rows[(size_t)cur];
        if (nav[Accept]) pressed = &r;
        else if ((nav[Left] || nav[Right]) && r.step) pressed = &r, step = nav[Left] ? -1 : 1;
    }
    if (pressed)
    {
        if (step && pressed->step) pressed->step(step);
        else if (pressed->activate) pressed->activate();
        if (pressed->kind == Row::Switch || pressed->kind == Row::Choice) changedAt = now;
        if (tab == TabQuit && pressed->kind == Row::Button) sel[tab] = 1;
    }
    if (nav[Back] && !inGrid)
    {
        if (hotkeys::Capturing()) hotkeys::CaptureCancel();
        else if (controls::Capturing()) controls::CaptureCancel();
        else if (quitAsked) quitAsked = 0;
        else if (launcher) screen = Screen::Start;
        else requests.push_back({Act::Resume});
    }
}

// ---------------------------------------------------------------- the start screen

enum Item { ItemPlay, ItemFiles, ItemMods, ItemHd, ItemUpdate, ItemDiscord, ItemCoffee, ItemSettings, ItemQuit, ItemInstall, ItemRom, ItemDeluxe, ItemWii, ItemWiiTextures, ItemFolder, ItemBack, ItemAdd, ItemCharacter };  // (the last: the first of them)
int item = ItemPlay;                // where the controller or the keyboard is
bool itemClicked = false;           // the mouse's button went down on it

// Whether it is pressed; hot: the mouse is over it, or the cursor on it.
bool Pressable(int id, ImVec2 a, ImVec2 b, bool& hot)
{
    const bool over = Over(a, b);
    if (over && ImGui::GetIO().MouseClicked[0]) item = id, itemClicked = true;
    hot = over || (cursor && item == id);
    if (over && itemClicked && item == id && ImGui::GetIO().MouseReleased[0]) return true;
    return item == id && nav[Accept];
}

void Ring(ImDrawList* dl, int id, ImVec2 a, ImVec2 b, float round)
{
    if (!cursor || item != id) return;
    const float g = 3 * S;
    dl->AddRect(ImVec2(a.x - g, a.y - g), ImVec2(b.x + g, b.y + g), C(start::kGold), round + g, 0, std::max(1.5f, 2 * S));
}

enum class Kind { Primary, Secondary, Ghost };

bool DrawButton(ImDrawList* dl, int id, const char* label, ImVec2 a, ImVec2 size, Kind kind, look::Icon icon, float px)
{
    const ImVec2 b(a.x + size.x, a.y + size.y);
    bool hot = false;
    const bool hit = Pressable(id, a, b, hot);
    const float round = std::min(10 * S, size.y / 2);
    int color = start::kText;
    if (kind == Kind::Primary) dl->AddRectFilled(a, b, C(hot ? start::kAccentHigh : start::kAccent), round), color = 0xFFFFFF;
    else if (kind == Kind::Secondary)
    {
        dl->AddRectFilled(a, b, C(hot ? start::kSurfaceHigh : start::kSurface), round);
        dl->AddRect(a, b, C(hot ? 0x545963 : start::kBorder), round, 0, std::max(1.0f, S));
    }
    else
    {
        if (hot) dl->AddRectFilled(a, b, C(start::kSurfaceHigh), round);
        else color = start::kTextDim;
    }
    Ring(dl, id, a, b, round);
    const ImVec2 z = look::Measure(look::SemiBold, px, label);
    const float iw = icon == look::None ? 0 : px * 1.05f, gap = icon == look::None ? 0 : px * 0.5f;
    const float x = (a.x + b.x - z.x - iw - gap) / 2, y = (a.y + b.y) / 2;
    look::DrawIcon(dl, icon, ImVec2(x + iw / 2, y), iw, C(color));
    look::Text(dl, look::SemiBold, px, ImVec2(x + iw + gap, y - z.y / 2), C(color), label);
    return hit;
}

// A round one with an icon; its name comes under it with the cursor.
bool DrawRound(ImDrawList* dl, int id, look::Icon icon, ImVec2 a, float size, const char* name, float right)
{
    const ImVec2 b(a.x + size, a.y + size), c(a.x + size / 2, a.y + size / 2);
    bool hot = false;
    const bool hit = Pressable(id, a, b, hot);
    dl->AddCircleFilled(c, size / 2, C(hot ? start::kSurfaceHigh : start::kSurface), 48);
    if (cursor && item == id) dl->AddCircle(c, size / 2 + 3 * S, C(start::kGold), 48, std::max(1.5f, 2 * S));
    look::DrawIcon(dl, icon, c, size * 0.46f, C(hot ? start::kText : start::kTextDim));
    if (hot)
    {
        const float px = 12.5f * S;
        const ImVec2 z = look::Measure(look::SemiBold, px, name);
        ImVec2 ta(c.x - z.x / 2 - 8 * S, b.y + 8 * S);
        const float w = z.x + 16 * S;
        ta.x = std::min(ta.x, right - 8 * S - w);
        const ImVec2 tb(ta.x + w, ta.y + z.y + 8 * S);
        dl->AddRectFilled(ta, tb, C(start::kSurfaceHigh), 6 * S);
        dl->AddRect(ta, tb, C(start::kBorder), 6 * S, 0, std::max(1.0f, S));
        look::Text(dl, look::SemiBold, px, ImVec2(ta.x + 8 * S, ta.y + 4 * S), C(start::kText), name);
    }
    return hit;
}

// How far something is.
void Bar(ImDrawList* dl, ImVec2 a, float w, float part)
{
    const float h = 5 * S;
    dl->AddRectFilled(a, ImVec2(a.x + w, a.y + h), C(start::kSurfaceHigh), h / 2);
    if (part > 0) dl->AddRectFilled(a, ImVec2(a.x + std::max(h, w * std::min(part, 1.0f)), a.y + h), C(start::kGold), h / 2);
}

const float kIconEdge = 0.098f;       // (free around the icon)

void DrawBrand(ImDrawList* dl)
{
    const float x = 28 * S, y = 21 * S, z = 30 * S, px = 17 * S;
    const float e = z * kIconEdge;
    dl->AddImage(look::ProgramIcon(), ImVec2(x + e, y + e), ImVec2(x + z - e, y + z - e));
    look::Text(dl, look::Bold, px, ImVec2(x + z + 10 * S, y + (z - px) / 2), C(start::kText), "Replumbed");
}

// ---------------------------------------------------------------- choosing a file or a folder

// Folder by folder, so that it works with a controller and over a game's full screen: for the DS's game (its .nds file), a character or the
// folder that Deluxe's or the Wii game's files or its textures are in, which is marked where it is seen.
namespace fs = std::filesystem;

enum class Pick { Rom, Deluxe, Wii, WiiTextures, Character };
struct
{
    const char* title;
    hd::Finder files;                       // what is in the folder that is looked for
    Act use;
    Item item;                              // on the page with the files
} const kPicks[] = {{"New Super Mario Bros. (USA)", nullptr, Act::UseRom, ItemRom}, {"New Super Mario Bros. U Deluxe", hd::GameFiles, Act::UseDeluxe, ItemDeluxe},
                    {"New Super Mario Bros. Wii", hd::WiiFiles, Act::UseWii, ItemWii},
                    {"New Super Mario Bros. Wii: HD textures", hd::WiiTextures, Act::UseWiiTextures, ItemWiiTextures},
                    {"Characters", nullptr, Act::AddCharacter, ItemAdd}};

struct Browser
{
    struct Entry
    {
        std::string name;
        fs::path path;
        bool folder, good;                  // good: what is looked for
    };
    Pick what = Pick::Rom;
    Screen from = Screen::Start;
    fs::path at;                            // (empty: the drives and other places to start from)
    std::vector<Entry> entries;             // the first one leads up, if there is one
    int chosen = 0;
    float scroll = 0;
    double since = 0;
    bool canMake = false;                   // (characters from other files)
};
Browser browser;
std::string characterFrom;                  // the file the last one was made from

std::string Lower(std::string s)
{
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

fs::path Home()
{
#ifdef _WIN32
    const wchar_t* home = _wgetenv(L"USERPROFILE");
#else
    const char* home = getenv("HOME");
#endif
    return home ? fs::path(home) : fs::path();
}

// The folder's list, with the cursor on what the last one was (going up) or at the top.
void Enter(const fs::path& to, const fs::path& on = {})
{
    std::error_code e;
    std::vector<Browser::Entry> list;
    const auto add = [&](const fs::path& p, std::string name) {
        if (fs::is_directory(p, e)) list.push_back({std::move(name), p, true, kPicks[(int)browser.what].files && !kPicks[(int)browser.what].files(p.u8string()).empty()});
    };
    browser.at = to;
    browser.scroll = 0;
    browser.chosen = 0;
    if (to.empty())
    {
        if (!Home().empty()) add(Home(), Home().filename().u8string());
#ifdef _WIN32
        const DWORD drives = GetLogicalDrives();
        for (int i = 0; i < 26; i++)
            if (drives >> i & 1) add(fs::path(std::string(1, (char)('A' + i)) + ":\\"), std::string(1, (char)('A' + i)) + ":");
#else
        for (const char* place : {"/run/media", "/media", "/mnt"})      // (memory cards and other disks)
            for (const auto& d : fs::directory_iterator(place, fs::directory_options::skip_permission_denied, e))
            {
                if (d.path().filename() != Home().filename()) add(d.path(), d.path().filename().u8string());
                else                                                    // (.../the user's name/the disk)
                    for (const auto& p : fs::directory_iterator(d.path(), fs::directory_options::skip_permission_denied, e))
                        add(p.path(), p.path().filename().u8string());
            }
        add("/", "/");
#endif
        browser.entries = std::move(list);
        return;
    }
    for (const auto& d : fs::directory_iterator(to, fs::directory_options::skip_permission_denied, e))
    {
        const std::string name = d.path().filename().u8string();
        if (name.empty() || name[0] == '.' || name[0] == '$') continue;
#ifdef _WIN32
        if (const DWORD kind = GetFileAttributesW(d.path().c_str()); kind != INVALID_FILE_ATTRIBUTES && kind & FILE_ATTRIBUTE_HIDDEN) continue;
#endif
        if (d.is_directory(e)) add(d.path(), name);
        const std::string kind = Lower(d.path().extension().u8string());
        if (browser.what == Pick::Rom ? kind == ".nds" : browser.what == Pick::Character && hd::IsCharacter(name) && (browser.canMake || kind == ".nsmbcharacter"))
            list.push_back({name, d.path(), false, true});
    }
    // (a disc's tracks: the file that names them is enough)
    const auto is = [](const Browser::Entry& n, const char* kind) { return !n.folder && Lower(n.path.extension().u8string()) == kind; };
    if (std::any_of(list.begin(), list.end(), [&](const Browser::Entry& n) { return is(n, ".cue"); }))
        list.erase(std::remove_if(list.begin(), list.end(), [&](const Browser::Entry& n) { return is(n, ".bin"); }), list.end());
    std::sort(list.begin(), list.end(), [](const Browser::Entry& a, const Browser::Entry& b) {
        return a.folder != b.folder ? a.folder : Lower(a.name) < Lower(b.name);
    });
    const fs::path up = to == to.root_path() ? fs::path() : to.parent_path();
    list.insert(list.begin(), {"..", up, true, false});
    browser.entries = std::move(list);
    for (size_t i = 1; i < browser.entries.size(); i++)
        if (browser.entries[i].path == on) browser.chosen = (int)i;
    if (on.empty() && browser.entries.size() > 1) browser.chosen = 1;
}

void Browse(const Model& m, Pick what)
{
    browser.what = what;
    browser.from = screen;
    browser.since = Clock();
    screen = Screen::Browse;
    std::error_code e;
    browser.canMake = m.canMakeHd;
    const std::string& had = what == Pick::Character ? characterFrom : what == Pick::Rom ? m.romPath : what == Pick::Deluxe ? m.deluxe : what == Pick::Wii ? m.wii : m.wiiTextures;
    std::string there = had;
    if (had.empty() && what == Pick::WiiTextures) there = hd::DolphinsTextures();
    if (there.empty() && kPicks[(int)what].files) there = hd::Nearby(m.programDir, kPicks[(int)what].files);
    fs::path on = fs::u8path(there);
    if (on.empty() || !fs::exists(on, e)) on.clear();
    Enter(on.empty() ? Home() : on.parent_path(), on);
}

void DrawBrowser(ImDrawList* dl, const Model& m, ImVec2 size)
{
    DrawBrand(dl);
    const float bz = 36 * S;
    const auto leave = [&] {
        screen = browser.from;
        item = browser.from != Screen::Start ? kPicks[(int)browser.what].item : browser.what == Pick::Rom ? ItemPlay : ItemHd;
    };
    item = ItemBack;
    const bool accept = nav[Accept];
    nav[Accept] = false;                    // (it is the list's)
    const bool had = cursor;
    cursor = false;
    const bool back = DrawRound(dl, ItemBack, look::Back, ImVec2(size.x - 28 * S - bz, 18 * S), bz, "Back", size.x);
    cursor = had;
    if (back || nav[Back]) return leave();

    const float w = std::min(size.x - 112 * S, 820 * S), x = (size.x - w) / 2, top = 164 * S, row = 44 * S;
    look::Text(dl, look::Bold, 26 * S, ImVec2(x, 84 * S), C(start::kText), kPicks[(int)browser.what].title);
    look::Text(dl, look::Regular, 13 * S, ImVec2(x, 124 * S), C(start::kTextDim),
               look::Fit(look::Regular, 13 * S, browser.at.empty() ? std::string() : browser.at.u8string(), w).c_str());
    const int count = (int)browser.entries.size(), fit = std::max(1, (int)((size.y - 40 * S - top) / row));
    int& chosen = browser.chosen;
    if (nav[Up]) chosen = std::max(0, chosen - 1);
    if (nav[Down]) chosen = std::min(count - 1, chosen + 1);
    if (nav[TabPrev]) chosen = std::max(0, chosen - fit);
    if (nav[TabNext]) chosen = std::min(count - 1, chosen + fit);
    const float most = (float)std::max(0, count - fit);
    const float wheel = ImGui::GetIO().MouseWheel;
    static float want = 0;
    if (wheel != 0) want = std::clamp(want - wheel * 3, 0.0f, most);
    else if (cursor || browser.scroll == 0) want = std::clamp(want, (float)std::max(0, chosen - fit + 1), (float)chosen);
    want = std::clamp(want, 0.0f, most);
    browser.scroll += (want - browser.scroll) * (std::fabs(want - browser.scroll) > (float)fit ? 1.0f : Ease());
    if (std::fabs(want - browser.scroll) < 0.01f) browser.scroll = want;

    const ImVec2 a(x, top), b(x + w, top + fit * row);
    dl->AddRectFilled(a, b, C(start::kSurface), 10 * S);
    dl->AddRect(a, b, C(start::kBorder), 10 * S, 0, std::max(1.0f, S));
    dl->PushClipRect(ImVec2(a.x - 8 * S, a.y), ImVec2(b.x + 8 * S, b.y), true);
    int picked = accept ? chosen : -1;
    for (int i = std::max(0, (int)browser.scroll - 1); i < std::min(count, (int)browser.scroll + fit + 2); i++)
    {
        const Browser::Entry& n = browser.entries[i];
        const ImVec2 p(x + 6 * S, top + (i - browser.scroll) * row + 3 * S), q(x + w - 6 * S, p.y + row - 6 * S);
        const bool over = Over(p, q) && Over(a, b), on = over || (cursor && i == chosen);
        if (over && ImGui::GetIO().MouseClicked[0]) picked = chosen = i;
        if (on) dl->AddRectFilled(p, q, C(start::kSurfaceHigh), 7 * S);
        if (cursor && i == chosen) dl->AddRect(p, q, C(start::kGold), 7 * S, 0, std::max(1.5f, 2 * S));
        const float iz = 20 * S, cy = (p.y + q.y) / 2, px = 15 * S;
        look::DrawIcon(dl, i == 0 && n.name == ".." ? look::Back : n.folder && !n.good ? look::Folder : look::Box, ImVec2(p.x + 14 * S + iz / 2, cy), iz,
                       C(n.good ? start::kGold : start::kTextDim));
        look::Text(dl, n.good ? look::SemiBold : look::Regular, px, ImVec2(p.x + 28 * S + iz, cy - px * 0.6f), C(on || n.good ? start::kText : start::kTextDim),
                   look::Fit(n.good ? look::SemiBold : look::Regular, px, n.name, w - 90 * S - iz).c_str());
    }
    dl->PopClipRect();
    if (most > 0)
    {
        const float h = b.y - a.y - 16 * S, t = std::max(24 * S, h * fit / count), y = a.y + 8 * S + (h - t) * (browser.scroll / most);
        dl->AddRectFilled(ImVec2(b.x + 7 * S, y), ImVec2(b.x + 11 * S, y + t), C(start::kBorder), 2 * S);
    }
    if (nav[Left] && !browser.at.empty()) picked = 0;
    if (picked < 0 || picked >= count) return;
    const Browser::Entry n = browser.entries[picked];
    if (n.good)
    {
        requests.push_back({kPicks[(int)browser.what].use, 0, n.path.u8string()});
        if (browser.what == Pick::Character) characterFrom = n.path.u8string();
        leave();
    }
    else want = 0, Enter(n.path, picked == 0 && n.name == ".." ? browser.at : fs::path());
}

void DrawStart(ImDrawList* dl, const Model& m, ImVec2 size)
{
    const bool game = !m.romPath.empty() && m.romProblem.empty();
    // The HD graphics: a way to them until there are some.
    const bool offerHd = game && m.canMakeHd && !m.hdMade && m.hdProgress < 0;
    const bool newer = m.update.state != update::State::None;
    if ((item == ItemHd && !offerHd) || (item == ItemMods && !game) || (item == ItemUpdate && !newer)) item = ItemPlay;
    // Where each direction leads.
    static const struct { int from; Nav way; int to; } kWays[] = {
        {ItemPlay, Up, ItemSettings}, {ItemPlay, Down, ItemFiles}, {ItemFiles, Up, ItemPlay},
        {ItemCoffee, Right, ItemSettings}, {ItemSettings, Left, ItemCoffee}, {ItemSettings, Right, ItemQuit}, {ItemQuit, Left, ItemSettings},
        {ItemCoffee, Left, ItemDiscord}, {ItemDiscord, Right, ItemCoffee}, {ItemDiscord, Left, ItemUpdate}, {ItemUpdate, Right, ItemDiscord}, {ItemDiscord, Down, ItemPlay},
        {ItemUpdate, Down, ItemPlay}, {ItemCoffee, Down, ItemPlay}, {ItemSettings, Down, ItemPlay}, {ItemQuit, Down, ItemPlay},
        {ItemFiles, Right, ItemMods}, {ItemMods, Left, ItemFiles}, {ItemMods, Up, ItemPlay}, {ItemMods, Right, ItemHd}, {ItemHd, Left, ItemMods}, {ItemHd, Up, ItemPlay}};
    if (item > ItemQuit) item = ItemPlay;
    for (const auto& w : kWays)
        if (item == w.from && nav[w.way] && (w.to != ItemHd || offerHd) && (w.to != ItemMods || game) && (w.to != ItemUpdate || newer)) { item = w.to; break; }

    const float hero = 168 * S, title = 30 * S, sub = 15 * S, bw = 240 * S, bh = 52 * S;
    const float total = hero + 30 * S + title * 1.25f + 10 * S + sub + 30 * S + bh + 14 * S + 30 * S;
    const float top = 70 * S, bottom = size.y - 44 * S, cx = size.x / 2;
    float y = top + std::max(0.0f, (bottom - top - total) / 2);
    const float glow = hero * 1.7f;
    dl->AddImage(look::Glow(), ImVec2(cx - glow, y + hero / 2 - glow), ImVec2(cx + glow, y + hero / 2 + glow));
    DrawBrand(dl);
    const float e = hero * kIconEdge;
    const ImVec2 ia(std::floor(cx - hero / 2 + e), std::floor(y + e));
    dl->AddImage(look::ProgramIcon(), ia, ImVec2(ia.x + hero - 2 * e, ia.y + hero - 2 * e));
    y += hero + 30 * S;
    look::TextCentered(dl, look::Bold, title, cx, y, C(start::kText), "New Super Mario Bros.");
    y += title * 1.25f + 10 * S;
    look::TextCentered(dl, look::Regular, sub, cx, y, C(start::kTextDim),
                       game ? "Running from your own copy (Nintendo DS, USA)." : "Your own copy of the game is needed (Nintendo DS, USA): its .nds file.");
    y += sub + 30 * S;
    if (DrawButton(dl, ItemPlay, game ? "Play" : "Choose the game", ImVec2(cx - bw / 2, y), ImVec2(bw, bh), Kind::Primary, game ? look::Play : look::Folder, 17 * S))
    {
        if (game) requests.push_back({Act::Play});
        else return Browse(m, Pick::Rom);
    }
    y += bh + 12 * S;
    struct Way { Item item; const char* name; look::Icon icon; bool there; };
    const Way ways[] = {{ItemFiles, "Game files", look::Folder, true}, {ItemMods, "Mods", look::Star, game}, {ItemHd, "HD graphics", look::Box, offerHd}};
    const auto wide = [&](const Way& w) { return look::Measure(look::SemiBold, 13.5f * S, w.name).x + 48 * S; };
    float x = cx + 6 * S;
    for (const Way& w : ways)
        if (w.there) x -= (wide(w) + 12 * S) / 2;
    for (const Way& w : ways)
    {
        if (!w.there) continue;
        if (DrawButton(dl, w.item, w.name, ImVec2(x, y), ImVec2(wide(w), 30 * S), Kind::Ghost, w.icon, 13.5f * S))
        {
            if (w.item == ItemHd) return Browse(m, Pick::Deluxe);
            screen = w.item == ItemMods ? Screen::Mods : Screen::Files;
            item = w.item == ItemMods ? ItemAdd : ItemRom;
            return;
        }
        x += wide(w) + 12 * S;
    }
    if (m.hdProgress >= 0)
    {
        y += 30 * S + 14 * S;
        const std::string text = "HD graphics: " + std::to_string((int)(m.hdProgress * 100)) + "%";
        look::TextCentered(dl, look::Regular, 13 * S, cx, y, C(start::kTextDim), text.c_str());
        Bar(dl, ImVec2(cx - bw / 2, y + 22 * S), bw, m.hdProgress);
    }

    const float bz = 36 * S, by = 18 * S;
    float bx = size.x - 28 * S - bz;
    if (DrawRound(dl, ItemQuit, look::Close, ImVec2(bx, by), bz, "Quit", size.x)) requests.push_back({Act::Quit});
    bx -= bz + 10 * S;
    if (DrawRound(dl, ItemSettings, look::Gear, ImVec2(bx, by), bz, "Settings", size.x))
    {
        screen = Screen::Settings;
        onTabs = true;
        plateThere = false;
        pageSince = Clock();
    }
    bx -= bz + 10 * S;
    if (DrawRound(dl, ItemCoffee, look::Heart, ImVec2(bx, by), bz, "Buy Me a Coffee", size.x)) SDL_OpenURL(kSupportUrl);
    bx -= bz + 10 * S;
    if (DrawRound(dl, ItemDiscord, look::Discord, ImVec2(bx, by), bz, "Discord", size.x)) SDL_OpenURL(discord::kInvite);
    if (newer)
    {
        const std::string name = "Update to " + m.update.version;
        const float uw = look::Measure(look::SemiBold, 14 * S, name.c_str()).x + 52 * S;
        if (DrawButton(dl, ItemUpdate, name.c_str(), ImVec2(bx - 14 * S - uw, by), ImVec2(uw, bz), Kind::Secondary, look::Download, 14 * S)) ShowUpdate();
    }
    const std::string version = "Replumbed " + m.version;
    look::Text(dl, look::Regular, 12.5f * S, ImVec2(size.x - 28 * S - look::Measure(look::Regular, 12.5f * S, version.c_str()).x, size.y - 24 * S - 12.5f * S),
               C(start::kTextFaint), version.c_str());
}

void DrawFiles(ImDrawList* dl, const Model& m, ImVec2 size)
{
    if (item < ItemRom) item = ItemRom;
    const bool game = !m.romPath.empty() && m.romProblem.empty();
    // (from the button to go back at the top down the list)
    const auto next = [&](int i, bool down) {
        do i = down ? (i == ItemBack ? ItemRom : std::min(i + 1, (int)ItemFolder)) : i == ItemBack || i == ItemRom ? ItemBack : i - 1;
        while (!m.canMakeHd && (i == ItemDeluxe || i == ItemWii || i == ItemWiiTextures));
        return i;
    };
    if (nav[Down]) item = next(item, true);
    if (nav[Up]) item = next(item, false);
    DrawBrand(dl);
    const float bz = 36 * S;
    if (DrawRound(dl, ItemBack, look::Back, ImVec2(size.x - 28 * S - bz, 18 * S), bz, "Back", size.x) || nav[Back])
    {
        screen = Screen::Start;
        item = ItemFiles;
        return;
    }
    const float w = std::min(size.x - 112 * S, 820 * S), x = (size.x - w) / 2;
    float y = 92 * S;
    look::Text(dl, look::Bold, 26 * S, ImVec2(x, y), C(start::kText), "Your game files");
    y += 54 * S;
    const auto card = [&](int id, look::Icon icon, const char* name, const std::string& line, bool good, const char* button) {
        const float h = 68 * S, cw = 120 * S, ch = 38 * S, iz = 24 * S, tx = x + 20 * S + iz + 16 * S;
        const ImVec2 a(x, y), b(x + w, y + h);
        dl->AddRectFilled(a, b, C(start::kSurface), 10 * S);
        dl->AddRect(a, b, C(start::kBorder), 10 * S, 0, std::max(1.0f, S));
        look::DrawIcon(dl, icon, ImVec2(x + 20 * S + iz / 2, y + h / 2), iz, C(start::kTextDim));
        look::Text(dl, look::SemiBold, 15 * S, ImVec2(tx, y + 14 * S), C(start::kText), name);
        float lx = tx, lw = b.x - 20 * S - cw - 16 * S - tx;
        if (good)
        {
            look::DrawIcon(dl, look::Check, ImVec2(lx + 7 * S, y + 44 * S), 15 * S, C(start::kGood));
            lx += 20 * S;
            lw -= 20 * S;
        }
        look::Text(dl, look::Regular, 13 * S, ImVec2(lx, y + 36 * S), C(good ? start::kText : start::kTextDim), look::Fit(look::Regular, 13 * S, line, lw).c_str());
        y += h + 10 * S;
        return DrawButton(dl, id, button, ImVec2(b.x - 20 * S - cw, a.y + (h - ch) / 2), ImVec2(cw, ch), Kind::Secondary, look::None, 15 * S);
    };
    if (card(ItemRom, look::Box, "New Super Mario Bros. (USA)", game ? m.romPath : m.romProblem, game, game ? "Change" : "Choose"))
        return Browse(m, Pick::Rom);
    if (m.canMakeHd)
    {
        const bool making = m.hdProgress >= 0, made = m.hdMade && m.deluxeProblem.empty();
        const float at = y;
        const std::string line = making ? "HD graphics: " + std::to_string((int)(m.hdProgress * 100)) + "%" : !m.deluxeProblem.empty() ? m.deluxeProblem
                                 : !m.deluxe.empty() ? m.deluxe : made ? "HD graphics: ready." : "HD graphics: not chosen yet.";
        const bool hit = card(ItemDeluxe, look::Box, "New Super Mario Bros. U Deluxe", line, made && !making, making ? "Stop" : m.deluxe.empty() ? "Choose" : "Change");
        if (making) Bar(dl, ImVec2(x + 60 * S, at + 57 * S), w - 60 * S - 156 * S, m.hdProgress);
        if (hit && !making) return Browse(m, Pick::Deluxe);
        if (hit) requests.push_back({Act::StopHd});
        if (card(ItemWii, look::Box, "New Super Mario Bros. Wii (optional)", m.wii.empty() ? "Not chosen yet." : m.wii, !m.wii.empty(), m.wii.empty() ? "Choose" : "Change"))
            return Browse(m, Pick::Wii);
        if (card(ItemWiiTextures, look::Box, "New Super Mario Bros. Wii: HD textures (optional)", m.wiiTextures.empty() ? "Not chosen yet." : m.wiiTextures, !m.wiiTextures.empty(),
                 m.wiiTextures.empty() ? "Choose" : "Change"))
            return Browse(m, Pick::WiiTextures);
    }
    if (card(ItemFolder, look::Folder, "Saves, settings and logs", m.userDir, false, "Open")) requests.push_back({Act::OpenUserFolder});
}

// The newer version: what is new in it, and the button for it; then how far it is.
void DrawUpdate(ImDrawList* dl, const Model& m, ImVec2 size)
{
    using update::State;
    const update::View& u = m.update;
    const bool loading = u.state == State::Loading, installing = u.state == State::Installing || u.state == State::Installed;
    if (u.state == State::None) { screen = Screen::Start; return; }
    if (nav[Up]) item = ItemBack;
    if (nav[Down] || (item != ItemBack && item != ItemInstall) || installing) item = ItemInstall;
    DrawBrand(dl);
    const float bz = 36 * S;
    if (!installing && (DrawRound(dl, ItemBack, look::Back, ImVec2(size.x - 28 * S - bz, 18 * S), bz, "Back", size.x) || nav[Back]))
    {
        if (loading) requests.push_back({Act::StopUpdate});
        screen = Screen::Start;
        item = ItemUpdate;
        return;
    }
    const float w = std::min(size.x - 112 * S, 820 * S), x = (size.x - w) / 2, bw = 200 * S, bh = 48 * S, row = 30 * S;
    look::Text(dl, look::Bold, 26 * S, ImVec2(x, 92 * S), C(start::kText), ("Replumbed " + u.version).c_str());
    float y = 146 * S;
    const int fit = std::max(0, (int)((size.y - 130 * S - y) / row)), count = std::min((int)u.news.size(), fit);
    if (count)
    {
        const ImVec2 a(x, y), b(x + w, y + (float)count * row + 24 * S);
        dl->AddRectFilled(a, b, C(start::kSurface), 10 * S);
        dl->AddRect(a, b, C(start::kBorder), 10 * S, 0, std::max(1.0f, S));
        for (int i = 0; i < count; i++)
        {
            const float cy = y + 12 * S + ((float)i + 0.5f) * row;
            dl->AddCircleFilled(ImVec2(x + 25 * S, cy), 3 * S, C(start::kGold), 16);
            look::Text(dl, look::Regular, 15 * S, ImVec2(x + 40 * S, cy - 9 * S), C(start::kText), look::Fit(look::Regular, 15 * S, u.news[(size_t)i], w - 60 * S).c_str());
        }
        y = b.y;
    }
    y += 24 * S;
    if (!installing && DrawButton(dl, ItemInstall, loading ? "Stop" : u.state == State::Failed ? "Try again" : "Update", ImVec2(x, y), ImVec2(bw, bh),
                                  loading ? Kind::Secondary : Kind::Primary, loading ? look::None : look::Download, 16 * S))
        requests.push_back({loading ? Act::StopUpdate : Act::Update});
    const float tx = installing ? x : x + bw + 24 * S;
    if (loading || installing)
    {
        const std::string text = installing ? "Installing..." : std::to_string((int)(u.progress * 100)) + "%";
        look::Text(dl, look::SemiBold, 14 * S, ImVec2(tx, y + 8 * S), C(start::kText), text.c_str());
        Bar(dl, ImVec2(tx, y + 33 * S), x + w - tx, installing ? 1.0f : u.progress);
    }
    else if (u.state == State::Failed)
        look::Text(dl, look::Regular, 15 * S, ImVec2(tx, y + 15 * S), C(start::kBad), look::Fit(look::Regular, 15 * S, u.problem, x + w - tx).c_str());
}

// What is added to the game: so far characters that play in Mario's place.
void DrawMods(ImDrawList* dl, const Model& m, ImVec2 size)
{
    const int count = (int)m.characters.size();
    if (item != ItemBack && (item < ItemAdd || item >= ItemCharacter + count)) item = ItemAdd;
    // (from the button to go back at the top to the one that adds, and down the list)
    if (nav[Down]) item = item == ItemBack ? ItemAdd : std::min(item + 1, ItemCharacter + count - 1);
    if (nav[Up]) item = item <= ItemAdd ? ItemBack : item - 1;
    DrawBrand(dl);
    const float bz = 36 * S;
    if (DrawRound(dl, ItemBack, look::Back, ImVec2(size.x - 28 * S - bz, 18 * S), bz, "Back", size.x) || nav[Back])
    {
        screen = Screen::Start;
        item = ItemMods;
        return;
    }
    const float w = std::min(size.x - 112 * S, 820 * S), x = (size.x - w) / 2, cw = 120 * S, ch = 38 * S;
    look::Text(dl, look::Bold, 26 * S, ImVec2(x, 92 * S), C(start::kText), "Mods");
    look::Text(dl, look::SemiBold, 17 * S, ImVec2(x, 155 * S), C(start::kText), "Characters");
    if (DrawButton(dl, ItemAdd, m.makesCharacter ? "Adding..." : "Add", ImVec2(x + w - 20 * S - cw, 146 * S), ImVec2(cw, ch), Kind::Secondary, look::None, 15 * S) && !m.makesCharacter)
        return Browse(m, Pick::Character);

    const float top = 196 * S, row = 62 * S;
    const int fit = std::max(1, (int)((size.y - 32 * S - top) / row));
    const float most = (float)std::max(0, count - fit), wheel = ImGui::GetIO().MouseWheel;
    static float scroll = 0, want = 0;
    if (wheel != 0) want -= wheel;
    else if (cursor && item >= ItemCharacter) want = std::clamp(want, (float)std::max(0, item - ItemCharacter - fit + 1), (float)(item - ItemCharacter));
    want = std::clamp(want, 0.0f, most);
    scroll += (want - scroll) * Ease();
    if (std::fabs(want - scroll) < 0.01f) scroll = want;
    const ImVec2 a(x, top), b(x + w, top + (float)std::clamp(count, 1, fit) * row);
    dl->AddRectFilled(a, b, C(start::kSurface), 10 * S);
    dl->AddRect(a, b, C(start::kBorder), 10 * S, 0, std::max(1.0f, S));
    if (!count) look::Text(dl, look::Regular, 15 * S, ImVec2(x + 20 * S, top + row / 2 - 9 * S), C(start::kTextDim), "None yet");
    const std::string plays = Get("game.player");
    dl->PushClipRect(a, b, true);
    for (int i = std::max(0, (int)scroll); i < std::min(count, (int)scroll + fit + 1); i++)
    {
        const std::string& name = m.characters[i];
        const float y = top + ((float)i - scroll) * row, iz = 24 * S;
        const bool on = plays == name;
        if (i > (int)scroll) dl->AddLine(ImVec2(x + 20 * S, y), ImVec2(b.x - 20 * S, y), C(start::kBorder), std::max(1.0f, S));
        look::DrawIcon(dl, on ? look::Check : look::Star, ImVec2(x + 20 * S + iz / 2, y + row / 2), iz * (on ? 0.8f : 1), C(on ? start::kGood : start::kTextDim));
        look::Text(dl, look::SemiBold, 16 * S, ImVec2(x + 36 * S + iz, y + row / 2 - 10 * S), C(start::kText), look::Fit(look::SemiBold, 16 * S, name, w - 100 * S - iz - cw).c_str());
        if (DrawButton(dl, ItemCharacter + i, on ? "Playing" : "Play as", ImVec2(b.x - 20 * S - cw, y + (row - ch) / 2), ImVec2(cw, ch), Kind::Secondary, look::None, 15 * S))
            Set("game.player", on ? "" : name, "");
    }
    dl->PopClipRect();
    if (most > 0)
    {
        const float h = b.y - a.y - 16 * S, t = std::max(24 * S, h * fit / count), y = a.y + 8 * S + (h - t) * (scroll / most);
        dl->AddRectFilled(ImVec2(b.x + 7 * S, y), ImVec2(b.x + 11 * S, y + t), C(start::kBorder), 2 * S);
    }
}

// ---------------------------------------------------------------- over everything

struct Message
{
    std::string text;
    double since, until;
};
std::vector<Message> messages;

// "Press any button to start" under the title's logo, as Deluxe has its "Press L + R to start" (Layout/TitleMarioPlusLuigi: InText,
// Loop and OutText, in frames of 60 a second; a screen is 720 high): it comes and goes over 10 frames, a little larger, and
// breathes while it waits. After a button the title goes to black, and the file select comes out of it.
void DrawTitlePrompt(ImDrawList* dl, const Model& m, ImVec2 size, double now)
{
    constexpr float kChange = 10.0f, kLoop = 40.0f, kLarger = 0.0538f, kBreath = 0.07f, kBlackIn = 15.0f, kBlackOut = 15.0f;
    static nsmb::TitlePrompt was = nsmb::TitlePrompt::None;
    static double since = 0.0, pressedAt = -1.0, uncoverAt = -1.0;      // uncoverAt: the black goes from then on
    const auto smooth = [](float t) { return t * t * (3 - 2 * t); };
    if (m.prompt != was)
    {
        const nsmb::TitlePrompt before = was;
        was = m.prompt;
        if (m.prompt == nsmb::TitlePrompt::Pressed) pressedAt = now, uncoverAt = -1.0;
        else if (before == nsmb::TitlePrompt::Pressed && pressedAt >= 0.0)
            uncoverAt = std::max(now + 2 / 60.0, pressedAt + (kChange + kBlackIn + 3) / 60.0);
        if (before != nsmb::TitlePrompt::Waiting) since = now;
    }
    static bool back = false;
    if (const bool cameBack = nsmb::TitleCameBack(); cameBack != back)
    {
        back = cameBack;
        if (back) pressedAt = now - 1.0, uncoverAt = now + 5 / 60.0;
    }
    if (open || m.pictureH <= 0.0f) return;
    const float k = m.pictureH / 720.0f;
    if (m.prompt != nsmb::TitlePrompt::None)
    {
        const float t = (float)((now - since) * 60.0), left = m.prompt == nsmb::TitlePrompt::Pressed ? (float)((now - pressedAt) * 60.0) : 0.0f;
        const float in = std::clamp(t / kChange, 0.0f, 1.0f), out = std::clamp(left / kChange, 0.0f, 1.0f);
        const float round = std::fmod(t / kLoop + 0.5f, 1.0f), breath = smooth(1 - std::fabs(round * 2 - 1));
        const float scale = (1 + kLarger * ((1 - smooth(in)) + smooth(out))) * (1 + kBreath * breath), shown = in * (1 - out);
        const float px = 62.4f * k * scale, wider = -k * scale;
        const ImVec2 at(m.pictureX, m.pictureY + 525.0f * k);
        const char* text = "Press any button to start";
        if (shown > 0.0f)
        {
            const ImU32 color = IM_COL32((int)(242 + 13 * breath + 0.5f), (int)(195 + 22.5f * breath + 0.5f), 0, (int)(shown * 255 + 0.5f));
            // (its shadow: soft, a little below)
            const int around = 12;
            bool have = true;
            for (int i = 0; i < around && have; i++)
            {
                const float a = 6.2831853f * i / around, r = (i % 2 ? 4.5f : 2.0f) * k;
                have = look::Outlined(dl, px, wider, ImVec2(at.x + std::cos(a) * r, at.y + std::sin(a) * r + 4.0f * k),
                                      IM_COL32(0, 0, 0, (int)(shown * 11 + 0.5f)), text);
            }
            if (!look::Outlined(dl, px, wider, at, color, text))
            {
                const ImVec2 z = look::Measure(px, text), to(at.x - z.x / 2, at.y - z.y / 2);       // (no elements pack)
                for (int i = 0; i < 24; i++)
                {
                    const float r = 6.2831853f * i / 24;
                    look::Text(dl, px, ImVec2(to.x + std::cos(r) * 4.5f * k, to.y + std::sin(r) * 4.5f * k), look::Color(0, shown), text);
                }
                look::Text(dl, px, to, color, text);
            }
        }
    }
    if (pressedAt < 0.0) return;
    float black = std::clamp(((float)((now - pressedAt) * 60.0) - kChange) / kBlackIn, 0.0f, 1.0f);
    if (uncoverAt >= 0.0 && now >= uncoverAt) black = 1 - std::clamp((float)((now - uncoverAt) * 60.0) / kBlackOut, 0.0f, 1.0f);
    if (black > 0.0f) dl->AddRectFilled(ImVec2(0, 0), size, IM_COL32(0, 0, 0, (int)(black * 255 + 0.5f)));
    else if (uncoverAt >= 0.0) pressedAt = -1.0;
}

void DrawMessages(ImDrawList* dl, ImVec2 size, double now)
{
    messages.erase(std::remove_if(messages.begin(), messages.end(), [&](const Message& t) { return now > t.until; }), messages.end());
    const bool plain = open && screen != Screen::Settings;          // (the start screen's look)
    // (over the settings at the bottom, away from the rows)
    const bool below = open && !plain;
    float y = plain ? 74 * S : below ? size.y - 24 * K : 24 * K;
    for (const Message& t : messages)
    {
        shown = (float)std::clamp(std::min((now - t.since) * 6.0, (t.until - now) * 3.0), 0.0, 1.0);
        const float k = plain ? S : K, px = (plain ? 13.5f : 23.0f) * k, room = size.x - 96 * k;
        const std::string text = plain ? look::Fit(look::SemiBold, px, t.text, room) : look::Fit(px, t.text, room);
        const ImVec2 z = plain ? look::Measure(look::SemiBold, px, text.c_str()) : look::Measure(px, text.c_str());
        const float w = z.x + (plain ? 32 : 44) * k, h = z.y + (plain ? 20 : 13) * k;
        if (below) y -= h;
        const ImVec2 a(std::floor((size.x - w) / 2), y - (1 - shown) * (below ? -14 : 14) * k), b(a.x + w, a.y + h);
        if (plain)
        {
            dl->AddRectFilled(a, b, C(start::kSurfaceHigh), 10 * k);
            dl->AddRect(a, b, C(start::kBorder), 10 * k, 0, std::max(1.0f, k));
            look::Text(dl, look::SemiBold, px, ImVec2(a.x + 16 * k, a.y + 10 * k), C(start::kText), text.c_str());
        }
        else
        {
            Plate(dl, a, b, 7 * k);
            look::Text(dl, px, ImVec2(a.x + 22 * k, a.y + 6.5f * k), C(menu::kInk), text.c_str());
        }
        y += below ? -12 * k : h + 12 * k;
    }
    shown = 1.0f;
}

// While rewinding: how far it still goes, in the middle of the lower edge (between the level's progress and the item).
void DrawRewind(ImDrawList* dl, const Model& m, ImVec2 size)
{
    if (open || m.rewind < 0.0f) return;
    char text[16];
    const int seconds = (int)m.rewind;
    snprintf(text, sizeof text, "%d:%02d", seconds / 60, seconds % 60);
    const float px = 30 * K, arrow = 17 * K, h = 46 * K, tw = look::Measure(px, "0:00").x, w = tw + 2 * arrow + 58 * K;
    const ImVec2 a(std::floor((size.x - w) / 2), std::floor(size.y - h - 24 * K)), b(a.x + w, a.y + h);
    Plate(dl, a, b, 9 * K);
    const float mid = (a.y + b.y) / 2;
    for (int i = 0; i < 2; i++)
    {
        const float x = a.x + 21 * K + i * arrow;
        dl->AddTriangleFilled(ImVec2(x, mid), ImVec2(x + arrow, mid - 11 * K), ImVec2(x + arrow, mid + 11 * K), C(menu::kInk));
    }
    const ImVec2 z = look::Measure(px, text);
    look::Text(dl, px, ImVec2(b.x - 20 * K - z.x, mid - z.y / 2), C(menu::kInk), text);
}

// The achievements that were earned, one after the other: a plate that comes down from the top.
const float kAwardTop = 206;        // below the score, the time and Mega Mario's meter (where that isn't further down: PC_HUD_METER_DROP)
const float kMegaMeterBottom = 20, kDSPixel = 1080 / 192.0f;
struct EarnedPlate { int achievement; double since; };
std::vector<EarnedPlate> awards;
constexpr double kAwardStays = 5.5;

void DrawAwards(ImDrawList* dl, ImVec2 size, double now)
{
    if (awards.empty()) return;
    EarnedPlate& a = awards.front();
    if (open)                       // (it waits for the menu to close)
    {
        a.since = 0;
        return;
    }
    if (a.since == 0) a.since = now;
    const double t = now - a.since;
    if (t > kAwardStays)
    {
        awards.erase(awards.begin());
        return;
    }
    const std::string title = achievements::Title(a.achievement), points = std::to_string(achievements::Get(a.achievement).points);
    const char* head = "Achievement earned!";
    const float h = 74 * K, small = 20 * K, px = 29 * K, left = 74 * K, pw = 50 * K, right = pw + 32 * K;
    const std::string name = look::Fit(px, title, size.x * 0.62f - left - right);
    const float w = left + right + std::max(look::Measure(px, name.c_str()).x, look::Measure(small, head).x);
    const float top = std::max(kAwardTop, (kMegaMeterBottom + (float)game::GetValue(PC_HUD_METER_DROP)) * kDSPixel + 14);
    const auto ease = [](double v) { v = std::clamp(v, 0.0, 1.0); return 1.0f - (float)std::pow(1.0 - v, 3.0); };
    const float in = std::min(ease(t / 0.35), ease((kAwardStays - t) / 0.35)), y = -h - 12 * K + (h + 12 * K + top * K) * in;
    const ImVec2 p(std::floor((size.x - w) / 2), std::floor(y)), q(p.x + w, p.y + h);
    const float round = 16 * K;
    dl->AddRectFilled(ImVec2(p.x - 5 * K, p.y - 5 * K), ImVec2(q.x + 5 * K, q.y + 5 * K), C(menu::kInk), round + 5 * K);
    dl->AddRectFilled(ImVec2(p.x - 3 * K, p.y - 3 * K), ImVec2(q.x + 3 * K, q.y + 3 * K), C(menu::kWhite), round + 3 * K);
    dl->AddRectFilled(p, q, C(menu::kBar), round);
    dl->PushClipRect(ImVec2(p.x + round * 0.3f, p.y), ImVec2(q.x - round * 0.3f, q.y), true);
    int line = 0;
    for (float dy = 4 * K; dy < h + 4 * K; dy += 22 * K * 0.87f, line++)
        for (float dx = (line % 2) * 11 * K; dx < w + 4 * K; dx += 22 * K)
        {
            const float corner = std::min(std::min(dx, w - dx), std::min(dy, h - dy));
            if (corner > 5 * K) dl->AddCircleFilled(ImVec2(p.x + dx, p.y + dy), 3.6f * K, C(menu::kDot, 0.6f), 10);
        }
    dl->PopClipRect();
    Medal(dl, ImVec2(p.x + left / 2 + 1 * K, (p.y + q.y) / 2), 27 * K, true);
    look::Text(dl, small, ImVec2(p.x + left, p.y + 11 * K), C(menu::kYellow), head);
    look::Text(dl, px, ImVec2(p.x + left, p.y + 33 * K), C(menu::kWhite), name.c_str());
    const ImVec2 pa(q.x - pw - 16 * K, (p.y + q.y) / 2 - 17 * K), pb(pa.x + pw, pa.y + 34 * K);
    Plate(dl, pa, pb, 7 * K);
    look::Text(dl, 26 * K, ImVec2((pa.x + pb.x - look::Measure(26 * K, points.c_str()).x) / 2, pa.y + 4 * K), C(menu::kInk), points.c_str());
}

// (Where the login was is "Log out" now: the selection doesn't stay there.)
void LoggedIn()
{
    Toast("Logged in to RetroAchievements");
    sel[TabAwards] = 0;
    bringIntoView = true;
}

// The code that a phone's camera reads, to log in to RetroAchievements there.
void DrawPhoneCode(ImDrawList* dl, ImVec2 size)
{
    if (!phoneCode) return;
    const retro::Phone p = retro::PhoneNow();
    if (p.state == retro::Phone::Done || p.state == retro::Phone::Off)
    {
        phoneCode = false;
        if (p.state == retro::Phone::Done) LoggedIn();
        return;
    }
    const float side = 340 * K, w = 460 * K, h = side + (p.problem.empty() ? 130 : 164) * K;
    const ImVec2 a((size.x - w) / 2, (size.y - h) / 2), b(a.x + w, a.y + h);
    dl->AddRectFilled(ImVec2(0, 0), size, C(0x000000, 0.55f));
    float y = Card(dl, a, b);
    const auto middle = [&](float px, const std::string& text, int color) {
        const std::string t = look::Fit(px, text, w - 32 * K);
        look::Text(dl, px, ImVec2((size.x - look::Measure(px, t.c_str()).x) / 2, y), C(color), t.c_str());
    };
    middle(27 * K, "Log in with your phone", menu::kWhite);
    y += 40 * K;
    const ImVec2 ca((size.x - side) / 2, y);
    dl->AddRectFilled(ca, ImVec2(ca.x + side, ca.y + side), C(menu::kWhite), 8 * K);
    if (p.size && p.state == retro::Phone::Waiting)
    {
        // (whole pixels, with the free edge that readers need)
        const float one = std::max(1.0f, std::floor(side / (p.size + 8))), at = (side - one * p.size) / 2;
        const ImVec2 o(std::floor(ca.x + at), std::floor(ca.y + at));
        for (int r = 0; r < p.size; r++)
            for (int c = 0; c < p.size; c++)
            {
                int end = c;
                while (end < p.size && p.dark[(size_t)(r * p.size + end)]) end++;
                if (end > c) dl->AddRectFilled(ImVec2(o.x + c * one, o.y + r * one), ImVec2(o.x + end * one, o.y + (r + 1) * one), C(0x000000));
                c = end;
            }
    }
    y += side + 12 * K;
    if (!p.problem.empty()) middle(21 * K, p.problem, menu::kYellow), y += 34 * K;
    char left[32];
    snprintf(left, sizeof left, "%d:%02d", p.secondsLeft / 60, p.secondsLeft % 60);
    if (p.state != retro::Phone::Failed) middle(27 * K, p.state == retro::Phone::LoggingIn ? "Logging in..." : left, menu::kYellow);
}

// Its buttons, before the page under it gets them.
void PhoneCodeInput()
{
    if (!phoneCode) return;
    if (nav[Back] || ImGui::GetIO().MouseClicked[0]) phoneCode = false, retro::PhoneStop();
    else if (nav[Accept]) retro::PhoneStart();
    memset(nav, 0, sizeof nav);
    ImGui::GetIO().MouseClicked[0] = false;
}

// While a shortcut is being changed: the countdown, big, over everything.
void DrawCountdown(ImDrawList* dl, ImVec2 size, double now)
{
    if (!hotkeys::Capturing()) return;
    const double left = hotkeys::CaptureLeft(now);
    const std::string number = std::to_string((int)std::ceil(left));
    const std::string what = std::string("Hold the buttons for ") + hotkeys::Name(hotkeys::CaptureAction());
    const float px = 25 * K, big = 70 * K, w = std::max(look::Measure(px, what.c_str()).x + 60 * K, 360 * K), h = 210 * K;
    const ImVec2 a((size.x - w) / 2, (size.y - h) / 2), b(a.x + w, a.y + h);
    dl->AddRectFilled(ImVec2(0, 0), size, C(0x000000, 0.55f));
    const float y = Card(dl, a, b);
    look::Text(dl, px, ImVec2((size.x - look::Measure(px, what.c_str()).x) / 2, y), C(menu::kWhite), what.c_str());
    const ImVec2 middle(size.x / 2, y + px + 72 * K);
    look::Text(dl, big, ImVec2(middle.x - look::Measure(big, number.c_str()).x / 2, middle.y - big / 2), C(menu::kYellow), number.c_str());
    // (a ring that empties)
    dl->PathArcTo(middle, 54 * K, -1.5708f, -1.5708f + 6.2832f * (float)(left / 5.0), 48);
    dl->PathStroke(C(menu::kYellow, 0.8f), 0, 5 * K);
}

// ---------------------------------------------------------------- playing together

// Over the running game: how to play Mario vs. Luigi or the minigames with others, and the code of the room to join.
enum class Sheet { None, Way, Code } sheet = Sheet::None;
double sheetSince = 0;
int wayChosen = 0;                      // 0: local, 1: online
std::string codeTyped;                  // (stays for the next time)
int codeAt = 0;                         // of the letters, then Paste and Delete
bool codeBusy = false;                  // that room is looked for
const char* const kCodeLetters = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
const int kCodeAcross = 8, kCodeCount = 31, kCodePaste = kCodeCount, kCodeDelete = kCodeCount + 1;

void CodeAdd(const std::string& more)
{
    if (codeBusy) return;
    const std::string clean = together::CleanCode(more);
    if (codeTyped.size() >= together::kCodeLength && !clean.empty()) codeTyped.clear();     // (another one)
    codeTyped = together::CleanCode(codeTyped + clean);
    if (codeTyped.size() == together::kCodeLength && !clean.empty()) requests.push_back({Act::EnterCode, 0, codeTyped});
}
void CodePaste()
{
    if (char* pasted = SDL_GetClipboardText())
    {
        if (together::CleanCode(pasted).size() == together::kCodeLength) codeTyped.clear();
        CodeAdd(pasted);
        SDL_free(pasted);
    }
}
void CodeDelete() { if (!codeBusy && !codeTyped.empty()) codeTyped.pop_back(); }

// The keyboard's letters. true: that key was one.
bool CodeKey(const SDL_Event& e)
{
    const SDL_Keycode key = e.key.keysym.sym;
    if (key == SDLK_BACKSPACE && !codeTyped.empty()) CodeDelete();
    else if (key == SDLK_v && (e.key.keysym.mod & KMOD_CTRL)) CodePaste();
    else if (key > 0x20 && key < 0x7F && !together::CleanCode(std::string(1, (char)key)).empty() && !(e.key.keysym.mod & (KMOD_CTRL | KMOD_ALT))) CodeAdd(std::string(1, (char)key));
    else return false;
    keysSkip = 2;
    return true;
}

void Middle(ImDrawList* dl, float px, float x, float y, ImU32 color, const std::string& text)
{
    const ImVec2 z = look::Measure(px, text.c_str());
    look::Text(dl, px, ImVec2(x - z.x / 2, y - z.y / 2), color, text.c_str());
}

// One of a sheet's buttons: true when it was clicked. over: the mouse is on it and has moved.
bool SheetButton(ImDrawList* dl, ImVec2 a, ImVec2 b, float px, const std::string& text, bool chosen, bool& over)
{
    const float r = 7 * K;
    over = cursorShown && ImGui::GetIO().MouseDelta.x * ImGui::GetIO().MouseDelta.x + ImGui::GetIO().MouseDelta.y * ImGui::GetIO().MouseDelta.y > 0 && Over(a, b);
    if (chosen) Plate(dl, a, b, r);
    else dl->AddRectFilled(a, b, C(menu::kRowHot), r), dl->AddRect(a, b, C(menu::kLine), r, 0, std::max(1.0f, 1.3f * K));
    Middle(dl, px, (a.x + b.x) / 2, (a.y + b.y) / 2, C(chosen ? menu::kInk : menu::kWhite), text);
    return Over(a, b) && ImGui::GetIO().MouseClicked[0];
}

// It comes with a little jump.
void SheetBack(ImDrawList* dl, ImVec2 size, double now)
{
    shown = (float)std::clamp((now - sheetSince) / 0.12, 0.0, 1.0);
    dl->AddRectFilled(ImVec2(0, 0), size, C(0x000000, 0.5f));
}

void DrawWay(ImDrawList* dl, const Model& m, ImVec2 size, double now)
{
    SheetBack(dl, size, now);
    const float w = 560 * K, h = 218 * K, slide = (1 - shown) * 18 * K;
    const ImVec2 a((size.x - w) / 2, (size.y - h) / 2 + slide), b(a.x + w, a.y + h);
    const float y = Card(dl, a, b);
    Middle(dl, 34 * K, size.x / 2, y + 22 * K, C(menu::kYellow), m.ask);
    int picked = -1;
    if (nav[Left] || nav[Up]) wayChosen = 0;
    if (nav[Right] || nav[Down]) wayChosen = 1;
    if (nav[Accept]) picked = wayChosen;
    const float gap = 20 * K, bw = (w - 60 * K - gap) / 2, by = y + 68 * K, bh = 78 * K;
    for (int i = 0; i < 2; i++)
    {
        const ImVec2 ba(a.x + 30 * K + i * (bw + gap), by), bb(ba.x + bw, by + bh);
        bool over = false;
        if (SheetButton(dl, ba, bb, 36 * K, i ? "Online" : "Local", wayChosen == i, over)) picked = wayChosen = i;
        if (over) wayChosen = i;
    }
    if (nav[Back]) requests.push_back({Act::PlayTogether, 0, {}});
    else if (picked >= 0) requests.push_back({Act::PlayTogether, 1 + picked, {}});
    shown = 1.0f;
}

// Six places for the letters.
void DrawCodeLetters(ImDrawList* dl, float x, float y, float across, const std::string& code, bool caret)
{
    const float gap = 10 * K, h = across * 1.18f, w = 6 * across + 5 * gap;
    for (size_t i = 0; i < together::kCodeLength; i++)
    {
        const ImVec2 a(x - w / 2 + i * (across + gap), y), b(a.x + across, y + h);
        dl->AddRectFilled(a, b, C(menu::kRowValue), 7 * K);
        dl->AddRect(a, b, C(caret && i == code.size() ? menu::kYellow : menu::kLine), 7 * K, 0, std::max(1.0f, 1.8f * K));
        if (i < code.size()) Middle(dl, h * 0.74f, (a.x + b.x) / 2, (a.y + b.y) / 2, C(menu::kWhite), std::string(1, code[i]));
    }
}

void DrawCode(ImDrawList* dl, const Model& m, ImVec2 size, double now)
{
    SheetBack(dl, size, now);
    codeBusy = m.online.phase == together::OnlineView::Connecting;
    const float w = 620 * K, h = 442 * K;
    const ImVec2 a((size.x - w) / 2, (size.y - h) / 2 + (1 - shown) * 18 * K), b(a.x + w, a.y + h);
    float y = Card(dl, a, b);
    Middle(dl, 32 * K, size.x / 2, y + 16 * K, C(menu::kYellow), "Room code");
    y += 44 * K;
    DrawCodeLetters(dl, size.x / 2, y, 54 * K, codeTyped, !codeBusy);
    y += 78 * K;
    if (codeBusy) Middle(dl, 23 * K, size.x / 2, y + 10 * K, C(menu::kWhite), std::string("Connecting") + std::string(1 + (size_t)(now * 2.5) % 3, '.'));
    else if (!m.online.trouble.empty()) Middle(dl, 23 * K, size.x / 2, y + 10 * K, C(menu::kYellow), look::Fit(23 * K, m.online.trouble, w - 40 * K));
    y += 34 * K;

    // The letters, eight in a row; the last row ends with Paste and Delete.
    const int rows = 4;
    int row = codeAt >= kCodeCount ? rows : codeAt / kCodeAcross, column = codeAt >= kCodeCount ? (codeAt - kCodeCount) * 4 : codeAt % kCodeAcross;
    if (!codeBusy)
    {
        if (nav[Up]) row = (row + rows) % (rows + 1);
        if (nav[Down]) row = (row + 1) % (rows + 1);
        const int step = nav[Right] ? 1 : nav[Left] ? -1 : 0;
        if (step && row == rows) column = column < 4 ? 4 : 0;
        else if (step)
        {
            const int count = std::min(kCodeAcross, kCodeCount - row * kCodeAcross);
            column = (column + step + count) % count;
        }
        codeAt = row == rows ? kCodeCount + (column >= 4) : std::min(row * kCodeAcross + column, kCodeCount - 1);
    }
    int pressed = !codeBusy && nav[Accept] ? codeAt : -1;
    const float gap = 7 * K, bw = (w - 60 * K - 7 * gap) / 8, bh = 42 * K;
    const float before = shown;
    if (codeBusy) shown *= 0.45f;
    for (int i = 0; i < kCodeCount + 2; i++)
    {
        const bool wide = i >= kCodeCount;
        const float bx = a.x + 30 * K + (wide ? (i - kCodeCount) * (4 * bw + 4 * gap) : (i % kCodeAcross) * (bw + gap));
        const float by = y + (wide ? rows : i / kCodeAcross) * (bh + gap);
        const ImVec2 ba(bx, by), bb(bx + (wide ? 4 * bw + 3 * gap : bw), by + bh);
        bool over = false;
        const bool click = SheetButton(dl, ba, bb, 27 * K, i == kCodePaste ? "Paste" : i == kCodeDelete ? "Delete" : std::string(1, kCodeLetters[i]), codeAt == i, over);
        if (codeBusy) continue;
        if (over || click) codeAt = i;
        if (click) pressed = i;
    }
    shown = before;
    if (pressed == kCodePaste) CodePaste();
    else if (pressed == kCodeDelete) CodeDelete();
    else if (pressed >= 0) CodeAdd(std::string(1, kCodeLetters[pressed]));
    if (nav[Back])
    {
        if (!codeBusy && !codeTyped.empty() && usingPad) CodeDelete();
        else requests.push_back({Act::LeaveCode, 0, {}});
    }
    shown = 1.0f;
}

// The host's: what the other player needs. Over the game's screen, which goes on.
void DrawRoom(ImDrawList* dl, const Model& m)
{
    const together::OnlineView& v = m.online;
    if (!v.host || !m.looksForOther || m.pictureH <= 0 || (v.phase != together::OnlineView::Opening && v.phase != together::OnlineView::Waiting && v.phase != together::OnlineView::Failed)) return;
    // (in the minigames' menu it is between two other plates)
    struct Smaller
    {
        const float before = K;
        ~Smaller() { K = before; }
    } smaller;
    if (m.twoPictures) K = m.pictureH / 720.0f * 1.22f;
    const float w = 500 * K, h = 172 * K, x = m.pictureX;
    const ImVec2 a(x - w / 2, m.pictureY + m.pictureH * (m.twoPictures ? 0.46f : 0.42f)), b(a.x + w, a.y + h);
    const float y = Card(dl, a, b);
    if (v.phase != together::OnlineView::Waiting)
    {
        const std::string text = v.phase == together::OnlineView::Failed ? v.trouble : "Opening a room...";
        Middle(dl, 25 * K, x, (a.y + b.y) / 2 + 4 * K, C(menu::kWhite), look::Fit(25 * K, text, w - 40 * K));
        return;
    }
    Middle(dl, 28 * K, x, y + 12 * K, C(menu::kYellow), "Room code");
    DrawCodeLetters(dl, x, y + 40 * K, 60 * K, v.code, false);
}

// What the game says while it connects (in the look with HD graphics; else its own letters are there).
void DrawGameMessage(ImDrawList* dl, const Model& m)
{
    if (m.message.empty() || m.pictureH <= 0) return;
    const float k = m.pictureH / 720.0f, px = 40 * k, w = std::max(look::Measure(px, m.message.c_str()).x + 90 * k, 560 * k), h = 96 * k;
    const ImVec2 a(m.pictureX - w / 2, m.pictureY + (m.lost ? 312 : 78) * k), b(a.x + w, a.y + h);
    dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, 255), 14 * k);
    dl->AddRectFilled(ImVec2(a.x + 5 * k, a.y + 5 * k), ImVec2(b.x - 5 * k, b.y - 5 * k), IM_COL32(16, 18, 24, 255), 10 * k);
    if (!look::Outlined(dl, px, 0, ImVec2(m.pictureX, (a.y + b.y) / 2), IM_COL32(255, 255, 255, 255), m.message.c_str()))
        Middle(dl, px, m.pictureX, (a.y + b.y) / 2, IM_COL32(255, 255, 255, 255), m.message);
}

void DrawTogether(ImDrawList* dl, const Model& m, ImVec2 size, double now)
{
    const bool joining = !m.online.host && (m.online.phase == together::OnlineView::AskCode || m.online.phase == together::OnlineView::Connecting);
    const Sheet wanted = open ? Sheet::None : !m.ask.empty() ? Sheet::Way : joining ? Sheet::Code : Sheet::None;
    if (wanted != sheet)
    {
        sheet = wanted;
        sheetSince = now;
        padBlocked = true;              // (what is held isn't for it)
        keysSkip = 1;
        memset(navHeld, 0, sizeof navHeld);
        memset(nav, 0, sizeof nav);
        if (sheet == Sheet::Code) codeTyped.clear(), codeAt = 0;
    }
    if (open) return;
    if (sheet != Sheet::Code) DrawGameMessage(dl, m);
    DrawRoom(dl, m);
    if (sheet == Sheet::Way) DrawWay(dl, m, size, now);
    if (sheet == Sheet::Code) DrawCode(dl, m, size, now);
}
}

// ---------------------------------------------------------------- interface

bool Init(SDL_Window* w, SDL_GLContext context)
{
    window = w;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags &= ~(ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad);
    // (the pointer is this file's: hidden after 10 seconds without moving)
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    if (!ImGui_ImplSDL2_InitForOpenGL(window, context) || !ImGui_ImplOpenGL3_Init("#version 330 core"))
    {
        fprintf(stderr, "menu: error: Dear ImGui did not start: no menu\n");
        ImGui::DestroyContext();
        return false;
    }
    // (the backend opens controllers for ImGui's own navigation: not used)
    ImGui_ImplSDL2_SetGamepadMode(ImGui_ImplSDL2_GamepadMode_Manual, nullptr, 0);
    look::Init();
    fprintf(stderr, "menu: ready (Dear ImGui %s)\n", IMGUI_VERSION);
    ready = true;
    return true;
}

void Shutdown()
{
    if (!ready) return;
    for (SlotView& v : slots)
        if (v.tex) glDeleteTextures(1, &v.tex), v.tex = 0;
    look::Shutdown();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    ready = false;
}

bool Ready() { return ready; }

void UseElements(const std::string& pack)
{
    if (ready) look::UseLettering(pack);
}

bool Event(const SDL_Event& e)
{
    if (!ready) return false;
    if (e.type == SDL_MOUSEMOTION || e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEWHEEL)
    {
        lastMouse = Clock();
        if (!cursorShown) { SDL_ShowCursor(SDL_ENABLE); cursorShown = true; }
        if (open || Asks()) usingPad = cursor = false;
    }
    if (open && e.type == SDL_KEYDOWN && !e.key.repeat && controls::CaptureKey(e.key.keysym.scancode))
    {
        keysSkip = 2;
        return true;
    }
    if (open && typing != Field::None && (e.type == SDL_KEYDOWN || e.type == SDL_TEXTINPUT))
    {
        TypeEvent(e);
        return true;
    }
    if (Asks() && sheet == Sheet::Code && e.type == SDL_KEYDOWN && CodeKey(e)) return true;
    ImGui_ImplSDL2_ProcessEvent(&e);
    if (!open && !Asks()) return false;
    switch (e.type)
    {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
    case SDL_TEXTINPUT:
    case SDL_MOUSEMOTION:
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEWHEEL: return true;
    default: return false;
    }
}

void Open(bool asLauncher)
{
    open = true;
    launcher = asLauncher;
    screen = asLauncher ? Screen::Start : Screen::Settings;
    item = ItemPlay;
    if (!Shows(tab)) tab = asLauncher ? TabPrelaunch : TabGame;
    onTabs = true;
    plateThere = false;
    quitAsked = 0;
    pageSince = Clock();
    padBlocked = true;
    keysSkip = 1;
    slotsDirty = true;
    memset(navHeld, 0, sizeof navHeld);
}

void Close()
{
    open = false;
    if (hotkeys::Capturing()) hotkeys::CaptureCancel();
    if (controls::Capturing()) controls::CaptureCancel();
    grid.active = grid.carrying = false;
    typing = Field::None;
    if (phoneCode) phoneCode = false, retro::PhoneStop();
}

bool IsOpen() { return open; }
bool IsLauncher() { return open && launcher; }
bool Asks() { return !open && sheet != Sheet::None; }

void Toast(const std::string& text, double seconds)
{
    const double now = Clock();
    if (messages.size() >= 3) messages.erase(messages.begin());
    messages.push_back({text, now, now + seconds});
}

void Award(int achievement) { awards.push_back({achievement, 0}); }

int Slot() { return SlotNow(); }

void SetSlot(int slot)
{
    Set("states.slot", std::to_string(std::clamp(slot, 1, states::kSlots)), "1");
}

void Frame(Model& m, int dw, int dh, double now)
{
    if (!ready) return;
    settings = m.settings;
    // Inter for this window's size (made again when it changes).
    const float want = std::clamp(std::min(std::max(1, dh) / 720.0f, std::max(1, dw) / 1100.0f), 0.4f, 6.0f);
    if (std::fabs(want - fontsFor) > fontsFor * 0.01f)
    {
        look::BuildFonts(want);
        ImGui_ImplOpenGL3_DestroyFontsTexture();
        ImGui_ImplOpenGL3_CreateFontsTexture();
        fontsFor = want;
    }
    if (const std::string r = hotkeys::TakeCaptureResult(); !r.empty())
    {
        if (!open) Toast(r, 3.5);
        if (settings) hotkeys::Store(*settings);
        requests.push_back({Act::SettingChanged, 0, "hotkeys"});
    }
    controls::CapturePads(m.pads, now);
    if (std::string r; controls::TakeChanged(r))
    {
        if (!r.empty() && !open) Toast(r, 3.5);         // (in the settings its row shows it)
        if (settings) controls::Store(*settings);
        requests.push_back({Act::SettingChanged, 0, "controls"});
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 size = io.DisplaySize;
    S = std::min(size.y / 720.0f, size.x / 1100.0f);
    K = std::min(size.y / 720.0f, size.x / 1280.0f);
    // The pointer hides after 10 seconds without moving.
    if (cursorShown && now - lastMouse > 10.0)
    {
        SDL_ShowCursor(SDL_DISABLE);
        cursorShown = false;
    }
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    if (open)
    {
        ReadNav(m, now);
        PhoneCodeInput();
        if (std::string why; const int came = retro::Outcome(loginAsked, why))
        {
            loginAsked = 0;
            if (came > 0) LoggedIn();
        }
        if (launcher) dl->AddRectFilled(ImVec2(0, 0), size, C(start::kBack));
        switch (screen)
        {
        case Screen::Start: DrawStart(dl, m, size); break;
        case Screen::Files: DrawFiles(dl, m, size); break;
        case Screen::Mods: DrawMods(dl, m, size); break;
        case Screen::Browse: DrawBrowser(dl, m, size); break;
        case Screen::Update: DrawUpdate(dl, m, size); break;
        case Screen::Settings: DrawSettings(dl, m, size, now); break;
        }
        if (io.MouseReleased[0]) itemClicked = false;
    }
    else if (Asks()) ReadNav(m, now);
    DrawTitlePrompt(dl, m, size, now);
    DrawTogether(dl, m, size, now);
    DrawPhoneCode(dl, size);
    DrawRewind(dl, m, size);
    DrawAwards(dl, size, now);
    DrawMessages(dl, size, now);
    DrawCountdown(dl, size, now);
    ImGui::Render();
}

void Render()
{
    if (ready && ImGui::GetDrawData()) ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

std::vector<Request> Take()
{
    std::vector<Request> r;
    r.swap(requests);
    return r;
}

bool WantsMouse() { return open || Asks(); }

// (tests) Before the game: the start screen's three, then the settings'.
int PageCount() { return launcher ? 3 + TabCount - 2 : TabCount - 1; }

void ShowPage(int page)
{
    page = std::clamp(page, 0, PageCount() - 1);
    onTabs = false;
    if (launcher && page < 3)
    {
        screen = page == 2 ? Screen::Mods : page ? Screen::Files : Screen::Start;
        return;
    }
    screen = Screen::Settings;
    int left = launcher ? page - 3 : page;
    for (int t = 0; t < TabCount; t++)
        if (Shows(t) && left-- == 0) SwitchTab(t);
}

void ShowUpdate()
{
    if (!launcher) return;
    screen = Screen::Update;
    item = ItemInstall;
}

void OpenFolder(const std::string& path)
{
#ifdef _WIN32
    const int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    std::wstring wpath((size_t)std::max(0, n - 1), L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wpath.data(), n);
    ShellExecuteW(nullptr, L"open", wpath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
    const std::string cmd = "open '" + path + "' &";
    if (system(cmd.c_str()) != 0) Toast("Could not open " + path);
#else
    const std::string cmd = "xdg-open '" + path + "' >/dev/null 2>&1 &";
    if (system(cmd.c_str()) != 0) Toast("Could not open " + path);
#endif
}
}
