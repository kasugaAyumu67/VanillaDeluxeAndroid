// ov129
#include "Minigame/Games/BobombReverse.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define FILE_REVERSE_BOARD_2P 0xE800    // the lower screen's boards,
#define FILE_REVERSE_BOARD_3P 0xE801
#define FILE_REVERSE_BOARD_4P 0xE802
#define FILE_REVERSE_LOWER_CLOUDS 0xE803
#define FILE_REVERSE_LOWER_TILES 0xE804
#define FILE_REVERSE_LOWER_PALETTE 0xE805
#define FILE_REVERSE_UPPER_CLOUDS 0xE806
#define FILE_REVERSE_JUNIOR 0xE807      // Bowser Jr. on his airship
#define FILE_REVERSE_UPPER_TILES 0xE808
#define FILE_REVERSE_UPPER_PALETTE 0xE809
#define FILE_REVERSE_SPRITE_PALETTE 0xE80A
#define FILE_REVERSE_SPRITE_TILES 0xE80B

#define CELL_SIZE 16
#define QUEUE_SPACING 48                // pixels
#define QUEUE_X 96
#define QUEUE_Y 160
#define PIECE_SPEED FX32(2)
#define CLOUD_SPEED FX32(0.25)
#define CLOUD_WIDTH FX32(256)
#define HINT_SPEED 8
#define IDLE_TIME 180
#define SHADOW_TIME 32                  // the last frames of a fall
#define OUT_SPACING 24                  // of the Bob-ombs before "Destroyed!"

#define MAP_WIDTH 32                    // tiles

static inline void startSprite(SpriteAnimation& sprite, const SpriteAnimation::Data& data, s32 screen, bool playing)
{
    sprite.start(&data, screen, SpriteAnimation::FOREVER, true, true);
    sprite.playing = playing;
    sprite.screenGap = getScreenGap();
}

void BobombReverse::restart(s32 step)
{
    updateFunction = &BobombReverse::startRoulette;
    scoreboard.resetScores();
    switch (Net::connectedConsoleCount) {
    case 2:
        boardSize = 6;
        boardX = 80;
        boardY = 48;
        break;
    case 3:
        boardSize = 7;
        boardX = 72;
        boardY = 40;
        break;
    case 4:
        boardSize = 9;
        boardX = 56;
        boardY = 24;
        break;
    default:
        boardSize = 0;
        break;
    }

    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++) {
            board[x][y] = NO_COLOR;
            Vec2 position;
            position.x = FX32(boardX + x * CELL_SIZE - CELL_SIZE / 2);
            position.y = FX32(boardY + y * CELL_SIZE - CELL_SIZE / 2);
            pieces[x][y].setup(position, NO_COLOR);
        }
    }

    switch (Net::connectedConsoleCount) {
    case 2:
        setPiece(3, 3, 0, 0);
        setPiece(4, 3, 1, 0);
        setPiece(3, 4, 1, 0);
        setPiece(4, 4, 0, 0);
        break;
    case 3:
        setPiece(3, 3, 2, 0);
        setPiece(4, 3, 0, 0);
        setPiece(5, 3, 1, 0);
        setPiece(3, 4, 1, 0);
        setPiece(4, 4, 2, 0);
        setPiece(5, 4, 0, 0);
        setPiece(3, 5, 0, 0);
        setPiece(4, 5, 1, 0);
        setPiece(5, 5, 2, 0);
        break;
    case 4:
        setPiece(3, 4, 0, 0);
        setPiece(4, 4, 0, 0);
        setPiece(3, 5, 0, 0);
        setPiece(4, 5, 0, 0);
        setPiece(6, 5, 1, 0);
        setPiece(7, 5, 1, 0);
        setPiece(6, 6, 1, 0);
        setPiece(7, 6, 1, 0);
        setPiece(5, 3, 2, 0);
        setPiece(6, 3, 2, 0);
        setPiece(5, 4, 2, 0);
        setPiece(6, 4, 2, 0);
        setPiece(4, 6, 3, 0);
        setPiece(5, 6, 3, 0);
        setPiece(4, 7, 3, 0);
        setPiece(5, 7, 3, 0);
        break;
    }

    player = firstPlayer - 1;           // nextTurn() goes on to the next
    bannerPlayer = firstPlayer - 1;
    passes = 0;
    turnTimer = 0;
    endTimer = 0;
    cloudX = 0;
    idleTimer = 0;

    startSprite(blinking, blinkAnimation, TOP_SCREEN, true);
    startSprite(hair, hairAnimation, TOP_SCREEN, true);
    pointing.start(&pointAnimation, TOP_SCREEN, 1, true, true);
    pointing.playing = false;
    pointing.screenGap = getScreenGap();
    startSprite(tail, tailAnimation, TOP_SCREEN, true);
    pressing.start(&pressAnimation, BOTTOM_SCREEN, 1, true, true);
    pressing.playing = false;
    pressing.screenGap = getScreenGap();
    for (s32 i = 0; i < COLOR_COUNT; i++)
        startSprite(pieceSprites[i], pieceAnimations[i], BOTTOM_SCREEN, true);
    startSprite(possibleMove, possibleMoveAnimation, BOTTOM_SCREEN, true);

    queueX = FX32(192);
    beltSound = 0;
    for (s32 i = 0; i < QUEUE_LENGTH; i++) {
        queueColors[i] = getPlayerAfter(i + 1);
        queuePositions[i].x = FX32(QUEUE_X + i * QUEUE_SPACING);
        queuePositions[i].y = FX32(QUEUE_Y);
        startSprite(queue[i], walkAnimations[queueColors[i]], TOP_SCREEN, true);
        queueOut[i] = false;
        queueShadows[i] = true;
    }
    for (s32 i = 0; i < 4; i++) {
        colors[i] = i;
        justOut[i] = false;
    }
    hintState = NO_HINT;
    hintX = 0;
    hintTimer = 0;
    jumpVelocity.x = 0;
    jumpVelocity.y = 0;
    first = 0;
    jumpTimer = 0;
    queueTimer = 0;
    explosionTimer = 0;
    fallTimer = 0;
    cellPressed = false;
    outTimer = 0;
}

