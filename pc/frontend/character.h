// What comes with a character that plays in Mario's place, beside its models (render/models.h): its sounds, and its name in the
// words that a level is won with ("Sonic Clear"). A character's file is tools/characters/make_character.py's.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace melonDS { struct SoundSwaps; }

namespace character
{
struct Parts
{
    std::array<float, 3> color = {1.0f, 0.1f, 0.0f};        // the character's own, 0 to 1
    std::shared_ptr<const melonDS::SoundSwaps> sounds;      // null: none, Mario's voice stays
    bool jumps = false;                                     // a jump is among them
};
Parts Read(const std::string& path);

// "NAME Clear" in place of "Mario Clear": four sprites side by side, 64, 64, 64 and 32 pixels wide, 32 high.
struct Words
{
    static constexpr int kWidth = 224, kHeight = 32, kFiner = 8;
    std::vector<uint8_t> pixels;                            // of all four, by rows: numbers of colors
    int row = 1;                                            // of the game's palette, for the DS's look
    struct Look { int row; std::vector<uint8_t> rgba; };    // kFiner times as large, for the other look: in that row's place
    std::array<Look, 3> looks;                              // in its colors, and the two that it flashes in before
    std::array<std::array<uint16_t, 16>, 3> palettes;       // the game's, of those rows
};

// The game as the console has it, whose file with those words is put in place.
class ClearWords
{
public:
    // rom: may be written to; stays there until Set isn't called any more.
    bool Open(uint8_t* rom, size_t size, std::string& why);
    // name "": Mario's own words. False: they stay, for the reason in why.
    bool Set(const std::string& name, const std::array<float, 3>& color, std::string& why);
    const Words& Now() const { return words; }
    int Row() const { return words.row; }                   // what the game's list of palettes gets (1: Mario's)

private:
    uint8_t* file = nullptr;
    std::vector<uint8_t> own;                               // the file as it was
    std::vector<uint8_t> colors;                            // the palettes
    Words words;
};
}
