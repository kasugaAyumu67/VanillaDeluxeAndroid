#pragma once

#include "Minigame/Fader.hpp"
#include "Nitro/Gx.hpp"
#include "Net/Net.hpp"

namespace Minigame {

// Opens the next scene from a growing star or circle in the middle of both screens, and closes the last one the same way.
// Two windows are what is open: the hardware gets new borders for them in every line.
class ShapeFader : public ColorFader {
public:
    enum Shape {
        STAR,                           // on white
        PLAIN,                          // no shape: a ColorFader
        CIRCLE                          // on black
    };

    enum State { IDLE, OPENING, OPEN, CLOSING, CLOSED };

    bool unkE;
    bool interruptsOn;                  // the line interrupts belong to the fader
    s32 state;                          // State, for the shapes
    s32 shape;
    s32 nextShape;                      // once this one is done
    fx32 size;                          // of the shape, in pixels from the middle; 512: everything is open
    fx32 speed;
    fx32 acceleration;
    bool shapePending;                  // nextShape is set

    ShapeFader();
    virtual ~ShapeFader();
    virtual void update();
    virtual bool fadeIn(s32 frames, s32 unused);        // 0: at once, otherwise as long as the shape always takes
    virtual bool fadeOut(s32 frames, s32 unused);
    virtual bool isFadedIn();
    virtual bool isFadedOut();
    virtual bool isFading();
    virtual void setFadedOut();
    virtual void setFadedIn();

    bool setShape(s32 shape);           // true: only after the fade that is going on
    void reset();
    void draw();
    void drawStar();
    void drawCircle();
    void startWindows();
    void stop();                        // the interrupts and the windows

    static void resetInstance();
};
CHECK_SIZEOF(ShapeFader, 0x2C);

extern ShapeFader shapeFader;
extern bool shapeFadeStarted;           // shapeFader closed the last scene: the next one opens with it
extern bool noSubScreenWindows;         // a menu or game shows its own windows there

// The borders in every line; some games use them for their own effects.
struct LineWindows {
    u8 right0;                          // window 0 is the right half
    u8 left0;
    u8 right1;
    u8 left1;
};
CHECK_SIZEOF(LineWindows, 4);

#define LINE_WINDOWS_CLOSED 0x80807F7F

extern LineWindows lineWindows[2][GX_LCD_HEIGHT];
extern s32 shownLineWindows;            // the one of the two that the interrupts read
extern s32 readyLineWindows;            // what they go on with in the next frame

// Fades wait in this state of the connection, which never comes.
inline bool canFade()
{
    return !(Net::connectionState == Net::NET_UNUSED && Net::sessionState != Net::SESSION_WAITING);
}

}
