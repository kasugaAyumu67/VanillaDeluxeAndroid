// Which buttons and keys play the DS's buttons (the settings' Controls page), kept in settings.ini [controls]: for each action a
// controller's buttons or triggers (SDL's names) and keys (SDL's names of their places on the keyboard).
//
// In menus the buttons that accept and go back stay where the controller has them, whatever they do in play, and Start stays
// Start; the left stick is always a second d-pad. Back is a tap while it is part of a shortcut (hotkeys.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <SDL.h>

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace controls
{
// The actions; a bit for each, the DS's buttons in the order the DS has them. The stored item is the DS's touch button.
enum Action { A, B, Select, Start, Right, Left, Up, Down, R, L, X, Y, Item, Count };
const char* Name(int action);               // "Jump (A)"
const std::vector<int>& Order();            // as the menu lists them

void Load(const std::map<std::string, std::string>& settings);
void Store(std::map<std::string, std::string>& settings);
void ResetDefaults();

// The actions a controller's buttons and sticks hold down. menu: in the game's menus, where the bottom button accepts and the
// right one goes back, or the other way around (rightAccepts).
uint32_t PadBits(SDL_GameController* pad, float deadzone, bool menu, bool rightAccepts);
bool Plays(int input);                      // one of the actions is on this button or trigger (hotkeys.h)
uint32_t BackBits();                        // what a tap of Back does
uint32_t KeyBits(const std::set<SDL_Scancode>& held);

std::string PadLabel(int action, SDL_GameController* pad);  // "LB or LT"
std::string KeyLabel(int action);                           // "Backspace or Right Shift"

// Changing one: the next button (or key) pressed is the action's. An action that had it gets this one's old one.
void CaptureStart(int action, bool keyboard, double now);
bool Capturing();
bool CapturingKey();
int CaptureAction();
double CaptureLeft(double now);
void CaptureCancel();
bool CaptureKey(SDL_Scancode key);          // a key went down: true when it was taken
void CapturePads(const std::vector<SDL_GameController*>& pads, double now);
bool TakeChanged(std::string& message);     // once after a change (or none in time): what happened
}
