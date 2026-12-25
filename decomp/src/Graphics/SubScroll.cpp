#include "Graphics/SubScroll.hpp"
#include "Game/Game.hpp"
#include "Nitro/Mi.hpp"

SubScroll::State SubScroll::state;

void SubScroll::set(s32 bg, s32 x, s32 y)
{
    state.x[bg] = x;
    state.y[bg] = y;
    state.changed[bg] = true;
}

void SubScroll::stop()
{
    if (Game::vblankCallback == onVBlank)
        Game::clearVBlankCallback();
}

void SubScroll::start()
{
    MI_CpuClear8(state.x, sizeof(state.x));
    MI_CpuClear8(state.y, sizeof(state.y));
    MI_CpuClear8(state.changed, sizeof(state.changed));
    Game::setVBlankCallback(onVBlank);
}

void SubScroll::onVBlank()
{
    apply(&state);
}

void SubScroll::apply(State* state)
{
    if (state->changed[0]) {
        G2S_SetBG0Offset(state->x[0], state->y[0]);
        state->changed[0] = false;
    }
    if (state->changed[1]) {
        G2S_SetBG1Offset(state->x[1], state->y[1]);
        state->changed[1] = false;
    }
    if (state->changed[2]) {
        G2S_SetBG2Offset(state->x[2], state->y[2]);
        state->changed[2] = false;
    }
    if (state->changed[3]) {
        G2S_SetBG3Offset(state->x[3], state->y[3]);
        state->changed[3] = false;
    }
}

void Game::clearVBlankCallback()
{
    vblankCallback = NULL;
}

void Game::setVBlankCallback(void (*callback)())
{
    vblankCallback = callback;
}
