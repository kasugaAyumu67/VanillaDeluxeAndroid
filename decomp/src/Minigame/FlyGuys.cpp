// ov127
#include "Math/Math.hpp"
#include "Minigame/FlyGuy.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define SMALL FX32(1)
#define LARGE 0x1998                    // 1.6

#define SETUP(scale, velocityX, velocityY, minX, maxX, minY, maxY, x, y, motion) \
    { scale, { FX32(velocityX), FX32(velocityY), 0 }, FX32(minX), FX32(maxX), FX32(minY), FX32(maxY), \
      { FX32(x), FX32(y), 0 }, FlyGuy::motion }

// Extra ones at the start: the corners of the upper screen.
static const FlyGuy::Setup extraSetups[4][4] = {
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, 120, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, 104, 120, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, 24, 120, 104, 120, TRIANGLE),
        SETUP(SMALL, 0, -1, -192, 192, -192, 192, 104, 120, AROUND_TOP_SCREEN)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, 120, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, -104, 120, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, 24, 120, -104, 120, TRIANGLE),
        SETUP(SMALL, 0, 1, -192, 192, -192, 192, -104, 120, AROUND_TOP_SCREEN)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, 24, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, 104, 24, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, -24, 24, 104, 24, TRIANGLE),
        SETUP(SMALL, -1, 0, -192, 192, -192, 192, 104, 24, AROUND_TOP_SCREEN)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, 24, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, -104, 24, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, -24, 24, -104, 24, TRIANGLE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, 24, AROUND_TOP_SCREEN)
    }
};

// For those that come later: a place each, and what they do there.
static const FlyGuy::Setup slowSetups[9][2] = {
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 104, 120, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, 104, 120, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, -104, 120, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, -104, 120, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 104, 24, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, 104, 24, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, -104, 24, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, -104, 24, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 104, -24, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, 104, -24, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, -104, -24, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, -104, -24, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 104, -192, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -8, 96, 104, -192, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, -104, -192, SIDE_TO_SIDE),
        SETUP(LARGE, 1, 1, -192, 192, -8, 96, -104, -192, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 0, -192, SIDE_TO_SIDE),
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 0, -144, SIDE_TO_SIDE)
    }
};

// The first three.
static const FlyGuy::Setup formations[15][3] = {
    {
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, -64, -203, HOVER),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, 0, -203, HOVER),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, 64, -203, HOVER)
    },
    {
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, -96, -203, HOVER),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, -64, -203, HOVER),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, 96, -203, HOVER)
    },
    {
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, -64, -203, HOVER),
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 0, -144, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, 64, -203, HOVER)
    },
    {
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, -64, -203, SIDE_TO_SIDE),
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, -32, -155, SIDE_TO_SIDE),
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 0, -107, SIDE_TO_SIDE)
    },
    {
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, -96, -112, UP_AND_DOWN),
        SETUP(LARGE, 1, 0, -192, 192, -192, 192, 0, -203, SIDE_TO_SIDE),
        SETUP(LARGE, 0, 1, -192, 192, -96, 96, 96, -112, UP_AND_DOWN)
    },
    {
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, -64, -203, HOVER),
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, 0, -203, HOVER),
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, 64, -203, HOVER)
    },
    {
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, -96, -203, HOVER),
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, -64, -203, HOVER),
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, 96, -203, HOVER)
    },
    {
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, -64, -203, HOVER),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 0, -144, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 0, -192, 192, -192, 192, 64, -203, HOVER)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -64, -203, SIDE_TO_SIDE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -32, -155, SIDE_TO_SIDE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 0, -107, SIDE_TO_SIDE)
    },
    {
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, -96, -112, UP_AND_DOWN),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 0, -203, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, 96, -112, UP_AND_DOWN)
    },
    {
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, -96, 104, HOVER),
        SETUP(SMALL, 0.5, 0.25, -32, 32, 0, 128, 0, -203, DIAGONAL_BOUNDS),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, 96, 104, HOVER)
    },
    {
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, -96, -208, HOVER),
        SETUP(SMALL, 1, 1, -192, 192, -192, 192, 0, -32, DIAGONAL_BOX),
        SETUP(LARGE, 0, 0, -192, 192, -192, 192, 96, -208, HOVER)
    },
    {
        SETUP(SMALL, 1, -1, -96, 96, -192, -24, -96, -24, FALLING_LINE),
        SETUP(SMALL, 0, 1, 192, 192, -96, 96, 96, 104, UP_AND_DOWN),
        SETUP(SMALL, -1, -1, -96, 96, -192, -24, 96, -24, RISING_LINE)
    },
    {
        SETUP(SMALL, 1, 0.5, -32, 32, 0, 256, -64, -203, DIAGONAL_BOUNDS),
        SETUP(SMALL, 1, 0.5, -32, 32, 0, 256, 0, -203, DIAGONAL_BOUNDS),
        SETUP(SMALL, 1, 0.5, -32, 32, 0, 256, 64, -203, DIAGONAL_BOUNDS)
    },
    {
        SETUP(SMALL, 0, 1.25, -192, 192, -192, 192, -104, 120, AROUND_TOP_SCREEN),
        SETUP(SMALL, 0, -1.25, -192, 192, -192, 192, -104, -104, AROUND_BOTTOM_SCREEN),
        SETUP(SMALL, 0, 1.25, -192, 192, -192, 192, 104, -104, AROUND_BOTTOM_SCREEN)
    }
};

