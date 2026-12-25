// What the frontend shares with its melonDS Platform implementation (platform.cpp).
#pragma once
#include <atomic>
#include <cstdint>
#include <string>

namespace host
{
extern std::string UserDir;             // user/ beside the program: saves, settings, logs, the game library
extern std::atomic<bool> StopRequested; // the console stopped itself
extern bool CoreDebugLog;               // melonDS's debug-level messages in the log
// The game wrote to its save memory (the frontend writes the save file). tag: the cartridge's
// (null for the console being played; a test's second console has its own).
void SaveWritten(const uint8_t* data, uint32_t len, uint32_t offset, uint32_t count, void* tag);
// While set, the save memory's writes are not written to the save file (a save state being
// loaded puts its own copy of the save memory in the cartridge: the file keeps the player's).
extern std::atomic<bool> SaveWritesBlocked;
extern std::atomic<bool> Blowing;       // the player blows into the microphone (platform.cpp makes the sound of it)
}
