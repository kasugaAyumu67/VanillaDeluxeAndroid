// Controller shortcuts: actions on buttons held together (Back + RB saves a state, Back + LB
// loads it, Back + Start opens the menu, ...), kept in settings.ini [hotkeys].
//
// A shortcut fires when its last button goes down while the others are held; when one contains
// another, only the larger fires. Back (the DS's Select) is a modifier while it is part of a
// shortcut: held, it holds that controller's buttons back from the game, and the DS's Select is
// a tap of it (pressed and let go with no shortcut). A shortcut that fired keeps its buttons
// from the game until they are let go (Back + RB must not also press R).
//
// The one for the graphics can be a single button that plays nothing (L3), and so can the one that rewinds, which counts while it
// is held (L2). A single button holds nothing back: Mario runs on.
//
// A shortcut is changed by a 5-second countdown: whatever is held when it ends is the new one
// (as in msr2ds).
#pragma once
#include <SDL.h>

#include <map>
#include <string>
#include <vector>

namespace hotkeys
{
enum Action { SaveState, LoadState, NextSlot, PrevSlot, Menu, Look, Rewind, Count };
const char* Name(int action);   // "Save state"

// From the settings (the defaults where they have none), and back (only what differs).
void Load(const std::map<std::string, std::string>& settings);
void Store(std::map<std::string, std::string>& settings);
void ResetDefaults();

// Once a pass (main thread): the actions whose shortcut went down on a controller. While the
// menu is open only the menu's own shortcut (it closes it) and the graphics' fire, on the start screen none.
std::vector<int> Tick(const std::vector<SDL_GameController*>& pads, bool menuOpen, double now, bool startScreen = false);
// This shortcut's buttons are down (not in the menu): for the one that rewinds.
bool Holding(int action);
// This controller's buttons are held back from the game now.
bool Muted(SDL_GameController* pad);
// Back is part of a shortcut (it plays the DS's Select only as a tap), and the tap's Select now.
bool BackIsModifier();
bool SelectTapped(double now);

// "Back + RB", with the names of this controller's buttons (or the most recent one's).
std::string Label(int action, SDL_GameController* pad);
// A button's name on this controller (or the most recent one's): "Back", "Share", "Minus".
std::string ButtonName(SDL_GameControllerButton button, SDL_GameController* pad = nullptr);
// Buttons and triggers as numbers (SDL_GameControllerButton, or 100 + a trigger's axis): the ones held on a controller now,
// one's name on it, and to and from the settings' text (SDL's names; -1: none by that name). A light pull of a trigger is enough,
// and a button that went down since the last picture is held, even if it is up again (WentDown: SDL's event says so).
std::vector<int> Held(SDL_GameController* pad);
void WentDown(SDL_JoystickID pad, int button);
void PictureDone();                         // (those are over)
std::string InputName(int input, SDL_GameController* pad);
std::string InputText(int input);
int InputFromText(const std::string& name);
// The controller whose buttons were pressed last (nullptr: none yet).
SDL_GameController* LastPad();

// The countdown (5 seconds): at its end what is held on a controller becomes the shortcut
// (fewer than two buttons, but for the ones that can be a single one: it stays as it was). Finished: what happened, for a message.
void CaptureStart(int action, double now);
bool Capturing();
int CaptureAction();
double CaptureLeft(double now);
void CaptureCancel();
std::string TakeCaptureResult();   // "" while none
}
