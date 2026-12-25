// Controller shortcuts (hotkeys.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "hotkeys.h"
#include "controls.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace hotkeys
{
namespace
{
using Set = std::vector<int>;   // SDL_GameControllerButton, or kAxis + a trigger's axis
const int kAxis = 100;
const double kCountdown = 5.0;
const int kPulled = 8000;       // a trigger, of 32767

struct Def
{
    const char* key;        // settings.ini [hotkeys] <key>=...
    const char* name;
    const char* standard;   // SDL's names, "+" between
};
const Def kDefs[Count] = {
    {"save_state", "Save state", "back+rightshoulder"},
    {"load_state", "Load state", "back+leftshoulder"},
    {"next_slot", "Next slot", "back+dpright"},
    {"prev_slot", "Previous slot", "back+dpleft"},
    {"menu", "Open the menu", "back+start"},
    {"look", "HD graphics on/off", "leftstick"},
    {"rewind", "Rewind (hold)", "lefttrigger"},
};

Set combos[Count];
bool was[Count] = {}, holding[Count] = {};
std::map<SDL_GameController*, Set> mutedUntilUp;   // a shortcut that fired, per controller
std::map<SDL_JoystickID, Set> wentDown;            // since the last picture
// Back as a modifier: when it went down, and whether a shortcut fired while it was held.
bool backHeld = false, backUsed = false;
double backDownAt = 0, selectUntil = 0;
SDL_GameController* lastPad = nullptr;

struct Capture
{
    bool active = false;
    int action = -1;
    double until = 0;
} capture;
std::string captureResult;

Set Parse(const std::string& text)
{
    Set out;
    size_t p = 0;
    while (p <= text.size())
    {
        size_t plus = text.find('+', p);
        if (plus == std::string::npos) plus = text.size();
        std::string name = text.substr(p, plus - p);
        while (!name.empty() && name.back() == ' ') name.pop_back();
        while (!name.empty() && name.front() == ' ') name.erase(name.begin());
        if (!name.empty())
        {
            const int item = InputFromText(name);
            if (item < 0) return {};   // (a name this SDL does not know: the whole shortcut is off)
            if (std::find(out.begin(), out.end(), item) == out.end()) out.push_back(item);
        }
        p = plus + 1;
    }
    return out;
}

std::string Text(const Set& s)
{
    std::string out;
    for (int x : s)
        if (const std::string n = InputText(x); !n.empty()) out += (out.empty() ? "" : "+") + n;
    return out;
}

bool Contains(const Set& held, const Set& combo)
{
    for (int x : combo)
        if (std::find(held.begin(), held.end(), x) == held.end()) return false;
    return true;
}

bool Has(const Set& s, int x) { return std::find(s.begin(), s.end(), x) != s.end(); }

// The button's name on this kind of controller (SDL's buttons are by position here: A the bottom one).
std::string ItemName(int x, SDL_GameController* pad)
{
    const SDL_GameControllerType t = pad ? SDL_GameControllerGetType(pad) : SDL_CONTROLLER_TYPE_UNKNOWN;
    const bool ps = t == SDL_CONTROLLER_TYPE_PS3 || t == SDL_CONTROLLER_TYPE_PS4 || t == SDL_CONTROLLER_TYPE_PS5;
    const bool nin = t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO || t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
                     t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT || t == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
    auto pick = [&](const char* xbox, const char* playstation, const char* nintendo) { return ps ? playstation : nin ? nintendo : xbox; };
    if (x == kAxis + SDL_CONTROLLER_AXIS_TRIGGERLEFT) return pick("LT", "L2", "ZL");
    if (x == kAxis + SDL_CONTROLLER_AXIS_TRIGGERRIGHT) return pick("RT", "R2", "ZR");
    switch ((SDL_GameControllerButton)x)
    {
    case SDL_CONTROLLER_BUTTON_A: return pick("A", "Cross", "B");
    case SDL_CONTROLLER_BUTTON_B: return pick("B", "Circle", "A");
    case SDL_CONTROLLER_BUTTON_X: return pick("X", "Square", "Y");
    case SDL_CONTROLLER_BUTTON_Y: return pick("Y", "Triangle", "X");
    case SDL_CONTROLLER_BUTTON_BACK: return pick("Back", t == SDL_CONTROLLER_TYPE_PS5 ? "Create" : "Share", "Minus");
    case SDL_CONTROLLER_BUTTON_GUIDE: return pick("Guide", "PS", "Home");
    case SDL_CONTROLLER_BUTTON_START: return pick("Start", "Options", "Plus");
    case SDL_CONTROLLER_BUTTON_LEFTSTICK: return pick("LS", "L3", "LS");
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return pick("RS", "R3", "RS");
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return pick("LB", "L1", "L");
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return pick("RB", "R1", "R");
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return "D-pad up";
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return "D-pad down";
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return "D-pad left";
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return "D-pad right";
    case SDL_CONTROLLER_BUTTON_MISC1: return "Share";
    case SDL_CONTROLLER_BUTTON_TOUCHPAD: return "Touchpad";
    default: break;
    }
    if (x >= SDL_CONTROLLER_BUTTON_PADDLE1 && x <= SDL_CONTROLLER_BUTTON_PADDLE4)
        return "Paddle " + std::to_string(x - SDL_CONTROLLER_BUTTON_PADDLE1 + 1);
    return "?";
}

void Fire(int action, const char* how)
{
    fprintf(stderr, "input: shortcut %s (%s)%s\n", kDefs[action].name, Text(combos[action]).c_str(), how);
}
}

std::vector<int> Held(SDL_GameController* pad)
{
    Set s;
    for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++)
        if (SDL_GameControllerGetButton(pad, (SDL_GameControllerButton)b)) s.push_back(b);
    if (const auto it = wentDown.find(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))); it != wentDown.end())
        for (int b : it->second)
            if (!Has(s, b)) s.push_back(b);
    for (SDL_GameControllerAxis a : {SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT})
        if (SDL_GameControllerGetAxis(pad, a) > kPulled) s.push_back(kAxis + (int)a);
    return s;
}

