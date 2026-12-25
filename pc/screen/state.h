// Where the game is, read from its memory after each game frame (state.cpp): the scene, whether
// a menu is open and on which screen. The one-screen view, the controller's menu buttons and
// the log follow it.
#pragma once
#include <cstdint>
#include <string>

namespace nsmb
{
// The game's scenes (Scene::currentSceneID).
enum class Scene : uint16_t
{
    Boot = 0, Connect, Debug, Stage, TitleScreen, VSMenu, VSConnect, Save, World, Worldmap, VSResults,
    CorruptedSave, Ending, StageIntro, GameOver, VSStageIntro, SoundTest, Key,
    MinigameMenu = 0x146,   // (0x146 up to 0x181: the minigames)
    Invalid = 0x181,        // (none yet)
};

struct GameState
{
    uint16_t scene = 0;
    bool bottomMenu = false;   // a menu the game draws on the bottom screen is up (title, VS, save, mini-games, the world map's options)
    bool stopped = false;               // the other player is gone: only the message is left, on the upper screen
    bool bothScreens = false;  // the minigames, which need both: shown as one tall picture
    bool touchBack = false;    // of those a menu that is left only by touching its arrow
    bool hudLate = false;     // in a level, the next frame has only a part of the HUD
    bool paused = false;       // in a level, the pause menu is open (on the top screen)
    bool menu = false;         // the game is in a menu (A accepts, B goes back) rather than in play
    int subSprites = 0;        // sprites the game drew on the bottom screen this frame
    // On the title screen, its menu on the bottom screen: -1 none (the new game's intro), 0 the first
    // menu (Mario Game, Mario vs. Luigi, Minigames, Options), 1 the file select, 4 Options; and its
    // phase: 0-1 coming in, 2 in place and waiting for the player, 3-6 chosen and going.
    int8_t titleMenu = -1;
    uint8_t titleMenuPhase = 0;
};

// Read the game's state (on the game's thread, after a frame).
GameState ReadState();
const char* SceneName(uint16_t scene);
// The same for a player: "World 1-1", "World 3 Castle", "World map" with "World 3", "Minigames" with "Picture Poker" (on the game's
// thread, after a frame).
struct Place { std::string name, more; };
Place PlaceNow(const GameState& state);
}
