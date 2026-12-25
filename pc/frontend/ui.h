// The launcher and the in-game menu (Dear ImGui, drawn over the game's picture in its window).
//
// The launcher comes first when the program starts on its own: Play, the game's files, the settings. The game starts only from
// Play. In play, F1 / Esc or the controller's Back + Start opens the settings over the paused game, with the save states and
// quitting. All of it works with a controller (the d-pad or stick, A to choose, B to go back, LB / RB for the pages), the keyboard
// (arrows, Enter, Esc, Q / E) and the mouse, whose pointer hides after 10 seconds without moving.
#pragma once
#include <SDL.h>

#include <map>
#include <string>
#include <vector>

#include "link.h"
#include "title.h"
#include "update.h"

namespace ui
{
using Settings = std::map<std::string, std::string>;   // settings.ini: "section.key" -> value

// What the menu shows; the program fills it in before each pass.
struct Model
{
    Settings* settings = nullptr;
    bool inGame = false;            // over a running game (else the launcher)
    std::string version;            // "v0.1.0t"
    // the launcher
    std::string romPath;            // the ROM chosen ("" none)
    std::string romProblem;         // why it cannot be played ("" when it can)
    std::string userDir;
    bool updates = false;           // the program looks for newer versions of itself
    update::View update;            // the newer one
    // the HD graphics from Deluxe (hd.h)
    bool canMakeHd = false;         // the maker is there
    std::string deluxe;             // the folder chosen ("" none)
    std::string deluxeProblem;      // why there are no packs from it
    std::string wii;                // the folder of New Super Mario Bros. Wii, for what only that game has ("" none)
    std::string wiiTextures;        // a texture pack of it for Dolphin ("" none)
    bool hdMade = false;            // there are packs
    float hdProgress = -1.0f;       // 0 to 1 while they are made
    std::string programDir;
    // what the program runs with
    std::string displayInfo;        // "5120x2160 at 120 Hz"
    int displayHz = 60;
    std::string where;              // where the game is now
    std::vector<SDL_GameController*> pads;
    std::vector<std::string> texturePacks;   // in user/textures, by name
    std::vector<std::string> elementPacks;   // in user/elements
    std::vector<std::string> modelPacks;     // in user/models, by name
    std::vector<std::string> scenePacks;     // in user/scenes, by name
    std::vector<std::string> characters;     // in user/characters, by name
    bool makesCharacter = false;             // another one is being made
    // the title screen's "Press any button to start", and where the game's picture is in the window (its middle, top and height)
    nsmb::TitlePrompt prompt = nsmb::TitlePrompt::None;
    bool twoPictures = false;       // the minigames': the one below is the other half
    float pictureX = 0, pictureY = 0, pictureH = 0;
    float rewind = -1.0f;           // while rewinding: the seconds left to go back
    std::string ask;                // the game waits to hear how to play together: this ("": it doesn't)
    together::OnlineView online;        // a room, or the way to one
    bool looksForOther = false;     // connecting for Mario vs. Luigi: the other player isn't there yet
    bool lost = false;              // ... or isn't anymore: only the message is on the screen
    std::string message;            // connecting for Mario vs. Luigi: what the game says
};

// The player's choices, for the program to carry out.
enum class Act
{
    None, Play, Resume, Quit, QuitToStart, SaveState, LoadState, PlayFromState, Fullscreen, OpenUserFolder,
    PlayTogether,     // slot: 0 not after all, 1 on the local network, 2 online
    EnterCode,        // key: the room's
    LeaveCode,
    UseRom, UseDeluxe, UseWii, UseWiiTextures,  // key: the file, the folder
    AddCharacter,     // key: the file it is made from
    StopHd,
    Update, StopUpdate,             // to the newer version (in the game: back to the start screen for it)
    SettingChanged,   // key: the setting ("display.aspect", "controls", ...), already changed in Model::settings
};
struct Request
{
    Act act = Act::None;
    int slot = 0;
    std::string key;
};

// With the window's OpenGL context current. false: no menu (the program goes on without one).
bool Init(SDL_Window* window, SDL_GLContext context);
void Shutdown();
bool Ready();
// The elements pack the settings' lettering comes from ("": none).
void UseElements(const std::string& pack);

// Each SDL event (main thread): true when it was the menu's (the game does not get it).
bool Event(const SDL_Event& e);
void Open(bool launcher);
void Close();
bool IsOpen();
bool IsLauncher();
bool Asks();            // a question over the running game has the buttons, the keys and the mouse
// A short message at the top of the screen.
void Toast(const std::string& text, double seconds = 2.5);
// This achievement (pc/achievements) was earned: it is shown at the top of the screen for a while, one after the other.
void Award(int achievement);
// The save state slot the menu and the shortcuts use (settings states.slot), 1..8.
int Slot();
void SetSlot(int slot);
// One pass: the menu's (or only the messages') picture for a window of dw x dh pixels. Then
// Render() draws it into the bound framebuffer (once or several times: each present).
void Frame(Model& m, int dw, int dh, double now);
void Render();
std::vector<Request> Take();
bool WantsMouse();
// (tests) Shows this page: before the game the start screen's two first, then the settings' in their order.
void ShowPage(int page);
int PageCount();
void ShowUpdate();      // the start screen's page of the newer version

void OpenFolder(const std::string& path);
}
