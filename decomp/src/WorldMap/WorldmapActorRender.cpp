// ov008
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/Particle.hpp"
#include "Graphics/UI.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMapPictures.hpp"
#include "WorldMap/WorldmapActor.hpp"

// What moves on the map in every state, and how it is drawn.

enum { PARTICLE_TOWER_CRASH = 2, PARTICLE_TOWER_DUST = 0x18 };
enum { SFX_TOWER_FALLS = 0x1D, SFX_TOWER_CRASH = 0x23 };
enum { PLACE_LEFT_ARROW = 8, PLACE_RIGHT_ARROW = 9 };

#define BRIDGE_WORLD 7
#define BRIDGE_NODE 6                   // the castle in front of the bridge

#define TOWER_CRASH_FRAME 20
#define CASTLE_CRASH_FRAME 21
#define BOWSER_JR_FRAME 35

#define ORBIT_ANGLE_SPEED 0x200
#define WANDER_DISTANCE FX32(15)
#define WANDER_SPEED FX32(0.75)
#define WANDER_YAW 0x4000               // to the left and right
#define WANDER_YAW_SPEED 0x400

const u32 WorldmapActor::torchParticles[3] = { 4, 5, 6 };

const fx32 WorldmapActor::playerRotations[4][9] = {
    { FX32(1), 0, 0, 0, FX32(1), 0, 0, 0, FX32(1) },
    { 0, 0, -FX32(1), 0, FX32(1), 0, FX32(1), 0, 0 },
    { -FX32(1), 0, 0, 0, FX32(1), 0, 0, 0, -FX32(1) },
    { 0, 0, FX32(1), 0, FX32(1), 0, -FX32(1), 0, 0 }
};

Vec3 WorldmapActor::torchPositions[2] = {
    Vec3(FX32(1036), FX32(8), FX32(12)),
    Vec3(FX32(1076), FX32(8), FX32(12))
};

inline void WorldmapActor::restart(AnimationCtrl& animation)
{
    animation.init(0, FrameCtrl::ONCE, FX32(1), 0);
    animation.setFrame(0);
}

// They go once through their animation at each beat; until the music comes, again and again.
inline void WorldmapActor::updateTrees()
{
    if (treesFile == 0)
        return;
    bool beat = SND::bgmVariables[2] == 1;
    if (treesDance) {
        if (beat) {
            if (treesAnimationFile != 0)
                restart(treesAnimation);
            if (treesPatternsFile != 0)
                restart(treesPatterns);
        }
    } else if (beat)
        treesDance = true;
    else {
        if (treesAnimationFile != 0 && treesAnimation.finished())
            restart(treesAnimation);
        if (treesPatternsFile != 0 && treesPatterns.finished())
            restart(treesPatterns);
    }
    if (!treesWait) {
        if (treesAnimationFile != 0)
            treesAnimation.update();
        if (treesPatternsFile != 0)
            treesPatterns.update();
    }
}

inline void WorldmapActor::fallTower(s32 tower)
{
    if (!Game::fader.fadedIn())
        return;
    towers[tower].update();
    if (towerFlags[tower] & TOWER_MAKES_SOUND) {
        towerFlags[tower] &= ~TOWER_MAKES_SOUND;
        SND::playSFX(SFX_TOWER_FALLS, NULL);
    }
    u32 crashFrame = tower >= CASTLE ? CASTLE_CRASH_FRAME : TOWER_CRASH_FRAME;
    u16 frame = towers[tower].getFrame();
    if (frame == crashFrame) {
        Vec3 place(towerPositions[tower].x, towerPositions[tower].y, towerPositions[tower].z);
        place.y += FX32(60);
        Particle::Handler::createParticle(PARTICLE_TOWER_DUST, place);
        Particle::Handler::createParticle(PARTICLE_TOWER_CRASH, place);
        SND::playSFX(SFX_TOWER_CRASH, NULL);
    } else if (frame == BOWSER_JR_FRAME) {
        if (Save::mainSave.currentWorld != BRIDGE_WORLD || Save::mainSave.currentWorldmapNode != BRIDGE_NODE)
            WorldMap::events |= WorldMap::EVENT_BOWSER_JR;
    }
    if (!towers[tower].finished())
        return;
    towerIsDown = true;
    towerFlags[tower] &= ~TOWER_FALLS;
    towerFlags[tower] |= TOWER_FALLEN;
    towers[tower].init(TOWER_ANIM_RUIN, FrameCtrl::LOOPING, FX32(1), 0);
    if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_RAISES_BRIDGE) {
        WorldMap::cameraTargetX = playerPosition.x;
        setState(STATE_BRIDGE_RISES);
    }
}

