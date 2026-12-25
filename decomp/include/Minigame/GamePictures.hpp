#pragma once

#include "Minigame/SpriteAnimation.hpp"

// The pictures that the minigames share: each is one that Picture.hpp and ScreenPicture.hpp can draw. The tiles and colors are in
// files that every game loads itself, so a picture is only right in the games named here.
namespace Minigame {

// Picture Poker, Memory Match and the other games with cards.
// The back, turned half and turned to the edge; the front and turned half of the star, the cloud, Luigi, Mario, the
// flower, the mushroom, the Goomba, Bowser, the Boo and Yoshi; from 23 the same upside down
extern GXOamAttr* cardPictures[46];
extern GXOamAttr* betPictures[3];                       // "Bet!" dark and bright, a large triangle
extern GXOamAttr* handValuePictures[6];                 // the hands from five of a kind to one pair, with what they pay
extern GXOamAttr* handValuePanelPicture;                // a dark area behind one of them; the games make it see-through
extern GXOamAttr* drawButtonPictures[2];                // "Draw" and "Hold"
extern GXOamAttr* smallDrawButtonPictures[2];           // the same, narrower
extern GXOamAttr* cloudIconPictures[3];                 // these: on white, on red and on green
extern GXOamAttr* mushroomIconPictures[3];
extern GXOamAttr* flowerIconPictures[3];
extern GXOamAttr* luigiIconPictures[3];
extern GXOamAttr* marioIconPictures[3];
extern GXOamAttr* starIconPictures[3];

// Sort or Splode, Bob-omb Sudden Death, Bob-omb Trampoline. 0 and 1 are two steps.
extern GXOamAttr pinkBobombPicture0[];
extern GXOamAttr pinkBobombPicture1[];
extern GXOamAttr blackBobombPicture0[];
extern GXOamAttr blackBobombPicture1[];
extern GXOamAttr litPinkBobombPicture0[];               // with a burning fuse
extern GXOamAttr litPinkBobombPicture1[];
extern GXOamAttr litBlackBobombPicture0[];
extern GXOamAttr litBlackBobombPicture1[];
extern GXOamAttr litGoldBobombPicture0[];
extern GXOamAttr litGoldBobombPicture1[];
extern GXOamAttr flashingPinkBobombPicture0[];          // with bright spots all over
extern GXOamAttr flashingPinkBobombPicture1[];
extern GXOamAttr flashingBlackBobombPicture0[];
extern GXOamAttr flashingBlackBobombPicture1[];
extern GXOamAttr flashingGoldBobombPicture0[];
extern GXOamAttr flashingGoldBobombPicture1[];
extern GXOamAttr swollenPinkBobombPicture[];            // about to blow up
extern GXOamAttr swollenBlackBobombPicture[];
extern GXOamAttr swollenGoldBobombPicture[];
extern GXOamAttr bobombBlastPicture0[];                 // the blast, one after the other
extern GXOamAttr bobombBlastPicture1[];
extern GXOamAttr bobombBlastPicture2[];
extern GXOamAttr bobombBlastPicture3[];
extern GXOamAttr bobombBlastPicture4[];
extern GXOamAttr* smallRollerPictures[4];               // metal rollers, turning
extern GXOamAttr* largeRollerPictures[4];
extern GXOamAttr* gateTopPictures[5];                   // the upper edge of the gate, like gatePictures
extern GXOamAttr* gatePictures[5];                      // the green gate with two wings, from closed to open

// Danger, Bob-omb! Danger! and Run, Bob-omb, Run!
extern GXOamAttr* swollenBobombPictures[8];             // red, green, yellow, blue: about to blow up, small and large
extern GXOamAttr* bobombBlastPictures[5];
extern GXOamAttr* bobombPictures[8];                    // red, green, yellow, blue: two steps each
extern GXOamAttr* fireballPicture;
extern GXOamAttr* fireballSparkPicture;
// The face in the rock that spits fire: resting, opening its mouth, open, closing it; all of it together
extern const SpriteAnimation::Data rockFaceAnimations[5];
// Dust behind it while it moves: to one side starting, moving and stopping, then to the other
extern const SpriteAnimation::Data rockFaceDustAnimations[6];

// Puzzle Panel.
extern GXOamAttr* panelFrontPictures[3];                // the mushroom's side; turned half; turned to the edge
extern GXOamAttr* panelBackPictures[3];                 // the other side, in the same way
extern GXOamAttr* turnCountPictures[5];                 // signs with the numbers 0 to 4
extern GXOamAttr* turnsPictures[2];                     // "Turns" and "Turn"

// Which Wiggler?
extern GXOamAttr* wigglerFacePicture;                   // the faces are upside down
extern GXOamAttr* wigglerBlinkPicture;                  // with closed eyes
extern GXOamAttr* wigglerFrownPicture;
extern GXOamAttr* wigglerAngryPictures[3];              // angrier and angrier
extern GXOamAttr* wigglerFuriousPicture;
extern GXOamAttr* wigglerOpenMouthPictures[2];          // calm and furious
extern GXOamAttr* wigglerBodyPictures[12];              // four patterns, each in three colors: the angrier, the redder
extern GXOamAttr* wigglerSteamPictures[2];              // out of its head, small and large
extern GXOamAttr* wigglerDropPictures[3];               // a drop and its splash

// Bob-omb Squad, Lakitu Launch.
extern GXOamAttr* toadPictures[21];                     // walking, turning, standing
extern GXOamAttr* toadCloudPictures[4];                 // a cloud that dissolves
// From the front to the left and to the right, from behind to the left and to the right; the shadow
extern GXOamAttr* lakituPictures[5];
extern GXOamAttr* blastPictures[5];

// Mario's Slides.
extern GXOamAttr* spinningStarPictures[14];
extern GXOamAttr* marioHeadPicture;
extern GXOamAttr* downArrowsPicture;

// Coincentration.
extern GXOamAttr* warioPictures[15];
extern GXOamAttr* coinPictures[6];                      // turning
extern GXOamAttr* brickBlockPicture;
extern GXOamAttr* brickPiecePictures[6];                // the block bursting
extern GXOamAttr* bagPictures[2];                       // a bag with eyes and feet, from the side and from the front

// Hide and Boo Seek.
// 0-6 to the left, 7-13 to the right; the last of each is from behind
extern GXOamAttr* booPictures[14];
extern GXOamAttr* largeBooPictures[5];
extern GXOamAttr* ropePicture;
extern GXOamAttr* smokePictures[5];                     // a puff that dissolves
extern GXOamAttr* exclamationPicture;                   // "!"

// Wanted!
extern GXOamAttr* wantedHeadPictures[4];                // Mario, Luigi, Wario, Yoshi
extern GXOamAttr* spotlightPicture;                     // a circle, for the window of the sprites

// Whack-a-Monty.
extern GXOamAttr* montyPictures[4];                     // the upper and the lower half, twice
extern GXOamAttr* montyHitPictures[4];                  // flying away
extern GXOamAttr* dirtPictures[4];                      // two large and two small clods
extern GXOamAttr* holePicture;
// The parts of Luigi, who pops up too: cap, face, neck and body, twice
extern GXOamAttr* montyLuigiPictures[8];
extern GXOamAttr* montyStarPicture;

// Bounce and Trounce, Trampoline Time.
extern GXOamAttr* missedPictures[3];                    // "Missed 1" to "Missed 3" with the tiles of Bounce and Trounce
extern GXOamAttr* trampolineMissedPictures[3];          // the same with those of Trampoline Time
extern GXOamAttr* upArrowPicture;                       // above a Mario who can be thrown
extern GXOamAttr* trampolineMarioPicture;               // Mario's head: one who is left

// Balloon Racing.
extern GXOamAttr* redYoshiPictures[29];                 // the four Yoshis have the same poses
extern GXOamAttr* greenYoshiPictures[29];
extern GXOamAttr* yellowYoshiPictures[29];
extern GXOamAttr* blueYoshiPictures[29];
// Red, green, yellow, blue: where a Yoshi is that isn't to be seen
extern GXOamAttr* yoshiArrowPictures[4];
extern GXOamAttr* balloonPictures[16];                  // red, green, yellow, blue: small, large, and two of the bursting
extern GXOamAttr* flyGuyPictures[24];                   // red, green, yellow, blue: six each
extern GXOamAttr* wingPicture;                          // the games turn it

}
