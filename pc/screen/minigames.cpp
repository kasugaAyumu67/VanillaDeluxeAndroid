// The minigames' pointer (minigames.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "minigames.h"

#include <algorithm>
#include <cmath>

namespace nsmb
{
namespace
{
enum : uint32_t
{
    kA = 1 << 0, kB = 1 << 1, kRight = 1 << 4, kLeft = 1 << 5, kUp = 1 << 6, kDown = 1 << 7, kDirections = kRight | kLeft | kUp | kDown,
    kBlow = 1 << 8 | 1 << 9 | 1 << 10 | 1 << 11     // R, L, X, Y
};
const float kStickSpeed = 330.0f, kPadSpeed = 170.0f;       // DS pixels a second
const float kDeadZone = 0.12f;
const double kShown = 10.0;                                 // seconds after it was last used
}

void MinigamePointer::Update(bool isOn, bool back, double now, uint32_t& keys, float x, float y)
{
    const float dt = (float)std::clamp(now - last, 0.0, 0.05);
    last = now;
    if (isOn && !on) px = 128.0f, py = 96.0f, shownUntil = 0;
    on = isOn;
    down = goesBack = blows = false;
    if (!on) return;

    const float length = std::sqrt(x * x + y * y);
    float speed = 0.0f;
    if (length > kDeadZone)
    {
        // (slowly near the middle, to aim)
        const float far = std::min((length - kDeadZone) / (1.0f - kDeadZone), 1.0f);
        speed = kStickSpeed * far * far;
        x /= length, y /= length;
    }
    else if (keys & kDirections)
    {
        x = (float)((keys & kRight) != 0) - (float)((keys & kLeft) != 0);
        y = (float)((keys & kDown) != 0) - (float)((keys & kUp) != 0);
        speed = x != 0 && y != 0 ? kPadSpeed * 0.7071f : kPadSpeed;
    }
    px = std::clamp(px + x * speed * dt, 0.0f, 255.0f);
    py = std::clamp(py + y * speed * dt, 0.0f, 191.0f);
    down = (keys & kA) != 0;
    blows = (keys & kBlow) != 0;
    goesBack = back && !down && (keys & kB);
    if (speed > 0.0f || down) shownUntil = now + kShown;
    keys &= ~(kA | kDirections | kBlow);
}

void MinigamePointer::Draw(render::Overlay& overlay, const render::Rect& screen, double now) const
{
    if (!on || now >= shownUntil) return;
    // A ring, smaller while it touches: what is under it stays in sight.
    const float k = screen.w / 256.0f, r = (down ? 5.5f : 7.5f) * k, line = 2.2f * k, rim = 1.0f * k;
    const float x = screen.x + (px + 0.5f) * k, y = screen.y + (py + 0.5f) * k;
    const float fade = (float)std::clamp((shownUntil - now) / 0.3, 0.0, 1.0);
    const float none[4] = {0.0f, 0.0f, 0.0f, 0.0f}, dark[4] = {0.05f, 0.05f, 0.1f, 0.9f * fade};
    const float inside[4] = {1.0f, 1.0f, 1.0f, (down ? 0.35f : 0.0f) * fade}, color[4] = {1.0f, 0.86f, 0.1f, fade};
    overlay.Box({x - r - rim, y - r - rim, 2 * (r + rim), 2 * (r + rim)}, r + rim, none, line + 2 * rim, dark);
    overlay.Box({x - r, y - r, 2 * r, 2 * r}, r, inside, line, color);
}
}