static inline void setTile(void* map, s32 column, s32 row, u16 tile)
{
    MIi_CpuClear16(tile, (u16*)map + row * MAP_WIDTH + column, sizeof(u16));
}

// Bowser Jr. moves by other tiles in the background.
bool BobombReverse::commitFrame()
{
    if (!VersusGame::commitFrame())
        return false;

    const s32 eyeTiles[3][3][4] = {
        { { 0x91B5, 0x91B6, 0x91B7, 0x91B8 }, { 0x91D5, 0x91D6, 0x91D7, 0x91D8 }, { 0x91F5, 0x91F6, 0x91F7, 0x91F8 } },
        { { 0x9120, 0x91B6, 0x9122, 0x9123 }, { 0x9140, 0x9141, 0x9142, 0x9143 }, { 0x91F5, 0x9161, 0x9162, 0x91F8 } },
        { { 0x9124, 0x91B6, 0x9126, 0x9127 }, { 0x9144, 0x9145, 0x9146, 0x9147 }, { 0x91F5, 0x91F6, 0x9166, 0x91F8 } }
    };
    const s32 eyePictures[5] = { 0, 1, 2, 1, 0 };
    for (s32 row = 0; row < 3; row++) {
        for (s32 column = 0; column < 4; column++)
            setTile(G2_GetBG2ScrPtr(), 21 + column, 5 + row, eyeTiles[eyePictures[blinking.frame]][row][column]);
    }

    const s32 armTiles[3][4][7] = {
        {
            { 0x43C0, 0x43C0, 0x5234, 0x5235, 0x5236, 0x5237, 0x5238 },
            { 0x43C0, 0x43C0, 0x9254, 0x7255, 0x5256, 0x5257, 0x5258 },
            { 0x43C0, 0x43C0, 0xA274, 0x7275, 0x6276, 0xB277, 0xB278 },
            { 0x43C0, 0x43C0, 0xA294, 0xA295, 0x6296, 0x6297, 0x6298 }
        },
        {
            { 0x43C0, 0xB137, 0x5138, 0x5139, 0x513A, 0x513B, 0x513C },
            { 0x43C0, 0xB157, 0x7158, 0x5159, 0x515A, 0x515B, 0x515C },
            { 0x43C0, 0xA177, 0xA178, 0x7179, 0x6276, 0xB277, 0xB278 },
            { 0x43C0, 0xA197, 0xA198, 0x7199, 0x6296, 0x6297, 0x6298 }
        },
        {
            { 0x43C0, 0x9131, 0x5132, 0x5133, 0x5134, 0x5135, 0x5136 },
            { 0xB150, 0xA151, 0x7152, 0x7153, 0x5154, 0x5155, 0x5156 },
            { 0x7170, 0xA171, 0xA172, 0x7173, 0x6174, 0xB175, 0xB278 },
            { 0x43C0, 0xA191, 0x7192, 0x7193, 0x6296, 0x6297, 0x6298 }
        }
    };
    const s32 armPictures[5] = { 0, 1, 2, 1, 0 };
    for (s32 row = 0; row < 4; row++) {
        for (s32 column = 0; column < 7; column++)
            setTile(G2_GetBG2ScrPtr(), 18 + column, 9 + row, armTiles[armPictures[pointing.frame]][row][column]);
    }
    if (armPictures[pointing.frame] == 0) {
        setTile(G2_GetBG2ScrPtr(), 20, 13, 0xA2B4);
        setTile(G2_GetBG2ScrPtr(), 21, 13, 0xA2B5);
    } else {
        setTile(G2_GetBG2ScrPtr(), 20, 13, 0x43C0);
        setTile(G2_GetBG2ScrPtr(), 21, 13, 0x43C0);
    }

    const s32 tailTiles[2][2][3] = {
        { { 0xB1DA, 0xB1DB, 0x61DC }, { 0xB1FA, 0x61FB, 0x61FC } },
        { { 0xB19B, 0xB19C, 0x43C0 }, { 0xB1BB, 0xB1BC, 0x43C0 } }
    };
    for (s32 row = 0; row < 2; row++) {
        for (s32 column = 0; column < 3; column++)
            setTile(G2_GetBG2ScrPtr(), 26 + column, 6 + row, tailTiles[tail.frame][row][column]);
    }

    const s32 pressedTiles[2][2] = { { 0xE2A6, 0xE2A7 }, { 0xE2C6, 0xE2C7 } };
    if (pressing.frame > 0) {
        for (s32 row = 0; row < 2; row++) {
            for (s32 column = 0; column < 2; column++) {
                setTile((u16*)G2S_GetBG2ScrPtr() + cellPosition.y * 32 / 8 + cellPosition.x / 8, column, row,
                        pressedTiles[row][column]);
            }
        }
    } else if (cellPressed == true) {
        for (s32 row = 0; row < 2; row++) {
            for (s32 column = 0; column < 2; column++) {
                setTile((u16*)G2S_GetBG2ScrPtr() + cellPosition.y * 32 / 8 + cellPosition.x / 8, column, row,
                        cellTiles[row][column]);
            }
        }
        cellPressed = false;
    }
    return true;
}

