// ov010
#include "Game/ViewShaker.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

fx32 ViewShaker::offsetX[2];
fx32 ViewShaker::offsetY[2];
ViewShaker::Config ViewShaker::active[2];

const ViewShaker::Direction ViewShaker::directions[DIRECTION_COUNT] = {
    { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }
};

const ViewShaker::Config ViewShaker::configs[KIND_COUNT] = {
    { 0, FX32(1.625), FX32(0.1015625), FX32(1.625), FX32(0.0625), TRIGGERS_MEGA_WALK },
    { 0, FX32(2), FX32(0.0625), FX32(1), FX32(0.0625), TRIGGERS_MEGA_WALK },
    { 0, FX32(4), FX32(0.0625), FX32(1), FX32(0.0625), TRIGGERS_MEGA_GROUND_POUND | TRIGGERS_MEGA_POUND },
    { 0, FX32(4), FX32(0.0625), FX32(1), FX32(0.0625), 0 },
    { 0, FX32(1.625), FX32(0.1015625), FX32(1.625), FX32(0.0625), 0 },
    { 0, FX32(1), FX32(0.0625), FX32(1), FX32(0.0625), 0 },
    { 0, FX32(4), FX32(0.03125), FX32(1), FX32(0.0625), 0 },
    { FX32(2), 1, FX32(0.015625), FX32(2), FX32(0.00390625), LESS_SIDEWAYS },
    { FX32(2), FX32(1), FX32(0.015625), FX32(2), FX32(0.00390625), 0 },
    { 0, FX32(18), FX32(0.046875), FX32(1), FX32(0.00390625), 0 }
};

void ViewShaker::start(u8 kind, u8 viewID, s8 playerID, bool triggerActions)
{
    Config config = configs[kind];
    setConfig(playerID & 1, config);
    if (!triggerActions)
        return;
    if (config.flags & TRIGGERS_MEGA_GROUND_POUND) {
        s32 player = playerID & 1;
        Stage::requests |= Stage::REQUEST_MEGA_GROUND_POUND_0 << player;
        Stage::megaGroundPoundRequestViews[player] |= 1 << viewID;
    }
    if (config.flags & TRIGGERS_MEGA_WALK) {
        Stage::requests |= Stage::REQUEST_MEGA_WALK;
        Stage::megaInteractionRequestViews |= 1 << viewID;
    }
    if (config.flags & TRIGGERS_MEGA_POUND) {
        Stage::requests |= Stage::REQUEST_MEGA_POUND;
        Stage::megaInteractionRequestViews |= 1 << viewID;
    }
}

void ViewShaker::start(u8 kind, u8 viewID, s8 playerID)
{
    start(kind, viewID, playerID, true);
    s32 otherID = playerID ^ 1;
    Player* other = Game::getPlayer(otherID);
    if (other != NULL && viewID == other->viewID)
        start(kind, viewID, otherID, false);
}

void ViewShaker::start(u8 kind, u8 viewID)
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && viewID == player->viewID)
            start(kind, viewID, i, false);
    }
}

void ViewShaker::setConfig(u8 playerID, const Config& config)
{
    active[playerID] = config;
}

void ViewShaker::reset()
{
    destroy();
}

void ViewShaker::update()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Config& config = active[i];
        if (config.width == 0)
            continue;
        fx32 end = config.end;
        fx32 width = config.width;
        const Direction& direction = directions[Net::getRandomBelow(DIRECTION_COUNT)];
        if (Math::lerpFx32(width, end, config.slowdown, config.maxStep, config.minStep) == 0 && end == 0) {
            offsetX[i] = 0;
            offsetY[i] = 0;
        } else {
            offsetX[i] = width * direction.x;
            offsetY[i] = width * direction.y;
            if (config.flags & LESS_SIDEWAYS)
                offsetX[i] /= 2;
        }
        config.width = width;
    }
}

void ViewShaker::destroy()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        active[i].end = 0;
        active[i].width = 0;
        offsetX[i] = 0;
        offsetY[i] = 0;
    }
}

void ViewShaker::create()
{
    destroy();
}
