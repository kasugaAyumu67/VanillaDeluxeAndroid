#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageHUD.hpp"
#include "Player/Player.hpp"
#include "VS/VSMenuScene.hpp"

#define NEW_PLAYER_LIVES 5
#define COINS_FOR_LIFE 100
#define COINS_FOR_BATTLE_STAR 8
#define VS_LIVES_ENDLESS 2



Player* Game::players[PLAYER_MAX];
s32 Game::playerCount;
u32 Game::playerSpawnMask;
u8 Game::playerCharacter[PLAYER_MAX];
u8 Game::playerPowerup[PLAYER_MAX];
u8 Game::playerInventoryPowerup[PLAYER_MAX];
bool Game::playerDead[PLAYER_MAX];
s16 Game::playerMegaTimer[PLAYER_MAX];
s16 Game::playerMegaDestructionScore[PLAYER_MAX];
s16 Game::playerMiniShockedTimer[PLAYER_MAX];
s16 Game::playerStarmanTimer[PLAYER_MAX];
s32 Game::playerInCutscene;
s32 Game::playerLookingAtTarget;
VecFx32 Game::playerLookAtPosition;
VecFx32 Game::bossSwitchPosition;
Game::VSPipeState Game::playerVSPipeState[PLAYER_MAX];
s32 Game::playerLives[PLAYER_MAX];
s32 Game::playerBattleStars[PLAYER_MAX];
s32 Game::playerStarCoins[PLAYER_MAX];
s32 Game::playerCoins[PLAYER_MAX];
s32 Game::playerScore[PLAYER_MAX];
s32 Game::playerDisplayedStars[PLAYER_MAX];
s32 Game::playerDeaths[PLAYER_MAX];
s32 Game::playerCollectedStars[PLAYER_MAX];
u32 Game::playerJumpPressedRingBuffer[PLAYER_MAX][4];
u32 Game::playerJumpHeldRingBuffer[PLAYER_MAX][4];
u32 Game::playerTextureParams[PLAYER_TEXTURE_SLOTS];
u16 Game::playerPaletteParams[PLAYER_PALETTE_SLOTS];

const u16 Game::playerObjectIDs[2] = { 21, 21 };

void Game::setPlayerInCutscene(bool enable)
{
    playerInCutscene = enable;
}

BOOL Game::isPlayerInCutscene()
{
    return playerInCutscene;
}

void Game::setPlayerLookingAtTarget(bool enable)
{
    playerLookingAtTarget = enable;
}

BOOL Game::isPlayerLookingAtTarget()
{
    return playerLookingAtTarget;
}

void Game::setPlayerLookAtPosition(const Vec3& position)
{
    setPlayerLookAtPosition(position.x, position.y, position.z);
}

void Game::setPlayerLookAtPosition(fx32 x, fx32 y, fx32 z)
{
    playerLookAtPosition.x = x;
    playerLookAtPosition.y = y;
    playerLookAtPosition.z = z;
}

void Game::setBossSwitchPosition(const Vec3& position)
{
    setBossSwitchPosition(position.x, position.y, position.z);
}

void Game::setBossSwitchPosition(fx32 x, fx32 y, fx32 z)
{
    bossSwitchPosition.x = x;
    bossSwitchPosition.y = y;
    bossSwitchPosition.z = z;
}

Game::VSPipeState Game::getPlayerVSPipeState(s32 playerID)
{
    return playerVSPipeState[playerID];
}

void Game::setPlayerVSPipeState(s32 playerID, VSPipeState state)
{
    playerVSPipeState[playerID] = state;
}

void Game::addMegaDestructionScore(s8 playerID, s16 score)
{
    playerMegaDestructionScore[playerID] += score;
    if (playerMegaDestructionScore[playerID] > MEGA_DESTRUCTION_SCORE_MAX)
        playerMegaDestructionScore[playerID] = MEGA_DESTRUCTION_SCORE_MAX;
}

s16 Game::getMegaDestructionScore(s8 playerID)
{
    return playerMegaDestructionScore[playerID];
}

void Game::setMegaDestructionScore(s8 playerID, s16 score)
{
    playerMegaDestructionScore[playerID] = score;
}

s16 Game::getMegaTimer(s8 playerID)
{
    return playerMegaTimer[playerID];
}

void Game::setMegaTimer(s8 playerID, s16 timer)
{
    playerMegaTimer[playerID] = timer;
}

void Game::setMiniShockedTimer(s8 playerID, s16 timer)
{
    playerMiniShockedTimer[playerID] = timer;
}

s16 Game::getStarmanTimer(s8 playerID)
{
    return playerStarmanTimer[playerID];
}

void Game::setStarmanTimer(s8 playerID, s16 timer)
{
    playerStarmanTimer[playerID] = timer;
}

void Game::updatePlayerCameraFocus(s32 playerID)
{
    getPlayer(playerID)->followCamera(playerID);
}

s8 Game::getPlayerPowerup(s32 playerID)
{
    return playerPowerup[playerID];
}

void Game::setPlayerPowerup(s32 playerID, s32 powerup)
{
    playerPowerup[playerID] = powerup;
}

u32 Game::getPlayerTextureParams(s32 slot)
{
    return playerTextureParams[slot];
}

void Game::setPlayerTextureParams(s32 slot, u32 params)
{
    playerTextureParams[slot] = params;
}

u16 Game::getPlayerPaletteParams(s32 slot)
{
    return playerPaletteParams[slot];
}

void Game::setPlayerPaletteParams(s32 slot, u16 params)
{
    playerPaletteParams[slot] = params;
}

bool Game::getPlayerDead(s32 playerID)
{
    return playerDead[playerID];
}