bool BobombReverse::onVBlank()
{
    return VersusGame::onVBlank();
}

bool BobombReverse::beginFrame()
{
    return VersusGame::beginFrame();
}

s32 BobombReverse::onRender()
{
    if (hintState >= HINT_COMING && hintState <= HINT_LEAVING)
        drawBottomPicture(hintPicture, hintX, 96, OWN_PALETTE, 0);

    if (outTimer > 0) {
        s32 count = 0;
        for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
            if (justOut[i] == true)
                count++;
        }
        s32 drawn = 0;
        for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
            if (justOut[i] == true) {
                pieceSprites[i].draw(96 - count * OUT_SPACING / 2 + drawn * OUT_SPACING, outTextY);
                drawn++;
            }
        }
        drawBottomPicture(outPicture, 128 + count * OUT_SPACING / 2, outTextY, OWN_PALETTE, 0);
    }

    roulette.draw();
    scoreboard.draw();
    hair.draw(192, 43);
    if (fallTimer > 0)
        fallingPiece.draw(fallPosition.x, fallPosition.y - fallTimer * 4);

    for (s32 i = 0; i < QUEUE_LENGTH; i++) {
        queue[i].draw(queueX / FX32(1) + (queuePositions[i].x >> 12), queuePositions[i].y >> 12);
        if (queueShadows[i] == true) {
            s32 x = queuePositions[i].x >> 12;
            if (x >= QUEUE_X) {
                drawPicture(TOP_SCREEN, queueShadowPicture, x + queueX / FX32(1), 176, OWN_PALETTE, queue[i].priority, FX32(1),
                            FX32(1), 0, GX_OAM_MODE_XLU);
            }
        }
    }

    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++) {
            Piece& piece = pieces[x][y];
            piece.draw();
            s32 color = piece.color;
            if (canPlace(x, y, colors[player]) == true) {
                if (idleTimer >= IDLE_TIME && player == Net::localAid)
                    possibleMove.draw(piece.position.x >> 12, piece.position.y >> 12);
            } else if (color >= 0) {
                pieceSprites[color].draw(piece.position.x >> 12, piece.position.y >> 12);
            }
        }
    }

    if (fallTimer < SHADOW_TIME && fallTimer > 0) {
        fx32 scale = FX32(1) + fallTimer * FX32(0.125);
        drawPicture(BOTTOM_SCREEN, fallShadowPicture, fallPosition.x, fallPosition.y, OWN_PALETTE, 2, scale, scale, 0,
                    GX_OAM_MODE_XLU);
    }
    return true;
}

