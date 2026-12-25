#pragma once

// The achievements, those of the minigames at the end: pc/game/Watch.cpp sees when one is earned, the program (pc/achievements) keeps them,
// shows them and sends them to RetroAchievements. Each has its number in that site's set for the game (game 11729).
// X(name, number, points, title, description), in the order they are listed in.
#define PC_WORLD_ACHIEVEMENTS(X, w, castle, coins, poles) \
    X(W##w##_CASTLE, castle, 5, "World " #w ": Castle", "Finish the castle in World " #w ".") \
    X(W##w##_COINS, coins, 10, "World " #w ": Star Coins", "Collect every Star Coin in World " #w ".") \
    X(W##w##_POLES, poles, 10, "World " #w ": Flagpoles", "Reach the top of every flagpole in World " #w " in one session.")
#define PC_TOWER_ACHIEVEMENT(X, name, number, place) \
    X(name, number, 10, place ": Small Tower", "Enter the tower small and beat Bowser Jr. at the top, still small and without losing a life.")

#define PC_ACHIEVEMENTS(X) \
    PC_TOWER_ACHIEVEMENT(X, W1_TOWER, 510905, "World 1") \
    PC_WORLD_ACHIEVEMENTS(X, 1, 104609, 104610, 104611) \
    PC_TOWER_ACHIEVEMENT(X, W2_TOWER, 510906, "World 2") \
    PC_WORLD_ACHIEVEMENTS(X, 2, 104612, 104613, 104614) \
    PC_TOWER_ACHIEVEMENT(X, W3_TOWER, 510907, "World 3") \
    PC_WORLD_ACHIEVEMENTS(X, 3, 104628, 104629, 104630) \
    PC_TOWER_ACHIEVEMENT(X, W4_TOWER, 510908, "World 4") \
    PC_WORLD_ACHIEVEMENTS(X, 4, 104634, 104635, 104636) \
    PC_TOWER_ACHIEVEMENT(X, W5_TOWER, 510909, "World 5") \
    PC_WORLD_ACHIEVEMENTS(X, 5, 104934, 104935, 104936) \
    PC_TOWER_ACHIEVEMENT(X, W6_TOWER, 510910, "World 6, First Tower") \
    PC_TOWER_ACHIEVEMENT(X, W6_TOWER_2, 510911, "World 6, Second Tower") \
    PC_WORLD_ACHIEVEMENTS(X, 6, 104937, 104938, 104939) \
    PC_TOWER_ACHIEVEMENT(X, W7_TOWER, 510912, "World 7") \
    PC_WORLD_ACHIEVEMENTS(X, 7, 104940, 104941, 104975) \
    PC_TOWER_ACHIEVEMENT(X, W8_TOWER, 510913, "World 8, First Tower") \
    PC_TOWER_ACHIEVEMENT(X, W8_TOWER_2, 510914, "World 8, Second Tower") \
    X(W8_CASTLE, 104976, 10, "World 8: Bowser's Castle", "Finish Bowser's Castle.") \
    X(W8_COINS, 104977, 10, "World 8: Star Coins", "Collect every Star Coin in World 8.") \
    X(W8_POLES, 104978, 10, "World 8: Flagpoles", "Reach the top of every flagpole in World 8 in one session.") \
    X(ALL_EXITS, 104979, 25, "Every Road Open", "Clear every exit and use every cannon.") \
    X(ALL_SPENT, 104980, 25, "Spent to the Last One", "Collect all 240 Star Coins and spend them all.") \
    X(RED_HOUSE, 104981, 3, "Red House", "Finish a level with 11, 22 or 33 on the timer so that a red Toad House appears.") \
    X(GUESS, 104982, 5, "Called It", "In a red Toad House, press an item's button before you hit the block, then get that item: " \
        "L for a Mushroom, R for a Fire Flower, Down for a Blue Shell, Up for a Mini Mushroom.") \
    X(GREEN_HOUSE, 104983, 3, "Green House", "Finish a level with 44, 55 or 66 on the timer so that a green Toad House appears.") \
    X(CARDS, 104984, 5, "Bowser Comes Last", "In a green Toad House, hit all the other blocks before Bowser's card turns up.") \
    X(YELLOW_HOUSE, 104985, 3, "Orange House", "Finish a level with 77, 88 or 99 on the timer so that an orange Toad House appears.") \
    X(MEGA_METER, 104986, 2, "Nothing Left Standing", "Fill the whole destruction meter as Mega Mario.") \
    X(LUIGI, 104987, 3, "The Other Brother", "Finish a level as Luigi.") \
    X(CHALLENGE, 104988, 5, "No Turning Back", "Finish a level in the secret Challenge Mode.") \
    X(POLE_BROKEN, 104989, 2, "Timber!", "Finish a level by knocking its flagpole down as Mega Mario.") \
    X(STAR_FINISH, 104990, 5, "Sparkling Finish", "Finish a level while a Star still makes you invincible.") \
    X(COIN_BLOCK, 104991, 3, "Fast Hits", "Hit a coin block often enough that a Mushroom comes out.") \
    X(RED_COINS, 104992, 3, "Eight in Red", "Get the reward for all eight red coins.") \
    X(BOWSER_FIRE, 104993, 3, "Bowser: Fireballs", "Defeat Bowser with fireballs.") \
    X(BOWSER_SHELL, 104994, 5, "Bowser: Blue Shell", "Defeat Bowser with the Blue Shell.") \
    X(BOWSER_MEGA, 104995, 5, "Bowser: Mega Mushroom", "Defeat Bowser as Mega Mario.") \
    X(MINI_BOWSER, 510915, 5, "Mini Mario vs. Bowser", "Defeat Bowser in World 1 as Mini Mario.") \
    X(MINI_MUMMIPOKEY, 510916, 5, "Mini Mario vs. Mummipokey", "Defeat Mummipokey as Mini Mario.") \
    X(MINI_CHEEPSKIPPER, 510917, 5, "Mini Mario vs. Cheepskipper", "Defeat Cheepskipper as Mini Mario.") \
    X(MINI_MEGA_GOOMBA, 510918, 5, "Mini Mario vs. Mega Goomba", "Defeat Mega Goomba as Mini Mario.") \
    X(MINI_PETEY, 510919, 5, "Mini Mario vs. Petey Piranha", "Defeat Petey Piranha as Mini Mario.") \
    X(MINI_MONTY_TANK, 510920, 5, "Mini Mario vs. Monty Tank", "Defeat Monty Tank as Mini Mario.") \
    X(MINI_LAKITHUNDER, 510921, 5, "Mini Mario vs. Lakithunder", "Defeat Lakithunder as Mini Mario.") \
    X(MINI_DRY_BOWSER, 510922, 5, "Mini Mario vs. Dry Bowser", "Defeat Dry Bowser as Mini Mario.") \
    X(MINI_FINAL, 510923, 5, "Mini Mario vs. Father and Son", "Defeat Bowser Jr. and the giant Bowser as Mini Mario.") \
    X(SECRET_2_1, 105043, 3, "Secret Room: 2-1", "Find the secret room in 2-1.") \
    X(SECRET_3_A, 105044, 3, "Secret Room: 3-A", "Find the secret room in 3-A.") \
    X(SECRET_4_4, 105045, 3, "Secret Room: 4-4", "Find the secret room in 4-4.") \
    X(SECRET_5_3, 105046, 3, "Secret Room: 5-3", "Find the secret room in 5-3.") \
    X(SECRET_6_1, 105047, 3, "Secret Room: 6-1", "Find the secret room in 6-1.") \
    X(SECRET_8_2, 105048, 3, "Secret Room: 8-2", "Find the secret room in 8-2.") \
    X(BEACH, 105049, 4, "Beach Detour", "Take the side trip to the small beach in 3-A and collect coins there.") \
    X(CEILING, 105050, 4, "Up on the Roof", "Get on top of the ceiling in 5-2 and collect the coins there.") \
    X(SQUEEZE, 105051, 5, "Mind Your Head", "In World 1's castle, get past the moving ceiling while it goes down and up once.") \
    X(SHELL_COINS, 105052, 10, "One Long Slide", "Collect 50 coins in 2-1 in a single shell slide.") \
    X(DRY_FEET, 105053, 10, "Dry Feet", "Finish 3-C as Mini Mario from its start, without touching the water or taking a coin.") \
    X(OFF_THE_GRASS, 105054, 10, "Off the Grass", "Start 4-A and land on the green pipe at its end without touching grass after your first jump.") \
    X(TOWER_COINS, 105055, 10, "Rich at the Top", "Collect 85 coins in World 5's tower.") \
    X(SKY_COINS, 105056, 10, "Music in the Sky", "Collect 60 coins in the secret sky area of 6-2.") \
    X(BACK_ROOM, 105057, 25, "On Solid Ground", "Start World 6's castle and reach its back room without standing on a moving platform or " \
        "being Mini Mario.") \
    X(WIGGLER_COINS, 105058, 10, "Wiggler Express", "Collect 400 coins while you ride the giant Wiggler in 7-3.") \
    X(MONEYBAG, 105059, 2, "Money Well Earned", "Defeat a Moneybag and get a 1-Up from it.") \
    X(SLALOM_GOAL, 510924, 2, "Snowball Slalom: Goal", "Reach the goal in Snowball Slalom.") \
    X(SLALOM_ROW, 510925, 10, "Snowball Slalom: Three in a Row", "Reach the goal in Snowball Slalom three times in a row.") \
    X(LAKITU_11, 510926, 2, "Lakitu Launch: 11", "Get 11 Spiny Eggs into the pipes in Lakitu Launch.") \
    X(LAKITU_22, 510927, 10, "Lakitu Launch: 22", "Get 22 Spiny Eggs into the pipes in Lakitu Launch.") \
    X(DANGER_1111, 510928, 2, "Danger, Bob-omb! Danger!: 1,111", "Score 1,111 in Danger, Bob-omb! Danger!") \
    X(DANGER_4444, 510929, 10, "Danger, Bob-omb! Danger!: 4,444", "Score 4,444 in Danger, Bob-omb! Danger!") \
    X(MONTY_44, 510930, 2, "Whack-a-Monty: 44", "Score 44 in Whack-a-Monty.") \
    X(MONTY_77, 510931, 10, "Whack-a-Monty: 77", "Score 77 in Whack-a-Monty.") \
    X(BALLOON_GOAL, 510992, 4, "Balloon Racing: Goal", "Reach the airship in Balloon Racing.") \
    X(WANTED_30, 510932, 5, "Wanted!: Level 30", "Clear level 30 in Wanted!") \
    X(WANTED_TIME, 510933, 5, "Wanted!: 50 Seconds", "Have 50 seconds on the clock in Wanted!") \
    X(WIGGLER_20, 510934, 5, "Which Wiggler?: Level 20", "Clear level 20 in Which Wiggler?") \
    X(WIGGLER_TIME, 510935, 5, "Which Wiggler?: 50 Seconds", "Have 50 seconds on the clock in Which Wiggler?") \
    X(BOO_5, 510936, 2, "Hide and Boo Seek: Level 5", "Clear level 5 in Hide and Boo Seek.") \
    X(BOO_11, 510937, 10, "Hide and Boo Seek: Level 11", "Clear level 11 in Hide and Boo Seek.") \
    X(PANEL_11, 510938, 2, "Puzzle Panel: Level 11", "Clear level 11 in Puzzle Panel.") \
    X(PANEL_22, 510939, 10, "Puzzle Panel: Level 22", "Clear level 22 in Puzzle Panel.") \
    X(COINCENTRATION_22, 510940, 2, "Coincentration: 22", "Find 22 coins in Coincentration.") \
    X(COINCENTRATION_33, 510941, 10, "Coincentration: 33", "Find 33 coins in Coincentration.") \
    X(MEMORY_55, 510942, 2, "Memory Match: 55 Coins", "Own 55 coins in Memory Match.") \
    X(MEMORY_15, 510943, 10, "Memory Match: Level 15", "Clear level 15 in Memory Match.") \
    X(POKER_44, 510944, 2, "Picture Poker: 44 Coins", "Own 44 coins in Picture Poker.") \
    X(POKER_444, 510945, 10, "Picture Poker: 444 Coins", "Own 444 coins in Picture Poker.") \
    X(PAIR_ROW, 510946, 2, "Pair-a-Gone: Three in a Row", "Clear the table in Pair-a-Gone three times in a row.") \
    X(PAIR_99, 510947, 10, "Pair-a-Gone: 99 Coins", "Own 99 coins in Pair-a-Gone.") \
    X(SLIDES_10, 510948, 2, "Mario's Slides: 10", "Score 10 in Mario's Slides.") \
    X(SLIDES_30, 510949, 10, "Mario's Slides: 30", "Score 30 in Mario's Slides.") \
    X(SORT_40, 510950, 2, "Sort or 'Splode: 40", "Score 40 in Sort or 'Splode.") \
    X(SORT_120, 510951, 10, "Sort or 'Splode: 120", "Score 120 in Sort or 'Splode.") \
    X(BOUNCE_30, 510952, 2, "Bounce and Trounce: 30", "Score 30 in Bounce and Trounce.") \
    X(BOUNCE_80, 510953, 10, "Bounce and Trounce: 80", "Score 80 in Bounce and Trounce.") \
    X(SQUAD_20000, 510954, 2, "Bob-omb Squad: 20,000", "Score 20,000 in Bob-omb Squad.") \
    X(SQUAD_50000, 510955, 10, "Bob-omb Squad: 50,000", "Score 50,000 in Bob-omb Squad.") \
    X(TRAMPOLINE_10, 510956, 2, "Trampoline Time: 10", "Score 10 in Trampoline Time.") \
    X(TRAMPOLINE_40, 510957, 10, "Trampoline Time: 40", "Score 40 in Trampoline Time.")

enum PCAchievement {
#define PC_ACHIEVEMENT_NAME(name, number, points, title, description) PC_ACH_##name,
    PC_ACHIEVEMENTS(PC_ACHIEVEMENT_NAME)
#undef PC_ACHIEVEMENT_NAME
    PC_ACHIEVEMENT_COUNT
};

// What PCH_event tells the program.
enum PCEvent {
    PC_EVENT_ACHIEVEMENT = 1,           // a: PCAchievement
    PC_EVENT_CHARACTER,                 // the player chose who plays: a: 1 the next one, -1 the one before
    PC_EVENT_LINK                       // a: PCLinkCall; it has an answer
};
