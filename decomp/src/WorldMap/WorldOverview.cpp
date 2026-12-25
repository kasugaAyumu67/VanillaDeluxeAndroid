// ov008
#include "WorldMap/WorldOverview.hpp"
#include "Game/Game.hpp"
#include "Game/OptionsMenu.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMap.hpp"

#define NO_NODE MainSave::WorldmapActor::NONE     // the actor is gone

enum { PICTURE_MARIO = 0x19, PICTURE_LUIGI, PICTURE_ACTOR };        // in the layout file

#define WORLD_8 7
#define WORLD_8_AFTER_CASTLE 8
#define WORLD_8_CASTLE_NODE 6
#define SAME_PLACE -1

#define SCREEN_TILE_MASK 0x3FF

template <class Function>
static inline bool isSet(const Function& function) { return *(const u32*)&function != 0; }

const u32 WorldOverview::PlayerIcon::pictures[2] = { PICTURE_MARIO, PICTURE_LUIGI };

const u16 WorldOverview::Blinker::times[SPEED_COUNT][2] = { { 60, 20 }, { 60, 60 }, { 10, 10 } };

const u32 WorldOverview::screenFiles[SCREEN_COUNT] = { 0x73E, 0x740, 0x742, 0x744, 0x746, 0x748, 0x74A, 0x74E, 0x74C };
const u32 WorldOverview::maskFiles[SCREEN_COUNT] = { 0x73D, 0x73F, 0x741, 0x743, 0x745, 0x747, 0x749, 0x74D, 0x74B };

const ObjectProfile WorldOverview::profile = { WorldOverview::construct, 0x141, 0x128 };

WorldOverview::ActorIcon::StateFunctions WorldOverview::ActorIcon::states[STATE_COUNT] = {
    { &ActorIcon::beginStand, &ActorIcon::updateStand },
    { &ActorIcon::beginWalk, &ActorIcon::updateWalk }
};

WorldOverview::PlayerIcon::StateFunctions WorldOverview::PlayerIcon::states[STATE_COUNT] = {
    { &PlayerIcon::beginStand, &PlayerIcon::updateStand },
    { &PlayerIcon::beginWalk, &PlayerIcon::updateWalk },
    { &PlayerIcon::beginMeet, &PlayerIcon::updateMeet }
};

WorldOverview::Icon::StateFunctions WorldOverview::Icon::states[STATE_COUNT] = {
    { &Icon::beginHidden, NULL },
    { &Icon::beginShown, NULL },
    { &Icon::beginBlinkHidden, &Icon::updateBlinkHidden },
    { &Icon::beginBlinkShown, &Icon::updateBlinkShown }
};

u32 WorldOverview::getMaskFile(u32 world)
{
    return maskFiles[getScreen(world)];
}

u32 WorldOverview::getScreenFile(u32 world)
{
    return screenFiles[getScreen(world)];
}

void WorldOverview::Paths::update()
{
    u32 paths = getOpenPaths();
    if (paths != uncovered)
        uncover(paths);
}

void WorldOverview::Paths::create()
{
    u32 paths = getOpenPaths();
    uncovered = 0;
    uncover(paths);
}

bool WorldOverview::Paths::uncover(u32 paths)
{
    const PieceList* list = getPieces(Save::mainSave.currentWorld);
    bool changed = false;
    if (list != NULL) {
        const Piece* const* end = list->pieces + list->count;
        u32 before = uncovered;
        for (const Piece* const* piece = list->pieces; piece != end; piece++) {
            u32 needed = (*piece)->paths;
            if ((needed & paths) != needed || (needed & before) == needed)
                continue;
            setTiles((*piece)->tiles, (*piece)->tileCount);
            changed = true;
            before |= needed;
        }
        uncovered = paths;
    }
    return changed;
}

void WorldOverview::Paths::setTiles(const Tile* tiles, u8 count)
{
    if (tiles == NULL)
        return;
    const Tile* end = tiles + count;
    u16* screen = (u16*)G2S_GetBG0ScrPtr();
    for (; tiles != end; tiles++) {
        u16 tile = (screen[tiles->place] & ~SCREEN_TILE_MASK) | (tiles->tile & SCREEN_TILE_MASK);
        MI_CpuCopy8(&tile, &screen[tiles->place], sizeof(tile));
    }
}

