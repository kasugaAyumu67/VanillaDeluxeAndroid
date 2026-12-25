// The game as the console's ARM9: the decompiled code, compiled for the PC (tools/pc/build.py), in the place of melonDS's
// interpreter. It runs on its own stacks inside the console's thread and gives the turn back when its time is over.
//
// The DS's memory is at the DS's own addresses in this process, so that the game's pointers are the console's.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace melonDS { class NDS; class ARMv5; }

namespace game
{
// Takes the addresses the game needs. To be called first thing in main(), before anything else gets them.
bool Reserve(std::string& why);
// The program (an ELF file, or the one inside the exe when path is empty) and the ROM its pictures and tables come from.
bool Load(const std::string& path, const uint8_t* rom, size_t romSize, std::string& why);
bool Loaded();

// The console's main memory becomes the game's, and its ARM9 the game. Before NDS::Reset and SetupDirectBoot.
void Attach(melonDS::NDS& nds);
// The start of the program, after NDS::Reset and SetupDirectBoot: its variables as at the start.
void Start(uint32_t resetParameter = 0);
// The game asked for a new start (App::reset) with this parameter: the console has to be reset, then Start.
bool ResetWanted(uint32_t& parameter);
// Why the game stopped for good, or empty.
const std::string& Stopped();

// Where a function or variable of the game is, by its name in the object files; 0 when there is none.
uint32_t Symbol(const std::string& name);
// "_ZN4Game4mainEv+0x12" for an address in the game's code or data.
std::string Name(uint32_t address);
// What the game's stack looks like: the functions whose return addresses are on it.
std::string Stack(uint64_t sp, int count);
template <class T> T& At(uint32_t address) { return *(T*)(uintptr_t)address; }
template <class T> T& Var(const char* name) { return At<T>(Symbol(name)); }

// A value for the game's PC code (decomp/include/PC/Values.hpp). It is kept when the game starts again.
void SetValue(int index, uint32_t value);
uint32_t GetValue(int index);
// What each of an engine's 128 sprites belongs to, as the game loaded them last (PCSprite of decomp/include/PC/Port.hpp).
struct SpriteOwner
{
    uint32_t owner;
    int16_t x, y;
    uint32_t picture;
};
const SpriteOwner* SpriteOwners(int engine);

// What a save state needs besides the console's own. A state is for the same program only (Program: its checksum).
uint32_t Program();
void SaveState(std::vector<uint8_t>& out);
bool CheckState(const uint8_t* data, size_t size);
void LoadState(const uint8_t* data, size_t size);       // after the console's state was loaded

// The handler for what ends the program while the game has its turn (it gets an EXCEPTION_POINTERS* in Windows, else a Signal*,
// and then those of the whole program), and the game's stack where it called the program last.
#ifndef _WIN32
struct Signal
{
    int number;
    void* info;             // siginfo_t*
    void* context;          // ucontext_t*
};
#endif
void OnFatal(long (*handler)(void*));
// What the game tells the program (PCEvent of decomp/include/PC/Achievements.hpp), on the thread the game runs on.
void OnEvent(uint32_t (*handler)(uint32_t event, uint32_t a, uint32_t b, uint32_t c));
uint64_t CallStack();

struct Counters
{
    uint64_t switches, reads, writes, copies, faults;
};
const Counters& GetCounters();
// The places in the game's code that reach the hardware with plain accesses (slow), the most frequent first.
std::string FaultPlaces(int count);
}