s32 BobombReverse::onUpdate()
{
    roulette.update();
    turnSoundPlayed = false;
    blinking.update();
    hair.update();
    tail.update();
    pointing.update();
    if (!pointing.playing)
        pointing.restart();
    pressing.update();
    if (!pressing.playing)
        pressing.restart();
    for (s32 i = 0; i < QUEUE_LENGTH; i++)
        queue[i].update();
    for (s32 i = 0; i < COLOR_COUNT; i++)
        pieceSprites[i].update();
    possibleMove.update();

    if (fallTimer > 0) {
        fallTimer--;
        if (fallTimer == 0)
            Sound::playGameSFX(Sound::SFX_VS_REV_PIECE_LAND);
        fx32 scale = FX32(1) - fallTimer * 0x40;            // twice as large while it is high up
        if (scale < FX32(0.5))
            scale = FX32(0.5);
        fallingPiece.scale.x = scale;
        fallingPiece.scale.y = scale;
    }

    cloudX += CLOUD_SPEED;
    if (cloudX >= CLOUD_WIDTH)
        cloudX -= CLOUD_WIDTH;
    setBG3Offset(cloudX / FX32(1), 0);
    setSubBG3Offset(cloudX / FX32(1), 0);

    scoreboard.update();
    if (isSet(updateFunction))
        (this->*updateFunction)();
    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++)
            pieces[x][y].update();
    }

    switch (hintState) {
    case HINT_COMING:
        hintX -= HINT_SPEED;
        if (hintX <= 128) {
            hintState = HINT_THERE;
            hintTimer = 90;
        }
        break;
    case HINT_THERE:
        hintTimer--;
        if (hintTimer <= 0)
            hintState = HINT_LEAVING;
        break;
    case HINT_LEAVING:
        hintX -= HINT_SPEED;
        if (hintX <= -128)
            hintState = HINT_DONE;
        break;
    }
    return true;
}