u32 WorldOverview::Paths::getOpenPaths()
{
    u32 paths = 0;
    for (s32 i = 0; i < WorldMap::pathCount; i++) {
        if (Save::mainSave.pathFlags[Save::mainSave.currentWorld][i] & MainSave::PATH_UNLOCKED)
            paths |= 1 << i;
    }
    return paths;
}

const WorldOverview::Paths::PieceList* WorldOverview::Paths::getPieces(u32 world)
{
    return pieceLists[getScreen(world)];
}

WorldOverview::Paths::~Paths()
{
}

WorldOverview::Paths::Paths()
{
}

void WorldOverview::PlayerIcon::update(ActorIcon* actors, const Blinker& blinker)
{
    if (isSet(stateFunction))
        (this->*stateFunction)(actors, blinker);
    Icon::update(blinker);
}

void WorldOverview::PlayerIcon::updateMeet(ActorIcon* actors, const Blinker& blinker)
{
    ActorIcon* here = findActor(actors);
    if (here == NULL) {
        setState(STATE_STAND, actors, blinker);
        return;
    }
    if (here != actor) {
        actor = here;
        actor->show();
    }
    if (WorldMap::events & WorldMap::EVENT_PLAYER_WALKS)
        setState(STATE_WALK, actors, blinker);
}

// This and beginWalk() start with what the other of the two speeds shows.
bool WorldOverview::PlayerIcon::beginMeet(ActorIcon* actors, const Blinker& blinker)
{
    actor = findActor(actors);
    if (actor != NULL)
        actor->show();
    if (!blinker.shown[Blinker::PLAYER_WALKS])
        Icon::setState(Icon::STATE_BLINK_SHOWN, node, Blinker::PLAYER_STANDS);
    else
        Icon::setState(Icon::STATE_BLINK_HIDDEN, node, Blinker::PLAYER_STANDS);
    return true;
}

void WorldOverview::PlayerIcon::updateWalk(ActorIcon* actors, const Blinker& blinker)
{
    if (!(WorldMap::events & WorldMap::EVENT_PLAYER_WALKS))
        setState(STATE_STAND, actors, blinker);
}

bool WorldOverview::PlayerIcon::beginWalk(ActorIcon*, const Blinker& blinker)
{
    if (actor != NULL)
        actor->blink(blinker);
    if (!blinker.shown[Blinker::PLAYER_STANDS])
        Icon::setState(Icon::STATE_BLINK_SHOWN, node, Blinker::PLAYER_WALKS);
    else
        Icon::setState(Icon::STATE_BLINK_HIDDEN, node, Blinker::PLAYER_WALKS);
    return true;
}

void WorldOverview::PlayerIcon::updateStand(ActorIcon* actors, const Blinker& blinker)
{
    if (WorldMap::events & WorldMap::EVENT_PLAYER_WALKS)
        setState(STATE_WALK, actors, blinker);
    else if (findActor(actors) != NULL)
        setState(STATE_MEET, actors, blinker);
}

bool WorldOverview::PlayerIcon::beginStand(ActorIcon*, const Blinker&)
{
    node = Save::mainSave.currentWorldmapNode;
    Icon::setState(Icon::STATE_SHOWN, node, Blinker::PLAYER_STANDS);
    actor = NULL;
    return true;
}

void WorldOverview::PlayerIcon::setState(s32 state, ActorIcon* actors, const Blinker& blinker)
{
    if (state >= STATE_COUNT)
        return;
    const StateFunctions& functions = states[state];
    if (isSet(functions.begin) && !(this->*functions.begin)(actors, blinker))
        return;
    stateFunction = functions.update;
}

WorldOverview::ActorIcon* WorldOverview::PlayerIcon::findActor(ActorIcon* actors)
{
    ActorIcon* end = actors + WORLDMAP_ACTORS;
    for (; actors != end; actors++) {
        if (node == actors->node)
            return actors;
    }
    return NULL;
}

void WorldOverview::PlayerIcon::create(const Blinker& blinker)
{
    node = Save::mainSave.currentWorldmapNode;
    Icon::create(Icon::STATE_SHOWN, node, pictures[Game::luigiMode], Blinker::PLAYER_STANDS);
    setState(STATE_STAND, NULL, blinker);
}

WorldOverview::PlayerIcon::~PlayerIcon()
{
}