inline void WorldmapActor::updateTowers()
{
    for (s32 i = 0; i < WORLDMAP_TOWERS; i++) {
        if (!(towerFlags[i] & TOWER_MOVES))
            continue;
        if (towerFlags[i] & TOWER_FALLS) {
            fallTower(i);
            continue;
        }
        towers[i].update();
        if (towerFlags[i] & (TOWER_OPENED | TOWER_OPENED_BY_JR) && towers[i].finished()) {
            towerFlags[i] &= ~TOWER_MOVES;
            if (towerFlags[i] & TOWER_IS_RUIN) {
                towers[i].init(TOWER_ANIM_RUIN, FrameCtrl::LOOPING, FX32(1), 0);
                towerFlags[i] |= TOWER_FALLEN;
            } else
                towers[i].init(TOWER_ANIM_FALLS, FrameCtrl::ONCE, FX32(1), 0);
        }
    }
}

// To and fro in front of its node, with a turn at each end.
inline void WorldmapActor::wander(s32 actor)
{
    actorWanders[actor].x += wanderSpeeds[actor];
    if (wanderSpeeds[actor] < 0) {
        if (actorWanders[actor].x < -WANDER_DISTANCE) {
            actorWanders[actor].x = -WANDER_DISTANCE;
            wanderSpeeds[actor] = WANDER_SPEED;
            actorYawSpeeds[actor] = WANDER_YAW_SPEED;
            actorYawDelays[actor] = 0;
        }
    } else if (actorWanders[actor].x > WANDER_DISTANCE) {
        actorWanders[actor].x = WANDER_DISTANCE;
        wanderSpeeds[actor] = -WANDER_SPEED;
        actorYawSpeeds[actor] = -WANDER_YAW_SPEED;
        actorYawDelays[actor] = 0;
    }
}

// It stops for a while when it looks to the front.
inline void WorldmapActor::turn(s32 actor)
{
    if (actorYaws[actor] == 0 && actorYawDelays[actor] != 0)
        actorYawDelays[actor]--;
    else
        actorYaws[actor] += actorYawSpeeds[actor];
    if (actorYawSpeeds[actor] < 0) {
        if (actorYaws[actor] < -WANDER_YAW) {
            actorYaws[actor] = -WANDER_YAW;
            actorYawSpeeds[actor] = 0;
        }
    } else if (actorYaws[actor] > WANDER_YAW) {
        actorYaws[actor] = WANDER_YAW;
        actorYawSpeeds[actor] = 0;
    }
}

inline void WorldmapActor::updateActors()
{
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (actorBackwards[i] < 0)
            continue;
        actorWays[i].frameController.currentFrame = actorFrames[i];
        actorModels[i].update();
        if (actorWalking[i])
            continue;
        if (WorldMap::spawns[i].type == MainSave::WorldmapActor::FLYING_BLOCK) {
            actorYawSpeeds[i] += ORBIT_ANGLE_SPEED;
            fx32 radius = WorldMap::getActorOrbit(MainSave::WorldmapActor::FLYING_BLOCK);
            actorWanders[i].x = FX_Mul(radius, FX_Cos(actorYawSpeeds[i]));
            actorWanders[i].z = FX_Mul(radius / 2, FX_Sin(actorYawSpeeds[i]));
        } else if (actorYawSpeeds[i] != 0)
            turn(i);
        else
            wander(i);
    }
}

