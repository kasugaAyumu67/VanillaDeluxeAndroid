#pragma once

#include "Entity/Object.hpp"
#include "Math/Vec.hpp"

// What the scene is seen through.
class View : public Object {
public:
    MtxFx44 unk5C;
    MtxFx43 viewMatrix;

    View() { MTX_Identity44_(&unk5C); MTX_Identity43_(&viewMatrix); }
    virtual s32 onRender();
    virtual ~View();
};
CHECK_SIZEOF(View, 0xCC);

// Without perspective.
class OrthoView : public View {
public:
    Vec3 target;                    // what it looks at
    Vec3 position;
    Vec3 up;
    Vec3s rotation;

    OrthoView() {}
    virtual ~OrthoView();
};
CHECK_SIZEOF(OrthoView, 0x108);

class FixedOrthoView : public View {
public:
    Vec3 target;
    Vec3 position;
    Vec3 up;
    Vec3s rotation;

    FixedOrthoView() {}
    virtual ~FixedOrthoView();
};
CHECK_SIZEOF(FixedOrthoView, 0x108);

class PerspView : public View {
public:
    Vec3 target;
    Vec3 position;
    Vec3 up;
    Vec3s rotation;

    PerspView() {}
    virtual ~PerspView();
};
CHECK_SIZEOF(PerspView, 0x108);
