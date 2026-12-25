// Save states: the whole console in a file (user/states/slot_N.state), to go back to later, also
// in a later session.
//
// A state is taken and put back between two game frames, on the game's thread: melonDS's own
// snapshot of the console (both CPUs, memory, the 2D and 3D engines, sound, timers), plus the
// program's own records about the game's memory (screen/extra.h) and a small picture for the menu.
// The cartridge's save memory is in melonDS's snapshot, but a load keeps the one the console has
// now: the save file always holds the player's latest save, and loading an older state never
// takes it back (the game saves its own progress again when the player saves).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace melonDS { class NDS; }

namespace states
{
constexpr int kSlots = 8;

// At start: where the states are, and what a state must have been made with to be loaded here
// (the ROM, and the layout of this build's console: another build's states may not fit it).
void Setup(const std::string& userDir, const std::string& romSha1, const std::string& programVersion);
std::string SlotPath(int slot);   // slot 1 .. kSlots

// What a slot holds, for the menu (read from its file's start: quick).
struct Info
{
    bool used = false;          // a file is there
    bool usable = false;        // and this program can load it
    std::string why;            // why not, in words (used but not usable)
    int64_t savedAt = 0;        // when (seconds since 1970)
    std::string when;           // "Nov 28, 9:40 PM"
    std::string where;          // where the game was ("in a level")
    std::string version;        // the program that saved it
    int thumbW = 0, thumbH = 0;
    std::vector<uint32_t> thumb;   // its picture, B G R A bytes (as melonDS's pictures)
};
Info ReadInfo(int slot);
// Raised each time a state file has been written (the menu reads its slots again).
uint32_t Generation();

// What goes into a state besides the console.
struct Extra
{
    std::string where;
    int thumbW = 0, thumbH = 0;
    std::vector<uint32_t> thumb;
    std::vector<uint8_t> modules;   // nsmb::SaveExtra()
};

// On the game's thread, between frames. Save: the console as it is now into the slot (the file
// is compressed and written by a thread of its own, the game goes on at once). Load: the slot's
// state into the console, its modules' records into modules. Both: "" when done, else why not
// (a load that fails leaves the console as it was).
std::string Save(melonDS::NDS& nds, int slot, Extra extra);
std::string Load(melonDS::NDS& nds, int slot, std::vector<uint8_t>& modules, std::string* savedWhen = nullptr);

// Waits for the files still being written (before the program ends).
void FinishWrites();
}