s32 BobombReverse::onCreate()
{
    G2_SetBG2Priority(0);
    G2_SetBG2Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x14, 6, 0));
    loadGraphics(FILE_REVERSE_UPPER_TILES, G2_GetBG2CharPtr);
    loadGraphics(FILE_REVERSE_JUNIOR, G2_GetBG2ScrPtr);
    loadGraphics(FILE_REVERSE_UPPER_TILES, G2_GetBG3CharPtr);
    loadGraphics(FILE_REVERSE_UPPER_CLOUDS, G2_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_REVERSE_UPPER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);

    G2S_SetBG2Priority(3);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    G2S_SetBG3Priority(3);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0x14, 4, 0));
    loadGraphics(FILE_REVERSE_LOWER_TILES, G2S_GetBG2CharPtr);
    void* boardFile = NULL;
    switch (Net::connectedConsoleCount) {
    case 2:
        boardFile = FS::loadExtFile(FILE_REVERSE_BOARD_2P);
        break;
    case 3:
        boardFile = FS::loadExtFile(FILE_REVERSE_BOARD_3P);
        break;
    case 4:
        boardFile = FS::loadExtFile(FILE_REVERSE_BOARD_4P);
        break;
    }
    MI_UncompressLZ16(boardFile, G2S_GetBG2ScrPtr());
    FS::unloadFile(boardFile);
    loadGraphics(FILE_REVERSE_LOWER_CLOUDS, G2S_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_REVERSE_LOWER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);

    visiblePlanes |= GX_PLANE_BG2 | GX_PLANE_BG3;
    visiblePlanesSub |= GX_PLANE_BG2 | GX_PLANE_BG3;
    loadGameSprites(FILE_REVERSE_SPRITE_TILES, FILE_REVERSE_SPRITE_PALETTE);

    scoreboard.setup();
    scoreboard.setNameY(FX32(160), ON_UPPER, ALL_PLAYERS);
    scoreboard.setScoreY(FX32(176), ON_UPPER, ALL_PLAYERS);
    turnSoundPlayed = false;
    G2_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG2, 4, 10);
    G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG2, 4, 10);
    roulette.start(firstPlayer);
    restart(VersusEndSequence::NONE);
    scoreboard.startFall(FX32(40));
    return true;
}

void BobombReverse::Piece::finishTurning()
{
    if (turnTimer <= 0)
        return;
    turnTimer = 0;
    if (color >= 0)
        addScore(color, -1);
    addScore(nextColor, 1);
    color = nextColor;
}

void BobombReverse::Piece::turn(s32 color, s32 delay)
{
    nextColor = color;
    turnTimer = delay;
    if (delay > 0)
        return;
    if (this->color >= 0)
        addScore(this->color, -1);
    this->color = nextColor;
    addScore(nextColor, 1);
}

void BobombReverse::Piece::draw()
{
    if (sparkles.playing)
        sparkles.draw(position.x >> 12, position.y >> 12);
}

void BobombReverse::Piece::update()
{
    sparkles.update();
    if (!sparkles.playing)
        sparkles.restart();

    if (target != position) {
        if (target.sub(position).length() <= PIECE_SPEED) {
            position.x = target.x;
            position.y = target.y;
        } else {
            Vec2 step;
            step = target.sub(position);
            if (step.normalizeSafe()) {
                step *= PIECE_SPEED;
                position.x += step.x;
                position.y += step.y;
            }
        }
    }

    if (turnTimer <= 0)
        return;
    turnTimer--;
    if (turnTimer > 0)
        return;
    if (color >= 0) {
        playTurnSound();
        addScore(color, -1);
        sparkles.setFrame(1);
        sparkles.playing = true;
    }
    addScore(nextColor, 1);
    color = nextColor;
}

void BobombReverse::Piece::setup(const Vec2& position, s32 color)
{
    this->position.x = position.x;
    this->position.y = position.y;
    target.x = this->position.x;
    target.y = this->position.y;
    this->color = color;
    nextColor = color;
    unk20 = 0;
    turnTimer = 0;
    sparkles.start(&sparklesAnimation, BOTTOM_SCREEN, 1, true, true);
    sparkles.playing = false;
    sparkles.screenGap = getScreenGap();
}

Object* BobombReverse::create()
{
    return new BobombReverse;
}

BobombReverse::Piece::Piece()
{
}

static const u32 reverseArchives[] = { FS::Archive::ARCHIVE_VS_RIVERSI, FS::Archive::ARCHIVE_END };

GameProfile bobombReverseProfile = {
    BobombReverse::create, SCENE_VS_BOB_OMB_REVERSE, SCENE_VS_BOB_OMB_REVERSE, GameScene::MUSIC_GOES_ON,
    Sound::BGM_VS_REVERSI, reverseArchives
};

}