void WentDown(SDL_JoystickID pad, int button) { wentDown[pad].push_back(button); }
void PictureDone() { wentDown.clear(); }

std::string InputName(int input, SDL_GameController* pad) { return ItemName(input, pad ? pad : lastPad); }

std::string InputText(int input)
{
    const char* n = input >= kAxis ? SDL_GameControllerGetStringForAxis((SDL_GameControllerAxis)(input - kAxis))
                                   : SDL_GameControllerGetStringForButton((SDL_GameControllerButton)input);
    return n ? n : "";
}

int InputFromText(const std::string& name)
{
    const SDL_GameControllerButton b = SDL_GameControllerGetButtonFromString(name.c_str());
    if (b != SDL_CONTROLLER_BUTTON_INVALID) return (int)b;
    const SDL_GameControllerAxis a = SDL_GameControllerGetAxisFromString(name.c_str());
    return a == SDL_CONTROLLER_AXIS_TRIGGERLEFT || a == SDL_CONTROLLER_AXIS_TRIGGERRIGHT ? kAxis + (int)a : -1;
}

const char* Name(int action) { return action >= 0 && action < Count ? kDefs[action].name : "?"; }

void Load(const std::map<std::string, std::string>& settings)
{
    for (int a = 0; a < Count; a++)
    {
        auto it = settings.find(std::string("hotkeys.") + kDefs[a].key);
        combos[a] = Parse(it != settings.end() ? it->second : kDefs[a].standard);
    }
}

void Store(std::map<std::string, std::string>& settings)
{
    for (int a = 0; a < Count; a++)
    {
        const std::string key = std::string("hotkeys.") + kDefs[a].key;
        const std::string text = Text(combos[a]);
        if (text == Text(Parse(kDefs[a].standard))) settings.erase(key);
        else settings[key] = text.empty() ? "none" : text;
    }
}

void ResetDefaults()
{
    for (int a = 0; a < Count; a++) combos[a] = Parse(kDefs[a].standard);
}

bool BackIsModifier()
{
    for (const Set& c : combos)
        if (c.size() > 1 && Has(c, SDL_CONTROLLER_BUTTON_BACK)) return true;
    return false;
}

bool SelectTapped(double now) { return now < selectUntil; }