WorldOverview::PlayerIcon::PlayerIcon()
{
}

void WorldOverview::ActorIcon::update(const Blinker& blinker)
{
    if (isSet(stateFunction))
        (this->*stateFunction)(blinker);
    if (node != NO_NODE)
        Icon::update(blinker);
}

void WorldOverview::ActorIcon::updateWalk(const Blinker& blinker)
{
    if (!(WorldMap::events & WorldMap::EVENT_ACTORS_WALK))
        setState(STATE_STAND, blinker);
}

bool WorldOverview::ActorIcon::beginWalk(const Blinker& blinker)
{
    if (!blinker.shown[Blinker::PLAYER_WALKS])
        Icon::setState(Icon::STATE_BLINK_SHOWN, node, Blinker::PLAYER_WALKS);
    else
        Icon::setState(Icon::STATE_BLINK_HIDDEN, node, Blinker::PLAYER_WALKS);
    return true;
}

void WorldOverview::ActorIcon::updateStand(const Blinker& blinker)
{
    if (Save::mainSave.wmActors[Save::mainSave.currentWorld][index].node != NO_NODE) {
        if (node == NO_NODE)
            setState(STATE_STAND, blinker);
        else if (WorldMap::events & WorldMap::EVENT_ACTORS_WALK)
            setState(STATE_WALK, blinker);
    } else if (node != NO_NODE) {
        setState(STATE_STAND, blinker);
    }
}

bool WorldOverview::ActorIcon::beginStand(const Blinker& blinker)
{
    node = Save::mainSave.wmActors[Save::mainSave.currentWorld][index].node;
    if (node == NO_NODE)
        Icon::setState(Icon::STATE_HIDDEN, SAME_PLACE, Blinker::ACTOR_STANDS);
    else if (!blinker.shown[Blinker::ACTOR_STANDS])
        Icon::setState(Icon::STATE_BLINK_SHOWN, node, Blinker::ACTOR_STANDS);
    else
        Icon::setState(Icon::STATE_BLINK_HIDDEN, node, Blinker::ACTOR_STANDS);
    return true;
}

void WorldOverview::ActorIcon::setState(s32 newState, const Blinker& blinker)
{
    if (newState >= STATE_COUNT)
        return;
    const StateFunctions& functions = states[newState];
    if (isSet(functions.begin) && !(this->*functions.begin)(blinker))
        return;
    state = newState;
    stateFunction = functions.update;
}

void WorldOverview::ActorIcon::blink(const Blinker& blinker)
{
    if (node == NO_NODE || state != STATE_STAND)
        return;
    if (!blinker.shown[Blinker::ACTOR_STANDS])
        Icon::setState(Icon::STATE_BLINK_SHOWN, node, Blinker::ACTOR_STANDS);
    else
        Icon::setState(Icon::STATE_BLINK_HIDDEN, node, Blinker::ACTOR_STANDS);
}

void WorldOverview::ActorIcon::show()
{
    if (node != NO_NODE)
        Icon::setState(Icon::STATE_SHOWN, node, Blinker::ACTOR_STANDS);
}

void WorldOverview::ActorIcon::create(s32 newIndex, const Blinker& blinker)
{
    index = newIndex;
    node = Save::mainSave.wmActors[Save::mainSave.currentWorld][index].node;
    state = STATE_NONE;
    if (node == NO_NODE)
        Icon::create(Icon::STATE_HIDDEN, SAME_PLACE, PICTURE_ACTOR, Blinker::ACTOR_STANDS);
    else if (!blinker.shown[Blinker::ACTOR_STANDS])
        Icon::create(Icon::STATE_BLINK_SHOWN, node, PICTURE_ACTOR, Blinker::ACTOR_STANDS);
    else
        Icon::create(Icon::STATE_BLINK_HIDDEN, node, PICTURE_ACTOR, Blinker::ACTOR_STANDS);
    setState(STATE_STAND, blinker);
}

WorldOverview::ActorIcon::~ActorIcon()
{
}

WorldOverview::ActorIcon::ActorIcon()
{
}

void WorldOverview::Icon::render()
{
    if (OptionsMenu::step >= OptionsMenu::LOADING && OptionsMenu::step < OptionsMenu::HUD_COMES)
        return;
    if (!visible)
        return;
    UI::drawObject(UI::bnclSub->getObject(picture), NULL, true, NULL, 0, position.x - OptionsMenu::hudX, position.y, 0,
                   OAM::FLAGS_NONE);
}