void Game::setPlayerDead(s32 playerID, bool dead)
{
    playerDead[playerID] = dead;
}

u8 Game::getPlayerInventoryPowerup(s32 playerID)
{
    return playerInventoryPowerup[playerID];
}

void Game::setPlayerInventoryPowerup(s32 playerID, u8 powerup)
{
    playerInventoryPowerup[playerID] = powerup;
}

u8 Game::getPlayerCharacter(s32 playerID)
{
    return playerCharacter[playerID];
}

void Game::setPlayerCharacter(s32 playerID, u8 character)
{
    playerCharacter[playerID] = character;
}

u32 Game::getPlayerSpawnMask()
{
    return playerSpawnMask;
}

void Game::setPlayerSpawnMask(u32 mask)
{
    playerSpawnMask = mask;
}

s32 Game::getPlayerCount()
{
    return playerCount;
}

void Game::setPlayerCount(s32 count)
{
    playerCount = count;
}

s32 Game::getPlayerCollectedStars(s32 playerID)
{
    return playerCollectedStars[playerID];
}

void Game::setPlayerCollectedStars(s32 playerID, s32 count)
{
    playerCollectedStars[playerID] = count;
}

s32 Game::getPlayerDisplayedStars(s32 playerID)
{
    return playerDisplayedStars[playerID];
}

void Game::setPlayerDisplayedStars(s32 playerID, s32 count)
{
    playerDisplayedStars[playerID] = count;
}

void Game::addPlayerScore(s32 playerID, s32 count)
{
    if ((u32)playerID >= PLAYER_MAX)
        return;
    playerScore[playerID] += count;
    Save::mainSave.tempScore += count;
}

s32 Game::getPlayerScore(s32 playerID)
{
    return playerScore[playerID];
}

void Game::setPlayerScore(s32 playerID, s32 count)
{
    playerScore[playerID] = count;
}

bool Game::addPlayerCoin(s32 playerID)
{
    if (playerID < 0 || playerID >= PLAYER_MAX)
        return false;
    if (isVS()) {
        if (playerCoins[playerID] == COINS_FOR_BATTLE_STAR - 1) {
            StageHUD::giveCoinReward(playerID);
            playerCoins[playerID] = 0;
        } else
            playerCoins[playerID]++;
    } else {
        if (playerCoins[playerID] == COINS_FOR_LIFE - 1) {
            StageEntity::getCollectablePoints(8, playerID);     // a 1-Up
            playerCoins[playerID] = 0;
        } else
            playerCoins[playerID]++;
    }
    return true;
}

s32 Game::getPlayerCoins(s32 playerID)
{
    return playerCoins[playerID];
}

void Game::setPlayerCoins(s32 playerID, s32 count)
{
    playerCoins[playerID] = count;
}

void Game::addPlayerStarCoin(s32 playerID)
{
    playerStarCoins[playerID]++;
}

void Game::setPlayerStarCoins(s32 playerID, s32 count)
{
    playerStarCoins[playerID] = count;
}

void Game::addPlayerBattleStar(s32 playerID)
{
    playerBattleStars[playerID]++;
}

s32 Game::getPlayerBattleStars(s32 playerID)
{
    return playerBattleStars[playerID];
}

void Game::setPlayerBattleStars(s32 playerID, s32 count)
{
    playerBattleStars[playerID] = count;
}

void Game::addPlayerDeath(s32 playerID)
{
    if (Stage::getSecondsLeft() != 0)
        playerDeaths[playerID]++;
}

s32 Game::getPlayerDeaths(s32 playerID)
{
    return playerDeaths[playerID];
}

void Game::setPlayerDeaths(s32 playerID, s32 count)
{
    playerDeaths[playerID] = count;
}

s32 Game::losePlayerLife(s32 playerID)
{
    if (isVS() && VSMenuScene::livesOption == VS_LIVES_ENDLESS)
        return playerLives[playerID];
    if ((u32)playerID >= PLAYER_MAX)
        return 0;
    playerLives[playerID]--;
    return playerLives[playerID];
}

void Game::gainPlayerLife(s32 playerID)
{
    if ((u32)playerID < PLAYER_MAX && playerLives[playerID] < PLAYER_LIVES_MAX)
        playerLives[playerID]++;
}

s32 Game::getPlayerLives(s32 playerID)
{
    return playerLives[playerID];
}

void Game::setPlayerLives(s32 playerID, s32 count)
{
    playerLives[playerID] = count;
}

void Game::spawnPlayer(s32 playerID, u8 character, u32 settings, const Vec3* position, const Vec3s* rotation)
{
    settings = (settings & ~0xFF) + ((character & 0xF) << 4) + (playerID & 0xF);
    players[playerID] = (Player*)Actor::spawnActor(playerObjectIDs[character], settings, position, rotation, NULL, NULL);
}

Player* Game::getLocalPlayer()
{
    return players[localPlayerID];
}

Player* Game::getPlayer(s32 playerID)
{
    return players[playerID];
}

void Game::setPlayer(Player* player, s32 playerID)
{
    players[playerID] = player;
}

void Game::resetPlayerState()
{
    for (s32 i = 0; i < PLAYER_MAX; i++) {
        players[i] = NULL;
        playerLives[i] = NEW_PLAYER_LIVES;
        playerCoins[i] = 0;
        playerScore[i] = 0;
        playerInventoryPowerup[i] = isVS() ? 0 : 1;
        setPlayerPowerup(i, 0);
        for (s32 j = 0; j < 4; j++) {
            playerJumpPressedRingBuffer[i][j] = 0;
            playerJumpHeldRingBuffer[i][j] = 0;
        }
    }
}
