#pragma once

#include "Entity/Process.hpp"
#include "Graphics/View.hpp"

// What the title screen's 3D picture is seen through: object 323. It always shows the same place; the scene shakes it.
class TitleScreenCamera : public FixedOrthoView {
public:
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~TitleScreenCamera() {}

    static Object* construct();
    static const ObjectProfile profile;

private:
    void setOrtho(fx32 top, fx32 bottom, fx32 left, fx32 right);
};
CHECK_SIZEOF(TitleScreenCamera, 0x108);