void WorldOverview::Icon::update(const Blinker& blinker)
{
    if (isSet(updateFunction))
        (this->*updateFunction)(blinker);
}

void WorldOverview::Icon::updateBlinkShown(const Blinker& blinker)
{
    if (blinker.timers[blinkSpeed] == 0)
        setState(STATE_BLINK_HIDDEN, SAME_PLACE, blinkSpeed);
}

bool WorldOverview::Icon::beginBlinkShown(s32 node, u32 speed)
{
    blinkSpeed = speed;
    visible = true;
    findPosition(position, node);
    return true;
}

void WorldOverview::Icon::updateBlinkHidden(const Blinker& blinker)
{
    if (blinker.timers[blinkSpeed] == 0)
        setState(STATE_BLINK_SHOWN, SAME_PLACE, blinkSpeed);
}

bool WorldOverview::Icon::beginBlinkHidden(s32 node, u32 speed)
{
    blinkSpeed = speed;
    visible = false;
    findPosition(position, node);
    return true;
}

bool WorldOverview::Icon::beginShown(s32 node, u32 speed)
{
    blinkSpeed = speed;
    visible = true;
    findPosition(position, node);
    return true;
}

bool WorldOverview::Icon::beginHidden(s32 node, u32 speed)
{
    blinkSpeed = speed;
    visible = false;
    findPosition(position, node);
    return true;
}

void WorldOverview::Icon::setState(s32 state, s32 node, u32 speed)
{
    if (state >= STATE_COUNT)
        return;
    const StateFunctions& functions = states[state];
    if (isSet(functions.begin) && !(this->*functions.begin)(node, speed))
        return;
    updateFunction = functions.update;
}

// As a byte, SAME_PLACE is past the last node.
void WorldOverview::Icon::findPosition(Vec2s& position, s32 node)
{
    const NodePositions& nodes = nodePositions[getScreen(Save::mainSave.currentWorld)];
    if (nodes.positions == NULL || (u8)node >= nodes.count)
        return;
    position = nodes.positions[node];
}

void WorldOverview::Icon::create(s32 state, s32 node, u32 newPicture, u32 speed)
{
    picture = newPicture;
    position.x = 0;
    position.y = 0;
    setState(state, node, speed);
}

WorldOverview::Icon::~Icon()
{
}

WorldOverview::Icon::Icon()
{
}

void WorldOverview::Blinker::update()
{
    for (s32 i = 0; i < SPEED_COUNT; i++) {
        if (timers[i] != 0) {
            timers[i]--;
        } else {
            shown[i] = ~shown[i] & 1;
            timers[i] = times[i][shown[i]];
        }
    }
}

void WorldOverview::Blinker::create()
{
    MI_CpuFill8(shown, false, sizeof(shown));
    for (s32 i = 0; i < SPEED_COUNT; i++)
        timers[i] = times[i][shown[i]];
}

WorldOverview::Blinker::~Blinker()
{
}

WorldOverview::Blinker::Blinker()
{
    MI_CpuFill8(timers, 0, sizeof(timers));
    MI_CpuFill8(shown, false, sizeof(shown));
}

s32 WorldOverview::onDestroy()
{
    return true;
}

s32 WorldOverview::onRender()
{
    player.render();
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++)
        actors[i].render();
    return true;
}

s32 WorldOverview::onUpdate()
{
    blinker.update();
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++)
        actors[i].update(blinker);
    player.update(actors, blinker);
    paths.update();
    return true;
}

u32 WorldOverview::getScreen(u32 world)
{
    if (world == WORLD_8 && Save::mainSave.nodeFlags[WORLD_8][WORLD_8_CASTLE_NODE] & MainSave::NODE_COMPLETED)
        return WORLD_8_AFTER_CASTLE;
    return world;
}

s32 WorldOverview::onCreate()
{
    blinker.create();
    player.create(blinker);
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++)
        actors[i].create(i, blinker);
    paths.create();
    return true;
}

WorldOverview::~WorldOverview()
{
}

WorldOverview::WorldOverview()
{
}

Object* WorldOverview::construct()
{
    return new WorldOverview;
}