static const FlyGuy::Setup fastSetups[9][5] = {
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, 120, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, 104, 120, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, 24, 120, 104, 120, TRIANGLE),
        SETUP(SMALL, 0, -1, -192, 192, -192, 192, 104, 120, AROUND_TOP_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, 48, 120, 104, 120, RISING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, 120, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, -104, 120, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, 24, 120, -104, 120, TRIANGLE),
        SETUP(SMALL, 0, 1, -192, 192, -192, 192, -104, 120, AROUND_TOP_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, 48, 120, -104, 120, FALLING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, 24, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, 104, 24, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, -24, 24, 104, 24, TRIANGLE),
        SETUP(SMALL, -1, 0, -192, 192, -192, 192, 104, 24, AROUND_TOP_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, 24, 144, 104, 24, FALLING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, 24, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, -104, 24, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, -24, 24, -104, 24, TRIANGLE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, 24, AROUND_TOP_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, 24, 144, -104, 24, RISING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, -24, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, 104, -24, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, -72, -24, 104, -24, TRIANGLE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, -24, AROUND_BOTTOM_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, -192, -24, 104, -24, RISING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, -24, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -96, 96, -104, -24, UP_AND_DOWN),
        SETUP(SMALL, 1, 1, -104, 104, -72, -24, -104, -24, TRIANGLE),
        SETUP(SMALL, -1, 0, -192, 192, -192, 192, -104, -24, AROUND_BOTTOM_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, -192, -24, -104, -24, FALLING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, -192, SIDE_TO_SIDE),
        SETUP(SMALL, 0, 1, -192, 192, -8, 96, 104, -192, UP_AND_DOWN),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, -192, SIDE_TO_SIDE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 104, -192, AROUND_BOTTOM_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, -192, -24, 104, -192, FALLING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, -192, SIDE_TO_SIDE),
        SETUP(SMALL, 1, 1, -192, 192, -8, 96, -104, -192, UP_AND_DOWN),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, -104, -192, SIDE_TO_SIDE),
        SETUP(SMALL, -1, 0, -192, 192, -192, 192, -104, -192, AROUND_BOTTOM_SCREEN),
        SETUP(SMALL, -1, -1, -104, 104, -192, -24, -104, -192, RISING_LINE)
    },
    {
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 0, -192, SIDE_TO_SIDE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 0, -144, SIDE_TO_SIDE),
        SETUP(SMALL, 1, 0, -192, 192, -192, 192, 0, -96, SIDE_TO_SIDE),
        SETUP(SMALL, 2, 0, -192, 192, -192, 192, 0, -96, EVADE),
        SETUP(SMALL, 2, 0, -192, 192, -192, 192, 0, -48, EVADE)
    }
};

