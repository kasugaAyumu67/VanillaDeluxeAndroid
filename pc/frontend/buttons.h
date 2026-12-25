// The player's buttons on their way from the program, which looks at them for every picture, to the game, which does once a game
// frame: a press stays until the game has seen it, however short it was, and so does letting go between two presses.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <mutex>

class Buttons
{
public:
    // What is held now (the main thread's, for each picture).
    void Set(uint32_t held)
    {
        std::lock_guard<std::mutex> lock(Lock);
        Pressed |= held & ~Held;
        LetGo |= Held & ~held;
        Held = held;
    }
    // For the game's next frame (its thread's).
    uint32_t Next()
    {
        std::lock_guard<std::mutex> lock(Lock);
        const uint32_t now = Held | Pressed;
        const uint32_t again = now & Seen & LetGo;      // (let go and pressed since: up for this frame, down in the next)
        const uint32_t keys = now & ~again;
        Pressed = again;
        LetGo = 0;
        Seen = keys;
        return keys;
    }
    // What was only pressed for a moment while the game did not run is not for it.
    void Forget()
    {
        std::lock_guard<std::mutex> lock(Lock);
        Pressed = LetGo = 0;
    }

private:
    std::mutex Lock;
    uint32_t Held = 0, Pressed = 0, LetGo = 0, Seen = 0;
};
