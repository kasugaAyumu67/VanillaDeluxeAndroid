#pragma once

#include "Math/Rect.hpp"
#include "Math/Vec.hpp"

// A part of the area that the camera stays in.
class StageView {
public:
    struct Rect {
        u16 x;
        u16 y;
        u16 width;
        u16 height;

        static bool overlaps(const Rect& a, const Rect& b);
        static bool contains(const Vec3& position, const Rect& rect);
    };

    Rect rect;
    u8 id;
    u8 cameraSettingsID;            // of a StageCameraInfo
    u8 bgmID;                       // SND::Internal::Music
    u8 backgroundID;                // of a StageScreen
    u8 tilesetID;
    u8 foregroundID;
    u8 lightType;
    u8 progressPathID;              // the path the progress bar follows

    // The id of the view something is in, or NO_VIEW.
    static u8 getAt(const Rect& rect);
    static u8 getAt(const Vec3& position);

    static u16 getHeight(u8 viewID);            // in pixels, less one
    static u16 getWidth(u8 viewID);
    static u8 getProgressPathID(u8 viewID);
    static u8 getLightType(u8 viewID);
    static u8 getForegroundID(u8 viewID);
    static u8 getTilesetID(u8 viewID);
    static u8 getBackgroundID(u8 viewID);
    static u8 getCameraSettingsID(u8 viewID);
    static StageView* get(u8 id, Rectangle<fx32>* outRect);
};
CHECK_SIZEOF(StageView, 0x10);

// A rectangle that objects refer to by its number.
class StageZone {
public:
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    u8 id;
    u8 unk9;
    u8 unkA;
    u8 unkB;

    static StageZone* get(u8 id, Rectangle<fx32>* outRect);
};
CHECK_SIZEOF(StageZone, 0xC);
