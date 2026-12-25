#pragma once

#include "Math/Vec.hpp"

namespace Minigame {

#define SPRITE_POOL_SIZE 65

class SpritePool;

// ov129: something that comes and goes in a game, such as a flying coin or the "+1" for a point. The game has an array of
// each kind and a SpritePool for the array.
class PooledSprite {
public:
    Vec2 position;                      // in pixels
    s16 timer;                          // frames that are left, usually
    BOOL used;                          // setup() sets it; when the time is over the sprite clears it and calls remove()
    SpritePool* pool;
    PooledSprite* next;                 // of the used ones

    PooledSprite() {}
    ~PooledSprite() {}
    virtual void spawn(const void* arguments) = 0;
    virtual void update() = 0;
    virtual void draw() = 0;

    void add(SpritePool* pool);
    void remove();
};
CHECK_SIZEOF(PooledSprite, 0x20);

// One for a player, or with another number: the usual base.
class PooledPlayerSprite : public PooledSprite {
public:
    struct Arguments {
        Vec2 position;
        s16 player;
    };

    PooledPlayerSprite() {}
    ~PooledPlayerSprite() {}
    virtual void spawn(const void* arguments);          // calls setup()
    virtual void setup(Vec2 position, s16 player) = 0;
};
CHECK_SIZEOF(PooledPlayerSprite, 0x20);

class SpritePool {
public:
    s32 count;
    PooledSprite* sprites[SPRITE_POOL_SIZE];
    PooledSprite* first;                // the used ones, the newest first

    void setup(PooledSprite* sprites, s32 size, s32 count);     // size: of one, in bytes
    void clear();
    void update();                      // both only the used ones
    void draw();
    void spawn(Vec2 position, s16 player);      // of PooledPlayerSprites; nothing happens when all are used
    void spawn(const void* arguments);

    void add(PooledSprite* sprite);
    void remove(PooledSprite* sprite);
};
CHECK_SIZEOF(SpritePool, 0x10C);

}
