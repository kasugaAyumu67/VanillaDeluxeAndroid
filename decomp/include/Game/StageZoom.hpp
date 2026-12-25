#pragma once

#include "Game/Stage.hpp"
#include "Math/Vec.hpp"

// How large the camera shows the stage. A zoom above 1 shows more of it. See Stage::setZoom() for the usual way.
namespace Stage {

enum ZoomMode {                         // zoomMode
    ZOOM_PLAYERS,                       // each player's own, by setZoom() and zoomRequests
    ZOOM_FITS_POINTS,                   // so that the points from addZoomPoint() are on the screen
    ZOOM_GOES_BACK,                     // no points any more
    ZOOM_LINEAR                         // like ZOOM_PLAYERS, only the steps of the first player's
};

void resetZoom(fx32 zoom);                              // for everyone, at once, when an area starts
void resetPlayerZoom(fx32 zoom, u8 playerID);
void jumpToZoom(fx32 zoom, u8 playerID);                // the requests stay
void clearZoomRequests(s32 playerID);
void updateZoom();                                      // every frame

void addZoomPoint(fx32 x);                              // every frame, by up to two objects such as a boss

enum FocusFlag {
    FOCUS_MOVES_SLOWLY = 1,             // the zoom stays with one of these
    FOCUS_KEEPS_ZOOM = 2,
    FOCUS_ON_PLAYER = 8,
    FOCUS_LITTLE_ZOOM = 0x80000000      // instead of one by the distance
};

// Every frame: the players of a view see the place between them and a point.
void focusBetween(const Vec3& point, u32 flags, s32 viewID);
void resetFocus();                                      // where the players are

extern u8 zoomClamped[2];               // to what StageLayout::clampZoom() lets through
extern u8 zoomUnused[2];
extern u8 focusedBetween[2];
extern u16 zoomBackDelay;               // frames until ZOOM_FITS_POINTS makes everything larger again
extern s32 zoomInSpeed;                 // of ZOOM_FITS_POINTS, in 1/4096 of a fx32
extern s32 zoomOutSpeed;
extern fx32 zoomPushX;                  // how far it moves the camera to the left
extern s32 zoomTime[2];                 // what setZoom() was given; nothing reads it
extern fx32 focusX[2];
extern fx32 baseZoom[2];                // what setZoom() makes of it, on its way to targetZoom
extern fx32 zoomStep[2];
extern fx32 targetZoom[2];
extern fx32 requestedZoom[2];           // a factor for baseZoom, by zoomRequests
extern fx32 zoomPoints[2];              // of this frame; 0 for none

extern const s16 requestZooms[ZOOM_REQUEST_COUNT];

}
