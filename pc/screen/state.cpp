// Where the game is (state.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "state.h"

#include "PC/Link.hpp"
#include "PC/Values.hpp"
#include "game_host.h"

#include <iterator>

namespace nsmb
{
namespace
{
const uint32_t kBootMinigames = 1;      // App::BOOT_MINIGAMES
const uint32_t kObjectId = 0xC;         // Base::id

// The minigames for one player, from 0x154 on; the ones before them are menus.
const uint16_t kFirstMenu = 0x148, kFirstMinigame = 0x154, kFirstVersus = 0x166;
const char* const kMinigames[kFirstVersus - kFirstMinigame] = {
    "Memory Match", "Wanted!", "Bob-omb Squad", "Lakitu Launch", "Sort or 'Splode", "Mario's Slides", "Bounce and Trounce",
    "Snowball Slalom", "Coincentration", "Picture Poker", "Puzzle Panel", "Pair-a-Gone", "Trampoline Time", "Which Wiggler?",
    "Hide and Boo Seek", "Balloon Racing", "Whack-a-Monty", "Danger, Bob-omb! Danger!"};
}

GameState ReadState()
{
    GameState s;
    if (!game::Loaded()) return s;
    static const uint32_t currentScene = game::Symbol("_ZN5Scene14currentSceneIDE");
    static const uint32_t actorFreezeFlag = game::Symbol("_ZN5Stage15actorFreezeFlagE");
    static const uint32_t subSlotsLeft = game::Symbol("_ZN3OAM15objSlotsLeftSubE");
    static const uint32_t optionsStep = game::Symbol("_ZN11OptionsMenu4stepE");     // of the world map's options
    s.scene = game::At<uint16_t>(currentScene);
    // The minigames are a program of their own, which has its own scenes.
    static const uint32_t bootTarget = game::Symbol("_ZN3App10bootTargetE");
    static const uint32_t minigameScene = game::Symbol("_ZN8Minigame5Scene12currentSceneE");
    if (game::At<uint32_t>(bootTarget) == kBootMinigames)
    {
        const uint32_t object = game::At<uint32_t>(minigameScene);
        s.scene = object ? game::At<uint16_t>(object + kObjectId) : (uint16_t)Scene::MinigameMenu;
        // (while one gives way to the next)
        if (s.scene < (uint16_t)Scene::MinigameMenu || s.scene >= (uint16_t)Scene::Invalid) s.scene = (uint16_t)Scene::MinigameMenu;
        s.bothScreens = s.menu = true;
        s.touchBack = s.scene > kFirstMenu && s.scene < kFirstMinigame;
        return s;
    }
    static const uint32_t message = game::Symbol("PC_message");
    if (game::At<uint32_t>(message) == PC_MESSAGE_INTERRUPTED)
    {
        s.stopped = s.menu = true;
        return s;
    }
    const uint32_t left = game::At<uint16_t>(subSlotsLeft);
    s.subSprites = left <= 128 ? 128 - (int)left : 0;
    const Scene scene = (Scene)s.scene;
    const bool menuScene = scene == Scene::TitleScreen || scene == Scene::VSMenu || scene == Scene::VSConnect ||
                           scene == Scene::Save || scene == Scene::CorruptedSave ||
                           scene == Scene::SoundTest;
    // (the title scene also plays the intro, on the top screen, with nothing on the bottom one)
    s.bottomMenu = menuScene && (s.subSprites > 0 || scene == Scene::VSConnect || scene == Scene::VSMenu);
    if (scene == Scene::TitleScreen)
    {
        if (const uint32_t v = game::GetValue(PC_OUT_TITLE_MENU))
        {
            s.titleMenu = (int8_t)(v & 0xFF);
            s.titleMenuPhase = (uint8_t)(v >> 8);
            if (s.titleMenu > 0) s.bottomMenu = true;       // (its files have left, or are yet to come)
        }
    }
    // The pause menu of a level (on the upper screen) stops the actors with bit 7.
    s.paused = scene == Scene::Stage && (game::At<uint8_t>(actorFreezeFlag) & 0x80) != 0;
    // Its options and those of the world map's are on the bottom screen, once the rest there has left (step 1; the map's is still to
    // be seen in step 2) and until it comes back (10; the frame after that still lacks most of a level's HUD).
    static uint8_t lastStep = 0;
    const uint8_t step = game::At<uint8_t>(optionsStep);
    if ((s.paused || scene == Scene::Worldmap) && step > (s.paused ? 1 : 2) && step < 10) s.bottomMenu = true;
    s.hudLate = s.paused && step == 10 && lastStep == 9;
    lastStep = step;
    s.menu = s.bottomMenu || s.paused || scene == Scene::Worldmap || scene == Scene::VSResults;
    return s;
}

const char* SceneName(uint16_t scene)
{
    switch ((Scene)scene)
    {
    case Scene::Boot: return "starting up";
    case Scene::Connect: return "connecting";
    case Scene::Debug: return "debug";
    case Scene::Stage: return "in a level";
    case Scene::TitleScreen: return "the title screen";
    case Scene::VSMenu: return "the Mario vs. Luigi menu";
    case Scene::VSConnect: return "connecting for Mario vs. Luigi";
    case Scene::Save: return "saving";
    case Scene::World: return "the world";
    case Scene::Worldmap: return "the world map";
    case Scene::VSResults: return "Mario vs. Luigi results";
    case Scene::CorruptedSave: return "a damaged save";
    case Scene::Ending: return "the ending";
    case Scene::StageIntro: return "a level's start card";
    case Scene::GameOver: return "game over";
    case Scene::VSStageIntro: return "a Mario vs. Luigi start card";
    case Scene::SoundTest: return "the sound test";
    case Scene::Key: return "key";
    case Scene::Invalid: return "none yet";
    default:
        if (scene >= kFirstMinigame && scene < kFirstVersus) return kMinigames[scene - kFirstMinigame];
        return scene >= (uint16_t)Scene::MinigameMenu && scene < (uint16_t)Scene::Invalid ? "the minigames" : "an unknown scene";
    }
}

Place PlaceNow(const GameState& state)
{
    if (state.scene >= kFirstVersus && state.scene < (uint16_t)Scene::Invalid) return {"Vs. Battle", ""};
    if (state.scene >= (uint16_t)Scene::MinigameMenu && state.scene < (uint16_t)Scene::Invalid)
        return {"Minigames", state.scene >= kFirstMinigame ? SceneName(state.scene) : ""};
    static const uint32_t versus = game::Symbol("_ZN4Game6vsModeE"), node = game::Symbol("_ZN4Game16currentWorldNodeE"),
        save = game::Symbol("_ZN4Save8mainSaveE");
    const uint32_t kCurrentWorld = 0x20;                    // MainSave
    const Scene scene = (Scene)state.scene;
    if (scene == Scene::VSMenu || scene == Scene::VSConnect || scene == Scene::VSResults || scene == Scene::VSStageIntro) return {"Mario vs. Luigi", ""};
    if (!versus || !node || !save) return {};
    const std::string world = "World " + std::to_string(game::At<uint32_t>(save + kCurrentWorld) % 8 + 1);
    switch (scene)
    {
    case Scene::Stage:
    case Scene::StageIntro:
    {
        if (game::At<uint32_t>(versus)) return {"Mario vs. Luigi", ""};
        // (WorldmapNodeType, decomp/include/WorldMap/WorldMap.hpp)
        static const char* const kNodes[] = {
            "", "-1", "-2", "-3", "-4", "-5", "-6", "-7", "-8", "-A", "-B", "-C", " Ghost House", " Tower", " Castle", "", " Cannon",
            " Toad House", " Toad House", " Toad House", "", " Tower 2", " Castle", " Toad House"};
        const uint32_t kind = game::At<uint32_t>(node);
        return {world + (kind < std::size(kNodes) ? kNodes[kind] : ""), ""};
    }
    case Scene::World:
    case Scene::Worldmap:
    case Scene::Save: return {"World map", world};
    case Scene::Ending: return {"The ending", ""};
    case Scene::GameOver: return {"Game over", ""};
    default: return {"Title screen", ""};
    }
}
}
