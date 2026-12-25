// Which buttons and keys play the DS's buttons (controls.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "controls.h"

#include <algorithm>
#include <cstdio>

#include "hotkeys.h"

namespace controls
{
namespace
{
const double kWait = 6.0;                   // seconds for the new button

struct Def
{
    const char* key;                        // settings.ini [controls] pad_<key>, key_<key>
    const char* name;
    const char* pad;                        // SDL's names, "/" between
    const char* keyboard;
};
const Def kDefs[Count] = {
    {"a", "Jump (A)", "b", "X"},
    {"b", "Jump (B)", "a", "Z"},
    {"select", "World overview (Select)", "back", "Backspace / Right Shift"},
    {"start", "Pause (Start)", "start", "Return"},
    {"right", "Right", "dpright", "Right"},
    {"left", "Left", "dpleft", "Left"},
    {"up", "Up", "dpup", "Up"},
    {"down", "Down, duck", "dpdown", "Down"},
    {"r", "Look right (R)", "rightshoulder / righttrigger", "W"},
    {"l", "Look left (L)", "leftshoulder", "Q"},
    {"x", "Run (X)", "y", "S"},
    {"y", "Run (Y)", "x", "A"},
    {"item", "Use the stored item", "back", "Backspace / Right Shift"},
};

using Inputs = std::vector<int>;            // hotkeys' numbers of buttons and triggers, or SDL_Scancode
Inputs padOf[Count], keysOf[Count];

struct Capture
{
    bool active = false, keyboard = false, released = false;
    int action = -1;
    double until = 0;
} capture;
bool changed = false;
std::string changedText;

int KeyFromText(const std::string& s)
{
    const SDL_Scancode c = SDL_GetScancodeFromName(s.c_str());
    return c == SDL_SCANCODE_UNKNOWN ? -1 : (int)c;
}

template <class F> Inputs Parse(const std::string& text, F number)
{
    Inputs out;
    if (text == "none") return out;
    size_t p = 0;
    while (p <= text.size())
    {
        size_t e = text.find(" / ", p);
        if (e == std::string::npos) e = text.size();
        const int n = number(text.substr(p, e - p));
        if (n >= 0 && std::find(out.begin(), out.end(), n) == out.end()) out.push_back(n);
        p = e + 3;
    }
    return out;
}

template <class F> std::string Join(const Inputs& list, const char* between, F name)
{
    std::string out;
    for (int n : list) out += (out.empty() ? "" : between) + std::string(name(n));
    return out;
}

std::string PadText(int action)
{
    return Join(padOf[action], " / ", [](int n) { return hotkeys::InputText(n); });
}

std::string KeyText(int action)
{
    return Join(keysOf[action], " / ", [](int n) { return SDL_GetScancodeName((SDL_Scancode)n); });
}

bool Has(const Inputs& list, int n) { return std::find(list.begin(), list.end(), n) != list.end(); }

// Keys the program itself uses.
bool Reserved(SDL_Scancode k)
{
    return k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1 || (k >= SDL_SCANCODE_F5 && k <= SDL_SCANCODE_F8) || k == SDL_SCANCODE_F11 ||
           k == SDL_SCANCODE_LGUI || k == SDL_SCANCODE_RGUI || k == SDL_SCANCODE_LALT || k == SDL_SCANCODE_RALT;
}

// (Select does nothing in a level and the item nothing on the map: they can share a button)
bool Share(int a, int b) { return (a == Select && b == Item) || (a == Item && b == Select); }

void Give(Inputs (&all)[Count], int action, int input)
{
    const Inputs old = all[action];
    for (int o = 0; o < Count; o++)
    {
        if (o == action || Share(o, action) || !Has(all[o], input)) continue;
        all[o].erase(std::find(all[o].begin(), all[o].end(), input));
        if (!all[o].empty()) continue;
        for (int n : old)                   // (what this action had, where no other action still has it)
        {
            bool used = n == input;
            for (int k = 0; k < Count; k++) used = used || (k != action && Has(all[k], n));
            if (!used) all[o].push_back(n);
        }
    }
    all[action] = {input};
}

void Done(const std::string& what)
{
    capture = Capture();
    changed = true;
    changedText = what;
}
}

const char* Name(int action) { return action >= 0 && action < Count ? kDefs[action].name : "?"; }

const std::vector<int>& Order()
{
    static const std::vector<int> order = {A, B, X, Y, Item, Left, Right, Up, Down, L, R, Start, Select};
    return order;
}

void Load(const std::map<std::string, std::string>& settings)
{
    for (int a = 0; a < Count; a++)
    {
        const auto pad = settings.find(std::string("controls.pad_") + kDefs[a].key);
        const auto key = settings.find(std::string("controls.key_") + kDefs[a].key);
        padOf[a] = Parse(pad != settings.end() ? pad->second : kDefs[a].pad, hotkeys::InputFromText);
        keysOf[a] = Parse(key != settings.end() ? key->second : kDefs[a].keyboard, KeyFromText);
    }
}

void Store(std::map<std::string, std::string>& settings)
{
    for (int a = 0; a < Count; a++)
    {
        const std::string text[2] = {PadText(a), KeyText(a)};
        const char* standard[2] = {kDefs[a].pad, kDefs[a].keyboard};
        for (int i = 0; i < 2; i++)
        {
            const std::string key = std::string(i ? "controls.key_" : "controls.pad_") + kDefs[a].key;
            if (text[i] == standard[i]) settings.erase(key);
            else settings[key] = text[i].empty() ? "none" : text[i];
        }
    }
}

void ResetDefaults() { Load({}); }

uint32_t PadBits(SDL_GameController* pad, float deadzone, bool menu, bool rightAccepts)
{
    if (!pad) return 0;
    uint32_t k = 0;
    const std::vector<int> held = hotkeys::Held(pad);
    const auto down = [&](int n) { return Has(held, n); };
    for (int a = 0; a < Count; a++)
        for (int n : padOf[a])
        {
            if (n == SDL_CONTROLLER_BUTTON_BACK && hotkeys::BackIsModifier()) continue;    // (a tap: BackBits)
            if (menu && (n == SDL_CONTROLLER_BUTTON_A || n == SDL_CONTROLLER_BUTTON_B || n == SDL_CONTROLLER_BUTTON_START)) continue;
            if (down(n)) k |= 1u << a;
        }
    if (menu)
    {
        if (down(SDL_CONTROLLER_BUTTON_A)) k |= 1u << (rightAccepts ? B : A);
        if (down(SDL_CONTROLLER_BUTTON_B)) k |= 1u << (rightAccepts ? A : B);
        if (down(SDL_CONTROLLER_BUTTON_START)) k |= 1u << Start;
    }
    const float lx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
    const float ly = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
    const float dz = std::max(deadzone, 0.35f);     // a direction, not an analog value: half way
    if (lx > dz) k |= 1u << Right;
    if (lx < -dz) k |= 1u << Left;
    if (ly > dz) k |= 1u << Down;
    if (ly < -dz) k |= 1u << Up;
    return k;
}

bool Plays(int input)
{
    for (const Inputs& on : padOf)
        if (Has(on, input)) return true;
    return input == SDL_CONTROLLER_BUTTON_START;
}

uint32_t BackBits()
{
    uint32_t k = 0;
    for (int a = 0; a < Count; a++)
        if (Has(padOf[a], SDL_CONTROLLER_BUTTON_BACK)) k |= 1u << a;
    return k;
}

uint32_t KeyBits(const std::set<SDL_Scancode>& held)
{
    uint32_t k = 0;
    for (int a = 0; a < Count; a++)
        for (int n : keysOf[a])
            if (held.count((SDL_Scancode)n)) k |= 1u << a;
    return k;
}

std::string PadLabel(int action, SDL_GameController* pad)
{
    const std::string s = Join(padOf[action], " or ", [&](int n) { return hotkeys::InputName(n, pad); });
    return s.empty() ? "None" : s;
}

std::string KeyLabel(int action)
{
    // (the key's name on this computer's keyboard layout)
    const std::string s = Join(keysOf[action], " or ", [](int n) -> std::string {
        const SDL_Keycode k = SDL_GetKeyFromScancode((SDL_Scancode)n);
        const std::string name = k == SDLK_RETURN ? "Enter" : k ? SDL_GetKeyName(k) : SDL_GetScancodeName((SDL_Scancode)n);
        return name.empty() ? "?" : name;
    });
    return s.empty() ? "None" : s;
}

void CaptureStart(int action, bool keyboard, double now)
{
    capture = Capture();
    capture.active = true;
    capture.keyboard = keyboard;
    capture.action = action;
    capture.until = now + kWait;
    fprintf(stderr, "input: %s: waiting for its new %s\n", Name(action), keyboard ? "key" : "button");
}

bool Capturing() { return capture.active; }
bool CapturingKey() { return capture.active && capture.keyboard; }
int CaptureAction() { return capture.active ? capture.action : -1; }
double CaptureLeft(double now) { return capture.active ? std::max(0.0, capture.until - now) : 0.0; }
void CaptureCancel()
{
    if (capture.active) fprintf(stderr, "input: %s: not changed\n", Name(capture.action));
    capture = Capture();
}

bool CaptureKey(SDL_Scancode key)
{
    if (!capture.active) return false;
    if (key == SDL_SCANCODE_ESCAPE)
    {
        Done("");
        return true;
    }
    if (!capture.keyboard) return false;
    if (Reserved(key))
    {
        changed = true;                     // (it goes on waiting)
        changedText = std::string(SDL_GetScancodeName(key)) + " is the program's own: another key";
        return true;
    }
    const int a = capture.action;
    Give(keysOf, a, (int)key);
    fprintf(stderr, "input: %s is now on the key %s\n", Name(a), KeyText(a).c_str());
    Done(std::string(Name(a)) + ": " + KeyLabel(a));
    return true;
}

void CapturePads(const std::vector<SDL_GameController*>& pads, double now)
{
    if (!capture.active) return;
    if (now >= capture.until)
    {
        fprintf(stderr, "input: %s: nothing was pressed, it stays\n", Name(capture.action));
        Done(std::string(Name(capture.action)) + ": nothing was pressed, it stays as it was");
        return;
    }
    if (capture.keyboard) return;
    int first = -1;
    SDL_GameController* from = nullptr;
    for (SDL_GameController* p : pads)
        for (int n : hotkeys::Held(p))
            if (first < 0 && n != SDL_CONTROLLER_BUTTON_GUIDE) first = n, from = p;
    if (first < 0) capture.released = true;
    if (first < 0 || !capture.released) return;     // (the button that chose this row is still down)
    const int a = capture.action;
    Give(padOf, a, first);
    fprintf(stderr, "input: %s is now on the button %s\n", Name(a), PadText(a).c_str());
    Done(std::string(Name(a)) + ": " + PadLabel(a, from));
}

bool TakeChanged(std::string& message)
{
    if (!changed) return false;
    changed = false;
    message = changedText;
    return true;
}
}
