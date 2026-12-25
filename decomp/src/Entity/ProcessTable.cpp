#include "Actors/Actor22.hpp"
#include "Actors/Actor229.hpp"
#include "Actors/Amp.hpp"
#include "Actors/ArchLift.hpp"
#include "Actors/ArrowLift.hpp"
#include "Actors/ArrowSign.hpp"
#include "Actors/BabyBlooper.hpp"
#include "Actors/BalanceLift.hpp"
#include "Actors/BallAndChain.hpp"
#include "Actors/Barrel.hpp"
#include "Actors/BattleStar.hpp"
#include "Actors/Bellows.hpp"
#include "Actors/BellowsPipe.hpp"
#include "Actors/BendingMushroom.hpp"
#include "Actors/BigCheepCheep.hpp"
#include "Actors/BigSpikedBall.hpp"
#include "Actors/Blockhopper.hpp"
#include "Actors/Blooper.hpp"
#include "Actors/BobOmb.hpp"
#include "Actors/Boo.hpp"
#include "Actors/BossController.hpp"
#include "Actors/BossKey.hpp"
#include "Actors/BossRoomMarker.hpp"
#include "Actors/BossSwitch.hpp"
#include "Actors/BouncyBricks.hpp"
#include "Actors/BouncyMushroom.hpp"
#include "Actors/Bowser.hpp"
#include "Actors/BowserFlame.hpp"
#include "Actors/BowserJr.hpp"
#include "Actors/BoxLift.hpp"
#include "Actors/Bro.hpp"
#include "Actors/BrokenBlock.hpp"
#include "Actors/Broozer.hpp"
#include "Actors/Bubble.hpp"
#include "Actors/BulletBill.hpp"
#include "Actors/BulletBillBlaster.hpp"
#include "Actors/BulletBillSpawner.hpp"
#include "Actors/BumpFloor.hpp"
#include "Actors/Burner.hpp"
#include "Actors/BuzzyBeetle.hpp"
#include "Actors/CauldronJunior.hpp"
#include "Actors/ChainChomp.hpp"
#include "Actors/ChainChompLog.hpp"
#include "Actors/Checkpoint.hpp"
#include "Actors/CheepCheep.hpp"
#include "Actors/CheepCheepSpawner.hpp"
#include "Actors/CheepChomp.hpp"
#include "Actors/Cheepskipper.hpp"
#include "Actors/CheepskipperChild.hpp"
#include "Actors/ClimbingRope.hpp"
#include "Actors/ClimbingVine.hpp"
#include "Actors/CloudFloor.hpp"
#include "Actors/Coin.hpp"
#include "Actors/CoinSpawner.hpp"
#include "Actors/Cork.hpp"
#include "Actors/Crowber.hpp"
#include "Actors/CrowberSpawner.hpp"
#include "Actors/DonutLift.hpp"
#include "Actors/Dorrie.hpp"
#include "Actors/DrawBridge.hpp"
#include "Actors/DryBones.hpp"
#include "Actors/EventBlock.hpp"
#include "Actors/EventController.hpp"
#include "Actors/FallingLift.hpp"
#include "Actors/FenceKoopa.hpp"
#include "Actors/FireBar.hpp"
#include "Actors/FirePiranha.hpp"
#include "Actors/FireSnake.hpp"
#include "Actors/Flagpole.hpp"
#include "Actors/FlameChomp.hpp"
#include "Actors/FlipFence.hpp"
#include "Actors/FlipLift.hpp"
#include "Actors/Flipper.hpp"
#include "Actors/FlyingBlock.hpp"
#include "Actors/GiantWiggler.hpp"
#include "Actors/GoalFlag.hpp"
#include "Actors/Goomba.hpp"
#include "Actors/GroundPiranha.hpp"
#include "Actors/GrowingBlock.hpp"
#include "Actors/HammerBro.hpp"
#include "Actors/HangingBlock.hpp"
#include "Actors/HeightFloor.hpp"
#include "Actors/HiddenBlock.hpp"
#include "Actors/HiddenDoor.hpp"
#include "Actors/HitBlock.hpp"
#include "Actors/Item.hpp"
#include "Actors/KabOmb.hpp"
#include "Actors/KoopaTroopa.hpp"
#include "Actors/Lakithunder.hpp"
#include "Actors/Lakitu.hpp"
#include "Actors/LakituSpawner.hpp"
#include "Actors/Lift.hpp"
#include "Actors/LiftBalance.hpp"
#include "Actors/LiftSpawner.hpp"
#include "Actors/LightningBolt.hpp"
#include "Actors/LineLift.hpp"
#include "Actors/Liquid.hpp"
#include "Actors/LoopMarker.hpp"
#include "Actors/Manhole.hpp"
#include "Actors/MegaDropSpawner.hpp"
#include "Actors/MegaGoomba.hpp"
#include "Actors/Moneybag.hpp"
#include "Actors/MontyTank.hpp"
#include "Actors/Moray.hpp"
#include "Actors/Mummipokey.hpp"
#include "Actors/OneWayLift.hpp"
#include "Actors/Peach.hpp"
#include "Actors/PeteyPiranha.hpp"
#include "Actors/PhantomHand.hpp"
#include "Actors/PipeArrow.hpp"
#include "Actors/PipeCannon.hpp"
#include "Actors/PipeCurrent.hpp"
#include "Actors/PipeEnemySpawner.hpp"
#include "Actors/PipePiece.hpp"
#include "Actors/PipePiranha.hpp"
#include "Actors/Podoboo.hpp"
#include "Actors/Pokey.hpp"
#include "Actors/RedCoin.hpp"
#include "Actors/RedCoinRing.hpp"
#include "Actors/RisingMushroom.hpp"
#include "Actors/RollingWheelLift.hpp"
#include "Actors/RotatingCannon.hpp"
#include "Actors/RouletteBlock.hpp"
#include "Actors/SandTornado.hpp"
#include "Actors/SavageLift.hpp"
#include "Actors/ScreenEffect.hpp"
#include "Actors/ScrollObjects.hpp"
#include "Actors/Scuttlebug.hpp"
#include "Actors/ScuttlebugSpawner.hpp"
#include "Actors/Seaweed.hpp"
#include "Actors/Seesaw.hpp"
#include "Actors/SeesawMushroom.hpp"
#include "Actors/Shark.hpp"
#include "Actors/SharkSpawner.hpp"
#include "Actors/Skeeter.hpp"
#include "Actors/SkeeterBomb.hpp"
#include "Actors/Skewer.hpp"
#include "Actors/SledgeBro.hpp"
#include "Actors/Snailicorn.hpp"
#include "Actors/SnakeBlock.hpp"
#include "Actors/SnowFloor.hpp"
#include "Actors/SnowSpike.hpp"
#include "Actors/Snowball.hpp"
#include "Actors/SnowyBranch.hpp"
#include "Actors/SoftGround.hpp"
#include "Actors/SpikeBass.hpp"
#include "Actors/SpikeBassSpawner.hpp"
#include "Actors/SpikeTop.hpp"
#include "Actors/SpikedBall.hpp"
#include "Actors/SpikedBallTrigger.hpp"
#include "Actors/SpikedBlock.hpp"
#include "Actors/SpikedBoxLift.hpp"
#include "Actors/SpinBlock.hpp"
#include "Actors/SpinningLog.hpp"
#include "Actors/Spiny.hpp"
#include "Actors/Splunkin.hpp"
#include "Actors/Squiggler.hpp"
#include "Actors/StarCoin.hpp"
#include "Actors/StretchingMushroom.hpp"
#include "Actors/SwayingMushroom.hpp"
#include "Actors/SwellingGround.hpp"
#include "Actors/Swing.hpp"
#include "Actors/SwingingBlock.hpp"
#include "Actors/SwingingPole.hpp"
#include "Actors/Switch.hpp"
#include "Actors/Swoop.hpp"
#include "Actors/Thwomp.hpp"
#include "Actors/Tightrope.hpp"
#include "Actors/TileGod.hpp"
#include "Actors/TiltMetalDish.hpp"
#include "Actors/ToadHouseBlock.hpp"
#include "Actors/Toadsworth.hpp"
#include "Actors/Trampoline.hpp"
#include "Actors/TripleWheelLift.hpp"
#include "Actors/TurningLift.hpp"
#include "Actors/Turntable.hpp"
#include "Actors/VSPipe.hpp"
#include "Actors/VolcanoEruption.hpp"
#include "Actors/WarpCannon.hpp"
#include "Actors/WarpEntrance.hpp"
#include "Actors/WaterSplash.hpp"
#include "Actors/WheelLift.hpp"
#include "Actors/Whirlpool.hpp"
#include "Actors/Whomp.hpp"
#include "Actors/WideningMushroom.hpp"
#include "Actors/Wiggler.hpp"
#include "Actors/WobbleRock.hpp"
#include "Actors/WorldmapFlyingBlock.hpp"
#include "Actors/Zoom.hpp"
#include "Ending/EndingCamera.hpp"
#include "Ending/EndingController.hpp"
#include "Ending/EndingScene.hpp"
#include "Entity/Process.hpp"
#include "Game/BootScene.hpp"
#include "Game/CorruptedSaveScene.hpp"
#include "Game/GameOverScene.hpp"
#include "Game/KeyConfigScene.hpp"
#include "Game/MegaMeter.hpp"
#include "Game/MultiBootScene.hpp"
#include "Game/SoundTestScene.hpp"
#include "Game/StageCamera.hpp"
#include "Game/StageFX.hpp"
#include "Game/StageIntroScene.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLateActor.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageSelectScene.hpp"
#include "Player/Player.hpp"
#include "Title/TitleBirds.hpp"
#include "Title/TitleBowserJr.hpp"
#include "Title/TitleCloud.hpp"
#include "Title/TitleFlower.hpp"
#include "Title/TitleLogoModel.hpp"
#include "Title/TitlePeach.hpp"
#include "Title/TitlePlayer.hpp"
#include "Title/TitleScene.hpp"
#include "Title/TitleScreenCamera.hpp"
#include "Title/TitleShell.hpp"
#include "Title/TitleToads.hpp"
#include "VS/VSConnectScene.hpp"
#include "VS/VSIntroScene.hpp"
#include "VS/VSMenuScene.hpp"
#include "VS/VSResultScene.hpp"
#include "VS/VSStatus.hpp"
#include "WorldMap/SaveSelectScene.hpp"
#include "WorldMap/WorldCamera.hpp"
#include "WorldMap/WorldMapCamera.hpp"
#include "WorldMap/WorldMapScene.hpp"
#include "WorldMap/WorldOverview.hpp"
#include "WorldMap/WorldSelectRing.hpp"
#include "WorldMap/WorldSelectScene.hpp"
#include "WorldMap/WorldmapActor.hpp"
#include "WorldMap/WorldmapBowserJr.hpp"
#include "Minigame/BootScene.hpp"
#include "Minigame/FreePlayScene.hpp"
#include "Minigame/GameIntroScene.hpp"
#include "Minigame/Games/BalloonRacing.hpp"
#include "Minigame/Games/BobombReverse.hpp"
#include "Minigame/Games/BobombSquad.hpp"
#include "Minigame/Games/BobombSuddenDeath.hpp"
#include "Minigame/Games/BobombTrampoline.hpp"
#include "Minigame/Games/BounceAndTrounce.hpp"
#include "Minigame/Games/Coincentration.hpp"
#include "Minigame/Games/DangerBobomb.hpp"
#include "Minigame/Games/HideAndBooSeek.hpp"
#include "Minigame/Games/JumpingBrothers.hpp"
#include "Minigame/Games/JumpingSuddenDeath.hpp"
#include "Minigame/Games/LakituLaunch.hpp"
#include "Minigame/Games/LuigisThrillingCards.hpp"
#include "Minigame/Games/MariosSlides.hpp"
#include "Minigame/Games/MemoryMatch.hpp"
#include "Minigame/Games/PairAGone.hpp"
#include "Minigame/Games/PicturePoker.hpp"
#include "Minigame/Games/PuzzlePanel.hpp"
#include "Minigame/Games/RunBobombRun.hpp"
#include "Minigame/Games/SnowballSlalom.hpp"
#include "Minigame/Games/SnowballSlam.hpp"
#include "Minigame/Games/SortOrSplode.hpp"
#include "Minigame/Games/TrampolineTime.hpp"
#include "Minigame/Games/VersusBalloonRacing.hpp"
#include "Minigame/Games/VersusCoincentration.hpp"
#include "Minigame/Games/VersusHideAndBooSeek.hpp"
#include "Minigame/Games/VersusLakituDuel.hpp"
#include "Minigame/Games/VersusLakituLaunch.hpp"
#include "Minigame/Games/VersusLovesMe.hpp"
#include "Minigame/Games/VersusLuigiJack.hpp"
#include "Minigame/Games/VersusMariosSlides.hpp"
#include "Minigame/Games/VersusMemoryMatch.hpp"
#include "Minigame/Games/VersusPairAGone.hpp"
#include "Minigame/Games/VersusPicturePoker.hpp"
#include "Minigame/Games/VersusPuzzlePanel.hpp"
#include "Minigame/Games/VersusSnowballSlalom.hpp"
#include "Minigame/Games/VersusSpeed.hpp"
#include "Minigame/Games/VersusTrampolineTime.hpp"
#include "Minigame/Games/VersusWanted.hpp"
#include "Minigame/Games/VersusWhackAMonty.hpp"
#include "Minigame/Games/VersusWhichWiggler.hpp"
#include "Minigame/Games/Wanted.hpp"
#include "Minigame/Games/WhackAMonty.hpp"
#include "Minigame/Games/WhichWiggler.hpp"
#include "Minigame/GroupMenuScene.hpp"
#include "Minigame/LobbyScene.hpp"
#include "Minigame/MainMenuScene.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/MultiplayerMenuScene.hpp"
#include "Minigame/ResultScene.hpp"
#include "Minigame/ShuffleScene.hpp"
#include "Minigame/ShuffleSettingsScene.hpp"
#include "Minigame/SinglePlayerMenuScene.hpp"
#include "Minigame/TestMenuScene.hpp"

