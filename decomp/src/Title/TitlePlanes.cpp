// ov009
#include "Title/TitleDemo.hpp"
#include "Graphics/GFX.hpp"

#define COVER_TOP 160                   // the lines below show no actors in WindowCtrl::COVER_BOTTOM

void TitlePlanes::setActorsBehind()
{
    G2_SetBG0Priority(1);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(0);
    G2_SetBG3Priority(2);
    order = ACTORS_BEHIND;
}

void TitlePlanes::setActorsInFront()
{
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(2);
    order = ACTORS_IN_FRONT;
}

void WindowCtrl::detach()
{
    GFX::activeWindows = NULL;
}

void WindowCtrl::setMode(u8 mode)
{
    dirty = true;
    this->mode = mode;
}

void WindowCtrl::update()
{
    if (!dirty)
        return;
    dirty = false;
    if (lastMode == mode)
        return;
    lastMode = mode;
    if (lastMode == COVER_BOTTOM) {
        GX_SetVisibleWnd(GX_WND_W0);
        G2_SetWnd0InsidePlane(GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ, true);
        G2_SetWndOutsidePlane(GX_PLANE_BG0 | GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ, true);
        G2_SetWnd0Position(0, COVER_TOP, GX_LCD_WIDTH - 1, GX_LCD_HEIGHT);
    } else {
        GX_SetVisibleWnd(GX_WND_NONE);
    }
}

void WindowCtrl::attach()
{
    GFX::activeWindows = this;
    dirty = false;
    mode = OFF;
    lastMode = OFF;
}