std::vector<int> Tick(const std::vector<SDL_GameController*>& pads, bool menuOpen, double now, bool startScreen)
{
    std::vector<int> fired;
    std::vector<Set> held;
    for (SDL_GameController* p : pads) held.push_back(Held(p));
    for (size_t i = 0; i < pads.size(); i++)
        if (!held[i].empty()) lastPad = pads[i];

    if (capture.active)
    {
        // The countdown: at its end, the most buttons held on one controller are the shortcut.
        if (now < capture.until) return fired;
        Set best;
        SDL_GameController* from = nullptr;
        for (size_t i = 0; i < pads.size(); i++)
            if (held[i].size() > best.size()) { best = held[i]; from = pads[i]; }
        const int a = capture.action;
        capture = Capture();
        const bool alone = (a == Look || a == Rewind) && best.size() == 1 && !controls::Plays(best[0]);
        if (best.size() >= 2 || alone)
        {
            combos[a] = best;
            mutedUntilUp[from] = best;   // (it must not fire now, nor reach the game or the menu)
            captureResult = std::string(kDefs[a].name) + ": " + Label(a, from);
            fprintf(stderr, "input: shortcut %s set to %s\n", kDefs[a].name, Text(best).c_str());
        }
        else
            captureResult = best.empty() ? std::string(kDefs[a].name) + ": nothing was held, it stays " + Label(a, lastPad)
                                         : std::string(kDefs[a].name) + ": hold two buttons or more; it stays " + Label(a, lastPad);
        return fired;
    }

    // Back: a tap (no shortcut while it was held, let go within a second) is the DS's Select.
    bool backNow = false;
    for (const Set& h : held) backNow = backNow || Has(h, SDL_CONTROLLER_BUTTON_BACK);
    if (backNow && !backHeld) { backDownAt = now; backUsed = false; }
    if (!backNow && backHeld && !backUsed && now - backDownAt < 1.0 && BackIsModifier() && !menuOpen) selectUntil = now + 0.1;
    backHeld = backNow;

    bool sat[Count] = {};
    for (int a = 0; a < Count; a++)
        for (const Set& h : held) sat[a] = sat[a] || (!combos[a].empty() && Contains(h, combos[a]));
    for (int a = 0; a < Count; a++)
    {
        const bool goesOn = holding[a] && sat[a] && !startScreen && !menuOpen;
        holding[a] = false;
        if (goesOn && a == Rewind)
        {
            holding[a] = true;
            continue;
        }
        if (!sat[a] || was[a]) continue;
        if (startScreen || (menuOpen && a != Menu && a != Look)) continue;
        const bool alone = combos[a].size() == 1;
        if (alone && controls::Plays(combos[a][0])) continue;       // (the game's since)
        bool covered = false;   // (a larger shortcut holding this one is down too: that one counts)
        for (int o = 0; o < Count && !covered; o++)
            covered = o != a && sat[o] && combos[o].size() > combos[a].size() && Contains(combos[o], combos[a]);
        if (covered) continue;
        holding[a] = true;
        if (a != Rewind) fired.push_back(a);
        Fire(a, menuOpen ? " in the menu" : "");
        backUsed = true;
        for (size_t i = 0; i < pads.size(); i++)
            if (!alone && Contains(held[i], combos[a])) mutedUntilUp[pads[i]] = combos[a];
    }
    for (int a = 0; a < Count; a++) was[a] = sat[a];
    for (size_t i = 0; i < pads.size(); i++)
    {
        auto it = mutedUntilUp.find(pads[i]);
        if (it == mutedUntilUp.end()) continue;
        bool any = false;
        for (int x : it->second) any = any || Has(held[i], x);
        if (!any) mutedUntilUp.erase(it);
    }
    return fired;
}

bool Holding(int action) { return action >= 0 && action < Count && holding[action] && !capture.active; }

bool Muted(SDL_GameController* pad)
{
    if (capture.active) return true;
    if (mutedUntilUp.count(pad)) return true;
    return BackIsModifier() && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK);
}

std::string ButtonName(SDL_GameControllerButton button, SDL_GameController* pad)
{
    return ItemName((int)button, pad ? pad : lastPad);
}

SDL_GameController* LastPad() { return lastPad; }

std::string Label(int action, SDL_GameController* pad)
{
    if (action < 0 || action >= Count || combos[action].empty()) return "None";
    if (!pad) pad = lastPad;
    std::string out;
    for (int x : combos[action]) out += (out.empty() ? "" : " + ") + ItemName(x, pad);
    return out;
}

void CaptureStart(int action, double now)
{
    capture.active = true;
    capture.action = action;
    capture.until = now + kCountdown;
    captureResult.clear();
    fprintf(stderr, "input: shortcut %s: waiting 5 seconds for the buttons\n", Name(action));
}

bool Capturing() { return capture.active; }
int CaptureAction() { return capture.active ? capture.action : -1; }
double CaptureLeft(double now) { return capture.active ? std::max(0.0, capture.until - now) : 0.0; }
void CaptureCancel()
{
    if (capture.active) fprintf(stderr, "input: shortcut %s: not changed (canceled)\n", Name(capture.action));
    capture = Capture();
}

std::string TakeCaptureResult()
{
    std::string r = captureResult;
    captureResult.clear();
    return r;
}
}