// By object id.
ObjectProfile* Game::mainProcessTable[] = {
    (ObjectProfile*)&BootScene::profile,                         // 0
    (ObjectProfile*)&multiBootSceneProfile,
    (ObjectProfile*)&StageSelectScene::profile,
    (ObjectProfile*)&StageScene::profile,
    (ObjectProfile*)&TitleScene::profile,
    (ObjectProfile*)&VSMenuScene::profile,
    (ObjectProfile*)&VSConnectScene::profile,
    (ObjectProfile*)&SaveSelectScene::profile,
    (ObjectProfile*)&WorldSelectScene::profile,
    (ObjectProfile*)&WorldMapScene::profile,
    (ObjectProfile*)&VSResultScene::profile,                     // 10
    (ObjectProfile*)&CorruptedSaveScene::profile,
    (ObjectProfile*)&EndingScene::profile,
    (ObjectProfile*)&StageIntroScene::profile,
    (ObjectProfile*)&GameOverScene::profile,
    (ObjectProfile*)&VSIntroScene::profile,
    (ObjectProfile*)&SoundTestScene::profile,
    (ObjectProfile*)&KeyConfigScene::profile,
    (ObjectProfile*)&StageFX::profile,
    (ObjectProfile*)&MultiCoinTimer::profile,
    (ObjectProfile*)&EventController::profile,                   // 20
    (ObjectProfile*)&Player::profile,
    (ObjectProfile*)&Actor22::profile,
    (ObjectProfile*)&PiranhaUp::profile,
    (ObjectProfile*)&PiranhaDown::profile,
    (ObjectProfile*)&PiranhaRight::profile,
    (ObjectProfile*)&PiranhaLeft::profile,
    (ObjectProfile*)&BulletBill::profile,
    (ObjectProfile*)&CheepCheep::profile,
    (ObjectProfile*)&BigCheepCheep::profile,
    (ObjectProfile*)&CoinCheepCheep::profile,                    // 30
    (ObjectProfile*)&Item::profile,
    (ObjectProfile*)&CardItem::profile,
    (ObjectProfile*)&BattleStar::profile,
    (ObjectProfile*)&BattleStar::starProfile,
    (ObjectProfile*)&BobOmb::profile,
    (ObjectProfile*)&Flagpole::profile,
    (ObjectProfile*)&Thwomp::profile,
    (ObjectProfile*)&GiantThwomp::profile,
    (ObjectProfile*)&Lakitu::profile,
    (ObjectProfile*)&Spiny::profile,                             // 40
    (ObjectProfile*)&Boo::profile,
    (ObjectProfile*)&BalloonBoo::profile,
    (ObjectProfile*)&MontyTank::profile,
    (ObjectProfile*)&ChainChompLog::profile,
    (ObjectProfile*)&ChainChomp::profile,
    (ObjectProfile*)&FireSnake::profile,
    (ObjectProfile*)&FlipFence::profile,
    (ObjectProfile*)&LargeFlipFence::profile,
    (ObjectProfile*)&Zoom::profile,
    (ObjectProfile*)&PipeCurrentUp::profile,                     // 50
    (ObjectProfile*)&PipeCurrentDown::profile,
    (ObjectProfile*)&PipeCurrentRight::profile,
    (ObjectProfile*)&PipeCurrentLeft::profile,
    (ObjectProfile*)&BuzzyBeetle::profile,
    (ObjectProfile*)&DryBones::profile,
    (ObjectProfile*)&BigDryBones::profile,
    (ObjectProfile*)&Podoboo::profile,
    (ObjectProfile*)&BulletBillSpawner::profile,
    (ObjectProfile*)&LakituSpawner::profile,
    (ObjectProfile*)&CheepCheepSpawner::profile,                 // 60
    (ObjectProfile*)&SharkSpawner::profile,
    (ObjectProfile*)&MegaDropSpawner::profile,
    (ObjectProfile*)&ScuttlebugSpawner::profile,
    (ObjectProfile*)&PipeEnemySpawner::profile,
    (ObjectProfile*)&FireBar::profile,
    (ObjectProfile*)&Coin::profile,
    (ObjectProfile*)&StarCoin::profile,
    (ObjectProfile*)&Bro::profile,
    (ObjectProfile*)&HammerBro::profile,
    (ObjectProfile*)&SledgeBro::profile,                         // 70
    (ObjectProfile*)&DonutLift::profile,
    (ObjectProfile*)&WideDonutLift::profile,
    (ObjectProfile*)&Whomp::profile,
    (ObjectProfile*)&Shark::profile,
    (ObjectProfile*)&Moray::profile,
    (ObjectProfile*)&BigMoray::profile,
    (ObjectProfile*)&ArrowSign::profile,
    (ObjectProfile*)&BowserFlame::profile,
    (ObjectProfile*)&Dorrie::profile,
    (ObjectProfile*)&RedCoin::profile,                           // 80
    (ObjectProfile*)&Skeeter::profile,
    (ObjectProfile*)&GrowingBlock::profile,
    (ObjectProfile*)&Goomba::profile,
    (ObjectProfile*)&Paragoomba::profile,
    (ObjectProfile*)&MiniGoomba::profile,
    (ObjectProfile*)&EventBlock::profile,
    (ObjectProfile*)&WarpEntrance::profile,
    (ObjectProfile*)&FireBro::profile,
    (ObjectProfile*)&BoomerangBro::profile,
    (ObjectProfile*)&Swoop::profile,                             // 90
    (ObjectProfile*)&Snailicorn::profile,
    (ObjectProfile*)&CoinSpawner::profile,
    (ObjectProfile*)&BossKey::profile,
    (ObjectProfile*)&KoopaTroopa::profile,
    (ObjectProfile*)&KoopaParatroopa::profile,
    (ObjectProfile*)&FenceKoopa::profile,
    (ObjectProfile*)&LightningBolt::profile,
    (ObjectProfile*)&Pokey::profile,
    (ObjectProfile*)&GroundPiranha::profile,
    (ObjectProfile*)&GroundPiranha::bigProfile,                  // 100
    (ObjectProfile*)&FirePiranha::profile,
    (ObjectProfile*)&FirePiranha::bigProfile,
    (ObjectProfile*)&SpikedBall::profile,
    (ObjectProfile*)&SpikedBallTrigger::profile,
    (ObjectProfile*)&BendingMushroom::profile,
    (ObjectProfile*)&FireSnake::otherProfile,
    (ObjectProfile*)&FlameChompSpawner::profile,
    (ObjectProfile*)&FlameChomp::profile,
    (ObjectProfile*)&FlameChompFireball::profile,
    (ObjectProfile*)&Amp::profile,                               // 110
    (ObjectProfile*)&Wiggler::profile,
    (ObjectProfile*)&CheepChomp::profile,
    (ObjectProfile*)&BowserJr::profile,
    (ObjectProfile*)&BossController::profile,
    (ObjectProfile*)&Peach::profile,
    (ObjectProfile*)&CauldronJunior::profile,
    (ObjectProfile*)&Scuttlebug::profile,
    (ObjectProfile*)&Moneybag::profile,
    (ObjectProfile*)&PeteyPiranha::profile,
    (ObjectProfile*)&Broozer::profile,                           // 120
    (ObjectProfile*)&VolcanoEruption::profile,
    (ObjectProfile*)&SkeeterBomb::profile,
    (ObjectProfile*)&CeilingSpiny::profile,
    (ObjectProfile*)&Bubble::profile,
    (ObjectProfile*)&PipeArrow::profile,
    (ObjectProfile*)&Squiggler::profile,
    (ObjectProfile*)&Splunkin::profile,
    (ObjectProfile*)&Mummipokey::profile,
    (ObjectProfile*)&Lakithunder::profile,
    (ObjectProfile*)&BallAndChain::profile,                      // 130
    (ObjectProfile*)&Bowser::bowserProfile,
    (ObjectProfile*)&Bowser::dryBowserProfile,
    (ObjectProfile*)&Bowser::giantBowserProfile,
    (ObjectProfile*)&Toadsworth::profile,
    (ObjectProfile*)&Cheepskipper::profile,
    (ObjectProfile*)&CheepskipperChild::profile,
    (ObjectProfile*)&AllEventsController::profile,
    (ObjectProfile*)&AnyEventController::profile,
    (ObjectProfile*)&RandomEventController::profile,
    (ObjectProfile*)&EventDelayController::profile,              // 140
    (ObjectProfile*)&ConditionsController::profile,
    (ObjectProfile*)&EventRowController::profile,
    (ObjectProfile*)&Blooper::profile,
    (ObjectProfile*)&Blooper::nannyProfile,
    (ObjectProfile*)&Blooper::scatteringNannyProfile,
    (ObjectProfile*)&BabyBlooper::profile,
    (ObjectProfile*)&SpikeTop::profile,
    (ObjectProfile*)&Crowber::profile,
    (ObjectProfile*)&KabOmb::profile,
    (ObjectProfile*)&SpikeBass::profile,                         // 150
    (ObjectProfile*)&RedCoinRing::profile,
    (ObjectProfile*)&PhantomHand::profile,
    (ObjectProfile*)&PhantomHandsTarget::profile,
    (ObjectProfile*)&CrowberSpawner::profile,
    (ObjectProfile*)&SnowSpike::profile,
    (ObjectProfile*)&Snowball::profile,
    (ObjectProfile*)&SpikeBassSpawner::profile,
    (ObjectProfile*)&VerticalCheckpoint::profile,
    (ObjectProfile*)&Checkpoint::profile,
    (ObjectProfile*)&MegaMeter::profile,                         // 160
    (ObjectProfile*)&VerticalLift::profile,
    (ObjectProfile*)&HorizontalLift::profile,
    (ObjectProfile*)&HorizontalLift::profile163,
    (ObjectProfile*)&FlipLift::profile,
    (ObjectProfile*)&VerticalBoxLift::profile,
    (ObjectProfile*)&HorizontalBoxLift::profile,
    (ObjectProfile*)&HorizontalBoxLift::profile167,
    (ObjectProfile*)&SpikedBoxLift::profile,
    (ObjectProfile*)&TiltMetalDish::profile,
    (ObjectProfile*)&WobbleRock::profile,                        // 170
    (ObjectProfile*)&Seesaw::profile,
    (ObjectProfile*)&LiftBalance::profile,
    (ObjectProfile*)&FallingLift::profile,
    (ObjectProfile*)&OneWayLift::profile,
    (ObjectProfile*)&TripleWheelLift::profile,
    (ObjectProfile*)&BalanceLift::profile,
    (ObjectProfile*)&LiftSpawner::profile,
    (ObjectProfile*)&PassingLift::profile,
    (ObjectProfile*)&RectangleLift::profile,
    (ObjectProfile*)&TriangleLift::profile,                      // 180
    (ObjectProfile*)&SquareLift::profile,
    (ObjectProfile*)&LineLift::profile,
    (ObjectProfile*)&RollingWheelLift::profile,
    (ObjectProfile*)&SwingingPole::profile,
    (ObjectProfile*)&BigSpikedBall::profile,
    (ObjectProfile*)&WheelLift::profile,
    (ObjectProfile*)&Manhole::profile,
    (ObjectProfile*)&BumpFloor::profile,
    (ObjectProfile*)&SwayingMushroom::profile,
    (ObjectProfile*)&SeesawMushroom::profile,                    // 190
    (ObjectProfile*)&StretchingMushroom::profile,
    (ObjectProfile*)&RisingMushroom::profile,
    (ObjectProfile*)&WideningMushroom::profile,
    (ObjectProfile*)&BouncyMushroom::profile,
    (ObjectProfile*)&WanderingMushroom::profile,
    (ObjectProfile*)&ClimbingRope::profile,
    (ObjectProfile*)&ClimbingVine::profile,
    (ObjectProfile*)&ArrowLift::profile,
    (ObjectProfile*)&SoftGround::profile,
    (ObjectProfile*)&SnowFloor::profile,                         // 200
    (ObjectProfile*)&CloudFloor::profile,
    (ObjectProfile*)&PipeCannon::profile,
    (ObjectProfile*)&Bellows::profile,
    (ObjectProfile*)&BellowsPipe::profile,
    (ObjectProfile*)&Cork::profile,
    (ObjectProfile*)&TileGod::profile,
    (ObjectProfile*)&WavyFloor::profile,
    (ObjectProfile*)&Barrel::profile,
    (ObjectProfile*)&ArchLift::profile,
    (ObjectProfile*)&Turntable::profile,                         // 210
    (ObjectProfile*)&PipePiece::profile,
    (ObjectProfile*)&SnowyBranch::profile,
    (ObjectProfile*)&Flipper::profile,
    (ObjectProfile*)&SnakeBlock::profile,
    (ObjectProfile*)&SavageLift::profile,
    (ObjectProfile*)&SkewerDown::profile,
    (ObjectProfile*)&SkewerUp::profile,
    (ObjectProfile*)&SkewerLeft::profile,
    (ObjectProfile*)&SkewerRight::profile,
    (ObjectProfile*)&DistancedSkewerDown::profile,               // 220
    (ObjectProfile*)&DistancedSkewerUp::profile,
    (ObjectProfile*)&DistancedSkewerLeft::profile,
    (ObjectProfile*)&DistancedSkewerRight::profile,
    (ObjectProfile*)&GiantWiggler::profile,
    (ObjectProfile*)&SandTornado::profile,
    (ObjectProfile*)&Whirlpool::profile,
    (ObjectProfile*)&SpinningLog::profile,
    (ObjectProfile*)&Swing::profile,
    (ObjectProfile*)&Actor229::profile,
    (ObjectProfile*)&DrawBridge::profile,                        // 230
    (ObjectProfile*)&SwellingGround::profile,
    (ObjectProfile*)&Tightrope::profile,
    (ObjectProfile*)&BouncyBricks::profile,
    (ObjectProfile*)&Burner::profile,
    (ObjectProfile*)&TimedBurner::profile,
    (ObjectProfile*)&GoalFlag::profile,
    (ObjectProfile*)&Trampoline::profile,
    (ObjectProfile*)&BanzaiBill::profile,
    (ObjectProfile*)&MegaGoomba::profile,
    (ObjectProfile*)&HitBlock::profile,                          // 240
    (ObjectProfile*)&BrokenBlock::profile,
    (ObjectProfile*)&Switch::profile,
    (ObjectProfile*)&BrickQuestionSwitch::profile,
    (ObjectProfile*)&PSwitch::profile,
    (ObjectProfile*)&BrickPSwitch::profile,
    (ObjectProfile*)&ExclamationSwitch::profile,
    (ObjectProfile*)&BrickExclamationSwitch::profile,
    (ObjectProfile*)&BulletBillBlaster::profile,
    (ObjectProfile*)&BanzaiBillBlaster::profile,
    (ObjectProfile*)&SwingingBlock::profile,                     // 250
    (ObjectProfile*)&SpikedBlock::profile,
    (ObjectProfile*)&SpikedBlock252::profile,
    (ObjectProfile*)&SpikedBlock253::profile,
    (ObjectProfile*)&SpinBlock::profile,
    (ObjectProfile*)&SpinBlock255::profile,
    (ObjectProfile*)&SpinBlock256::profile,
    (ObjectProfile*)&RouletteBlock::profile,
    (ObjectProfile*)&HangingBlock::profile,
    (ObjectProfile*)&Blockhopper::profile,
    (ObjectProfile*)&FlyingBlock::profile,                       // 260
    (ObjectProfile*)&WorldmapFlyingBlock::profile,
    (ObjectProfile*)&RotatingCannon::profile,
    (ObjectProfile*)&HiddenDoor::profile,
    (ObjectProfile*)&ToadHouseBlock::profile,
    (ObjectProfile*)&BossSwitch::profile,
    (ObjectProfile*)&BossRoomMarker::profile,
    (ObjectProfile*)&VSPipe::profile,
    (ObjectProfile*)&HiddenBlock::profile,
    (ObjectProfile*)&WarpCannon::profile,
    (ObjectProfile*)&ScrollRoomObject::conditionalProfile,       // 270
    (ObjectProfile*)&ScrollRoomObject::profile,
    (ObjectProfile*)&ScrollRoomEnd::leftProfile,
    (ObjectProfile*)&ScrollRoomEnd::rightProfile,
    (ObjectProfile*)&OpenScrollRoomEnd::leftProfile,
    (ObjectProfile*)&OpenScrollRoomEnd::rightProfile,
    (ObjectProfile*)&AutoScrollStart::profile,
    (ObjectProfile*)&ScrollLimit::profile,
    (ObjectProfile*)&Liquid::waterProfile,
    (ObjectProfile*)&Liquid::lavaProfile,
    (ObjectProfile*)&Liquid::jungleProfile,                      // 280
    (ObjectProfile*)&Liquid::poisonProfile,
    (ObjectProfile*)&CameraSlopeObject::profile,
    (ObjectProfile*)&OpenScrollRoomEnd::conditionalLeftProfile,
    (ObjectProfile*)&OpenScrollRoomEnd::conditionalRightProfile,
    (ObjectProfile*)&LoopMarker::partProfile,
    (ObjectProfile*)&LoopMarker::trapProfile,
    (ObjectProfile*)&ScreenEffect::hazeProfile,
    (ObjectProfile*)&ScreenEffect::cloudProfile,
    (ObjectProfile*)&ScreenEffect::seaAProfile,
    (ObjectProfile*)&ScreenEffect::seaBProfile,                  // 290
    (ObjectProfile*)&ScreenEffect::snowAProfile,
    (ObjectProfile*)&ScreenEffect::snowBProfile,
    (ObjectProfile*)&ScreenEffect::snowCProfile,
    (ObjectProfile*)&ScreenEffect::sparkAProfile,
    (ObjectProfile*)&ScreenEffect::sparkBProfile,
    (ObjectProfile*)&ScreenEffect::sparkCProfile,
    (ObjectProfile*)&ScreenEffect::treeAProfile,
    (ObjectProfile*)&ScreenEffect::treeBProfile,
    (ObjectProfile*)&ScreenEffect::thundercloudAProfile,
    (ObjectProfile*)&ScreenEffect::thundercloudBProfile,         // 300
    (ObjectProfile*)&Seaweed::profile,
    (ObjectProfile*)&WaterSplash::profile,
    (ObjectProfile*)&StageLayoutObject::profile,
    (ObjectProfile*)&VSStatus::profile,
    (ObjectProfile*)&TitleCloud::profile,
    (ObjectProfile*)&TitleBowserJr::profile,
    (ObjectProfile*)&TitleShell::profile,
    (ObjectProfile*)&TitlePlayer::profile,
    (ObjectProfile*)&TitlePeach::profile,
    (ObjectProfile*)&TitleToads::profile,                        // 310
    (ObjectProfile*)&TitleLogoModel::profile,
    (ObjectProfile*)&TitleFlower::profile,
    (ObjectProfile*)&TitleBirds::profile,
    (ObjectProfile*)&EndingController::profile,
    (ObjectProfile*)&GameOverScreen::profile,
    (ObjectProfile*)&StageCamera::profile,
    (ObjectProfile*)&WorldSelectRing::profile,
    (ObjectProfile*)&WorldCamera::profile,
    (ObjectProfile*)&WorldmapActor::profile,
    (ObjectProfile*)&WorldmapBowserJr::profile,                  // 320
    (ObjectProfile*)&WorldOverview::profile,
    (ObjectProfile*)&WorldMapCamera::profile,
    (ObjectProfile*)&TitleScreenCamera::profile,
    (ObjectProfile*)&EndingCamera::profile,
    (ObjectProfile*)&StageLateActor::profile,
    (ObjectProfile*)&Minigame::bootSceneProfile,
    (ObjectProfile*)&Minigame::multiBootSceneProfile,
    (ObjectProfile*)&Minigame::mainMenuSceneProfile,
    (ObjectProfile*)&Minigame::debugMenuSceneProfile,
    (ObjectProfile*)&Minigame::multiplayerMenuSceneProfile,      // 330
    (ObjectProfile*)&Minigame::shuffleSettingsSceneProfile,
    (ObjectProfile*)&Minigame::shuffleSceneProfile,
    (ObjectProfile*)&Minigame::groupMenuSceneProfile,
    (ObjectProfile*)&Minigame::lobbySceneProfile,
    (ObjectProfile*)&Minigame::resultSceneProfile,
    (ObjectProfile*)&Minigame::freePlaySceneProfile,
    (ObjectProfile*)&Minigame::gameIntroSceneProfile,
    (ObjectProfile*)&Minigame::testMenuSceneProfile,
    (ObjectProfile*)&Minigame::singlePlayerMenuSceneProfile,
    (ObjectProfile*)&Minigame::memoryMatchProfile,               // 340
    (ObjectProfile*)&Minigame::wantedProfile,
    (ObjectProfile*)&Minigame::bobombSquadProfile,
    (ObjectProfile*)&Minigame::lakituLaunchProfile,
    (ObjectProfile*)&Minigame::sortOrSplodeProfile,
    (ObjectProfile*)&Minigame::mariosSlidesProfile,
    (ObjectProfile*)&Minigame::bounceAndTrounceProfile,
    (ObjectProfile*)&Minigame::snowballSlalomProfile,
    (ObjectProfile*)&Minigame::coincentrationProfile,
    (ObjectProfile*)&Minigame::picturePokerProfile,
    (ObjectProfile*)&Minigame::puzzlePanelProfile,               // 350
    (ObjectProfile*)&Minigame::pairAGoneProfile,
    (ObjectProfile*)&Minigame::trampolineTimeProfile,
    (ObjectProfile*)&Minigame::whichWigglerProfile,
    (ObjectProfile*)&Minigame::hideAndBooSeekProfile,
    (ObjectProfile*)&Minigame::balloonRacingProfile,
    (ObjectProfile*)&Minigame::whackAMontyProfile,
    (ObjectProfile*)&Minigame::dangerBobombProfile,
    (ObjectProfile*)&Minigame::versusWhichWigglerProfile,
    (ObjectProfile*)&Minigame::jumpingSuddenDeathProfile,
    (ObjectProfile*)&Minigame::jumpingBrothersProfile,           // 360
    (ObjectProfile*)&Minigame::versusSnowballSlalomProfile,
    (ObjectProfile*)&Minigame::versusMariosSlidesProfile,
    (ObjectProfile*)&Minigame::versusMariosSlides2Profile,
    (ObjectProfile*)&Minigame::versusLovesMeProfile,
    (ObjectProfile*)&Minigame::versusCoincentrationProfile,
    (ObjectProfile*)&Minigame::versusMemoryMatchProfile,
    (ObjectProfile*)&Minigame::bobombSuddenDeathProfile,
    (ObjectProfile*)&Minigame::bobombTrampolineProfile,
    (ObjectProfile*)&Minigame::versusLakituDuelProfile,
    (ObjectProfile*)&Minigame::versusLakituLaunchProfile,        // 370
    (ObjectProfile*)&Minigame::versusHideAndBooSeekProfile,
    (ObjectProfile*)&Minigame::versusPicturePokerProfile,
    (ObjectProfile*)&Minigame::versusSpeedProfile,
    (ObjectProfile*)&Minigame::versusLuigiJackProfile,
    (ObjectProfile*)&Minigame::versusPuzzlePanelProfile,
    (ObjectProfile*)&Minigame::versusTrampolineTimeProfile,
    (ObjectProfile*)&Minigame::versusWhackAMontyProfile,
    (ObjectProfile*)&Minigame::runBobombRunProfile,
    (ObjectProfile*)&Minigame::luigisThrillingCardsProfile,
    (ObjectProfile*)&Minigame::bobombReverseProfile,             // 380
    (ObjectProfile*)&Minigame::versusBalloonRacingProfile,
    (ObjectProfile*)&Minigame::snowballSlamProfile,
    (ObjectProfile*)&Minigame::versusPairAGoneProfile,
    (ObjectProfile*)&Minigame::versusWantedProfile
};
