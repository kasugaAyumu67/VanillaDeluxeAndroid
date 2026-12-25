// ov129
#include "Minigame/SpritePool.hpp"

namespace Minigame {

void SpritePool::spawn(Vec2 position, s16 player)
{
    PooledPlayerSprite::Arguments arguments;
    arguments.position = position;
    arguments.player = player;
    spawn(&arguments);
}

void PooledPlayerSprite::spawn(const void* arguments)
{
    const Arguments* values = (const Arguments*)arguments;
    setup(values->position, values->player);
}

void SpritePool::draw()
{
    for (PooledSprite* sprite = first; sprite != NULL; sprite = sprite->next)
        sprite->draw();
}

void SpritePool::update()
{
    for (PooledSprite* sprite = first; sprite != NULL; sprite = sprite->next)
        sprite->update();
}

void SpritePool::clear()
{
    for (s32 i = 0; i < count; i++)
        sprites[i]->used = false;
    first = NULL;
}

void SpritePool::remove(PooledSprite* sprite)
{
    PooledSprite* last = first;
    if (last == sprite) {
        first = sprite->next;
        return;
    }
    for (PooledSprite* i = last->next; i != NULL; i = i->next) {
        if (i == sprite) {
            last->next = sprite->next;
            return;
        }
        last = i;
    }
}

void SpritePool::add(PooledSprite* sprite)
{
    sprite->next = first;
    first = sprite;
    sprite->pool = this;
}

void SpritePool::spawn(const void* arguments)
{
    s32 count = this->count;
    for (s32 i = 0; i < count; i++) {
        if (!sprites[i]->used) {
            sprites[i]->spawn(arguments);
            sprites[i]->add(this);
            return;
        }
    }
}

void SpritePool::setup(PooledSprite* sprites, s32 size, s32 count)
{
    for (s32 i = 0; i < count; i++) {
        this->sprites[i] = sprites;
        sprites = (PooledSprite*)((u8*)sprites + size);
    }
    this->count = count;
    clear();
}

void PooledSprite::remove()
{
    pool->remove(this);
}

void PooledSprite::add(SpritePool* pool)
{
    pool->add(this);
}

}