s32 WorldmapActor::onUpdate()
{
    WorldMap::playerIdle = false;
    if (WorldMap::paused)
        return true;
    updateState();
    playerWay.frameController.currentFrame = playerFrame;

    for (s32 i = 0; i < 2; i++) {
        if (worldParticles[i] != -1)
            worldEmitters[i] = Particle::Handler::runEmitter(worldEmitters[i], worldParticles[i], position,
                NULL, NULL, NULL, NULL);
    }
    for (s32 torch = 0; torch < 2; torch++) {
        for (s32 i = 0; i < 3; i++)
            torchEmitters[torch][i] = Particle::Handler::runEmitter(torchEmitters[torch][i], torchParticles[i],
                torchPositions[torch], NULL, NULL, NULL, NULL);
    }

    if (mapJointsFile != 0)
        mapJoints.update();
    if (mapTexturesFile != 0)
        mapTextures.update();
    if (mapPatternsFile != 0)
        mapPatterns.update();
    updateTrees();
    for (s32 i = 0; i < DISC_MODELS; i++)
        discPatterns[i].update();
    updateTowers();
    playerModel().update(playerFlags);
    updateActors();
    return true;
}

inline bool WorldmapActor::isCameraFree() const
{
    return WorldMap::cameraHeld || state == STATE_LOOK_AROUND || state == STATE_LOOK_BACK || state == STATE_UNLOCK_PATHS
        || state == STATE_OPEN_SIGN || state == STATE_BRIDGE_RISES || state == STATE_ALL_COINS_SPENT
        || state == STATE_HOUSE_COMES;
}

inline void WorldmapActor::renderPlayer(const MtxFx43& playerPlace)
{
    MtxFx43 matrix = playerPlace;
    MTX_Concat43(&matrix, &Game::modelMatrix, &Game::modelMatrix);
    if (!(playerFlags & PLAYER_IN_PIPE) && playerBackwards)
        MTX::rotateY(Game::modelMatrix, -0x8000);
    matrix = Game::modelMatrix;
    if (playerDirection != DIRECTION_OF_WAY) {
        for (s32 i = 0; i < 9; i++)
            (&matrix.m[0][0])[i] = playerRotations[playerDirection][i];
    }
    playerModel().render(matrix, playerScale);
}

inline void WorldmapActor::renderActor(s32 actor, const MtxFx43& mapMatrix, const Vec3& size)
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    actorWays[actor].drawAt(Game::modelMatrix, &scale);
    actorWays[actor].getNodeMatrix(0, &Game::modelMatrix);
    fx32 x = Game::modelMatrix.m[3][0];
    fx32 y = Game::modelMatrix.m[3][1];
    fx32 z = Game::modelMatrix.m[3][2];
    MTX_Concat43(&Game::modelMatrix, &mapMatrix, &Game::modelMatrix);
    if (actorBackwards[actor])
        MTX::rotateY(Game::modelMatrix, -0x8000);
    MtxFx43 wayMatrix = Game::modelMatrix;

    MTX::setTranslation(Game::modelMatrix, x, y, z);
    MTX::translate(Game::modelMatrix, actorOffsets[actor].x, actorOffsets[actor].y, actorOffsets[actor].z);
    MTX::translate(Game::modelMatrix, actorWanders[actor].x, actorWanders[actor].y, actorWanders[actor].z);
    MtxFx43 matrix;
    if (!actorWalking[actor] || WorldMap::spawns[actor].type == MainSave::WorldmapActor::FLYING_BLOCK) {
        MTX::rotateY(Game::modelMatrix, actorYaws[actor]);
        matrix = Game::modelMatrix;
    } else {
        matrix = Game::modelMatrix;
        for (s32 i = 0; i < 9; i++)
            (&matrix.m[0][0])[i] = (&wayMatrix.m[0][0])[i];
    }
    actorPositions[actor].x = matrix.m[3][0];
    actorPositions[actor].y = matrix.m[3][1];
    actorPositions[actor].z = matrix.m[3][2];
    actorModels[actor].render(matrix, &size, actorOffsets[actor]);
}

inline void WorldmapActor::renderAt(Model& model, const Vec3& place)
{
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    model.draw(Game::modelMatrix, &scale);
}

