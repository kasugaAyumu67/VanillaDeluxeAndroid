# How to decompile a unit

Goal: readable C++, as a person writes it, that does exactly what the game's code does. Run everything from this folder.

1. Read. `tools/read.py MODULE FIRST [LAST]` prints a stretch as short C++ that has been checked already: where it says
   nothing after the function's name its arithmetic, order and widths can be relied on; `partial`, `mocked` and `WRONG` are
   marked. `tools/facts.py CLASS` tells what is known about a class: fields, enums, functions, variables. When a place isn't
   clear, `tools/brief.py MODULE FIRST` has the instructions.
2. Work out what belongs together: a source file's functions are next to each other.
3. Write `include/<Area>/<Unit>.hpp` and `src/<Area>/<Unit>.cpp`, functions in the game's order. A unit of an overlay starts
   with a comment `// ov010`.
4. `tools/check.py <Area>/<Unit>` until nothing is WRONG. `--diff NAME` writes both versions' instructions to `build/diff/`.
5. `tools/selftest.py <Unit>`: planted mistakes that go unnoticed show what the runs don't reach.
6. A full `tools/check.py` updates `config/progress.tsv`.

`src/Entity/Scene.cpp`, `src/Entity/Actor.cpp` and `src/Entity/Base.cpp` show what the result looks like.

## Writing it

- Write what the code means, not what the registers do. The translation has one variable for each register: join them back
  into the expressions, loops, `if`/`else` and `switch` a person writes, and turn `goto` into structure.
- Everything inline in the game's code that has a name or happens in several places (a fixed-point product, a state's test,
  a copied vector, a getter) becomes an inline function, once, in the header it belongs to. Look for an existing one first.
- Fields, enumerators and constants have names. Numbers in fixed point are `FX32(1.5)`, angles hex, times in frames decimal.
  What isn't understood stays `unk1C` or `fn_ov010_020CE048`: no guesses as names, no guesses in comments.
- Comments are short and say what the code doesn't: units, what a flag does, why. None for the obvious. American English.
- An object's state functions, tables and constants stand with its code; a table that has an address in the game gets the name
  `config/symbols.txt` has for it, so that its bytes get compared.
- 4 spaces, braces of functions on their own line, lines up to 120 characters or so, `lowerCamel` functions and fields,
  `UPPER_CASE` enumerators and macros. No C++ comments that count functions or repeat addresses.

## Names

- Our function stands for the game's by its C++ name, from `config/symbols.txt` and `config/names/` (which wins).
  `fn_02044430`, `fn_ov010_020CE048` and `lbl_0208B694` work for what has no name yet.
- A wrong or missing name goes in `config/names/<Area>.txt`, mangled (`c++filt` checks it), with how it is known. Name
  something only when you know what it does. The reference is right most of the time, not always: the instructions decide.
- After adding names of functions that aren't in `config/functions.tsv`, `tools/game.py update` finds the functions again.

## Rules

- C++ of 1998 (`-std=gnu++98`), so that the game's own compiler can take it later: no `auto`, `nullptr`, `override`.
- `s32` is `long` and `u32` `unsigned long`: the names depend on it.
- Constants, signedness, the width of loads and stores and the order of hardware writes all count. `ldrb`/`ldrsb` tell
  `u8` from `s8`; `lsl #16; asr #16` is a cast to `s16`.
- `x * y` with `+ 0x800 >> 12` in 64 bits is `FX_Mul`; an index of `(u16)angle >> 4` in `FX_SinCosTable_` is `FX_Sin`/`FX_Cos`.
- Enums have the size of an `int` for the game's names but often live in a byte: declare such a field `u8` with a comment.
- Classes with `virtual` are plain C++ classes; `check.py` compares their tables with the game's byte for byte.
- A class with a virtual destructor (`Vec2`, `Vec3`, `Vec3s`) that is passed or returned by value goes by address.
- The game's compiler tests only the first word of a pointer to a member function against NULL: use `isSet`.
- `CHECK_SIZEOF` for every struct whose size is known.
- `untested` and `partial` are honest results. Never bend code or types to turn a grade green.
- `config/explained.tsv` is for the few functions whose impossible worlds `check.py` can't tell from others. An entry needs a
  cause that was seen in both runs, not a guess, and names exactly the difference it causes and, where that can be said, the
  worlds it needs. Anything wider hides mistakes: run `tools/selftest.py` on the unit after adding one.
- A type decides which worlds are possible. A `bool` for what the game treats as a number, or an index into a table that is
  declared too short, can hide a difference: when a note says that many worlds are impossible, look at the types first.
- A difference that only a run with an impossible world shows (overlapping objects, a pointer into the middle of another) is
  still looked into; say in the report why the world is impossible.
- No game instructions in the repo or in comments; they stay in `build/`. Nothing from `build/auto/` is pasted into `src/`.
- Don't copy code whose license doesn't allow it, the SDK's or the reference's headers included: `tools/facts.py` gives facts,
  the header is ours: what our code needs, in our words and order of thought.

## Where things go

| Area | Headers |
| --- | --- |
| `Nitro` | the SDK's functions the game calls, a header for each library: `Os Mi Fx Gx G2d G3d Snd Fs Card Pad Pm Wm Rtc` |
| `Entity` | `Base Process List Object Scene Actor` |
| `Math` | `Math Vec Matrix Random ArcFunction SpringFunction` |
| `System` | `Heap App FS Cache Input Save` |
| `Graphics` | `Model Animation FrameCtrl Texture OAM GFX View Fader FadeMask WindowCtrl BlendColor Font TextBox Particle UI` |
| `Sound` | `SND SNDInternal` |
| `Net` | `Net Wifi` |
| `Game` | `Game Stage StageView Entrance StageController StageLayout StageActor StageEntity Effect Fireball Projectile` |
| `Physics` | `Collider ActiveCollider CollisionMgr Platform PlatformMgr LineController` |
| `Player` | `PlayerBase Player PlayerModel` |
| `Actors` | one for each enemy, item and object |
| `WorldMap`, `Title`, `VS`, `Ending` | the world map, the title screen and file select, Mario vs. Luigi, the ending |
| `Minigame` | the minigames' program: scenes, menus, sound, what the games share; `Minigame/Games` has the games |
| `Runtime` | the compiler's own library: division, memory, exceptions, static objects |

A class derived from another keeps its own header; small helpers of one class stay in that class's header. When two people
work at the same time, each owns the units of an area: add a missing declaration to another's header, but don't reorder or
rename there.