namespace FlyGuys {

FlyGuy* flyGuys;
s32 count;
s32 flyingCount;
s32 score;
BOOL showScore;
s32 stomperCount;
Stomper* stompers[STOMPER_COUNT];

s32 startArgument;                      // what start() was called with; nobody reads it
static s32 startFormation;
static s32 extraPlaces[3];              // the lines of extraSetups that are taken

static inline s32 getRandomBelow(s32 end)
{
    return (s32)(Net::getRandom12() * end) >> 12;
}

bool areAllHidden()
{
    for (s32 i = 0; i < count; i++) {
        if (!flyGuys[i].isInState(&FlyGuy::updateHidden))
            return false;
    }
    return true;
}

void leaveAll()
{
    for (s32 i = 0; i < count; i++)
        flyGuys[i].leave();
}

void enterSlow()
{
    for (s32 i = 0; i < count; i++) {
        if (flyGuys[i].isInState(&FlyGuy::updateHidden)) {
            s32 place = getRandomBelow(9);
            flyGuys[i].enter(&slowSetups[place][getRandomBelow(2)]);
            Math::stepFx<s32>(flyingCount, count, 1);
            return;
        }
    }
}

void enterFast()
{
    for (s32 i = 0; i < count; i++) {
        if (flyGuys[i].isInState(&FlyGuy::updateHidden)) {
            s32 place = getRandomBelow(9);
            flyGuys[i].enter(&fastSetups[place][getRandomBelow(5)]);
            Math::stepFx<s32>(flyingCount, count, 1);
            return;
        }
    }
}

void draw()
{
    for (s32 i = 0; i < count; i++)
        flyGuys[i].draw();
}

void update()
{
    for (s32 i = 0; i < count; i++)
        flyGuys[i].update();

    // Two that fly the same way in the same place push each other apart.
    for (s32 i = 0; i < count; i++)
        flyGuys[i].pushed = false;

    for (s32 i = 0; i < count; i++) {
        if (!flyGuys[i].canBePushed())
            continue;
        for (s32 j = i + 1; j < count; j++) {
            if (!flyGuys[j].canBePushed())
                continue;

            Vec3 distance = Vec3::sub(flyGuys[i].position, flyGuys[j].position);
            Vec3 velocity = Vec3::sub(flyGuys[i].velocity, flyGuys[j].velocity);
            if (distance.length() < FX32(18) && velocity.length() < 0x100 && distance.normalizeSafe()) {
                flyGuys[i].position += distance;
                flyGuys[j].position -= distance;
                flyGuys[i].pushed = true;
                flyGuys[j].pushed = true;
            }
        }
    }
}

void start(s32 unused, s32 formation)
{
    startFormation = formation;
    startArgument = unused;
    flyingCount = count;
    score = 0;

    for (s32 i = 0; i < count; i++) {
        if (i < 3) {
            flyGuys[i].phase = 0;
            flyGuys[i].start(&formations[startFormation][i]);
            flyGuys[i].updateMatrix();
        } else {
            s32 place = getRandomBelow(4);
            s32 motion = getRandomBelow(4);
            for (s32 j = 0; j < i - 3; j++) {
                if (place == extraPlaces[j]) {
                    place = getRandomBelow(4);
                    j = 0;              // the loop goes on with the second one, so two can still get the first one's place
                }
            }
            extraPlaces[i - 3] = place;
            flyGuys[i].phase = 0;
            flyGuys[i].start(&extraSetups[place][motion]);
            flyGuys[i].updateMatrix();
        }
    }
}

bool create(FlyGuy* flyGuys, s32 count)
{
    showScore = false;
    FlyGuys::count = count;
    flyingCount = count;
    FlyGuys::flyGuys = flyGuys;
    stomperCount = 0;

    for (s32 i = 0; i < FlyGuys::count; i++) {
        if (!FlyGuys::flyGuys[i].create())
            return false;
    }
    return true;
}

}
}