// size stays the last house's for a blue one.
inline void WorldmapActor::renderHouse(s32 house, u32 world, Vec3& size)
{
    MTX::setTranslation(Game::modelMatrix, housePositions[house].x, housePositions[house].y, housePositions[house].z);
    s32 node = WorldMap::houses[house].id;
    if (node != 0) {
        if (houseFlags[house] & HOUSE_BASE)
            houses[MODEL_HOUSE_BASE].draw(Game::modelMatrix, &scale);
        u8 type = WorldMap::nodes[node].type;
        if (houseFlags[house] & HOUSE_SHOWN && isToadHouse(type)) {
            const Vec3& from = houseFlags[house] & HOUSE_CHANGES ? houseScale : scale;
            size.x = from.x;
            size.y = from.y;
            size.z = from.z;
            houses[type - NODE_RED_TOAD_HOUSE].draw(Game::modelMatrix, &size);
        }
        if (houseFlags[house] & HOUSE_BLUE)
            houses[MODEL_BLUE_HOUSE].draw(Game::modelMatrix, &size);
    } else if (houseFlags[house] & HOUSE_SHOWN) {
        const Vec3& from = houseFlags[house] & HOUSE_CHANGES ? houseScale : scale;
        size.x = from.x;
        size.y = from.y;
        size.z = from.z;
        houses[MODEL_HOUSE_BASE].draw(Game::modelMatrix, &size);
        houses[(u8)(Save::mainSave.nodeFlags[world][0] & 3)].draw(Game::modelMatrix, &size);
    }
}

s32 WorldmapActor::onRender()
{
    Vec3 size(FX32(1), FX32(1), FX32(1));
    u32 world = Save::mainSave.currentWorld;

    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    playerWay.drawAt(Game::modelMatrix, &scale);
    playerWay.getNodeMatrix(0, &Game::modelMatrix);
    MtxFx43 playerPlace = Game::modelMatrix;
    playerPosition.x = Game::modelMatrix.m[3][0];
    playerPosition.y = Game::modelMatrix.m[3][1];
    playerPosition.z = Game::modelMatrix.m[3][2];
    if (isCameraFree()) {
        WorldMap::cameraFocus.x = WorldMap::cameraTargetX;
        WorldMap::cameraFocus.y = 0;
        WorldMap::cameraFocus.z = cameraZ;
    } else {
        WorldMap::cameraFocus.x = playerPosition.x;
        WorldMap::cameraFocus.y = 0;
        WorldMap::cameraFocus.z = 0;
    }

    if (arrows & ARROW_LEFT)
        UI::draw(PLACE_LEFT_ARROW, WorldMapPictures::leftArrow, 0, arrowOffset.x, 0);
    if (arrows & ARROW_RIGHT)
        UI::draw(PLACE_RIGHT_ARROW, WorldMapPictures::rightArrow, 0, -arrowOffset.x, 0);

    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    map.drawAt(Game::modelMatrix, &scale);
    MtxFx43 mapMatrix = Game::modelMatrix;
    if (WorldMap::playerVisible)
        renderPlayer(playerPlace);
    for (s32 i = 0; i < WORLDMAP_ACTORS; i++) {
        if (actorBackwards[i] >= 0)
            renderActor(i, mapMatrix, size);
    }
    if (treesFile != 0)
        trees.draw(mapMatrix, &scale);

    for (s32 i = 0; i < WorldMap::nodeCount; i++) {
        if (WorldMap::nodes[i].flags & WorldmapNode::NODE_SHOWN && discStates[i] != DISC_HIDDEN)
            renderAt(discs[discStates[i]], WorldMap::getNodePosition(i));
    }
    for (s32 i = 0; i < WORLDMAP_SIGNS; i++) {
        if (!signShown[i])
            continue;
        MTX::setTranslation(Game::modelMatrix, signPositions[i].x, signPositions[i].y, signPositions[i].z);
        MTX::rotate(Game::modelMatrix, signRotations[i].x, signRotations[i].y, signRotations[i].z);
        signs[i].draw(Game::modelMatrix, &scale);
    }
    for (s32 i = 0; i < WORLDMAP_HOUSES; i++) {
        if (houseFlags[i] != 0)
            renderHouse(i, world, size);
    }
    for (s32 i = 0; i < WORLDMAP_TOWERS; i++) {
        if (towerFlags[i] & TOWER_SHOWN)
            renderAt(towers[i], towerPositions[i]);
    }
    if (bridgeFlags & BRIDGE_SHOWN)
        renderAt(bridge, bridgePosition);
    return true;
}
