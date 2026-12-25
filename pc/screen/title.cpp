// The title screen goes straight to the file select (user's choice, 2026-11-28), which has the rows for
// the minigames and Mario vs. Luigi (pc/game/TitleRows.cpp).
//
// The game's first menu (Mario Game, Mario vs. Luigi, Minigames, Options, on the bottom screen)
// waits out of sight: the window shows the title screen with "Press any button to start" under the
// logo (frontend/ui.cpp). The player's button then becomes A for that menu (its cursor starts on Mario
// Game; the player's own keys do not reach it), so the game's sound comes with the press, and the
// window shows the file select as it slides in, which does not get that press. B on the file select
// goes back to the title screen, which waits for a button again.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "title.h"

#include <atomic>
#include <cstdio>

#include "extra.h"
#include "state.h"

namespace nsmb
{
namespace
{
const uint32_t kKeyA = 1u << 0;

bool enabled = true;
bool entered = false;   // the player pressed a button on the title: the file select is shown
bool pending = false;   // pressed: on the way to the file select
bool swallow = false;   // the keys (or touch) of that press are held back until let go
uint32_t pulse = 0;
uint32_t prevKeys = 0;
bool hold = false;
bool touchOk = true;
std::atomic<TitlePrompt> prompt{TitlePrompt::None};
std::atomic<bool> cameBack{false};
int filesStay = 0;      // game frames the lower screen is still shown for, until the program's black covers the change
}

void TitleSaveExtra(ExtraWriter& w)
{
    w.Put(entered);
    w.Put(pending);
    w.Put(swallow);
    w.Put(pulse);
    w.Put(hold);
}

bool TitleLoadExtra(ExtraReader& r)
{
    bool e = false, p = false, s = false, h = false;
    uint32_t pu = 0;
    r.Get(e);
    r.Get(p);
    r.Get(s);
    r.Get(pu);
    r.Get(h);
    if (!r.ok) return false;
    entered = e;
    pending = p;
    swallow = s;
    pulse = pu;
    hold = h;
    // (the keys held now are the player's of now: a button held through the load is not a press)
    prevKeys = ~0u;
    return true;
}

void SetTitleSkip(bool on) { enabled = on; }
bool TitleHoldsLogo() { return hold; }
bool TitleTouch() { return touchOk; }
TitlePrompt TitlePromptNow() { return prompt; }
bool TitleCameBack() { return cameBack; }

void TitleAfterFrame(GameState& gs)
{
    if (enabled && entered && gs.scene == (uint16_t)Scene::TitleScreen && gs.titleMenu == 0 && !cameBack)
    {
        cameBack = true;
        filesStay = 3;
    }
    if (filesStay > 0)
    {
        filesStay--;
        gs.bottomMenu = true;
    }
    else if (hold) gs.bottomMenu = false;
}

uint32_t TitleKeys(const GameState& gs, uint32_t keys, bool touching, bool clicked)
{
    const uint32_t pressed = keys & ~prevKeys;
    prevKeys = keys;
    hold = false;
    touchOk = true;
    prompt = TitlePrompt::None;
    if (!enabled || gs.scene != (uint16_t)Scene::TitleScreen || gs.titleMenu < 0)
    {
        entered = pending = swallow = false;
        cameBack = false;
        return keys;
    }
    const bool press = pressed != 0 || clicked;
    const bool waiting = gs.titleMenuPhase == 2;   // (the menu in place, taking the player's keys)
    switch (gs.titleMenu)
    {
    case 0:   // the game's first menu (Mario Game, Mario vs. Luigi, ...)
        if (entered)
            fprintf(stderr, "title: back to the title screen\n");
        entered = swallow = false;
        hold = true;
        touchOk = false;
        // Phase 0: none yet (the title coming in, or a file chosen and the intro playing, both on the
        // top screen): the player's keys go on (they skip the intro) and are not the title's.
        if (gs.titleMenuPhase == 0)
        {
            pending = false;
            return keys;
        }
        if (press && !pending) fprintf(stderr, "title: a button\n");
        pending = pending || press;
        prompt = pending ? TitlePrompt::Pressed : TitlePrompt::Waiting;
        // A for the game when the player has pressed and the menu waits.
        if (!waiting || !pending)
        {
            pulse = 0;
            return 0;
        }
        return (pulse++ % 8) < 2 ? kKeyA : 0;
    case 1:   // the file select
        // Back from the minigames or Mario vs. Luigi, the game begins with it.
        if (!entered && !pending && gs.titleMenuPhase <= 1)
        {
            entered = true;
            fprintf(stderr, "title: back to the file select\n");
        }
        if (!entered)
        {
            // (not pressed: from a save state of before v0.0.1k, where it waited here)
            pending = pending || press;
            if (!pending)
            {
                hold = true;
                touchOk = false;
                prompt = TitlePrompt::Waiting;
                return 0;
            }
            entered = true;
            pending = false;
            swallow = true;
            cameBack = false;
            fprintf(stderr, "title: the file select\n");
        }
        if (swallow && (keys || touching))
        {
            touchOk = false;
            return 0;
        }
        swallow = false;
        return keys;
    default:  // (Options and the rest: not reached from the title now)
        swallow = false;
        return keys;
    }
}
}
