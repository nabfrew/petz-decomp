# How this compiler does things, and how the authors wrote

A common list. Add what you learn, short, with the function where it was seen. **[P]** proven by a match or a test, **[L]** likely, **[G]** guess. All with build 8447.

## Flags
`/MD /W3 /GX /GR /O2 /Ob2 /YXPetzCommon.h /Zi /D WIN32 /D NDEBUG /D _WINDOWS`

- `/O2` [P]: matched functions; `/O1` gives others. `/Ob2` [P]: with `/O2` alone the initialiser `_$E18` is a jump to `_$E17`; in the exe it stands alone.
- `/Oy-`, `/Oa`, `/Op`, `/G6` are **not** used [P]: each breaks functions of `XStack.cpp` that match without. `/G5` makes no difference there.
- `/MD` [P]: imports from MSVCRT are called through `__imp__`. `/GX` [P]: exception parts. `/GR` [P]: class descriptions (RTTI) in the exe.
- `/Zi` [L]: line numbers were recorded and the exe names a pdb.
- Since part 3a the flag is `/YXPetzCommon.h` [likely]: the precompiled header ends behind `PetzCommon.h`, and every other header counts as source (docs/common_header.md, section 3). What is said of `/YX` here holds for it too. Files without it have `-/YXPetzCommon.h` in `config/files.csv`.
- `/YX` [P]: with an automatic precompiled header the initialisers from headers come after the file's functions; without, before. In about 110 objects (most of Petz, Behavior and Toyz, and 18, 42, 54, 57, 59, 64) they come **first**: these were compiled without it. Take `/YX` away for them (`-/YX`). Shown on whole objects: 143 `SliderWindow` and 179 `Sprite_HotC` are complete without `/YX` and have the wrong order with it, 116 likewise in all but one function; 154 `SurfaceMap` has them last and is complete with it. Still not known: why the authors did so. `/Yu` does not fit: then only one object would have the initialisers.
- `/Ob1` and `/Ob2` gave the same for every function of part 1b.
- `/W3` and the three `/D` [G].
- Build 8168 and 8447 gave the same for every function tried so far.

## Header things
- `<fstream.h>` alone gives the first initialiser the number 18; `<iostream.h>`, `<iomanip.h>`, `<strstrea.h>` give 12; Windows' headers, `math.h`, `rpc.h` 2; `<string>` 23. So the number shows what is included. Each initialised constant takes three numbers: 18, 21, 24 ... [P]
- An object whose own initialiser has a much higher number than ours (`_$E76` in `XGUID.cpp`, once `_$E43` in ours) has seen more static members. **Every declared static data member of a class takes one number of the initialisers**, of whatever type, used or not; a constant with code takes three, with a destructor five; `extern`, enums and constants without code none. The first own number less 42 is the count, 33 in every file from `PetzCommon.h`. `python tools/header_measure.py --statics`; `docs/common_header.md`. [P by experiments; objects 2, 43, 47]
- A `#line` above the last `#include` stops `/YX` from working. The checker puts its own below. [P]
- Places in `.bss` follow from the **names**, not from the order in the source. A wrong name of a static object shows as a wrong place of its neighbours. [P: the same `WarnErr.cpp` compiled with 15 names for the unnamed static of `PetzCommon.h` and nothing else changed: its place moves with the name. `theStackTrace` fits seven objects but not 70, `theStackTraceInit` only 70, `s_StackTraceInit` all eight compared (47, 63, 70, 88, 143, 154, 179, 196): offsets of all names in `.bss`. So a gap between neighbours tests a guessed name; it does not prove one. 61 then refuted `s_StackTraceInit`: the place there is between `s_ErrorIndex` (70) and `s_pSoundNameBuffer` (61). Order is the same whatever else is in the file, so hundreds of names can be tried in one compile; of about 650, 21 lay there, `s_StackTraceInitializer` fits all complete objects]
- `__FILE__` is `C:\Petz\Alpo\Source\<folder>\<file>`; the checker takes care of it. `__LINE__` in asserts needs the true line number.
- Classes were not marked `__declspec(dllexport)` [P by test]: the compiler then puts inline functions into every object, and the original has none of that. The exports came from a list. Do not mark anything.

- `#pragma hdrstop` after `PetzCommon.h` leaves the class headers out of the automatic precompiled header; then inline and compiler-made functions stand after the constructor. Needed for `XBrain.cpp`; `XStateMachine.cpp` is the opposite. Try both when only the order is wrong. [P]
- `c_ZeroPoint` (in 122 objects) must be defined before the constants with pi: `XPoint.h` in `PetzCommon.h`. [P: data of 143, 179]
- A copy of an inline function in a later object was thrown away by the linker; only the first object's is in the exe. The goals' and plans' `Clone` and destructors in the exe are those of object 87, where the copy constructor is not visible. In object 99 our own `Clone` differs, and that means nothing.
- Overloaded virtual functions go into the vtable in the opposite order of declaration; `tools/frames.py` takes care. [P]

- With `/YX` functions and initialisers come out in the order of the place of their intermediate code; the headers (up to the last `#include`, with `/YXPetzCommon.h` up to that one) and the source each count from their own start and are then merged. Only bodies of functions that are no templates count, inline ones too, declarations do not. An inline function comes at its own place or at its first use, whichever is later. So an initialiser that stands among the file's functions tells how much inline code the headers have before it, and an inline function used early but put out late tells between which constants its header stands. `tools/header_measure.py`; `docs/common_header.md`. [P by experiments]
- The names of types in an object stand in the order of the class declarations, those of texts in the order of the code: `tools/name_order.py` compares both. Five places in `Goals.h` and `Plans.h` were put right by it. [P: object 87]
- Instances of a class template come out at the end, by class in the order of instantiation and within a class in the order of the members' definitions. [P: `XTSmartPtr` in 20 objects]
- If a number is recorded for the source lines, `c ? a : b` against `if`/`else` can be told from it: three lines more were exactly one `if`/`else` in `PreparePopupMenu`, and 197 of 216 wrong lines went with it. [P]
- `$T` numbers count the declarations before; modulo 64 they can swap two loads. [P: objects 17 and 31]

## How code comes out
- `return a && b;` ends with `mov eax, 1` and the zero apart (`QuickCheckValid`). `bool x = a || b` keeps a full register; `(a || b) ? true : false` gives `mov bl, 1` / `xor bl, bl` (`MakeGUID`). [P]
- Several `return false;` are not joined into one; each has its own end. [P: `QuickCheckValid`]
- Locals on the stack: their number and size decide `sub esp`. A stack 4 bytes larger with everything else equal is an array one element longer: 17 bytes for 16 in `MakeGUID`. [P]
- Two separate variables for "result" and "status by address": a variable whose address is given away lives in memory from the start. [P: `MakeGUID`]
- `return (a || b || c) == 0;` gives `xor eax,eax / test / sete`; `return !(a || b || c)` gives jumps (`XTRect::DoesIsect`).
- `p ? dynamic_cast<T *>(p) : 0` tests `p` before the call; a bare `dynamic_cast<T *>(p)` does not (`AlpoSprite::SetDirty`).
- A point given by value to an inline function (`SetCenter(XTPoint<T> p)`) leaves the fields it changes in memory; by reference they are kept in registers (`AlpoSprite::SetGrabPoint`).
- How much a header declares changes code that has nothing to do with it: with all functions of `XTRect` in `XPoint.h`, `start_pass_main` and `start_pass_1_quant` of the JPEG library came out right.
- A loop over a member array that should run by pointer in a register: give data and count to an inline function (`SafeDeleteAll` in `~XLibraryListLarge`) instead of writing the loop in place. Parameters of inline functions are locals of their own and often change the registers. [P]
- A reference (`StackState &now = m_now;`) instead of the member changes what is read again after a store. [P: `RestoreState`, from 104 bytes different to 9]
- `/Ob2` also inlines small functions that stand **later** in the file, and functions without the word `inline`. Functions with `...` never. [P]
- `x / 256` of a signed number: `cdq; and edx, 0xff; add; sar 8`. `>> 2` is a plain `sar`. `% 2` gives the `and 0x80000001; jns` form. `/ 17` of an unsigned number is a multiplication by `0xf0f0f0f1`. [P]
- `switch` with cases 0 and 1: `sub eax, 0; je; dec eax; je`. [P: `PickFrom2`]
- `* 256.0 / twoPi` with a variable `twoPi` stays multiplication and division, in the order written. `atan2`, `sin`, `cos`, `sqrt` become instructions. [P: `NormalizeVector`]
- Struct assignment of up to 4 words: single moves; larger: `rep movsd`. [P]
- A constructor's initialisation list stores in the order of the **fields**, a body in the order written. [P: `CWave`]
- An order of loads and stores is often the order of assignments. The initialisation list stores before the vtable pointer, the body after. `a = b = 0` stores `b` first. [P]
- Two variables that get the result of one call are two stores on the stack. A product used twice was a local variable. Blocks of `case` stand in the order of the source. [P]
- One variable or two decides registers and stack: in `PlanSharpenClawsOnSprite::Execute` a new `x`, but `point.y` used again, took 37 different lines down to 4. Try this before the order of declarations, which seldom matters. [L]
- `else if` branches with the same content are joined; the later one jumps to the first. [P: `StateWrestleSwitch`]
- Inline accessor or member: the accessor reads into a register before a call, the member is compared in memory. [P: `GetWrestlerAction`]
- A loop bound `sizeof(a) / sizeof(a[0])` gives the unsigned `jb`, a number gives `jl`. [P]
- `x <= limit` with floats: `test ah, 0x41`; `x < limit`: `test ah, 1`. `operator[]` by value or by reference changes the order in which floats are loaded. Names of parameters, declarations and the order of factors change nothing there. [P]
- `char s[n] = "\0"` loads a word, `""` a byte. [P]
- `min` and `max` are templates by `const &`; `TICKS_PER_SECOND` is a macro `60U`, not a function. [P]
- Row loops in an own `operator=` against the implicit one: single moves against `rep movsd`. [P: `XRotation`]
- An early `return -1` stands at the **end** of the function if its condition is an inline function returning `bool`, and right behind the test if the same condition is written out. So the place shows that there was an inline function. [P: three functions of `WarnErr.cpp`]

## The inliner
**The rule is known [P].** The model in `tools/inliner.py` gives the same as the compiler for 720 of 720 random trees of calls, and it fits the functions of the JPEG part, whose true source is known (`python tools/inliner.py jpeg`). Where the original calls something that ours puts in place, compiler and flags are right and our source is too cheap or has too few calls.

1. **Cost** of a function: the nodes of its own source, before anything is put in place, plus 12, plus 1 for each parameter. `w = 1` 4, `w = a` 5, `v[i] = i` 6, `w = a + i` 7, `p->x = i` 7, `w = p->x` 8, `v[i] = a + i` 9, `p->x = p->y` 11, `if (a) w = i` 12, a loop with `for` about 27; a call 4, with an argument 6, a virtual call 11. A declaration without a value costs nothing. Measure instead of counting: `python tools/inliner.py cost Sprites.h "XTSmartPtr<AlpoSprite *> *p, AlpoSprite *q" "*p = q" "??4"`.
2. Up to 40 ("tiny"): always in place, free, down to depth 8.
3. More than 40: in place if the cost is not above what is left. A function that is compiled has max(1000, twice its own cost).
4. In the order of the source, each call with everything inside it before the next: take the cost off, then the calls inside share what is left **divided by the number of calls of inline functions still to come at this level, this one included**. What they do not use comes back. Tiny and refused calls count in that number, calls of other functions do not.
5. Without the word `inline` (`/Ob2`): only up to 174, own source alone. `static`, called exactly once and address not taken: as if `inline`, up to the whole budget. JPEG: in place up to 161, called from 179; the `static` ones with one call in place up to 752. Three of those are called (`select_ncolors`, `compute_color`, `per_scan_setup`): they stand inside functions that are put in place themselves, so only a share is left.
6. Member functions of templates count as `inline` even when defined outside the class without the word.

Changes nothing: order of definition, number of functions in the file, `/Zi`, `/GX`, `/G5`, `/G6`, `/Gi`, `/Gm`, `/Zm`, `/Oa`, `/Op`, `/Ox`. `/O1` and `/Os` let in only tiny ones. `/Ob2` is proven once more: with `/Ob1` for all, `??1CWave`, four `??_G` and three `Clone` no longer match. Limit of the model: destructors of objects with several members use about 37 more than it says.

**A call at the very start that others have in place**: at the top level a call has all that is left, so a small `r += p` there is always in place. If the original calls it, it stands inside one more inline function, which gets only what is left divided by the calls still to come. `XCopyBitsTransparent` (budget 1,000) calls both `operator+=`, `XCopyBits` (larger, so more budget) has them in place: one `MoveToOrigin(rect, port)` in both gives both. [P for the form, G for the name]

**A manipulator in a chain** (`in >> x >> commaOptional`): it stands inside the small `operator>>` and so gets only a share, while a plain call beside it has all that is left. So one is called and a dearer one next to it is in place. A long function with many of them shows by where they change over how many small inline calls are still to come. [P: `Linez::ReallyLoadLinezFile`, 41 places]
**Each `[]` on a `pfarray` is such a small call**, so look for arrays behind the place before looking for accessors. [P: `MouseSprite::NewState`, `PetSprite::NewState` and `DoMouseDangling` match only with `m_fudgers` as `pfarray` and the assignment to `m_3358` in one more inline function; then not two calls more may stand in `NewState`.]

**Counting missing small calls by place.** Put n empty inline calls at one place at a time (trial copies only) and score by the calls that differ, not by lines: fewer lines with the wrong calls mislead. The place where they help is where to look; in `StateBeOnLedge::Execute` it is between the block of `isLeaving` and the first list. [F]

**The layout of a class from its compiler-made destructor needs a second witness.** Such a destructor hangs on the fields alone, so all layouts can be searched, but one that gives all bytes can still be wrong: of 178 for `ActivitiesType` one did, and the constructor of `PetSprite` refuted it. The second witness is the exception table: each member with a destructor has its own entry there, with its class and its place (`tools/disasm.py NAME`, "exception part"). Whether a destructor was written or made by the compiler is in `docs/map/functions.csv`: `record` or `made`. [P]

**Plain arrays tried as `pfarray`, one at a time over all functions** (2027-01-01, matched and parked; "noise": only what turns with any further template in a header, `BehaviorChromosome()`, `start_pass_1_quant`, and some lines of `GoalRunAwayFromSprite::Filter`, `GoalHairball::Filter` and `DefineVocabulary`):

| field | gained | lost | |
|---|---|---|---|
| `ScriptSprite::m_requestedFudgers[59]` | `UpdateRequestedFudgerList` | none | **in the source**, with `memset(&m_requestedFudgers, ...)`; with `SetNull()` it does not match |
| `ScriptSprite::m_2d68`, `m_2d7c`, `m_2d90`, `m_2da4`, `m_2db8` (`[5]`), `m_2df8[100]` | none | none | noise only |
| `ScriptSprite::m_2f98`, `m_2fc4`, `m_2fec` (`[10]`) | none | none | no difference at all |
| `ScriptSprite::m_stacks[6]` | none | `CloneCopy`, `ResetStack` | plain |
| `ScriptSprite::m_layers[5]` | none | `CloneCopy` | plain |
| `BallState::m_diffFrom`, `m_diffTo`, `m_diffUnturned` (`[5]`) | none | none | noise only |
| `PetSprite::m_3dec[7]` | none | none | `InitPetSprite` 3 lines farther; `SetNull()` is a call there, the exe has seven stores |
| `ToySprite::m_preTilt`, `m_preRotation`, `m_preRoll` (`[3]`), each and all three | none | constructor of `Sprite_Tugs` | plain |
| `Stack::m_savedPositions[10]` | none | 10, in `XScrSprt.cpp`, `XScrVerb.cpp`, `XStack.cpp` | plain |
| `Stack::m_states`, `m_savedElements` (`[10]`), `Linez::m_unusedAreas[15]`, `Sprite_Case::m_filmstrips[4]` | none | none | no difference |
| the four pairs of `Sprite_TClo` and of `Sprite_CClo` | none | none | constructor and `Draw` farther |

`AlpoSprite` has no plain array that is known. Not tried: `StateMachine::m_history` (its `memset` does not take a `pfarray`), arrays in unions and of `char`.

**Small functions around a global or a field, tried one at a time in every parked function that has the expression.** `GetScreen()` for `g_ShlGlobals->m_screen` and `IsSaverOn()` for `g_ShlGlobals && g_ShlGlobals->m_2b` are in `ShlGlobals.h` now. [P: `PlanGoToOpenArea::Execute` (object of `Plans.cpp`, six places) and `PlanTrickSlideOnWall::Execute` (104, eight places) match with the first, `XBallz::SetIndivBallIndex` and `Area_ScreenSaver::EndScreenSaver` with the second; with the expression written out in them, the function still standing in the header, none of the four does. `PlanDig` must not have the first. G: names.] Supported by functions that do not match yet: `InitPetSprite` gets all its calls but two, `StateWrestler::Execute` all its calls; in `DoMouseWaitInHole` the second brings `_fround` and both calls of `_destruct` and `SafeDeleteVector` right (`Append` and the last `~XSmartObject` stay wrong); in `DoMouseLocomote` the first changes no call, only 113 differing lines to 67. Others bring some functions nearer, none to a match: one around `g_ShlGlobals->m_30` (`InitPetSprite`, `GimmeSpace`), one around `g_EmptySprite` (`GoalWatchObject::Filter`, `GoalGravityGame::Filter`, `PlanLonely`). So when calls are missing, **look first at how other objects read the same global**.
**How many small calls are missing: count them.** Put an empty inline function `Nop()` n times behind the place where in place and called differ (only in a trial) and raise n until the calls agree; then look for so many accessors. One was missing in `XBallzDataBase::LoadBallzHeader`, and its callers `DoInitBallz`, `InitBallz` and the constructor of `XBallzQuick` came right with it. [P for the count, F for the name of the accessor] If no n does it, the call does not stand at the top level (point 3: there it has all that is left): `DoDynamicBallSizeMods` calls `CalcHalfWidth` through one more inline function. [P]

**A call with several arguments behind `dynamic_cast` as an inline function of its own** (`NewPicture(name, count)` in the closets, `NewToy` in `Host.cpp`): the addresses of both arguments are then worked out before the constants are pushed, and the calls before it in the function come right. [P for the function, G for the name: `LoadToyzData`, `LoadClotData`, 119 different lines to 7] A whole test as an inline member function (`IsOnFullSpot(i, mouse)`) loads the base of the array anew in each round. [P: `RunClicks` of both closets]

**How to use it.** Calls right at first and "in place" wrong further down, or the other way: the **number** of small inline calls or the own cost of the function is off. Measure how much is missing with statements without effect (`if (0) c = 7;`, an empty inline function called n times), then look for the true accessors, and take the measuring statements out. Examples: `PlanRunAwayFlirt::Execute` matches only if exactly two of the three tests of `m_step % 4` are accessors (measured with the old `XDLink::Detach`); `GoalPlayFetch::Filter` needs about 60 more own cost.

**`pfvector`, solved by costs.** Eight functions (`_construct`, `_destruct`, `_copy`, `_set`, `_deallocate`, `Append`, `SetNull`, `Trim`) hold a check that makes no code but costs 11 nodes; `Copy` holds 4 nodes, `Allocate` 2 to 4 [F: two `((void)0);`; `_copy` and `Copy` together 10 to 14]. [P: that something of about this cost stands in each: without it callers go wrong; F: `if (0 && !(x)) f();`, `if (0) f();` fits as well; G: name and condition.] The constructor has `new char[]` itself, no helper [P: `XFurInfo::DoParse`]; the copy constructor has a list of initialisers [P: 7 lines]. In `SetSize`, `Allocate` and `GrowSize` the 11 must not stand [P: `SetN<char>`]; in `SetN`, `AppendAllocate` and `Pop` it cannot be told. `_invalidateIfDEBUG` is empty [P]: the only two calls of it are nine levels deep, and tiny functions are refused from level 9 on. `pfvector_base` has no fields; `pfarray` has it as a base too [P: `Clothing`'s constructor, `pfarray::Copy`]. (P proven, F fits only, G guessed.)
- `v.Append(x)` and `v.AppendAllocate() = x` do the same, but the second has one level less, so more is left for what is inside. If several such places in one function disagree, try both for each before looking for accessors. [P: `DirSpyTask::UpdateAdoptedPets`, 16 combinations]
- The first call in a function has the whole budget. If the original refuses it, it stands inside another inline function: `a = b` (`operator=` calls `Copy`), not `a.Copy(b)`. [P: `FlatClothingInfo::DoPutOn`]
- `LoadAndCheckLibrary`: the limit of 174 for functions without `inline` decided between two ways to write it (159 put in place, 175 called). If a small function of the same file is called in the exe and put in place by ours, measure its own cost first. [P]
- A member array cleared in a loop gives `xor ecx, ecx` and stores straight at its place; `memset` on it takes the address into a register first. [P: `CShlGlobals::CShlGlobals`, the part compared]
- Cases with the same value written one by one (`case 0: n = a; break; case 1: n = a; break;`) give `sub`, `dec`, `dec`; put together the compiler tests a range. [P: `BeginInitGasGuage`]
- An empty constructor of the element is a call too. `XTRect` has none, `BallAdd` has one: `SetN` and `Allocate` of both match only so. [P]
- `max(a, b)` is `a > b ? a : b`. [P]
- A function is not put into itself: `in >> ws` inside a manipulator used as `in >> a >> commaOptional` stays a call of `operator>>`. So that call shows a manipulator. [P: `LinezCache::GetATwoIntLine`]

**`XDLink::Detach` and the 26 parked rows that name it (object 139, second look).**
- No single cost of `Detach` fits them. The cost is fixed from both sides by functions that do not depend on each other: below 90 `~PlanToken` is lost, above 91 `~XBallzDataBase` and `GoalHoardSprites::Execute`. The form before had 91, the one now has 90. Of the 26 rows only `PlanToken::InternalInitialize` and `~XBallGroupMaster` are cured by a truer form, and `PlanLonely::Execute` gets worse. The others want something in their own source. [P]
- What is not as in the exe is the form: the records give `Detach` 5 source lines (ours had 6) and `AttachTo` 7 (ours had 8). [P]
- The local `next` does not belong in `Detach`: without it `~XBallGroup`, `~XBallGroupMaster`, `RemAlpo`, `_deletePointers` of `XTSmartPtr<Area *>` and four `Filter`s match. But one local must be somewhere on the way, or the exception parts of `InteractionToken()`, `BehaviorToken()` and `CharacterVoiceFocus()` are 4 or 8 bytes off: in `operator=(T)`, as `T old = m_pointer;`. [P for the number of locals, F for the place]
- Ruled out: `GetNext`/`GetPrevious`/`SetNext`/`SetPrevious` on the neighbours or on the right side (11 to 17 lost, each call brings a place for `this`); a function `Reset` or `SetLinks` for the last two stores (cost 68 to 78); `AttachTo` through a local pointer or reference, or `m_pointer` tested after the assignment (about 180 lost). [P]
- The form that stands in `XDLink.h` now needs 11 nodes without code, as the check of `pfvector`. 12 functions came with it. Two were lost at first because their own source was wrong: `PlanSharpenClawsOnSprite::Execute` has the tests of `m_step % 4` for done and failed written out [P that at least one is, no accessor then in the third], `ScriptSprite::CloneCopy` lacks about 30 nodes of own cost [P]; four local pointers give them, but only fit and are out again, so it is parked. [P for the numbers]
- So where a `works` or matched function turns with a header, look first at how its `m_step % 4` tests are written: of all in `Plans.cpp` about 170 are written out and 20 are accessors. `PlanLonely::Execute` asks the same as the exe since both are written out.

## Earlier functions of the same file count
The compiler leaves out exception states around calls of functions that it has **compiled earlier in this file** and knows not to throw. [P: a use of `GoalToken` before `PlanRunAwayFlirt::Execute` takes 44 different lines to 24; `PlanSharpenClawsOnSprite::Execute`, 1,000 variants without success in part 1b, matches with an earlier function that destroys an `XTSmartPtr<Ledge *>`.] So with only the exception states wrong, write an earlier function of the object first, and do whole files from the top. Such functions match only in their file, not alone.

## From two whole engine files (part 2d: `XDrawPort.cpp`, `DxSound.cpp`)
- **Declared where it is used or at the top** decides order of stores and registers: in `doStream` the order of the initialised locals alone took 62 different lines to 7, in `CreateStreamSound` 9 to 2; an `int row = 1;` before the loop instead of in its header took `_initStaticCircleLookup` from 28 to 18. So "order seldom matters" holds for plain locals, not for initialised ones. [P]
- A call left as a call at the start of a function: it stands in an inline function, which gets only a share of the budget (`SetN` in `_initCircleLookup`). [P for the call, F for the form: counting down, `for (i = 8; i--; p++)`]
- An index `a | b | c` as an inline function of three `int` and with an **unsigned** result keeps the order of the source; written out, the compiler sorts it or it takes `+`. [P: `XRGBToRampIndex`]
- `int n = h.m_index;` in an inline function keeps the next inline function from using the same address again; it swaps registers (`Pause`, `StopAll`, `GPause`). [P]
- One field written through a reference, the next through the full expression changes the order of the stores. [P: `CreateStreamSound`; which of the two the author wrote where is only fitted]
- Accessor (`GetSize()`, `GetSamples()`) or field decides here too in which order two loads stand: `StuffBuffer`, `InitDSBuffer`. [P]
- Tail test: `do ... while (written < size)` where the loop surely runs once. [P: `StuffBuffer`]
- `switch (event - WAIT_OBJECT_0)` gives `sub ebx, 0`. [P: `doStream`]
- `if (!last) {...} else {... break;}`: the `else` part goes to the end of the function. [P: `doStream`]
- `catch (ErrorType)` and `catch (...)` make the same code; only the table of handlers tells them apart (the pointer to the type is 0 for `...`; check.py says "exception part ... byte 0x4 is 0x00"). Object 44 has the first everywhere. [P]
- `catch (const E &)` has the number 9 in the table of exceptions, `catch (E &)` 8. [P]
- An inline function comes out behind its first user. Its place against the initialisers of the common header shows where it is defined: `dsprintf` stands in `DxSound.cpp`, not in a header before `PetzCommon.h` (that would shift all numbers of the initialisers by 7). [L]
- Checked calls of DirectSound hold their own text: the name of the macro is lost, its form (`#call " Failed"`, `HRESULT` in a block of its own) is in the strings. [P]

## Differences and what they usually mean
- **The same text, another variable.** `[esp + 0x10]` is another place after each `push`, `pop` and call. `BehaviorDescriptor::Similarity` ends with `pop ebx`, `mov eax, [esp + 0x10]`: read as the count that stood at `[esp + 0x10]` before, it is the sum. It was taken for a bug of the original. `python tools/slots.py FILE [NAME]` follows the height and names every place by its distance from the return address (right for 1,084 of 1,092 functions tried, the others say `height lost`). A parked function may say `works` only after that comparison, line by line; "flow equal" is not enough. And a surprise in the arithmetic of a function that does not match is first of all a reason to doubt the reading. [P]
- A test through an accessor (`GetWeight()`) and one of the field itself load in another order: `Similarity` matches only with the accessor. [P for the difference]
- Only the order of two or three instructions: often another form of the statement, or a class that is not known well enough. The two parked functions of `XStack.cpp` are of this kind; one base, `DebugInfo`, is surely empty, the other is a guess.
- Other registers: number or order of locals, an inline function in between.
- `symbol` only: usually the access (`public` and `private` are part of the name of a static member), `const`, or the type.
- `kind of function`: `inline` or in the class where it was not, or the other way.

## How the authors wrote
- Goals' `Filter`: `return pet.FilterByRelationship(m_registryIndex, ..., RelationshipRange(low, high), (EventName)-1);`, guessed names. Something inline, with the range by value, stands between it and `MCIFilter`. [P for the form: 18 goals]
- A local for a handle that is used once (`HBITMAP loaded = LoadBitmap(...); icon = loaded;`, `HFONT font = ...; SelectObject(dc, font)`) moves all registers after it. Took `AdoptPetDlgProc` from 135 different lines to 0, `LoadAnIcon` likewise. [P]
- A maximum by reference, `b > a ? b : a`, with both values on the stack: `GrowSize`, `AdoptPetDlgProc`. [P]
- Reading loops: `for (line = Next(); line; line = Next()) { if (!_stricmp(line, "end")) break; ...`. [P: `SetInstData`]
- `throw` macros hold the true `__LINE__`. [P: `PetzIconsAndText.cpp`]
- A pointer is deleted by test, `delete`, zero: `SafeDelete` (true name, seen for nine classes). Arrays: `SafeDeleteVector`.
- `rand() >> 2` for every random number. Angles: 256 parts for the circle, tables `theCosTable` and `theSinTable` from -128 to 128 with values times 256.
- Rounding: an inline function that goes away from zero at one half (`Round`, guessed name). Seen in `NormalizeVector`, `Inclination`, `InitMath`.
- Fields that are known by name begin with `its` (`itsSavedPtrCount`), statics with `s_` or `s`, class data with `their`, globals with `the`. Our `m_` names are guesses.
- `pfvector<T, const char *>`: their own array: data, size, allocated.
- Messages go to `cprintf` and `dprintf`, inline functions or empty ones that still are called.
- `XAllocate` and others pass flags on as `flags & ~1`. A block is asked for with `GMEM_DDESHARE`. [P: `WSystem.cpp`]
- `#line N` in front of a function sets the true line for `PETZ_THROW` where the parts before it are not written yet. It works behind the last `#include`. [P: `WSystem.cpp`]
- A loop over a list that ends with zero by index (`instances[i] && !*resource`) compares in memory, by a moving pointer it loads first. [P: `XFindNamedResource`]
- Lists are asked for their length by a function (`GetSize()`), not by the field: the budget of the inliner fits only so. [P: `ScreenList`, `Host.cpp`; one loop of `ScreenList` fits only with the field]
- A derived class sets a field again that its base has just set (`: Match(match) { m_match = match; }`). [P: `ManyMatch`, `MaxiMatch`, `ToyzMatch`]
- A parameter copied into a local before it is changed (`const char *path = name;`) swaps the scratch registers at the end of the function. [P: `XSystem::Stat`]
- `return a == b ? true : false;` gives `sete al` alone, `return a == b;` with two calls goes by `xor ecx, ecx`. [P: `NonTestingKeyIsPressed`]
- `XTRect::GetCenter` makes its point by a function with both values (`Set`, guessed name); setting x and y one by one fits either `XSprite.cpp` or `LoadToyz`, not both. [P for the difference]
- Goals, plans and states: a constructor, a copy constructor and `Execute` (goals: `Filter` too) in the .cpp, `virtual ~X() {}` and `Clone() { return new X(*this); }` in the class. [P: all 305; one line each, so a macro is likely]. The copy of `Clone` in object 87 calls the copy constructor; in the file that has its body it is put in place.
- `RegisterGoal(X());` a hundred times in one function: the budget of the inliner is twice the function's own cost, so the first 30 are put in place and the rest called. One node more or less in `RegisterGoal` moves the border: `int i = 0;` before `for (i = 0; ...)` is needed. [P: `RegisterDefaultGoals`, `Plans`, `States`]
- A static table in a header stands in every object that includes it; so `PetPlanNameStrings` shows who includes `Plan.h` (87, 88, 101, 104). [P for the copies]
- With `/YX` the compiler dies (C1001, msc1.cpp line 1794) if the path in `TEMP` is longer than about 54 characters. `tools/toolchain.py` gives it a relative one. [P]
- The linker takes the first free name `lnkN` in `TEMP`; two at once can take the same. Each needs a `TEMP` of its own. [P]
- `class` or `struct` of a template can be read from a decorated name that has it as parameter: `V?$XTSize@HJ@@` is a class, `U?$XTRect@HJ@@` a struct. [P]
- A local for an element of an array (`Data *shared = s_SharedData[i];`) with the element read again afterwards gives other registers than one use of the local. [P: `Filmstrip::Data::Load`]
- A small `static` function whose address is taken stands behind the first function that uses it, not where it is written. [P: `x_jdatasrc.cpp`, `Xflmstrp.cpp`]
- `for (...) to += row - bytes * width;` is computed inside the loop if registers are short, a local `gap` before it before the loop; that changes who gets the registers. [P: `XResizeDib`]
- `memcpy(a->XLock(..), b->XLock(..), n)` in one statement locks b first. [P: `XOpenDIB` from a block]
- A counted search that leaves its place for later (`AddGoal`) copies the counter into a variable of its own (`int place = i;`): the original has two places on the stack. [P: `GoalManager::AddGoal`]
- Two constants get registers of their own if they are needed at the same time: with one `= -1` between the `= 0` the -1 goes into `ecx` beside the 0 in `eax`; with all `= -1` first it goes into `eax` and the 0 after it. `memset` of an array and a loop that clears it differ in where `mov ecx, count` stands. [P: `XCursor::XCursor`]
- A bound written out in the loop (`i < first + count`) and one kept in a variable give different registers. [P: `GoalManager::TrimGoals`]
- The end of a plan compares the step in place in one function (`token.m_step % 4 == 2`, `PlanDefendMe`) and through something that costs two more inline calls in another (`PlanRunAwayFlirt`). [P for the count, form guessed]
- `nullString` stands behind the tables of `Affinity.h` in 87, 88, 97 and 99, and before `PetPlanNameStrings` where both are. [P: order of the data]
- A sum of quotients (`mood / 2 + attitude / 3 + other / 6`) is not computed in the order it is written: the variable that got its first value last comes first, whatever the brackets. Where the original has another order, the variable had a value before: `int mood = 0;` further up and `mood += ...` later. The zero leaves no code. [P: `GoalAffectionToCursor::Filter`; it also gave `GoalPlayFetch::Filter` its places on the stack]
- `!(a == XTSmartPtr<T>(b))` loads `a` after the object is made, `a != XTSmartPtr<T>(b)` before. [P: `GoalAffectionToCursor::Filter`]
- Calls through the table of virtual functions take `eax` and `edx` in turn, and cases of a `switch` whose end is shared with another case still count, though nothing is seen of them. So the registers tell where in the file such a case stands. [P: `PlanAmbushPet`, steps 11 and 14 between 12, 28, 30 and 40; two orders fit]
- `if (failed) PlanFailure(); else SetupGoToStep(...);`: which of the two stands first decides whether the call is shared with the end of the function. [P: `PlanAffectionToCursor`]
- A size asked for twice (`list[Random() % list.GetSize()]` though `count` holds it) decides who gets `ebp`. [P: `PlanBeOnLedge`]
- A loop that ends with `jb` has an unsigned index. `cond ? true : false` in returns also decides which register holds the zero. [P: `XSecure.cpp`]
- Equal cases of a `switch` that are written separately (0, 1, 2, default) put the odd one out of line; written together they do not. [P: `AlignOverStepsGo`]
- "Between" in either direction is written `(a <= t && t <= b) || (b >= t && t >= a)`. [P: `DoFudgeModeAim`]
- In products of doubles the compiler orders two factors itself, whatever order is written; a factor between them (`y * v * z`) fixes it. A constant comes first; for the variable first, pass it by value to an inline function that multiplies it in place. [P: `AxisRotate::AsRotation`, `XRotation::ConvertTo`]
- What has an explicit zero (`static bool x = false;`, `static char text[255] = "";`, `X *X::s_Self = 0;`) stands in `.bss` behind the constants of the headers, in the order of the source; what has none stands among them, by its name. [P: `XSecure.cpp`, `VoiceRec.cpp`]
- The static symbols of a file stand in the symbol table in the reverse order of the source. [P: the table of names in `VoiceRec.cpp`]
- Two loops with one counter (`int i;` before both) and with one each give other places on the stack; so do variables declared inside or outside a loop: inside each gets a place of its own. [P: `VeterinaryHistory`'s copy constructor, `VeterinaryInfo::StreamIn`]
- `(flags & 2) != 0` as a `bool` is `shr al, 1; and al, 1`; with a `char` it shifts `eax`, with an `unsigned char` `al`. [P: `AncestryInfo::StreamIn`]
- `v[0] * v[0] + v[1] * v[1] + ...` with an `operator[] const` that returns a value keeps the values on the FPU stack; `v.x` loads them from memory each time (`PaintBallInfo::Update`).
- The value a small function starts from is parked on the stack and used again: that parameter is taken by value. Loaded twice from its place: by reference (`Average` in `Linez::Average`).
- A function called for the first and second of several equal lines and put in place for the third and fourth: each line has an inline function of its own around the call. Without it all of them come out the same (`_fround` in `Linez::FixupAddBalls`).
- One address in a register and three stores through it after all three values are worked out: an assignment of the whole vector, with `memcpy` in its `operator=` (`Linez::AverageBallAddedList`).
- Calls of `pfarray::Copy` and `_copy` in the assignment of a class: the generated `operator=`, taking its fields one by one.

## What the helpers of pfvector cost, measured over all sources (part 2e)
Each form was compiled with all 100 sources in a copy; a form counts only if functions of two objects agree and none is lost.

- **Fixed.** `Filmstrip::Data::Load` (44) agreed with the old form only with the search written out and four lines too many; with `FindShared` and `AddShared` it agrees with the new one. `SetSize` takes its memory from `_allocate` (won: the copy of `XLibraryListLarge` in 48, `Initialize` in 87 with the recorded 8 lines and without a function of its own, `AppendAllocate` twice in 97, `GetDefaultLoadInfoFromDLL` in 42; later copies in Match.cpp). The constructor from a number does not: 6 lost (46, 48, 88, 156). `Allocate` has one light check, `SetN` one to two (46, and `SetN<char>`).
- **Pinned to less than 2 more**, all others as they are: `_construct` (2 more: 2 lost, 9 fewer: 6), `_destruct` (4; 9 fewer: 55), `_copy` (6; 9 fewer: 23), `_deallocate` (1; 9 fewer: 14). So the checks in them, their number and the braces in `_copy` stay.
- **Ruled out:** a check in `SetSize`, in the destructor or in the copy constructor (10, 22, 6 lost); the copy constructor by `Copy` (32); `_destruct` and `SafeDeleteVector` in the destructor in place of `_deallocate` (25); `size` for `m_allocated` in `SetSize` (71); `SetSize(GrowSize(size))` without a local in `Allocate` (19); `SetN` without `_invalidateIfDEBUG` (66); `AppendAllocate` with `&m_data[m_size++]` or the pointer taken before the count (39, 37).
- **Open:** both assignments of `FlatClothingInfo` and `AddClothingInfo` match with 11 in `SetN` in place of 2, but the copy constructor of `pfvector<AddClothingInfo>` and `_copy<FlatClothingInfo>` are lost then. Those assignments are made by the compiler, so their own cost cannot be changed.
- **Nearly solved (object 115, on the branch `hold/pfvector-setn`):** 10 to 12 nodes in `SetN` in place of 2, `Copy` with 2 in place of 4, and `operator=` as two statements (`Copy(other); return *this;`). Won: `FlatClothingInfo::operator=` (1), `LinezDict::AddLine` (3), and `SetN` called with `_copy` in place in `RemoveSpritesWeDontKnowAbout` and `RemoveRootedSprites` (115), then only registers differ. Lost: the copy constructor of `pfvector<XFurInfo::MarkingGroup>` (46), which holds with `SetN`/`Copy` at 2/4, 6/2, 7/2, 10/0, 11/0 but not at 4/2, 8/2, 9/2, 10/2, 11/2, 12/2; with `Copy` at 0 `Allocate` of `FlatClothingInfo` is lost. Nodes: `((void)0);` 2, `if (0) ;` 7, `if (0) 0;` 9.
- **`operator=` is two statements** (`Copy(other); return *this;`), by itself: won `LinezDict::AddLine`, lost nothing. [P]
- **One picture that nearly fits:** a check of 11 in `Copy` or in `SetN` wins `FlatClothingInfo::operator=`; then the copy constructor of `pfvector<XFurInfo::MarkingGroup>` calls `_destruct<PBInfo>` where the exe has it in place, so `_destruct` would have to be cheaper, and that is also what `Genome::StreamIn` wants (41 for 47). But with `((void)count);` for the check in `_destruct` the whole loses 21 (`SetN` 11, `Copy` 2) or 27 (`Copy` 11). A check in `_deletePointers` alone loses `~Area`, `~VeterinaryHistory` and a `_destruct` and wins nothing; `~Area` then matches only with `.m_size = 0` for `SetNull()`, `~VeterinaryHistory` in none of 324 forms. [P for the counts]
- **A `pfvector::operator==`** with `m_size` as the number of bytes (the same mistake in four places) changes nothing in the tokens of `CustomDictionary.cpp`, but `GetCatColor` is lost with it and `GetDogColor` no longer comes right with 0 to 5 more statements in `RemoveDefaults`. So not in that form. [P]
- **Nearly solved (object 115, on the branch `hold/pfvector-setn`):** 10 to 12 nodes in `SetN` in place of 2, `Copy` with 2 in place of 4, and `operator=` as two statements (`Copy(other); return *this;`). Won: `FlatClothingInfo::operator=` (1), `LinezDict::AddLine` (3), and `SetN` called with `_copy` in place in `RemoveSpritesWeDontKnowAbout` and `RemoveRootedSprites` (115), then only registers differ. Lost: the copy constructor of `pfvector<XFurInfo::MarkingGroup>` (46), which holds with `SetN`/`Copy` at 2/4, 6/2, 7/2, 10/0, 11/0 but not at 4/2, 8/2, 9/2, 10/2, 11/2, 12/2; with `Copy` at 0 `Allocate` of `FlatClothingInfo` is lost. Nodes: `((void)0);` 2, `if (0) ;` 7, `if (0) 0;` 9. Looked at once more with the `_deletePointers` of 2e: the same picture. 11/2 wins `FlatClothingInfo::operator=` and `LinezDict::AddLine` and loses `MarkingGroup`; 6/2 and 7/2 lose no function and win `AddLine` only, but the order of the functions in objects 175, 187 and 192 is then wrong, and with the two `Remove...` functions `_copy` (0x00546CE0) is lost. So the four witnesses do not agree on any number for `SetN` alone: one of them has something else in its own code.
- **No evidence either way:** a check in `Pop`, the body or the initialiser list of the copy constructor, a second light check in `Allocate`.
- A whole `case` that is merged with a later one (`case 4` with the same reward as `case 44`) still counts for the turn of `eax` and `edx`; it must be written twice and in the original's order. [P: `PlanCatFight`]
- `const XTRect<int, long> &screen = g_ShlGlobals->m_screen;` gives the `lea` before the call; a member read again gives it anew. A member copied into a local before a call (`int ball = pet.m_3310;`) is loaded before it. [P: `PlanCarryPet`, `PlanBringSpriteToSprite`]
- A template with the parameter `pfvector<T *, const char *> &` crashes the compiler (C1001) when `T` is deduced; `pfvector<T, const char *> &` works. [P: `RealGetAlpoList`]
- `if (both || neither) fail; else do;`: the order of the two brackets and which branch stands first both show in the jumps. [P: `GoalComfortPet::Execute`]
- `x != f()->m_first` loads `x` before the call, `f()->m_first != x` after it. [P for the difference: `GoalEat::Filter`]
- `double factor = 1.0; ... factor *= c ? 0.5 : 0.1;` loads by `fld` and stores once; `factor = c ? 0.5 : 0.1;` stores whole numbers. The 1.0 is not seen. [P for the difference: `GoalFollowSprite::Filter`]
- **The riddle of the `Filter`s is solved** (branch `hold/addlink`, the working notes, fifth look): in `XTSmartPtr::operator=(T)` the object takes the link, `p->AddLink(*this);` with `void XSmartObject::AddLink(XDLink &link) { link.AttachTo(*this); }`. [P that the call goes through an inline function of the object: of about 150 forms only these four, by reference or pointer, in either class, give the exe's code at all places at once; the name is guessed.]
- The sign of it, over the whole exe: while an object with a destructor is alive (exception state not -1) the exe works out the address for `AttachTo` first and then loads the table of functions, otherwise it does so inside the call. `AttachTo(*p)` never does the first, a local or a parameter `XDLink &` always. So: when one source gives two pictures, ask first whether a destructor is pending. [P]
- Hidden behind such differences of registers were two real mistakes of ours (`GoalEat::Filter`: event 19 for 20; `StateSleepWalk::Execute`: a test outside its block). A parked row "only registers" is no proof of the same behaviour. [P]
- The end of a plan through inline functions of the token (`IsStepDone()`, `IsStepFailed()`, `IsStepRunning()`) takes from the inliner's budget; which of the three are accessors is seen by trying all. [P: `PlanDig`, `PlanGoToSprite`, `PlanHideBehindSprite`, `PlanRunAwayFromSprite`; the last one's name is guessed]
- The same tail (`HandleRewarded`, `PlanSuccess`, return) written in several cases is put together at the place of the **last** copy. A separate copy for each case instead of `case 4: case 44:` turns eax, ecx, edx in the blocks behind it. [P: `PlanNipAtPet`]
- The same for cases that share a block in the exe (`12` and `56`, `9` and `53`): written one by one in the order of their numbers, they are joined, and only so do the registers of the blocks between them come right and does the code after the `switch` stand in its place. Try this first when a plan differs by registers alone. [P: `PlanSleepTogether`, `PlanSwitchSprite`, `PlanTugOnSprite`, `PlanWantAttention`, `PlanWrestlePet`]
- If a case ends with a jump into the middle of another one, it does all that the other does from there on, not only the call. [P: `PlanSnubSprite`]
- `here = leftPoint = rightPoint = f();` stores the last named first. [P: `PlanSwitchSprite::GetEdgePoint`]
- `GoalToken *goal = ...; manager->AddGoal(GoalToken(n, goal->m_38, ...))` with the other pet's manager in a variable before: order of the loads. [P: `PlanLookAtLover`, `PlanNurse`, `PlanPutToBed`]
- Values computed all before the first is stored, loop flag first, volume last, but stored in the order of the fields: a function with four parameters (`Set(volume, pan, pitch, loop)`) called in place. A list of initialisers or assignments one by one gives the same code in simple functions and another inside a `try`. [P: the two long `XSound::XSoundPlay`, form of the function guessed]
- Order of the variables without a value: those written `= 0` come behind the others in `.bss`, in the order of the source; the others in the order that hangs on their names. So the place shows who wrote `= 0`, and that a variable belongs to this object. [P: the whole `.bss` of `WDraw.cpp`, 17 variables]
- A colour taken apart and used at once: `c.red = (BYTE)color; ...; return Index(c);` with a structure of three bytes is not the same as three `int` (`GetSysColorIndex`: 1 of 137 forms). [P]
- The slots of the frame show the scopes: a structure whose address is taken and that shares its place with nothing stands at the level of the function; two in blocks of their own share one. [P: `Linez::StreamOut`: one declaration moved out of its block, 0x58 became 0x74 and all places were right]
- Values that are all loaded into `eax` one statement after the other, where ours goes on to `ecx` and `edx`, come from inline accessors (`x.GetAngle()`), not from fields. [P: `Linez::StreamOut`, twice]
- One `break` that jumps far behind the loop to the other branch: `if (i < N) { ... } else ...` after the loop, not `if (i >= N) ... else`. [P: same]
- In a chain of `<<`, where the first value is loaded and written before the rest are loaded, the second is a structure with an `operator<<` of its own. [P: `[Move]` and `[Add Ball]` in the same function]
- Only `_construct` with a count gives `rep stosd` without a shift or a test; a loop with a counter that nothing uses has a `break` in the source. [P: `Linez::ClearExtraFuzz`]
- A cast in a list of initialisers (`(char *)m_sounds`) costs the inliner something: with four of them `GetOneStrVal` is above 174 and is called. [P that it is above; F that the casts are the reason]
- `in >> ws` in a condition calls `ws` directly, `ws(in)` calls `eatwhite`. [P]
- A value that the exe loads once where the source seems to write it several times (`Height(region[i]) * Width(region[i])`) stands in the call of one inline function with a reference parameter. [P: `XStage::DrawProfile`, 92 bytes]
- Two calls of `rand()` in the order "last argument first" show the arguments of one call, here `r.Set(x, y, x + Random() % 200 + 5, y + Random() % 200 + 5)`. [P: same]

## From object 36, second part

- **At the top level too, the calls inside an accepted function share what is left among the inline calls still to come.** Small ones (`operator[]`, `GetSize`) count. So one more accessor further down can turn a call further up from in place to called: `SafeDelete` in `XBallz::UsePlainTexture`, seen in `SetIndivBallIndex`, `LoadTextures` and `LoadChangedColors`. [P]
- **If the original calls something cheap, look for an inline function around it.** `_fround` in `XBallz::ZOrder` is called only when it stands in a small function of its own. [P for the layer, F for its name]
- **A test done twice in the exe: the value was read twice in the source.** `if (InRamp(a[i])) x = Shade(a[i]);` keeps both tests; with `int c = a[i];` first, the compiler joins them. [P: `SetIndivBallColor`, `SetGroupColor`]
- **`XTVector3` has no `operator=` of its own** [P: `CalcEyeDir`; 0 lost over all sources without it]. `ArcTan` holds its result in a local `double` before `_fround` [likely: the place on the stack shows in `SetBallTextureInfo` and `DrawEyeball`, but neither matches yet]. It is scaled in the same statement: `double angle = atan2(y, x) * 256.0 / twoPi;` [likely: with `_fround` in its present form only so, or with `*=` and `/=`, `DogzUpdateAlignmentList` and `CatzUpdateAlignmentList` match; the two-statement form was chosen before, when `_fround` was still wrong].
- A small function on doubles whose result goes through a local (`T average = ...; return average;`) keeps a converted `int` argument on the FPU stack over several calls; returned directly, it goes through memory. [P: `PaintBallInfo::Average`, 14 lines to 3]
- An index written out as a sum in every place (`a[m_balls + i].b[j]`) lets the compiler walk along `b` with a pointer; with the sum in a local it indexes. [P: `Linez::SetBodyAreaDefaults`]
- **Local variables that leave no code of their own still count.** `int kneeAmount = hindAmount;` is put in place, but the order of loads, the registers and the places on the stack turn with it; declarations without a value do nothing, nor do names outside the function. To measure how many are missing, add dead ones (`int d0 = 0;`, trial copies only) one by one until the distance drops, then look for the real ones. [P: `DogzExtendLegLength(BallFrameEx *, ...)`, 3,644 bytes: one amount for each of the three parts of a leg, 6 variables in all, where two would do; with 5 about 70 lines differ, with 2 about 170]
  - It is their number and their place that count: that function matches with exactly four dead ones at its start, in place of the real ones, whatever they are set to. At the end they do nothing of the kind, and more assignments to one of them are not the same as more variables. [P]
- **To find out whether inline calls are missing, and where:** put an empty inline function in a trial copy and call it once before each statement in turn. The places where the distance drops have a clear border; the missing call stands behind it. Then look there for what would be a function: an address tested for null, a count taken down, a size handed on as one object. [P: `Filmstrip::Data::MakeUnShareable`, `XBallz::DrawPaintBallz`, `Filmstrip::LoadFilmstrip`]
- **`x = x + y` costs more than `x += y`** and makes the same code. `MacroVectorAdd` and `VectorDivide` must have the long form, or too many of them are in place. So does `if (from != 0)` against `if (from)` in `VectorNormalize`. Casts from `int` to `short` cost nothing. [P: the lengthening functions of 38 and 41]
- A difference of two places put into an `XTPoint` keeps its places on the stack when `ArcTan` takes it, two `int`s do not. [likely: `DogzUpdateAlignmentList`, also by its number of lines]
- What all arms of an `if` chain do at the end is written **once**, behind the chain; the compiler copies it into every arm itself. Written in each arm, the constants 0 and 1 go into registers. [P: `GoalPause::Execute`, `GoalNewbornWriggle::Execute`]
- `flag = x == 0 ? true : false;` gives `test`/`sete`/`and 0ffh`, `flag = !x;` gives `neg`/`sbb`/`inc`. [P: `GoalNurse::Execute`, `GoalMate::Execute`, `GoalMountSprite::Execute`]
- `flag = a > b ? true : false;` gives `setg al` alone. [P: object 93]
- A local `XTimestamp` compared with a field is compared in place only if the field is an `XTimestamp` as well; with a number a temporary is made first. [P: `GetFreeLoveMode`, `ModifyCourtshipStage`]
- `n / 3.0f * 10.0f` is folded to one factor in double precision, kept as a `real4` (`__real@4@4000d555555555555000`); `n * (10.0f / 3)` rounds the factor to a float first. [P: `StateSprayed::Execute`]
- `if (++n == 2 ? a : n == 3 && b)` and `if (++n == 2 && a || n == 3 && b)` differ in where the false branch of `a` goes: with `?:` it leaves at once. [P: `StateNipper::Execute`]
- `!(x == XTSmartPtr<T *>(p))` is not the same as `x != ...`: another function is called. [P: `GoalPushWithNose::Execute`]
- `a = b = value;` with a smart pointer keeps the value in one register; `AlpoSprite *other = token.m_second; if (other != g_EmptySprite) { ... }` too, but compares with the register. [P: `GoalPlayWithSprite::Execute`, `GoalSnubSprite::Execute`]
- `case 3: if (n < 2) { again } else end; break; case 4: end; break;` shares the end of `case 4`; `if (n >= 2) { end; break; } again;` makes a second copy. [P: `GoalSpraySprite::Execute` and five more]
- The cases of an inner `switch` end in `return` and its default falls into the next case of the outer one. [P: `GoalWatchObject::Execute`, `GoalReactToSound::Execute`]
- `if (c) factor = 3.0; return (int)(n * factor);` loads the constant or the variable (`fld`, `jmp`, `fld`); `c ? 3.0 : factor` in the product does away with the variable. [P for the difference: `GoalSunYourself::Filter`]
- Several leading `if (..) return 0;` of a `Filter` are mostly one condition joined with `||`; each `return` with a live smart pointer costs the inliner a destructor. [P: goals from `PlayWithSprite` on]
- A small loop over a member array gives direct stores, `memset` first takes the address: `m_2da4[k] = -1` in a loop has a register of its own for the -1, apart from that of a `memset` or `rep stosd` before it. [P: `ScriptSprite::ScriptSprite`, `LoadScripts`]
- `int i = m_n++; v[i] = x;` stores the new count first; `v[m_n++] = x` stores it last. [P: `ScriptSprite::ResetStack`]
- A field that the exe loads before a chain of `&&` and `||`, although it is tested last, is a local variable set before the `if`. [P: `ResetStack`]
- `SafeDelete(p)` on a local that is dead afterwards leaves no store of the zero, but it counts for the inliner; `delete p` in its place gave 100 lines of difference elsewhere in the function. [P: `LoadDownloadedScripts`]
- Differences of floating numbers held in two locals `x`, `y` take more of the stack frame than one `XTPoint<float>`. [P: `SetEyesTarget`, `SetHeadTarget`]

## From the plans once more and `AlpoSprite.cpp`
- Cases of a `switch` written one by one in the order of their numbers, each with its own copy of a shared block: the compiler puts equal ends together itself. [P: `PlanMate` 63 to 3 lines, `PlanPlayFetch` 23 to 10, `PlanGivingGifts` 60 to the frame alone] Which of two equal blocks survives depends on their order. Braces round one case give its locals places of their own.
- `a = b` between two smart pointers, without a cast to the pointer, goes through one more function; `operator=(T)` inside it is then called instead of put in place. A cast takes that away. [P: `AlpoSprite::RunClicks`, 167 to 41 lines with this and one small setter]
- A list asked with `Match(...)` as a temporary: when `XSmartObject` (constructor or destructor) or `~XDLink` is called in the exe and put in place by ours, more small inline calls follow behind it in the original. Measured: 1 in `GetNewSessionID` (an accessor for the number; matches with it), 1 to 3 in `GetSpriteHoldingThis`, 7 in `GetIsBefore`, 8 in `GetIsBehind`. `GetDoor` and `SavePetsLeftOut` look the same; about 50 functions of the exe call `XSmartObject::XSmartObject`. [P for the first, F for the others]
- An array of `int` filled with one value by `pfarray::Set` becomes `rep stosd` like `memset(-1)`, but costs the inliner. [F: constructor of `AlpoSprite`]
- `sqrt` and `atan2` on `float` parameters or locals store and reload 4 bytes: seen as `fst dword ptr`. [P: `AlpoSprite::SetVelocity`]

## From the small sprites (151, 147, 152, 153)
- An empty loop is thrown away, but one whose body is emptied late stays: `for (...) if (!(i >= 0 && i < size)) do { } while (0);`. An empty counting loop in the exe is a switched-off check. [P: `Sprite_Prop::AddDependency`]
- A loop variable declared anew (`for (int j ...`) for later loops changes base and index of `a[j]` and the order of registers; with a dozen loops, try which of them share one. [P: `Sprite_Prop::Start`, `Sprite_CClo::Draw`]
- `Random() % v.GetSize()` written out calls `rand` first; through an inline function `Rand(n)` the divisor is worked out first. [P: 151]
- `v.AppendAllocate() = value` works out the value first, `v.Append(value)` the place. [likely: 147]
- A variable written `= 0` stands in `.bss` behind the constants of the headers, one without at its place before: this shows the owner of a variable between two objects. [P: 153]
- Visual C++ 6 cannot choose between `f(list<T> &)` and `f(list<Ptr<T> > &)`; the library of the game passes an unused last argument whose type decides. [P: the names of `RealGetAlpoList`]
- A test before or after the working out of a local is seen in the exe: 147 and 152 differ in just that in `Draw`. [P]
- A getter that only returns a field changes the order around it: the other side of `==` is loaded before the call (`f() == x.GetY()`), a local set by it is stored before the arguments of the next call. [P: `Sprite_Cabn::MoveAlpoInside`, `~Sprite_Cabn`]
- `if (a > b)` and `if (b < a)` on doubles give `fld`, `fcomp` and `fcom` with other masks: the exe shows which way round it was written. [P: `Sprite_Cabn::MoveAlpoInside`]
- Code behind the `return` of a block that is reached by two ways: with `goto` forwards to the last statements of the function the way through the failure comes last; an `if (i == -1)` around the second search leaves its test in the code. [P: the same]
- `&p->m_field` from an inline function with `? :` or two `return`s leaves a second test for 0 in the caller; return the object and take the field outside. [P: 128]
- A flag tested with `while (!isDone)` and set in every way out gives other code than `for (;;)` with `break`. [P: `BannerSprite::GetNewPointSize`]

## From the physics and the last of AlpoSprite (117)
- A `delete` of a member where too much is put in place behind it: a function in place around the delete (`DeleteObject(m_4af4)`) took `~PetSprite` from half to matched (139); guessed name. Two functions in place for a piece of code that stands twice gave `CreateHeadShot` the calls of the original.
- `p->x = f()` where `f` is called before the pointer is read: a setter in place (`m_petzInfo->SetTime5bbc4(time(0))`, 139).
- `XSmartObject` or `~XDLink` of a temporary `Match` called, not in place: before counting calls behind it, try a function in place around `GetAlpoList`. Three forms, told by where the host is loaded: `f(list, flags)` with the Match and `g_Oberon.m_0004` inside (host loaded behind the constructor: `GetIsBefore`, `GetIsBehind`); `f(host, list, flags)` with the Match inside (host loaded before it: `RunClicks`); `GetAlpoList(list, Match, flags)` of Oberon.h with the scene inside (`GetSpriteHoldingThis`, and its loop asks `list.GetSize()`). [P]
- `m_host->m_open == 3` asked twice puts the 3 into a register; through a getter in place inside the asking function it does not. [P: `RunClicks`]
- A point whose y is worked out and stored before x comes from a function that writes `p.y` first, not from `operator-`. [P: `RunClicks`]
- An in-place question that takes its angle by value keeps it on the FPU stack for the second comparison (`fld st(1)`, `fcompp`). [P: `Do2DPhysics`]
- Two points as locals, each used for half of a function, take their places by block: one object per half, its fields assigned one by one. [P: `Do2DPhysics`]
- `_fround` stays a call inside a function in place and goes in place at the top level. [likely: `DoDefaultPhysics`]
- **`works` can hide a wrong condition**: `RunClicks` was parked with `==` where the original has `!=`; the one line `je` against `jne` at the same target showed it. Look at the jumps of every parked function: `python tools/jumps.py FILE NAME` pairs the questions of both listings, `--parked works` does all rows. In `GetCartesianCoordinates` (`open`) it found `<` for `>=`. [P]
- **A table that the original has and ours has not is a sign of a case we missed.** Four functions (`DoIDM_FILE_ACTIVATESSV` and its like) were parked as "only the switch": value 32, the last byte of the table, belongs with 2 and 3. With it all four match. Listings used to leave out the last one to three bytes of a table. [P]
## From `CharacterSprite.cpp` (124)
- **The temporary match whose destructor is a call in the exe and in place in ours is not one pattern** (seven rows, each amount measured with nodes that do nothing, over the whole tree where a guard did not already fall) [P: trials]:
  - `IsSpriteBeingHeldByAPetOrMouse1` and `Sprite_Brus::RunUpdate` belong together: both match with 4 or more nodes in the constructors of `ChrzMatch` and `PetzMatch`, or with a little more in `~XSmartObject`. In the constructors of the seven simple classes 4 or 6 nodes lose only `DoPhotoDialog` in the whole tree (its form is fitted, the working notes). No ordinary form of the constructor has that amount: default argument, `this->`, a cast, the base's name, a reference, a local change nothing that helps; a setter in `Match` loses `PhotoDlgProc` and `StateExitPetDoor::Execute`. So it is a lead, not in.
  - **`DoPhotoDialog` is no witness for or against those 4 nodes** [P: 174 forms]. What it hangs on is its own cost: without the nodes it matches with 0 to 10 more of it, with 4 nodes with 3 to 16. With every small expression an accessor (`GetSize()` at the end, `IsTrial()` in both places) it lacks about 30 without and about 45 with the nodes. Of 19 ordinary forms (`order[count] = i; count++;`, five ways to step `i`, three of the rectangle, a local for the background) two more match without the nodes, in several combinations, and none with them; each way the freeing of the picture as a function makes it worse.
  - `ManyMatch` and `AdjMatch` cannot be dearer: 4 nodes lose `FindChewToy`, `FindSweetKindToy`, `FindRomanticToy`, `Sprite_PBru::AddInHostExtraCode`.
  - `~XSmartObject` cannot be dearer: `GetNext()->Detach()` turns the two and `GetPillowWeWereDroppedOn`, and brings `GetHoleToDigUp` from 80 lines to 31, but loses `FindRomanticToy`, `AddInHostExtraCode` and `~XBallzDataBase`. Five other forms of the first two do not bring them back; `~XBallzDataBase` comes back if `~XRefCountSmartObject` is not written, but the exe records that one as written by hand.
  - `GetAlpoList` cannot be dearer: one node in the form without a host loses `StateExitPetDoor::Execute`, 4 in the form with one lose `MyGet1AlpoByAdj`.
  - `GetDoor` comes to one line with 12 nodes in the form with a host or 50 in `DoorMatch`; `Sprite_Case::SetUsed`, `Sprite_Case::Draw` and `StateBeOnLedge::Execute` do not move with any amount up to 100. Their cause is in the functions themselves.
- **A setter `SetMatch` in one class at a time** (dk8827's idea, measured over all files) [P: trials]: in `ChrzMatch` it wins `IsSpriteBeingHeldByAPetOrMouse1`, in `DoorMatch` `GetDoor`, in `BaskMatch` and `MiceMatch` nothing. In `PetzMatch` it wins `Sprite_Brus::RunUpdate` and loses `DontSavePetsInPetSpriteDestructor`, `PhotoDlgProc`, `DoPhotoDialog`, `StateExitPetDoor::Execute` and `IsSpriteTooCloseForComfort`; in `ToyzMatch` it loses `Sprite_Cabn::Draw` and `Sprite_Case::DestroyAllToys`, in `ClotMatch` `NukeClot`. Seven classes that differ in one word are hardly written in two ways, so it is not in. The declaration alone, used by nobody, wins `GoalRunAround::Filter`, which hangs on the number of inline functions. An empty destructor written in `ChrzMatch` does the same as the setter there, but the exe has no checksum for the destructors of these classes: the compiler made them.
- **`const EMatch match` in the constructors of the seven match classes** makes `NukeToyz` match and loses nothing in the whole tree (dk8827 found it with a reference in `ToyzMatch` alone). By reference it cannot be in all: `DoorMatch(EMatch)` has its name in the exe, and a reference there loses it and three states of the pet door. Against it speaks one parked function: `DoMouseLocomote` goes from 11 lines to 21 by the `const` in `PetzMatch`. By reference `PetzMatch` would give `PreparePopupMenu` but takes `StateGimmeSpace` from 24 to 48. No other parked function that makes such a match moves with `const`. `NukeToyz` asks without a host; its twin `NukeClot` matches either way. [P: trials; the `const` is guessed]
- **Who holds the thing:** `GetGrabbing() && (GetGrabbing() == g_CursorSprite || m_3314)` stands in five files. As a function in place (`IsBrushing`, dk8827) `Sprite_Brus::RunUpdate` matches with it, and `RunUpdate` of Bowl, Pill and WCan and `ToySprite::RemInHostExtraCode` match too if they use it. The third argument must be the smart pointer by reference. [P: trials; the name is guessed]
- `XFurInfo::FixupBalls` matches with the steps of `Trim()` written out and the 15 recorded lines (13 with `Trim()`); `FixupPaintBalls` below it needs the call (67 lines off without). Other bodies of `Trim` change neither. [P: trials]
- `GetAlpoList(list, match, flags)` has no host: it asks the scene of `g_Oberon`. The exe has two copies of it, for doors in object 86 and for sprites in 94. [P] With it the order in which the scene and the flags are loaded is right in `GetAllToys` and `MyGet1AlpoByAdj`. The local `n` in it is fitted [L: `GetOtherPetSprites` matches with it and not without]. The form with a host (`Host.h`) stays guessed; it is used for the scene of a sprite.
- `while (true) { ... break; }` is not turned round by the compiler, `for (;;)` with the same body is. [P for the difference: `MyGet1AlpoByAdj`]
- `if (!p) return false; bool is = f(); return is;` loads the table of virtual functions early and keeps it (`mov edi, [esi]`, `mov edx, edi`); `return f();` does not. [P: `IsSpriteAboveHorizon1`]
- Two more nodes in `~XDLink` bring `IsSpriteBeingHeldByAPetOrMouse1` and lose three functions elsewhere (`~XBallzDataBase`, `GoalInsanity::Execute`, `Match::ScreenList`): not that.
- `RealGetAlpoList` for smart pointers (on the branch hold/getalpolist until object 115 is written): `Append`, as in the version for pointers, and one or two small inline calls more than ours had. [P for both] That one of them is an accessor for the room, `GetAllocated()`, is a guess; the version for pointers matches with it too.
- A virtual function of a header that stands **behind the destructors** in the exe was defined outside its class, as `inline` below it; defined inside it stands between `Clone` and `??_G`. [P: `Test` of `ChrzMatch`, `BaskMatch`, `DoorMatch`, `MiceMatch`, `PetzMatch`, `ToyzMatch`, `ClotMatch` in six objects; `Match`, `ManyMatch` and `MaxiMatch` have it inside]
- Which form of `GetAlpoList` a function uses differs from call to call, not from file to file: `MyGet1AlpoByAdj` matches with `GetAlpoList(*g_Oberon.m_0004, ...)` for its first list and the form without a host for its second, `GetPillowWeWereDroppedOn` with one more function in place around the form with a host. Try them for each call by itself. [P for the matches; L for the forms]

## From `CustomDictionary.cpp` (127)
- A search written out with `found = -1`, `found = i; break;` and one in an inline function that returns i give nearly the same code, but the second costs the budget of the inliner; `ParseDictionaryConceptTokenFile` came from 103 different lines to 51 with the first. [P for the difference]
- Two loops with `for (int i` and `for (i`: the same variable keeps one place on the stack; a second variable showed by another place. [P: `ConstructDictionary`]
- `DictionaryWordToken::operator=` costs 37 to 40, just tiny; two nodes more and everything inside it changes. [P]
## From `ToySprite.cpp` (155) and the toys (156 to 195)
- The pattern of a toy: a constructor that sets `m_baskable`, `m_caseable`, `m_holeable`, `m_presable`, most `m_grabCurs = 5`; names of animations `GrabbedA`, `RestingA`, `UsedA`; all functions as plain members. Of 22 such objects 19 came out whole with the first or second text. Short ones (`GetClassID`, `GetGrabbedZ`, `RunUpdate` of two toys) stand in the class: they come before `??_G` in the exe. [P]
- Two groups of headers, told by the data an object owes: with `Traits.h` and `Affinity.h` (`_ToyTraitStrings`, `_AffinityStrings`: 160, 162, 167, 177, 179, 184, 185, 188, 192, 195) include `Sprites.h` and `Affinity.h`; without (163, 165, 166, 173, 175, 176, 178, 180, 181, 190, 191, 193, 194) only the own header and what the functions use. `Filmstrip.h` belongs into all that hold `~ToySprite` in place: without it the strip is deleted as an unknown type. [P]
- `m_host` loaded through a pointer to the whole sprite, and not relative to the base `Host`, means a function in place (`GetHostArea`). [P: `Sprite_Ball::RunUpdate`]
- `a = b = f()` for two `bool`s and `return !p || !p->n;` give 32 bit constants for the answer; `if (...) return false; return true;` does not when it is put in place. [P: `Sprite_Stol`]
- `return a < b;` in the function itself gives `xor ecx, ecx; setl cl; mov al, cl`, through a function in place `setl al`. [P: `Sprite_Balloon::IsFloating`]
- `while (angle < -pi)` and `while (-pi > angle)` differ in the loop. [P: `Sprite_Toss::RunUpdate`]
- Three coordinates used together as one `XTVector3` keep their places in the frame in order, loose numbers go into dead arguments. [P: `AlignToPet`, `AlignHeldToyToPet`]
- `float x, y; return (int)sqrtf(y * y + x * x);` leaves `fstp st(2); fstp st(0)` before `__ftol`. [P: `GetToyDistFromPetMouth`, `Sprite_Toss::RunClicksDropped`]
- `(Random() % 16 + 16) * (Random() % 2 ? 1 : -1)` calls `rand` twice first, for the right side first. [P: `ToySprite3D::Toss`]
- `if (c) { whole body }` lets the pushes of `ebx` and `ebp` move behind the first test, `if (!c) return;` does not. [P: `RunUpdateTugging`]
- The functions of a template that are needed only by other functions of it come out in the order of their **declaration** in the class. The exe has `AppendAllocate` before `Copy` (4 objects, none the other way) and `_deallocate` before `_invalidateIfDEBUG` (127): so they stand in the true `PfVector.h`. [P for the rule in 127]
- **The place of the tree counts.** In a file with two classes that have several bases, the order of their thunks (`??_E...@@WD...`) changes with the length and form of the paths given to the compiler (`/I`, `/Fd`, `/Fo`, the file), the source being the same. Measured over all 100 files at five places: only 155, 175 and 192 change, only in this order, and no function gains or loses its match. Where the order is the original's, it is the order of the classes in the source. Since then the tools keep all lengths fixed (docs/checker.md, "The same in every folder"). [P: same sources, `/I` longer by one letter at a time: 5 of 16 lengths turn it round]
- A field indexed with `[]` may be a `pfarray<T, N>` and not a plain array. Its `operator[]` and `SetNull()` are functions in place and count for the budget, so that what follows is called and not put in place. `SetNull()` also gives the loops that clear it. [P: `GetNonDependentPetsArray`, `GetPetsNotOut`, `SavePetsLeftOut`]
- To measure how many functions in place are missing: put an empty one n times behind a place, only in a trial. The n that matches says how many to look for. [P: `DoDrawFrame`: 2 to 7, found two]
- `y = ...; return y == 0 && ... ? 0.0f : (float)atan2(y, ...)` keeps `y` in the coprocessor (`fcom`); `atan2f` in its place stores it first. [L: `Sprite_Danc::RunUpdate`]
- `float sum = x * x + y * y; return sqrtf(sum);` in a function in place gives `fstp dword` and `fld dword` before `fsqrt`. [L: the same]

## From `Import.cpp` (132)

- `break` out of a search, then `cmp i, n; jb` straight behind the loop and the failure below it, success last: all failures jump with `goto` into the body of `if (i >= n) { failed: ... return false; }`. Written as nested ifs the comparison goes behind the failure.
- `xor eax, eax; cmp; setne` where the exe has `mov al` or a jump: write `if (x) return false; return true;`, not `return !x;`. On its own such a function looks the same either way; taken into another place it does not.
- A local that keeps a slot of its own though its block is over: it was declared outside and handed to the inline helper by reference.
- `Max(0, x - 1)` gives `js`/`jl` with the place of the 0 first, `Max(x - n, 0)` gives `jg`. [P: in 164 and 187]
- `if (c) a = ..; else a = ..;` in place of `a = c ? .. : ..` decides which register holds the value. [P: `Sprite_Bowl::Eat`]
- `a + a` keeps `fadd st(0), st(0)`, while `* 2.0 / 60.0` is folded into one constant. [P: `Sprite_Cloc::DrawFace`]
- A virtual getter of the class itself is put in place in its destructor; where the exe calls it through the table, a function in place with a reference stands between. [P: `~Sprite_Cloc`, `~Sprite_Crpt`]
- A constant that the symbols of an object name before the tables of `Sprites.h` was defined before them: `c_Alpo_MinThrowSpeed`. [P: 172, 189]
- **One rect cut with another** (`XTRect::Isect(r)`, the twin of `Union(r)`) is not `Isect(a, b)` with `a` itself: the comparisons are the other way round. [P for the one argument, the body is guessed: `Sprite_Mist::RunUpdate`]
- `m_list.DeletePointers().m_size = 0;` costs the inliner less than `SetNull()` and is what `~Clot` has: with `SetNull` the destructor of the class above calls `SafeDeleteVector`. [P: 169]
- `double = float / 3.0f` gives a `float` constant that the listing shows with the full 1/3. [P: `Sprite_Danc::RunUpdate`]
- Registers one place further round after the first `GetStackDone()` of a function: 165, 170, 189, 193, 195. Cause: `Filmstrip::GetStackDone()` returns `m_stack->IsDone()`, one inline function more. [P]
- `p.Set(0, 0)` stores at its place in the order, `p.x = 0; p.y = 0;` is moved forward. [P: constructor of `Sprite_Danc`]
- A field given to the wrong class of several bases can show as nothing but one load out of place in the constructor; `compare_headers.py` names the class. [P: `m_state`, in `Sprite_Crpt` and not in `CFloatCarpet`]
- A rect with a stack place of its own, not shared with others, was declared at the start of the function or in an outer block. [P: `Sprite_Bask::Draw`; likely `Sprite_Crab::RunUpdate`, which has 2 bytes left]
- `a * b / c + Random() % 3 - 1`: `rand` is called first. [P: `DoJiggle`]
- `mov eax, [m_x]; cmp eax, zero` in place of `cmp [m_x], zero`: the field is read through an inline function that takes the sprite by reference. [P: `Sprite_Pres::Draw`, `Sprite_PCan::SetColor`]
- The address of the `Host` part is made for one store: `Host::SetOpen(EOpen)`, an inline of `Host`. [P: `Sprite_Cabn`, `Sprite_Danc`, `Sprite_Hole`, `Sprite_Pres`]
- y of a difference worked out before x: `Set(a.x - b.x, a.y - b.y)` in an inline function of its own, not `operator-`. [P: `Sprite_Bask::FixRects`]
- An XSmartPtr beside a plain pointer in `? :` makes a temporary; the exe has none where the source casts to `(AlpoSprite *)`. [P: `Sprite_PBru::Paint`]
- `XAbstractDraw &x = m_film` tests for 0, `m_film.GetBounds()` does not. [P: `Sprite_Pict`]
- A `bool` from an inline function that returns `bool` is tested twice (`test al, al; setne al; test al, al`) if the body says `!= 0`, once if it returns the `bool` itself. [P: `Sprite_Pres::FixRects`]

## The order of the thunks of several classes
In a file with two or more classes of several bases the groups of thunks (`??_E...@@WD...`) change places as whole groups, class by class. What was measured, with the source untouched but for lines put in at the end of `PetzCommon.h`:
- Any declaration turns it: 0 to 63 further `void f(int);`, `struct S;` or inline functions with a body, or further fields in one struct. Only what stands before the headers of the classes counts: 0 to 39 `struct S;` behind the last `#include` of 175 changed nothing. `BehaviorChromosome()` (130) is alike in this: declarations without a body turn it too if they stand in front of the headers or before the last one (`struct S;`: off with 1 to 28 more; `void f(int);`: off with 1 to 14 and 32 to 45), and nothing behind the last `#include` does, 0 to 63 `struct S;` or inline functions. Inline functions with a body in front: off with 1 to 9, 22 to 30 and 43 to 52. [P: 64 compilations each on 2027-01-01; the working notes say that only a body counts, which holds only behind the headers] Comments (up to 63 letters) and the length of one name change nothing. [P: 155, 175 and 192 for `void f(int);` and comments, 175 for the others]
- There is no period. Over 320 counts in 175 the original's order comes at 216; the best repeat is no better than chance allows, and a step of 16 agrees in 55 of 100, chance being 56. [P]
- The same count gives the same order every time. So nothing is random, and fixed paths do keep two checkouts of one source alike. They do not take the chance out of the next change of a header. [P]
- The order is there when the first half of the compiler (`c1xx.dll`) writes its table of names for the second; `c2.dll` only follows it. [P: files kept with `/Bkq`]
- What sets it inside `c1xx.dll` is **not found**. It hashes addresses in several tables, `(address >> 2) & 0xfff`; with each of these hashes made constant in a throwaway copy, and with all of them, the order turned just as before, so it is not them. [P] One sort by address (`qsort`, at 0x1042d1f5) is left; the compiler fails without it, so it could be neither shown nor excluded. That an address decides is likely, from what turns it, and no more than that. [G]
- So a source that gives the original's order at one count gives another at the next. The order is no evidence for or against a source, and no change of a source should be made for its sake.

## From `StatesBasic.cpp` (86)
- The short form of `GetAlpoList` (`Oberon.h`) hands the result straight back: with `int n` for it in between, `> 0` behind it is compared with the register that holds zero, in the exe with `test eax, eax` (`StateExitPetDoor`). But one local variable stands in it, and not for the host: without one `CharacterSprite::GetOtherPetSprites` is lost, with the host in one `MyGet1AlpoByAdj`. Of about 20 forms only those with a local for the Match or the flags suit all three. [P that, F which]
- `int i = Rand(list.GetSize()); toy = list[i];` and `toy = list[Rand(list.GetSize())]` address the list differently. [P, `StateLookAroundAtToys`]
- A width written out (`r.right - r.left`) and one by a function in place load in another order; `if (x != true) A(y); else A(1);` keeps the order of the branches. [P, `StateCatMoment`]
- `center += MakePoint(50, -20)` and `p.y += 5` before a call keep the point in memory and prevent that the ends of two branches are merged; the sum written in the argument merges them. [supported, `StatePreExitPetDoor`]
- A `bool` set in every branch and returned once stays in one register; several `return`s give `al`. [supported, `MustWait` in `StatePreExitPetDoor`]
- How many inline calls are missing behind a place can be measured: put `Abs(1);` (no code) there, 1 to 8 times, in a trial copy only, until the calls in front come out as in the exe. [P]
- `p->~T()` of a class without a written destructor is first a call of `??_G` with 0; only if something is left for the inliner it becomes `??1`. So `push 0; call ??_G` against `call ??1` is a question of the budget. [P: `LnzInfo::StreamIn`, 134]
- A small question asked through an inline function (`IsDoing(pet, 0x19b)` for `pet.m_action == 0x19b`) costs one more inline call, and turns the order of the blocks where `!= x` opens a long branch: the long part then stands far behind. Metascript went from 117 to 84 lines by it, Dropped from 279 to 255 (with the same missing calls). Look for it where a call is missing.
- `bool is = a && b && c; if (is) { is = false; ...` puts the body far behind, as in StateDropped; `is = false; if (a && b && c)` leaves it in line.
- An assignment to a smart pointer in its own inline function goes one level deeper and calls `Detach` sooner.

## From `MouseStates.cpp` (94)
- `p = a->GetDrawPoint(); SetDrawPoint(p);` needs one place on the stack for both results, `SetDrawPoint(a->GetDrawPoint())` needs two. [P, `DoMouseMightComeOut`]
- `!(m_target == GetMouseHole())` compares with the field in memory after the call; `m_target != GetMouseHole()` loads the field before it. [P, `DoGSMouseFlee`, `DoGSMouseExplore`]
- A double in a local before `_fround(d)` in a function in place leaves `fstp` to a local and two pushes, and makes room for it. [P, `IsMouseInDanger`]
- A rectangle set with left, right, top, bottom (not `Set`) decides which load comes first, as in `CollisionDetect`. [P]
- `g && g->m_2b` right behind a use of `g->m_30` is a sign of a function in place; written as one it gives the two inline calls missing in `DoMouseWaitInHole`. [supported]

## From `PlansTricks.cpp` (104)
- **The split between `pfvector::Append` and `AppendAllocate` is settled: 5 and 6 nodes, not 11 and 0.** Each pair was compiled over the 20 files it can touch (then all files): `FindChewToy`, `FindPlayToy`, `FindChildToy`, `FindRomanticToy`, `FindAttackableToy` need at most 5 in `Append`; `Clothing::AddTo` and `XLibraryListLarge::Append` need 11 or more in both together; `Match::ScreenList` with a list of its own needs at most 6 in `AppendAllocate`; `GetCatColor` is lost with 4 in `Append`. Only 5 and 6 satisfy all. [P for the numbers, with the rest of the header as it is] `m_size = m_size + 1;` for `m_size++;` gives the 6 by itself. [doubtful: both forms have the recorded 6 lines, with `m_size++` 16 functions are lost in several objects, but `FindRideableToy` matches with it] The 5 is that of `(void)(&item)`, a check that keeps its expression, as `VERIFY` of the MFC. [G] Two functions had been fitted to the old split: `ScreenList` from smart pointers to pointers (now `m_size` in its loops, as its sister has) and `GetPillowWeWereDroppedOn` (a helper that only fitted; taken out, the function is parked). `FindRideableToy` wants 2 to 4 in `AppendAllocate` and stays open.
- Costs measured in `Append` (`tools/inliner.py cost`; 39 without a check, and up to 40 a function is free): `((void)0);` 2, `this;` 3, `(void)this;` and `(void)&item;` 5, `m_size;` 6, `(void)m_size;` 8, `if (0) ;` 7, `if (0) 0;` 9, `PFVECTOR_CHECK` 11. `T *last`, `T &last` and `return last = item` cost the same; `n = n + 1` costs 6 more than `n++`. [P]
- Tried on top of that: `hold/getalpolist` and `hold/pfvector-setn` still lose one function each (`GrowSize` of the smart pointers, which object 115 makes; the copy constructor of `pfvector<MarkingGroup>`), so they do not hang on this split. [P]
- A screen held as `const XTRect<int, long> &screen = g_ShlGlobals->m_screen;` in a block of its own keeps its address in a register and costs no inline call; through a small function it costs one. `PlanNaughtyHideAllToys` wants the first, `PlanTrickSlideOnWall` the second. [P for the difference]
- `if (first || second) return first ? first : second;` is not the same as `return first ? first : second ? second : Find();`: the last call gets its own exit with the destructors. [P: `FindSweetKindToy`]
- The early exit that in the exe runs to the common end is a condition the other way round over the whole rest, with the assignment inside: `if (!use || !(toy = Get()) || ...) { ... } return toy;`. [P: both `GenericFind...ToyMatch`]
- `if (!Count(...))` gives `test eax, eax`; the result kept in a variable gives a comparison with the register that holds zero. [P: the same two]

## From `winmenu.cpp` (72)
- **The order of the cases of a `switch` counts where the blocks come out in the same places anyway**: registers in cases in front and the surviving copy of a shared end followed it. 17 lines of difference went to none. [P: 104 orders of `DoMenuWndProc`]
- `m_last += m_selected - m_first; m_first = m_selected;` gives two equal blocks that are joined; with a local variable for the difference they were not. [P]
- Three bytes copied in an odd order: a small inline function that returns the structure by value. [P: `GetIdealColor`]
## Small reads through a function, tried over whole files (`Goals`, `Plans`, `PlansTricks`, `StatesBasic`, `MouseStates`)
- One field at a time, every place of the file where it is read was sent through an inline function, about 130 fields. Nowhere did a function match by it, and it is not the way for the many that are parked. Three reads help without loss, a fourth only in its place: the screen as a whole (`GetScreen`; `PlanSSBringProp` has all calls right with it, `PlanDig` is lost by it), the ball (`GetTargetBall`), the tiredness of a pet in the hand, its action when it is given on (`StateLookAroundAtToys`). [P for the effect, G for the names]
- `const int &Get()` costs less than `int Get()`: the second has a temporary of its own. [P: `StateLookAroundAtToys` wants the first]
- A smart pointer given to a parameter that takes a pointer or a smart pointer by value: `f((AlpoSprite *)first)` and `f(XTSmartPtr<AlpoSprite *>(first))` call the same constructor, but the temporaries get other places on the stack. Four Filters want the first in `MatchAttitude`. [supported]
- `int mood = A(); mood += B();` and `int mood = A() + B();` are not the same for the inliner: `GoalFollowSprite` wants the second, most others the first. [supported]

## From `Sprite_Case.cpp` (146)

- A field of a parameter handed to a comparison behind a virtual call: `list[i]->GetAdjValue(2) == sprite.m_3670` compares with memory; read through a function in place, `== GetPlaceOf(sprite)`, it is loaded before the call. [P: `MoveAlpoInside` of `Sprite_Case` and of `Sprite_Cabn`, found apart]
- `fsqrt` behind the two `fstp` and not before them: the sum stands in a local, `double sum = x * x + y * y; return sqrt(sum);`. [P, the same two]
- A failure that stands at the end of the function in the exe, with `jne` back to the work before it: `if (best == -1) { ...; return false; } place: ...`, and a `goto place` from further up. A label inside the `if` that does the work gives another order. [P, the same two]
- `m_spots[i] = MakeRect(a, b, c, d)` computes in another order than `m_spots[i].Set(a, b, c, d)`. [P: `Sprite_Case::FixRects`, 48 to 4 lines]
- The number of source lines tells nothing about a local pointer used in the next line: `CloneCopy` has 37 with four such pointers and without them. [P]
## From `Wintrfce.cpp` (73)
- All four file dialogs set `OPENFILENAME` in the same order: filter, file, defExt, nMaxFile, title, initialDir, Flags. [P]
- `switch (answer) { case IDCANCEL: return; }` gives `sub eax, 2`, an `if` a comparison. The same with one case on `HIWORD(wParam)`. [P]
- An early `return` or the condition around the whole rest decides whether the destructor of a smart pointer given by value stands twice. [P: `DoLoadPictureDialog`]
- A point filled field by field and then assigned whole (`at.x = ...; at.y = ...; g->m_48c = at;`) differs from one built with its constructor. [P: `ProfilePickPet`, `ProfilePickGenerations`]
- `(i < 512) & (find != INVALID_HANDLE_VALUE)` with one `&`: `setl`, `setne`, `test`. [P: `EnableStartupShellLink`]
- A pointer that is a member and is read twice behind a test outside is a sign of a small member function. [supported: five places with `GetPictureHandle`]
## From `PetEvents.cpp` (85)

- **Measured, not in the source: something without code is missing in `~GoalToken` or what it takes apart.** Ten functions match if `~InteractionToken` holds a statement of 5 to 8 nodes without effect (`m_index;`, `if (0) ;`, `(void)m_index;`, `(void)&m_first;`, three `((void)0);`): `EventPaint`, `EventCamera`, `EventBackgroundChange`, `EventOverDisciplined`, `EventClothed`, `EventTreat`, `EventAphrodisiac`, `EventDisciplineToy`, `GoalStealToy::Execute`, `LearnAboutSprite`; `GoalInsanity` then wants `i = i + 1` for `i++`. [P for the effect] Three of them (`Clothed`, `Aphrodisiac`, `DisciplineToy`) take anything from 2 to 8. **Left out of the source:** all ten are one witness, a `GoalToken` taken apart last. Natural forms tried there, none gives the ten: the check of the game (`PFVECTOR_CHECK`, 11: two match, two are lost), one or two `((void)0);`, `return;`, an empty inline function, a call like `dprintf` (27 lost), a class round `m_index` with an empty destructor (60 lost), a base with an empty destructor (23 lost), a base without one (no effect), `~PlanVariablesType` written out (excluded, the compiler made it). The form measured is on `hold/token-verify`. **Second look at the chain of destructors (2027-01-01):** each of `~BehaviorToken`, `~PlanToken`, `~GoalToken` left to the compiler, in all seven mixtures, with and without the statement: no function gained anywhere, 23 to 52 lost; that all six are written out is proven, their records have a source line, which one made by the compiler has not. **For it speaks** an eleventh function, `CanGoToSleepAfterPetting` (140), which matches with the statement and was not known when it was found. So that something of this cost is missing is likely by functions of four objects; what it is, is open, and no form of it is supported. Not tried: a member of `PlanToken` or `GoalToken` with a destructor of its own, `~XTSmartPtr` written otherwise together with the 11 of `Detach`. How it was found: small functions with a single `AddGoal(GoalToken(...))` all differ in the same way, whatever stands around it. Then it is the class, not the function.
- A budget of 1000 does not ask for the function's own cost: 14 statements more before the call change nothing in a small function.
- `i++` and `i = i + 1` on a field cost the inliner different amounts. [P: `GoalInsanity::Execute` takes `i++` with an empty `~InteractionToken`, the other on `hold/token-verify`]
- Stack places of temporaries: `switch` with the long case first gives each `GoalToken` a place of its own, `if (index == ...)` lets them share. [P: `EventAphrodisiac`]
- The numbers of the exception states follow the order of the **source**, the code may stand the other way round. Read them first when two branches are to be ordered. [P: `EventWateringCan`, `EventAphrodisiac`]
- `EmotionToken(8, 100, p, p)` with the smart pointer twice, not one of them cast: a cast leaves a call of `operator T`. [S: `EventPet`]
- A field may be read directly and through its function in one file: `GetDependentID()` in `EventLoudNoise`, the field in `EventPet`. [P, S]

## From `StatesJump.cpp` (91) and `CMouseTrap.cpp` (95)

- Two equal ends of code are merged only if they use the same variable. A local of an inline function is another variable for each place where it is put in, even on the same place of the stack. So a merged end around `ComputeJumpDownPoint(p)` shows one `p` of the caller, given by reference. [supported, `StateBeOnLedge::Execute`]
- `if (a) strcat(s, a); else strcat(s, "x");` gives one merged `strcat` with the register order of the exe; `a ? a : "x"` as its argument does not. [P: `CMouseTrap::Init`]
- `if (!PercentChance(...))`: read the jump, not the block that stands first. The dog's two ways down from a ledge were the wrong way round at first and differed in one `jge` against `jl`.
- A function for a field can lose what the field gives: `GoalManager::GetPet()` loses `EmotionFear`, `m_pet` read from outside matches. [P]
- `~InteractionToken`, forms tried on 2027-01-01 with the 14 witnesses of 85 and 98 (ten of them in reach of the trial): a bare `m_index;`, `(void)m_index;` and `(void)(this != 0);` give all ten, and `m_index >= 0;` too; every question that a programmer would write (`(void)(m_index >= 0)`, `!= -1`, `m_first != 0`, `if (m_index) { }`, `if (!m_index) return;`) is too dear and gives one and loses one or two; `do { } while (0);` is too cheap. The same statement in `~BehaviorToken` gives the ten but loses two; in `~PlanToken` and `~GoalToken` two at most. A store (`m_index = 0`) is excluded by the bytes of `~InteractionToken` itself. So the place is likely, the form still without support: left out.

## From `StatesLocomote.cpp` (92)
- `bool isHit = rect.DoesIsect(other); if (isHit)` makes the value first (`xor eax, eax` / `mov eax, 1`, `sete al`), the call inside the condition jumps at once. [P: `BumpAnyToys`]
- `if (rect.Contains(f()))` reads through the pointer that `f` gives back; with `XTPoint<int> ball = f();` before it both values are loaded first. The same for a point that is handed on (`SetDrawPoint(ball)`), where it also decides the places of the temporaries. [P: `CheckForBlendAlign`; in `StatePerformLocomote::Execute` four places]
- `*to = a ? b ? 1 : 2 : c ? f() : 3;` as one expression goes through eax in each branch; four assignments, or two with `?:`, do not. [P: `ComputeCatchToyStuff`]
- A `switch` with every number as a case of its own, those with the value of `default` too, gets a table of addresses; with the few that differ it gets a table of bytes and a second one. [P: `GetNumFramesInJumpOrSkid`]
- `way -= place;` on a copy made before the question, and `here.x += way.x * -3;` for each field: `here - place` and `here + way * -3` need other registers. [P: `StateNewbornCrawl::Execute`]
- A flag set to `false` far from the other flags may take a register that the original gives to another flag. Where its declaration stands is worth a try before anything else: 143 different lines to 49 in `StatePerformLocomote::Execute` (8,190 bytes).
- `if (!x) a; else b;` puts other blocks in line than `if (x) b; else a;`. [the same function]
- One accessor more (`GetID()`) **behind** a temporary `GoalToken` decides how its destructor is taken apart. To find the number: empty calls behind it, in a trial copy.
- `Execute` of `StateSleepWalk` and `StateLocomote` have the riddle of the `Filter`s too; both have a frame for exceptions.

## From the states of 76, 78, 79, 81, 82 and 83
- Temporaries share a place on the stack only with others of the same kind of life: if the frame is 8 bytes too large, bind the returned point first (`const XTPoint<int> &there = f();`) and pass it then. [P: `StateSniffer`, `StateMounter`, `StatePickUpSprite`]
- Two sides of a comparison are not worked out in the order of the source when both are calls: `a(x) != a(y)` calls y first in an `if`, x first when the result goes into a `bool`. Try both orders before anything else. [P: `StateCarryPetDock`]
- `cmp eax, ecx` / `jg` or `cmp ecx, eax` / `jl` tells which side of `<=` a value stood on. [P: `StateEatDrinkFromBowl`]
- `sete al`, `cmp al, bl` in place of one `jne`: the `bool` is a variable and is asked twice (`if (isFull && ...) ... if (!isFull && ...)`); the second question leaves no code. [P: the same]
- Zero kept in ebx or ebp depends on how often zero is used in the whole function; a wrong form far away changes it everywhere. So look first for lines that differ for another reason. [P: the same, 47 lines gone by one comparison]
- Equal ends of branches (`SetPlanStepStatus(4); return;`) are put together by the compiler, in the place of the last one. No `goto` is needed for them. [P: `StateContactee`]
- `rect = f(); rect.DoesIsect(screen)` with a copy reads all four values first; on the returned rectangle itself it reads them one by one. [P: the same]
- A rectangle around two others is `rect.Union(a, b)`, the twin of `Isect(a, b)`: both parameters by reference, `b` worked out first. [P: `StateCatFightee`]
- `x += a.x; y += a.y;` apart and `p += a` differ in registers: the first reaches y through the object, the second through the point. [P: one place in `StateBounceDock`]
- `SetProcessing(true)` as an inline function gave eax for ecx in four functions: the field was written directly. So a small inline function that is only guessed is a suspect when one register is wrong. [P: `StateDroppedOntoLedge`, `ForcePetInBasket`]
- `rect.Shrink(20, 0)` against two lines: one inline call more or less decides at the end of a large function whether `~XDLink` stands in place. [P: `MeetFoodFinickinessRequirement`]

- `LooksChromosome()` (parked before: two instructions the other way round) began to match when `Ledge::AddInterested` came into `Ledge.h`, and `BehaviorChromosome()` stopped with the same change. So it may hang on the number of inline functions as well. The merge of `main` the same evening (new objects, other headers changed) turned both back. Since 2027-01-01 it is in `config/names.csv`: with its source as it stands it matches with 9, 10 and 31 further inline functions of 0 to 31, and with no number of names. `GoalRunAwayFromSprite::Filter` turns with them too. [P]

- Habits of the door states (object 86), each shown by a match [P: `StatePreExitPetDoor`, `StateExitPetDoor`, `StateEnterPetDoor`]:
  - A point moved with `here.x += a.x - b.x; here.y += a.y - b.y;` frees the register of the first difference before the second is read; `here += a - b` works out both differences first. One register in `StateExitPetDoor` hung on that after about 400 other forms.
  - A flag of another object read long before it is used (`mov al, [door+...]` in front of the first `if`) is a local `bool`, here `isLocked`. Written out in the condition it is read there.
  - A field read from the object each time (`door->GetHole()`) and a local reference to it give other orders of the loads in `GetCenter()`.
  - A variable set from a call and compared at once is a second local: `found = f(); baby = found; if (g() != found)`. With one variable it stayed in memory and every register behind it was another.
  - `p.y += 20;` inside the branches instead of `p.y + 20` in the arguments: 94 to 32 lines.
  - `_deallocate` called where the exe calls `_destruct` and `SafeDeleteVector`: the code stands one inline function too deep; the guessed function around it goes.
  - `and ecx, 0xff` behind a `setl cl`: a `bool` made `int` for an argument. `setge al; test al, al`: a `bool` variable. [L: `StateGimmeSpace`]

- `double d = sqrt(...); return _fround(d);` in the inline `Distance()` leaves `fstp qword ptr [esp+n]` and two pushes where `_fround` is called; with the root as the argument it is `sub esp, 8; fstp [esp]`. The stack is 8 bytes larger with it. [P: `MouseStates.cpp`; L: `StateDropped`, 269 to 71 lines]
- `while (true) { n++; if (n >= size || list[n]) break; }` costs the inliner something else than `do n++; while (n < size && !list[n]);`, with the same code for the loop: a constructor far behind it is in place only with the first. Try the forms of a loop before adding an accessor. [L: `StateLookAroundAtToys`, two guessed accessors less]

- A small function that takes its argument by reference reads it from memory again at the next use, and one that takes it by value keeps it in a register: `mov eax,[m]; neg eax; cmp; mov eax,[m]` against `mov ecx, eax; neg ecx`. `Abs(const int &)` is so; no function was lost with it. In the same way `IsApart(pet, pet.m_other)` with the smart pointer by reference reads the pointer before the first of two calls. [P: `StateSpinOnAFoot`, `PlanTrickPerformLeftOrRight`; `StateBounceDock`]
- A `jmp` to the next instruction between assignments: the values are chosen one by one with `flag ? a : b` on one local flag. [P, all but one place on the stack: `IsLocomotionTargetReached`]

## Macros without code: what hangs on each

Each was made to expand to nothing, alone, in copies, and all files compiled (`functions` counts those made by the compiler too, each once; against 7,061 matched; 2027-01-01). Names, conditions and what is called are guessed in all of them.

| macro | expands to | stop matching | begin to | reason to believe it | against it, or as good an explanation | verdict |
|---|---|---|---|---|---|---|
| `PFVECTOR_CHECK` | `if (0 && !(c)) DebugBreak()`, 11 nodes | 206 in 50 objects | 4 | the same cost is asked for in eight functions of the class by callers that have nothing to do with each other; the true, empty `_invalidateIfDEBUG` proves that the class had code for debugging only. `Insert` (`AlpoSprite.cpp`, `VoicePhrase.cpp`) and `XRegion::Clear` use it as well, each asked for by functions of two or more objects | `if (0) f();` fits too: the form is open, the cost not | keep |
| `XDLINK_CHECK` | the same, 11 nodes | 17 in 12 objects | 0 | fixed from both sides (90 or 91) by independent functions; the habit of `PFVECTOR_CHECK` | a longer true form of `Detach` with the same code; none found | keep |
| `RAMP_CHECK` | `if (0 && !(c)) abort()`, 11 nodes, twice in each of two functions | 3 in 3 objects | 0 | about 20 nodes are measured, that is two checks of the known kind; that the function is not tiny is proven by its calls in four objects | few witnesses; why `abort` and not `DebugBreak` is not measured | keep |
| `PFVECTOR_ASSERT` | `((void)0)`, 2 nodes | 17 in 12 objects | 0 | `assert` of the C library gives exactly this in a release; asked for at four places of the class | an accessor or local of 2 to 4 nodes in `Copy`, `SetN`, `Allocate` would do as well; the two in `pfvector_unsafe` have two witnesses only | keep, the places are doubtful |
| `PFVECTOR_VERIFY` | `(void)(e)`, 5 nodes, only in `Append` | 63 in 27 objects | 3 | that `Append` and `AppendAllocate` together hold 11 or more is asked for by independent functions | that just 5 of them stand in `Append` is asked for by five functions of object 104 of one pattern and by `GetCatColor`; no second place of the habit; a plain statement of this cost explains it as well | doubtful |
| `PROP_ASSERT` | `if (!(c)) do { } while (0)` | 1 in 1 object | 0 | not a matter of cost: three empty loops stand in the exe, so something in them vanished | does not meet the term of two objects; the form is open | keep, as evidence in the code |
| `TOKEN_ASSERT` | `((void)0)`, 2 nodes, three times in `~InteractionToken` | 14 in 5 objects | 0 (on another day `GoalRunAround::Filter`, which hangs on the number of inline functions) | sharp from both sides over the whole program: two win 3, three win 14, four win the same 14 and lose six; `assert` of the C library leaves this; the same form as `PFVECTOR_ASSERT`; `CanGoToSleepAfterPetting` and the three of `PetEmotions.cpp` came by it unasked | any one statement of 6 nodes does as well, and nearly all witnesses are of one pattern (a token taken apart); four other functions had to be written another way for it, each in one ordinary form that matches without it too, so they speak neither for nor against | in since 2027-01-02 |

Not macros, but of the same kind: the empty `_invalidateIfDEBUG` (without its three calls 104 in 31 objects stop) and the empty `cprintf` and `dprintf` (122 in 44). Their names and empty bodies stand in the exe. [P]

The number of source lines decides for none of them: a check that leaves no code leaves no line either (the recorded numbers are the same with and without, measured). So it is no argument for or against.

## From the dialogs of `Wintrfce.cpp` (object 73)
- All functions that need exception parts called, all others in place, in a function without an exception part: then no object in it has a destructor to run. One temporary too many (`cond ? find(x) : *p` with two types makes a copy) brings the exception part, and with it constructor, `_construct` and `find` come out differently. [P: `PetProfileDlgProc`; why the compiler does so is not known]
- `i < GetSize()` and `i < m_size` in a small function in place can give its callers other registers, while the function itself matches with both. [P: `AllCommentInfo::exists` in `PetProfileDlgProc`]
- An element used twice that gives `lea esi, [i*4]`, `add`, `mov` the first time: a reference to the element was taken (`CommentInfo *&item = list[i];`). [P: `PetProfileDlgProc`]
- A flag read as `mov`, `shr 3`, `test cl, 1`: `(bool)((flags >> 3) & 1)`; without the `bool` it is `test byte, 8`. [P: the same]
- A local declared one statement later changes when the values of the statement before are stored. [P: `right` in `DrawPetzGrid`]
- Cases of a `switch` with a jump table stand in the order of the source, those found by comparing do not. The numbers of the exception states give the order of cases with `new`. Which of two equal ends of cases are put together also depends on the registers and so on loops far before them. [P: `TravelDiaryDlgProc`]
- In a comparison the order of the two loads shows that one side is an inline function. [P: `GetWidth()` in `CreateSplashScreen`]
- All locals of a dialog procedure stood at the level of the function: nothing shares a place on the stack between cases. [P: `PrefsDlgProc`, `BirthDlgProc`, `TreeWndProc`, `PetProfileDlgProc`]
- **Data**: the order of an object's own symbols in the symbol table is the order of declaration backwards, and shows what stood in which header, before or behind another. Variables with `= 0` or `= ""` stand in `.bss` in the order of the source, those without a value come before them in an order that the source does not decide. [P: 173 functions and all data of object 73]

## From the small Behavior files, third part (objects 112, 113, 90, 89)
- Two temporaries of a class with a destructor share a place on the stack or not by what follows the `switch` case: with `return` in the case each had its own, with `done = true; break;` the last one and the one after the `switch` share it. [P: `HandleCatnipped`; all three cases need the flag]
- `if (!a) b = c; else b = true;` and `b = a ? true : c;` give `mov cl, 1` first; `a || c` gives a jump over `xor cl, cl`. [P: `isClose` in `HandleCaseZSort`]
- A choice from a number (`== 2`, `== 1`, otherwise by a test) that ends in two calls of the same function with other arguments: written into a `bool` by three branches, the jumps of the known ones go straight to their call. [P: the same]
- `n = Rand(100) + 30; flag = false;`: the store of the flag stands between the steps of the division. Written before, it stands before `rand`. [P: `HandleBlinking`]
- `cond ? true : false` in a `return` of a comparison leaves out the detour through `ecx` in some functions (`IFeelFinickyAbout`). [P; why not in all is not known]
- A getter in place, or a local, for one side of `m_x == VirtualCall()` loads that side before the call. [P: `HandleUserTugging`]
## From `DrawNextNode` (73), `Obj097.cpp` and `Obj075.cpp`
- `local * s_global` loads the global first; `(expression) * s_global` with the expression written out twice gives `imul reg, [global]`. [P: `DrawNextNode`]
- Several fields of one object all in registers before a call is made: they come through functions in place. [likely: `DrawNextNode`]
- A cheap function that is called beside an equal one in place: a small function stands round the called one. [P: `pfvector_unsafe<int>::Remove` in `AssociationMatrix::Cleanup`]
- A temporary handed straight to an inline function, or a named local first: this decides base and index in `lea`. [P: `GetAssociation(sprite)`] In the same way `int x = f(); return g(y, x);` and `return g(y, f());` give other registers. [P: `MatchAttitude(sprite)`]
- `|x|` of a `double`: a function in place `x < 0 ? -x : x` keeps it on the floating-point stack (`fcom`, `fchs`), a local with an `if` stores it first. [P: `PotatoBug2`]
- A field set through a function in place, for a plain assignment: the calls before it have less to share, and the registers after it change. An empty function gives the first and not the second, so the two can be told apart. [P: `DoBirthDialog`, `DoOnHisOwnPetDialog`]
- `xor edx, edx; test bl, bl; setne dl; add edx, 186`: `b ? 187 : 186`. `186 + b` gives `xor cx, cx; mov cl, bl; and ecx, 0xffff`. [P: `DoOnHisOwnPetDialog`]
- `test al, al` turned into a number that waits over a call (`sete bl`, later `neg`, `sbb`): the answer was kept in a `bool` before the other side was asked. [P: `TryToTargetAnEdge6`, edge 5]
- `catch (T)` and `catch (...)` give the same code; only the exception table tells them apart (the type in the entry of the handler is 0 for `...`). [P: `PetzApp::DoDrawFrame`]
- A large function that the original has in place, though ours calls it: a rarely used branch of it can be a function of its own, which costs the outer one only a call. [L: `GetClientRectGlobal`]
- Many `return 0` in a `switch`: blocks in front of the surviving copy get copies of their own, blocks behind it jump back to it. So the place of that copy tells which cases stand last in the source. [L: `PetzApp::DoWndProc`, 1,071 to 967 instructions by moving the cases of the mouse to the end]

**Variables that are never used still cost the inliner** (Filters of object 99, 2027-01-01). Counts and sums that stay 0 or constant leave no code,
but their declarations and the formula over them add to the function's own cost, and so decide which later calls stand in place. If many
sister functions all lack own cost, look for what they begin and end with in common before tuning each. See the working notes.

**Smart pointers and the Filters of object 99** (2027-01-01; measured in the working notes)
- `XTSmartPtr` has an `operator!=`: write `a != b`, never `!(a == b)`. Where the two pointers are of different types the left one is read first. [supported: eight places in three files]
- `a = b` between two smart pointers gives back the value (`T`), not a reference to the pointer. So `a = b = c` in a chain is its own form: where the original stores one pointer twice from the same register, try the chain before two statements. [supported: `ChaseSprite`, `SleepWalk` and `RunAwayFromSprite::Execute`]
- A Filter ends in three statements: `score = ...; score += bonus; return (int)(score * factor);`. In two statements 2 to 4 nodes are missing and later calls change between called and in place. [supported: 31 Filters allow just that]
- A wrong constant, a turned `if` or a wrong test hides behind "registers only" in a parked row. Read the `NUMBER`, `UNSURE` and `TURNED` lines of `jumps.py` before tuning anything: where the source is wrong, tuning is wasted. [P: `GoalReactToYesNo::Execute` matched by one constant]
- `good()` of a stream is `state == 0`, `fail()` is `state & 6`: `test byte ptr [..], 6` in the original is `fail()`. [P: the code of `SaveAPet`]
**A `delete` written out costs more than `SafeDelete`** (`Clothing::LoadClothingSpec`, 2027-01-01). `if (p) { delete p; p = 0; }` gives the same
code as `SafeDelete(p)`, but its nodes count as the function's own. Where our function is put in place at a call and the original's is not, and it
ends with `SafeDelete`, try this first. [P for this function: with `SafeDelete` its own cost is below 174 and the caller does not match.]

**Two loops with one counter, two places on the stack** (`FlatClothingInfo::DoPutOn`). If all places on the stack are there but in another order, try one
`int j;` for several inner loops instead of one in each: the order of the places follows that of the variables. [L]

**`while ((line = cache.GetNextLine()) != 0)` is not the same as the `for` with two calls**: the code is, the count of the calls still to come is
not. The constructor of `Clothing` came from 109 differing lines to 29 with it, and four functions of templates with it. [P]

**Setters count** (`SetControlSprite`, `EndControlSprite`, 2027-01-01). Where several smart pointers are set one after another and the wrong one is
called, try a small function for each field, the plain numbers between them too: both functions matched at once when `m_3300`, `m_3310` and `m_3314`
were set through functions. Every call still to come takes its share of the budget, also one that only stores a number. [L]

**The element each time, not a reference to it** (`LoadDownloadedScripts`, `LoadScripts`). When the index lies in memory and the address of the element
in a register worked out with `lea`, write `actions[i].m_00` and `= actions[i]` everywhere. With `const ActionInfo &action = actions[i];` the
register of the address and that of the number were exchanged, and some 350 other forms did not change that. In the same two functions one
`int i;` at the top for all loops gave the places on the stack. [P]

**A function without a differing line that still "differs"**: read the line `exception table`. A zero where the original has an address means
`catch (ErrorType)` and not `catch (...)`. `tools/jumps.py` says it as `CATCH` since then; `tools/slots.py` does not see it. [P: `LoadDownloadedScripts`]

**Plans of object 101** (2027-01-01). Unlike the Filters of 99 they have no beginning or end in common that is missing; each had its own cause.
- A point is named, turned in place and then given on: `XTPoint<int> nose = ...; nose = pet.ProjectPointGivenRotation(nose, ...); ball->SetDrawPoint(nose);`. A temporary handed straight on puts the places on the stack in another order. [P: `GetFaceToFace`, `Mothering`, `GivingGifts`]
- Two tests with the same answer as two `if`s, each with its own way out, not `||`. [P: `SSBringProp`, `LureMouse`]
- A plain local for an answer that is tested once (`bool isChrz = ...; if (isChrz)`) adds own cost and no code. Only the cost speaks for it. [L: `PickUpSprite`]
- `GetScreen().DoesIsect(r)` and `g_ShlGlobals->m_screen.DoesIsect(r)` give the same code but another number of calls. Measure each place by itself. [P: `GoToSprite`, `SwitchSprite`, `SSBringProp`]
- A function can hang on the first function of its file: `Lonely` matches only with a few more nodes in `PlanActNeglected`. [P, measured with empty statements; the real form is not found]

**`same` was not enough** (`PlanPlayFetch`, `LureMouse`, `ToySprite3D::RunUpdate`, `RunUpdateTugging`, 2027-01-01). Four functions were parked as working though one way of a
test led elsewhere: to the same call with another constant, or to fewer calls. `jumps.py` paired the questions and found them equal. Since then it
follows each pair of jumps that stand for each other and compares the calls behind them (`WAY`). Most hits come from bodies in place, from shared ends and from
repeated blocks that were paired one off; so read both listings at the two addresses.
- Two fields set to zero one after the other may be one point with `Set(0, 0)`. Behind a store through the reference of an inline function the compiler reads fields back from memory that it kept in hand before. So `m_3be8` and `m_3bf0` of `AlpoSprite` are one `XTPoint<double>`. [P: `SetVelocity(double, double)` matches, the constructor came from some 20 lines to 8; no other function changed]
- **Neighbouring numbers that might be one point, looked for on 2027-01-02** (239 pairs in the headers, those read or written together in a parked function). None of the others is supported: `m_2dcc`/`m_2dd0` of `ScriptSprite` are read and stored one by one in the exe; columns and rows, column width and row height of the cabinets are used each for itself. In both `FixRects` (`Sprite_Case`, `Sprite_Cabn`) the offset is worked out y first; a difference written so takes one line of three away in `Sprite_Case` and makes `Sprite_Cabn` worse, so it is not in. `operator-` of `XTPoint` is x first: proven, it has a record; y first loses 18 functions.
- **Types of local lists, measured on 2027-01-02** for the 47 parked functions that have one: `pfvector_unsafe` for `pfvector` gives the code of `GetDoor`, `Sprite_Brus::RunUpdate` and `IsSpriteBeingHeldByAPetOrMouse1` to the last byte, but their exception parts name `~pfvector`, so it is **excluded**. What is missing is as much as its constructor, destructor and `operator[]` cost besides. Also nearer with it, and not looked at further: `GetIconList` of `Sprite_Adpt` (38 to 10 lines), `DoRestorePetColor` (69 to 31, the pets), `CountHoardedObjects` (76 to 42), `GetPillowWeWereDroppedOn` (24 to 9). Before such a type is believed, read what the exception part calls.
- **A count declared first and set in the condition, `int n; if ((n = f()) > 0)`, costs the inliner something else than `int n = f(); if (n > 0)`**, with the same code otherwise. `MouseSprite::GetNextCuriosity` (2,492 bytes) matches with it in all four blocks (98 lines before) [P: the function matches]. Tried in the 51 other parked functions with such a place: no change in 41 of them, one to four lines nearer in two (`GoalLureMouse::Filter`, `GenerateNewGoal`), further off in the rest, so it is no general rule.
- **`BehaviorChromosome()` and `LooksChromosome()` hang on the inline functions of the classes in `Genome.h` and on the order of these classes** (measured on 2027-01-02 with 0 to 31 inline functions in front of `Genome.cpp`) [P: trials]. As the header stands they have no number in common (Behavior with 5 to 16 and 26 to 31, Looks with 17 and 18), so something there is not as in the original.
  - **The order of the classes is not it.** With Sprite, Looks, Behavior (and two more orders with Looks before Behavior) both match, but then `Clone` of Looks stands before `Clone` of Behavior in the object, and in the exe it is the other way round. So Behavior stands before Looks [P: all six orders compiled, 90 functions compared]; where Sprite stands is not shown. Vtables and RTTI come out alike with all six.
  - **Further inline functions give common numbers and keep the order of the exe:** one in each of the three classes: 3 to 15 and 25 to 31 (as `operator[]`: 3 to 14 and 24 to 31), one in Sprite and one in Behavior, two in Sprite, two or three in Behavior: about the same; two in each: 0 to 10 and 21 to 31. So one or two inline functions are probably missing in front of `Clone` of Behavior; there is no trace of which, and none is in the source.
  - None in common: one in Sprite, one or two in Looks, one in Behavior and one in Looks; further functions without a body; an accessor in `Chromosome` or in `Genome`; `Clone` of Sprite without a body in the class.
  - Nothing tried in `Genome.cpp` itself moves the numbers: 22 and 25 as numbers, constants, an enum or macros, placed in front or at the classes; `m_center`, `m_11` and `m_isStates` of `Allele()` written in other ways. `m_range` in the list of `Allele()`, or everything in its body, loses about ten functions.
- **`BehaviorChromosome()` and `LooksChromosome()` hang on the order of their classes in `Genome.h` and on the inline functions in them** (measured on 2027-01-02 with 0 to 31 inline functions in front of `Genome.cpp`) [P: trials]. As the header stands they have no number in common (Behavior with 5 to 16 and 26 to 31, Looks with 17 and 18). Both match in one compilation with:
  - the classes in the order Sprite, Looks, Behavior: 0 to 3 and 19 to 25, so also as the tree stands now; over all files nothing is lost [which order the original had is not known]
  - the order Looks, Sprite, Behavior: 0 to 10 and 19 to 31; Looks, Behavior, Sprite: 4 to 10 and 26 to 31
  - one more inline function in each of the three classes: 3 to 15 and 25 to 31 (with an `operator[]`: 3 to 14 and 24 to 31; two of them in each: 0 to 10 and 21 to 31)
  - none in common: the orders Behavior, Sprite, Looks and Behavior, Looks, Sprite; further functions without a body; an accessor in `Chromosome` or in `Genome`; `Clone` of Sprite without a body in the class.
  - Nothing in `Genome.cpp` itself moves the numbers: 22 and 25 as numbers, constants, an enum or macros, placed in front or at the classes; `m_center`, `m_11` and `m_isStates` of `Allele()` written in other ways. `m_range` in the list of `Allele()`, or everything in its body, loses ten functions.

**Four functions of the pets' files by three small observations** (`PetzInfo.cpp`, `Sprite_Case.cpp`, `Sprite_Adpt.cpp`, 2027-01-02).
- An argument that the exe loads before the first `push` of the `dynamic_cast` around the call belongs to a small function: `NewPet(name, count)`, as `NewToy` in `Host.cpp`. The same with a pointer that is loaded before the temporary smart pointer made of it: `Append(XTSmartPtr<PetzInfo *>(GetPetzInfo(pet)))`. [P that there is a function, its name guessed: `FixUpVersionIIPetz`, `LoadPetz`, `RunAdoptCertificate`]
- A store through a pointer field that takes another scratch register than ours was a setter: `m_5bba4->SetFemale(...)`, `SetAdopted(...)` of `AncestryInfo`. [P: the first two functions]
- An early `return` has an end of its own in the exe and not in ours: then look at the **end** of the function. In `CheckForValidV3Pet` what `FindLoadInfo` finds stands in a local (`found`); tested at once, both ends are one. It was the missing source line, too. [P]
- `catch (ErrorType error)` lies beside the data of a dialog and not in its place: the data is declared at the top of the function, as in `Import.cpp`. [P: `LoadPetz`]
- A bit tested as `shr 3; test 1` comes from a small function returning `bool`; `test ah, 2; xor eax, 0x200` from the flags in a local. [P: `RunAdoptCertificate`]
- A macro that is used forty times counts, but the amount alone proves nothing: with `READ` as `do { ... } while (0)` all calls but two of `PetzInfo::StreamIn` are as in the exe, and the same form in `Obj097.cpp` loses two matched functions. [Refuted as a form for the whole game]

**Too much own cost looks like too little** (`InitPetSprite`, 2027-01-02).
- A call that is in place in ours and a call in the exe does not always mean that small calls are missing. In `InitPetSprite` 13 to 24 statements *more* seemed to be needed; taking *away* almost any one plain line gave the same call, and with it the register of 0 and of `kind`. The cause was `m_hand.x = 0; m_hand.y = 0;` for `m_hand.Set(0, 0);`: 571 lines of difference fell to 135. So measure both ways: a trial copy without one plain line is the quickest test. [P: that it was too much; L: `Set`]
- A survey of the parked functions in this way (eight trials each) found few of this kind: removing a line helps mostly where the line itself holds the wrong call.
- `m_3ccc`-like scratch registers that are one step off while the code is the same: a load that the optimizer has taken away again counts in the rotation. `m_place.top + Height(m_place)` becomes one load of `bottom`, but the next scratch register is another than with `m_place.bottom`. [P]
- An argument computed before the object it is given to (`BIORHYTHM(2).Increment(400 / ...)`): the exe has it in a local first. [L]
- `PetzInternals::Init` lacks one small call behind `m_0048`, and any one will do: 17 of 41 forms match, with setters for 15 different fields. So none is in the source. The number of inline functions in the headers brought back four others meanwhile. [P: that the amount decides]
- A macro that is used forty times counts: with `READ` as `do { ... } while (0)` all calls but two of `PetzInfo::StreamIn` are as in the exe; without it 74 to 120 nodes are missing. [L, by the amount; nothing else in the file changes, `StreamOut` matches both ways]

**Three functions by where a value is read** (`XBallz.cpp`, `XLibraryList.cpp`, 2027-01-02)
- **The constructor `pfvector(int)` asks for memory by the field, not by the parameter**: `m_data = _allocate(m_allocated);`, as the copy constructor. With the parameter the compiler keeps a 0 in a register that the exe writes three times as a number. [P: `XLibraryListLarge`, which needs nothing else, and `SetupBallzCache`] Cost: 68 before; the new form alone 66 (8 functions lost), with `new char[...]` written out 71 (12 lost), with a check of 11 nodes 77 (19 lost), with one `PFVECTOR_ASSERT` 68 again and nothing lost. [the check: L, by the amount; what it asks is guessed]
- **An argument that the exe reads only behind `operator new`** comes from a small function: `new BallFrameEx(GetBallCount() + 445)`; with the field itself, or a local, it is read before. [P: `SetupBallzCache`; the name is guessed]
- **A choice with a calculation in both branches may be one expression**: `a[i] += f < 50 ? p[i] - p[i] * f / 50 : q[i] - (100 - f) * q[i] / 50;`. The value stands in no local, though it is used twice. With a local, or `if`/`else`, the compiler makes a pointer for each array; so the exe has one offset for all three. [P: `SetFatness`]
**One variable instead of two in `_fround`, and what hung on it** (`XPoint.h`, 2027-01-02)
- **`_fround` declares `int i;` once, above both branches**, not one `int i` in each. The instructions of `_fround` are the same; the places on the stack around it differ. [P: four parked functions match with it alone, `PlanPlayFetch::Execute` and `StatePouncing::Execute` among them, which had 44 and over 60 forms tried in their own text; `DogzUpdateAlignmentList` goes from 13 lines to 2; 0 lost by it.] If a function differs only in places on the stack, look at the locals of the small functions it takes in before turning its own text.
- **An inline function of its own around `_fround`** shows where the original calls `_fround` and ours has it in place: `fstp` to a local and two pushes. `ScaleSize()` for the sizes and the offsets in `MorphAddedBallz` gives the exe's three calls and the fourth in place; `SetAfterTilt()` does it in the constructor of `XBallz`. [P for the layer, F for the names]
- **An array that is only ever read with `[i]` may be a plain array.** Each `[i]` of a `pfarray` is an inline call and takes its share of the budget. The constructor of `XBallz` matches only with two or three such calls fewer in front of `_fround`; `m_zOrder`, `m_zShade` and `m_depth`, three neighbours that no source line uses otherwise, are `int [512]`. [P for the number, L for the three]

**Object 176 (`Sprite_Fthr.cpp`) and its exception records** (2027-01-02)
- With `m_data = _allocate(m_allocated)` in `pfvector(int)` the object is incomplete by one reference in `.xdata$x`: a function info record (`20 05 93 19 ...`) lies where the original has the unwind map (`ff ff ff ff ...`). The two records are the same for two functions, and which of them is taken turns with the number of names, as in 133. With 1, 2, 3, 5, 8, 12, 20 or 33 further names in `PfVector.h` it is complete, only with none it is not. Nothing is wrong in its source; it needs no work of its own. [P]

**A class as a proof, not as the source** (`XDrawPort.cpp`, 2027-01-02).
- `XDrawClipCircle` starts two circles. Written with a small class whose constructor sets row, width, offset, colour and size, all 66 jumps, both calls of `getOffsetTable` and even the two stores that nobody reads are as in the exe; with plain locals, set by reference, by pointer or by return value (about 400 forms), they are not. Still the class is not the source: its fields keep places of their own (32 bytes of stack too much), and `XFillEmbossCircle` and `XFillNormalCircle`, which match, differ with it. It shows that the rest of the function is right, and was left out. [P that the class does not fit the others; what the original had is open]
- A number that is loaded, stored and never read comes from a value the compiler finds unused only late: a field of a local object. An unused local is dropped together with its load. [L]
- A `char` that `DrawPixel` keeps as `int` shows as `and ecx, 0xff` and a store before the loop; as `unsigned char` the three colours of `XDrawLine(LineRenderBlock *)` lie side by side in single bytes and the frame has the size of the original. [P: frame and places]
- `n / 2` computed twice from the same field: one of the two went through a local or an argument. Both from the field are computed once. [L: the clamp in the same function]

**How much a missing small call proves** (stage 11 of piece C, 2027-01-02).
- If a function lacks n small inline calls, count where they could stand and how many exactly will do. `PetzInternals::Init`: a setter for any one of 15 fields, so nothing is shown. `LoadAdoptedPets`: exactly two (one and three fail), only behind the last `Trim`, where one statement is left and names `VoiceRec::s_Self` exactly twice: `VoiceRec::self()` twice, a function that was there already. [L]
- A local that shares its place on the stack in ours and not in the exe is declared further out. The `LARGE_INTEGER` of `LoadAdoptedPets`: declared in the block of its use the frame is 4 bytes too small, at any of five places outside of the inner loop all bytes agree. [P]
- A search loop whose counter is used behind it: `GetSize()` in the loop and a second local for what is made of the found element, declared behind the counter, gave counter, offset and object their registers (`InitPetSprite`, 48 lines at once). Each of the two alone does nothing, which is why some 50 single trials had failed: cross the forms. [L]
- A virtual function of the base that does just what two lines do may have been called by its class: `XSprite::SetDrawRect(rect)` in `ClipToPlaypen`. [L]
- **The order of the compiler-made functions is no witness for the place of an inline function.** One to four unused members in `PetzInternals.h` give 9, 12, 6 and 9 functions out of place in object 139, and change up to five other objects; `NewPet`, the setters and `GetBottom` move it no more than that. Nor is it three more for each function: unrelated members in `PetSprite.h` give 12, 12 and 9 (9 as it stands), unrelated functions at the end of `AlpoSprite.h` 9 and 6. It is the number and nothing about the place, so the notice of `progress.py --against` on a worse order is no reason to move a function. [P]
## From the Executes of `Goals.cpp` and `AdjMatch` (99, 2027-01-02)
- **The exception states tell how a test came into an `AdjMatch`.** Made with `AdjMatch match(adj, test, value)` there is one state more after the `Append` inside the constructor; with `AdjMatch match(eMatchAll); match.Append(adj, test, value);` there is none. Count the states before looking at the inliner. [P: `GoalLureMouse::Filter`, and supported by `GoalSpraySprite::Filter`, 155 to 56 lines]
- `Match.h` is settled as far as it goes: twelve other forms (bases named or not, `m_match` set in fewer places, `Append` with references or a result, destructors written out) were measured over its thirteen files; each loses 1 to 45 functions, and none wins as many. [P]
- Where a `bool` gets its first value is seen in the byte stored on the stack: `onArea = false` after the calls and not before them took 30 lines off `GoalSleep::Execute`. [S]
- A number asked for before the loop of `FindPet` stands in registers before the test of the loop: a small function returned it as `short` (`GetMotherID`), a field in its place is loaded after the test. [S: `GoalSleep::Execute`, one line]
- `~InteractionToken` once more, over the whole program: three `((void)0);` win 14 functions, `GoalEmotional::Execute` a new one among them, and lose `HandleCatnipped`, `StateDroppedOntoLedge::Execute`, `GoalInsanity::Execute`, `MaybeAddPauseGoal`; one alone wins 3 and loses none of the files measured. Nothing in `~XTSmartPtr`, `~XDLink`, `~PlanToken`, `~GoalToken` does as much. Still no form with a reason: left out. [P for the effect]
## `TOKEN_ASSERT` in `~InteractionToken` (2027-01-02)
Whole program, number of `((void)0);` in `~InteractionToken`, against the source before (won / lost of those counted): one 3 / 0, two 3 / 3, three 14 / 5, four 14 / 7, five 2 / 9. With the four functions below in their new form: two 3 / 0, three 14 / 1, four 14 / 6. Spread out, one and two in `~InteractionToken` and `~BehaviorToken` win the same 14 and lose 11, two and one lose 9, one and one win 3 and lose 5. [P]
- The four lost at three all want 3 to 8 nodes more of their own, and each has one ordinary form that gives it: `HandleCatnipped` `int state = attitude.PickState(); switch (state)`, `StateDroppedOntoLedge::Execute` `target.y = target.y + 1000` (or two nested `if`s further down), `GoalInsanity::Execute` `token.m_3c = token.m_3c + 1`, `MaybeAddPauseGoal` its first condition as two nested `if`s. Each of these matches with and without the checks. [P for the effect, L for the forms]
- `GoalRunAround::Filter` turns with the number of inline functions: on the main of these measurements it was lost at three and matched with 15 to 21 further ones; with the next state of main it matches as it stands, so nothing is lost. [P]

**The number of source lines and what the inliner lacks** (objects 85, 99, 101, 2027-01-02)
- **Use the recorded number to choose between forms that make the same bytes, and only then look for the cost.** `EventCursor`: an `if`/`else` for the priority gives 40 lines as recorded (37 with `?:`) and the same code; only with it do two small calls and some own cost give the match. Before, the same additions had been tried on the wrong text. [S]
- For the Filters the number does not decide how the conditions stand. In 50 of them every way of joining the first conditions (up to 200 each) was built with each `return 0` on the line of its `if`: 42 can match, mostly in many ways and with different numbers of lines; 610 of 6,211 matched functions have another number than recorded. With `return 0` on its own line others fit. [P for the counts]
- No common cost is missing in the Filters: with 15 empty statements more in all 50 only 16 can match. `NewbornWriggle`, `SpraySprite`, `TugOnSprite` and `ChaseSprite` want 30 to 60 nodes of their own. [P]
- After `TOKEN_ASSERT` an old finding "n small calls missing" in a function with tokens has to be measured again: `EventPet` no longer matches with the two it wanted. `PlanMate`, `PlanClimbWall`, `PlanBattEyes`, `PlanLonely`, `PlanInsanity` and `PlanSuckleSprite` do not change with 0 to 31 further inline functions. [P]
- `PlanClimbWall::Execute`: 126 sets of empty cases give no jump table, a test without effect in case 1 or 5 does, and nothing shows such a test. [P]

**Lines that are missing and cost that is missing: not one price** (145 parked functions, 2027-01-02)

Measured with 0 to 45 statements without code at the start, 3 nodes each. Of the 61 with fewer source lines than recorded 24 do not change by any, 12 come nearer, 5 of these match. Of the 84 others 14 come nearer, 4 match. Lines and cost are missing together in few functions:

| function | object | lines missing | nodes missing | per line |
|---|--:|--:|--:|--:|
| `PetSprite::EventCursor` | 85 | 1 | 18 to 23 | 18 to 23 |
| `PetSprite::HandleSocialAwareness` | 108 | 4 | 36 to 92 | 9 to 23 |
| `CustomDictionary::ParseDictionaryConceptTokenFile` | 127 | 1 | 51 to 56 | 51 to 56 |
| `PlanBattEyes::Execute` | 101 | 2 | 81 to 165 or more | 40 to 83 |
| `PetzInfo::SaveAPet` | 142 | none (33 when it matches, 31 recorded) | 21 to 41 | |

No single price fits them: there is no evidence here for one switched-off check. `GetAllToys`, `HandleDisciplined`, `NewbornWriggle` and `SpraySprite` lack cost and have too many lines. `SaveAPet` shows that what is put in place changes the count: the table says 15 for it. [P]

**What a wrong number of lines has led to** (objects 6, 51, 62, 131, 2027-01-02)

- The whole body on one line in the class: `XSprite::SetHoldPoint`, 1. [P for the line, G for the form]
- Two statements where twelve stood, with a function for the second half: `XDrawPort::ColorDistance`, 4. [P for the number, G for the function]
- One function for what stood in eight calls: `XCopyBits` (74 for 68) and `XCopyBitsTransparent` (25 for 20) had nearly the same surplus; with one clipping function called twice they have 68 and 19. The same surplus in two functions of a file that share a helper is a good sign. [P for XCopyBits]
- For `Host::FixZFixes` the number did not help, the order of the cases and `return` for `break` did: 2, 3, 1, 0, each with `return`. Try `return` in a `switch` that ends a function. [P that it matches]

**What the source lines say about the plans** (object 101, 2027-01-02; table of all parked functions: `docs/source_lines.md`, made by `tools/work/lines.py`)
- Of the 95 matched `Execute` of `Plans.cpp`, 3 had the recorded number, 5 were within one line, the sum of differences was 566, and ours had more in all but three. Three places put on one line each give 39, 77 and 97: `SetupGoToStep(...); return;`, `HandleRewarded(...); PlanSuccess(); return;`, and the end from `if (token.m_step % 4 == 2)` to the last `PlanFailure()`. So the text stands now; it is the same code. [S]
- The first two grow with how often they stand in a function: with one, two and three records of the second the median surplus is 1, 2 and 3. The end stands once in nearly every plan, so the number shows that about three lines too many are in each, not which. [S]
- `PlanFailure(); return;` is not among them: on one line it makes the count no better. [S, 13 functions]
- No fourth place was found: 22 kinds of statement counted in each function explain none of the rest, which lies on both sides (24 within one line too few, 14 within one too many, 18 further off).
- **Macro or one line is open.** `PlansTricks.cpp` with the same three places unchanged: 2 of 9 right and 5 within one line (0 and 0 before); with the end alone 3 and 7. The second place does not show there, and the first leaves no record of its own. `Goals.cpp` uses none of the three and can say nothing. In favour of macros: the same author put `PlanFailure(); return;` on two lines.
- As macros, in trial copies: braces round the second or the end lose nothing, `do {} while (0)` round the end loses 23 functions; round the first, braces lose 17 and `do {} while (0)` 21, also with the braces of the `if` around it taken away. No form wins a parked plan. [P for the counts]

**The six long states of `StatesBasic.cpp`** (object 86, 2027-01-02, none matches)
- **A difference of two points with y first is a function of its own in a third object**: `Dropped` needs it twice, once for the same two points of the cursor as `RunClicks` (`PointOf`, `Between` in `AlpoSprite.cpp`; 42 to 20 lines). It writes `p.y` first: with `Set(x, y)` (`GetWay` in `Sprite_Bask.cpp` and `Sprite_Pres.cpp`) the cursor is right and the rectangle is not. **`operator-` itself has x first:** with y first 18 functions are lost over all files, `operator-` among them. [P that it is not `operator-`; S for the form; names guessed]
- A field read only behind the calculation of an argument: the argument was a local. [S: the digging angle in `Metascript`, as in the branch for filling up]
- `p.Set(0, 0)` for `p.x = p.y = 0` changes what the inliner has for the rest: two `_destruct` in place as in the exe. [S: `Metascript`, 115 to 53 with the angle]
- In `a != b` with two smart pointers made in place the right side is made first. The order of the two loads shows how it was written. [S: `Held`, 188 to 141]
- **A `WAY` of `jumps.py` was a wrong program once more**: `if (!p) p = f(); if (p && g())` against `if (!p) { p = f(); if (p && g()) }`. The compiler leads the first question past the second in both, only to another place. [P: `Metascript`, 0x453]
- **`_destruct` in place and `SafeDeleteVector` called, or the other way round, has no single cause in `PfVector.h`.** Measured over all files: `PFVECTOR_ASSERT` for the check in `_destruct` loses 152, two of them 149, the loop as `while` 312, the assert in `_deallocate` 31, in both 182. Each function has to be looked at for itself. [P for the counts]

## Small functions taken in place, `XSex.cpp` (object 59, 2027-01-02)
Five parked functions match and one goes from 189 lines to 2 by the same look at the small functions they take in place:
- **The index in a local.** `GetTraitLinez` with `int ancestor = m_traits[trait];` gives `MixTraits`; its last block could then be written plainly. 9 forms of that block had not helped. [P]
- **A value read back from the field just set**: `m_added[i].m_color = m_color[ball]` in `ChangeBallColor` gives `MixFurColors`, as `SetBallTextureAndColor` has it in its own text. [P]
- **Two fields of an element added in a member of the element** (`AddLookup::GetBall`, guessed name) changes a register for the rest of the function: `SetBallTextureAndColor`. [P; that it is a member is a guess]
- **Three zeros by `SetNull`** and not as three assignments in the function put the store behind them in its place (`FindMove` in `CheckForBaseOffset`). `SetNull` is a template now. [P]
- **The order of two locals decides the order of the loads even where both are only arguments**: first `head`, then `base` in `CheckForBaseOffset`. 230 forms had kept the order. [P]
- `CAPoint()` has to cost enough to be called in object 39 and has to store in order in object 59. Of 80 forms only those that name the offset once (reference or pointer) do both. [S]
- `a != f()` and `f() != a` are two things: the operand on the left stands on the left in `cmp`, if it is in a register. [S: `CheckForExtraOffset`, twice]
- `v = XTVector3<long, long>(p->x, p->y, p->z)` loads all three before it stores; `v = p->v` does not. [S: `CheckForExtraOffset`, with the other forms of it 121 to 61 lines]
- A local in `TakePercent` makes all four calls of `*=` and `/=` calls (61 to 20 lines), one in `GetHeadDifference` turns four loads (6 to 2). What the locals were is a guess. [S]
## Which order of x and y a function supports

- **y written first** (`PointOf(x, y)`, `Between(from, to)` over it): `AlpoSprite::RunClicks`, `StateDropped::Execute` (twice), and by its source `MouseSprite.cpp`, which has a `PointOf` of its own. **y worked out first, by `Set(a.x - b.x, a.y - b.y)`**: `Sprite_Bask::FixRects`, `Sprite_Pres`. **x first**: `operator-` itself (18 functions are lost otherwise). Whether the first two belong in `XPoint.h` is to be settled over all files at once.
- **No witness:** `RunClicks` of `Sprite_CClo`, one line off with each of them.

## Measured on 147, 152 and 56

- A reference to a member inside a small function taken in place can exchange two registers in the function around it. Measured, not in the source: `pfvector &second = m_18;` from the middle of `DualArray2D::SetSecondN` on gives `LoadScripts` its esi and edi; at the head of the function two others differ.
- If any small inline call, whichever it is, gives the same gain, it is no witness for the one tried. `ScriptSprite()` goes from 48 lines to 9 with `Set3310(-1)`, `SetTargetSprite(0)`, `SetHeft(6)` or another loop variable alike. Try several unrelated ones before believing one.
- One `i`, one `piece` and one `place`, declared at the top and used by all three loops, give base and index of `m_spots[i]` in both `Draw`: declared anew in each loop, they change places. [P: `Sprite_CClo::Draw`, `Sprite_TClo::Draw`]
- A table copied from a twin can have other numbers: `c_TClo_SpotOffs` is 7, 8, 10, 10, 10. All functions matched with the wrong one; only the line `data` of `check.py --all` showed it.
## Base or index: `[eax + edx]` or `[edx + eax]` (2027-01-02)

For a sum of a pointer and an offset the compiler sorts the two by a number it gives each; the greater one is the base, and with equal ones the offset is. That is a model that fits all measurements, not read from the compiler. Measured in small files and in the functions named:

- The spelling does nothing: `a[i]`, `*(a + i)`, `i[a]`, `.m_data[i]`, a reference to the element, int, short, unsigned, or `operator[]`. Nor do its locals, `GetSize()` with a local, or the loops in `_copy`, `_construct` and `_destruct` (measured over `ReallyLoadLinezFile`).
- Both read from the same object: the offset is the base. If the index was just written or computed in the same block and the list lies far down in the object, the data pointer is the base. The limit was at 0x1054 in `LookAroundAtToys`-like code, and from about 0x8000 on it turns again.
- With a reference to the inner object that holds the list (`PetzInternals &internals = pet.m_internals;`) the data pointer counts as simple and the offset is the base. `StateLookAroundAtToys::Execute` (86) matches by that.
- A name for the place from which is counted turns it: `start = p - 1; end = (BYTE *)start + size;` matches `CWave::UnpackRiff` (4), where `p + size - 4` in about 900 forms gave the other order. That size does count from there. References as parameters turn it too; not put in, nothing else speaks for them. [P that it matches; **doubtful** that the authors wrote it so] For it: the size counts from `WAVE`, and 41 source lines for 42 recorded. The text of Microsoft's sample (`DSParseWaveResource`) does not match in 16 forms, all variables declared at the top in its order: one variable for the length of file and piece, one for both types, or both, are 2 off like none; its two separate `if`s are 32 off.
- Parameters: the one declared first goes first. Locals: the one declared last. `this` always comes second.
- An offset kept over several blocks (the multiple in a loop, a common expression) has a number that runs on with all numbers, locals and temporaries of the whole function, also those behind it, and starts again at some point. So it turns in windows, and both outcomes stand in one matched function (`DoReturnPetDialog`).

So for the last kind a wrong order says: something else in this function is not as it was, perhaps far away, perhaps in an inline function. Names, types, unused locals and functions in front do nothing. How far away the window is, in new numbers (`w[12] = 1;`) put at the end of a trial copy: `InitPetSprite` 70 to 90, the two closets' `Draw` 60 to 140, `ReallyLoadLinezFile` about 20 to 34. A filler is for measuring only and never goes in.

**What brought `PopScript` nearer** (57, 2027-01-02; to 144 lines; with the invented `LookAt`, which the exe contradicts and which is out again, 21)
- **The same order of load and store, or the same field loaded again, in many places of a long function, is no matter of those places.** It changed in all of them at once when one small function had one local more. So with such a picture leave the places alone and go through the small functions that are called most often. [S: `Stack::GetNext()`, about 80 calls; `long element;`, a value in each branch, one `return`; nothing lost in the four other objects that use it]
- `element = m_elements[m_position]; m_position++;` and `element = m_elements[m_position++];` give the same instructions but another cost: with the first `XDLink::Detach` is called in exactly the four assignments where the exe calls it, and is in place in the later ones. Before, two invented functions around the assignment had been taken as shown by that. [S]
- **An invented small function can stand in for a wrong form elsewhere.** `Next(stack)` had been put in six places; with the right `GetNext()` the function is nearer without it. After each finding, take the older helpers of the function out again and measure. [P for the measure]
- A field that the exe loads before a call whose result is subtracted from it was a local: `int angle = ...m_angle;` (110 to 58 lines together with one other change). [S]
- `left + Random() % (right - left)`: the call comes first, then both bounds are loaded. With the left bound behind, or the bounds as arguments of a small function, they are loaded before the call. [P]
- In a loop `if (x >= 0) { ... }` around the whole body and `if (x < 0) continue;` differ in whether -1 is kept in a register over the loop. [S]

**What brought `DoDefaultPhysics` from over 1,000 lines to about 310 without places on the stack** (117, 2027-01-02)
- The same way as in `PopScript`: first the small thing that stands in most places. Here it was how a rectangle is shifted (16 places): `rect.Move(PointOf(x, y))`, y written first, gives the order of the exe everywhere and calls `operator+=` in the first place, as the exe does. With `rect += MakePoint(x, y)` every place was a little wrong. [S]
- **A temporary point has a place on the stack of its own, two whole numbers share theirs with others.** The exe puts the differences of two places of the mouse where other numbers are converted to floating point; so they were locals of a function given two points, not a point. [S]
- A store that is made although the value is set again before each use means the name is used somewhere else on the way: here a `double y` in an inner block hid the outer `int y`, and a point was made from the wrong one (the value was the same, the exe converts once, ours twice). [P]
- `a + b * f` and `b * f + a`: the exe works out the first term first when both are calls in place. [S]
- `(rand() >> 2) % n` in one function or with `rand() >> 2` in a function inside it: another register for the result. [S]
- **A name for a value that is used once can take a place on the stack away.** `GetHoldPoint` matches with the middle of the picture written into the sum; with it in a local first the frame is 8 bytes smaller. [P]
- In the exe a factor of 1.0 is really multiplied, and a 1.0 in the source is left out. **The compiler makes it of several plain steps**: `a += pi * 0.5; a *= -1.0; a -= pi * 0.5;` is worked together to `pi * -0.5 - a * 1.0` and then the last step, byte for byte. So an expression that looks like nobody wrote it may be three statements. 1,700 forms compiled; only this one and its like (`a = -a` in the middle with a second -1.0) give it. [P]
- **A register kept for a value over a long stretch can hang on one difference of points.** `rect.Move(Between(m_3680.GetTL(), ledge.GetTL()))`, y first, makes all bytes from 0x156 to 0x510 right but the double numbers between; with the two differences written out, 50 lines there were wrong, and trying at those lines themselves led nowhere. [S]
- **An int that is stored although it stays in a register is a variable whose address is taken.** Here x is kept in the place of `gravity`, which `GetInstData` is given by address: one variable for both. [S]
- **A place on the stack that two tools called "the same" was another variable**: the exe compares the weight with 50 and not the gravity. `jumps.py` does not tell places on the stack apart, and `touches.py` does not look at them; so after a frame has become right, go through `slots.py` once more. [P]
- **Empty calls as a measure, then forms against it**: with so many empty calls in front of a place that the calls are right, every other difference can be tried by itself; without them the same forms show nothing. [S]

## Small functions of the shared headers, form by form (2027-01-02)

About 250 forms of 98 small functions, each compiled over the files with parked functions whose code it changes: `XPoint.h`, `PfVector.h`, `XDLink.h`, `XStruct.h`, and the most used ones of `XTimestamp.h`, `DualArray.h`, `XDrawPort.h`, `Oberon.h`, `AlpoSprite.h`, `Stack.h`, `XTColorRamps.h`, `XBallz.h`, `ShlGlobals.h`, `Filmstrip.h`, `PetzCommon.h`. Varied: a local or none, where it stands, the result through `Set`, two stores or a list, by value or by reference, the order. The forms that won something were then measured over all files.

- **Changing the shared functions alone always lost a match.** These were the results before trying changes in the callers.

| form | won | lost |
|---|---|---|
| `GetTL` with `Set` | `FixRects` of `Sprite_Cabn` | `StatePotatoBug::Execute` |
| `GetTL`, y first | the same | 6 |
| `Max` with two returns | `XFillOutlineCircle` (also with one function more around `Max()`; not put in, nothing but its effect speaks for it) | `Sprite_Seed::RunAlways` (`Min` too: one more) |
| `SafeDelete` with `p != 0` | `~PetzInfo` | 3 |
| `GrowSize`, both steps by reference | `SetGoalHistory` and two copies | 5 |
| `GrowSize` in one line | `_FindFiles`, `~XLibraryListSmall` | 25 |
| `Allocate` without its local | 4 (`TakeOff`, `LoadClotData`, `LoadToyzData`, `CreateBrdIndexAndLook`) | 41 |
| `_allocate` with a local | 9 | 160 |
| `GetNext()->Detach()` in `~XSmartObject` | 4 | 3 (known before) |

- One of these changes stays, with a change in the caller (dk8827): `GetCenter` of the same class is proven to use `Set`; `FixRects` of `Sprite_Case` and `Sprite_Door` come as near with it as with the `TopLeft` with y first that each file had of its own, and farther with two assignments (8 lines for 3, 30 for 24); `CheckForUnroll` needs it when its other lack is filled. With `GetTL` using `Set`, `StatePotatoBug::Execute` keeps its match by taking the corner with `MakePoint` from the draw bounds; that text is guessed, as others in that function are, and has one source line more (135, the exe 128).
- `Max` with two returns was tried with a countdown function in `Sprite_Seed::RunAlways` and is not in. With that `Max`, 6 of the 8 ways to use the function in an odd number of the four places match and none of the even ones, so neither all nor none; that fits an amount and says nothing about a meaning. With the plain `Max` the same 6 match, and none as well. `Sprite_Bowl::RunAlways` has the same lines and matches with plain `Max`, and with the function in any of its three places. [P: trials]
- **`XFillOutlineCircle` matches without touching `Max`** (dk8827): the same three table lookups and the same calculation of the left width of the outline stand twice in it and once in `XDrawClipCircle`; as `InitOutline` and `LeftOutlineWidth`, used in all three places, they give 63 recorded lines (67 before, the exe 62). [P: trials] `InitOutline` alone gives 58 lines and a function far off, `LeftOutlineWidth` alone changes nothing. `XDrawClipCircle` stays as far away as it was. Names and the division into two are guessed.
- **Numbers in a `pfarray` are cleared with `Clear()`, pointers with `SetNull()`.** In the matched `XBallz::XBallz` each of `m_textureChanged`, `m_addActive` and `m_morph` needs `Clear()` and `m_frames` needs `SetNull()`; `PetzInternals::Init` matches with `m_0048.Clear()` (dk8827), and not with `SetNull`, `Set(0)`, a loop or `memset`. [P: trials]
- `~XLibraryListSmall` matches with `AppendAllocate() = item` in place of `Append(item)`, leaving `GrowSize` alone. The instructions already agreed. The offset in the exception data moved from `ebp-0x44` to `ebp-0x3c`. The same habit is proven elsewhere: `XDownload::GetDefaultLoadInfoFromDLL` matches with it and is 44 lines off with `Append`; `ClothingInfo::InitFromFile` is 7 lines off with it and 28 with `Append`.
- `ScriptSprite()` with `SetTargetSprite(0)` has the 30 recorded source lines (36 with the plain assignment), and `InitBallStates` matches. The function is real and called with 0 in four other places, but a setter elsewhere does the same.
- `LoadDownloadedScripts` only needs one name more: `count` and `length` declared at the top (any order, or both) as in its twin `LoadScripts`, or even an extra declaration that is not used. So the place is a guess by the twin.
- **`operator-` of `XTPoint` stays with two assignments.** `FixRects` of `Sprite_Case` also matches without a function of its own if `operator-` uses `d.Set(...); return d;`, but then `Sprite_Hart::Draw` matches only with a fitted `CenterOn`, and `BannerSprite::Draw` (parked) goes from 16 differing lines to 130, with a call of `operator-` the original does not have. `return d.Set(...)` loses `Draw` of CClo and TClo. So `FixRects` keeps `Difference` and `SetSpot` (dk8827), both needed, both guessed, one user each. A change of a shared function is to be tried on the parked rows too, not only on what matches. [P: trials]
- `ScaleOffset` in `Linez::FixupAddBalls` (dk8827): without it, in any of five texts, 2 lines or more are left; with it 19 source lines as recorded. All three offsets take the factor of x: a fault of ours before. [P]
- `PaintBallInfo::Average` wants the squares of the length named, `Parse` wants them in one expression. Of eight bodies of `GetLength` used by both none fits both, so `LengthSquared` beside it is fitted until one is found. [P: trials]
- The angle between two points of the crab: a `float` result and `float` differences in locals, both are needed. `AngleBetween` in `Utility.cpp` also returns `float`. [P: 20 forms]
- `CShlGlobals::LoadGlobals` needs `IsTrial()` at its first test only; at the second, and for the day of the year, it matches either way. `DayOfYear(const time_t &)` is there for the 60 recorded lines (62 without); by value it loses the match. [P: trials]
- `PrepareDrawFrame` (dk8827): `ClientBounds` gives the 25 recorded lines (26 before); seven ways to clear the rectangle without it leave 3 lines or more. `InvalidateDlgItem`, the only other caller, does not clear its rectangles and refuses it. [P: trials; guessed]
- Neither won nor lost: `*this = other` in the copy constructor of `XTSmartPtr`. Left as they are.
- `InitPetSprite` goes from 18 lines to 5 with about 35 quite different forms, and never below 5: it counts numbers there, and the forms say nothing about themselves.
- **What did help was the same local put into all one-line getters at once (158).** It finds places where something small is missing, not where it belongs. In `XMemory::GetPointer` it made `DogzExtendLegLength` match (220 lines before). The likely source is not a local there but a second function: `(BallzHeader *)m_header->GetPointer()` stood in 16 places in three files, and as `GetHeader()` it does the same and loses nothing. So look for an expression that is written again and again, and give it a function. Two more such signs are not followed up: `AssociationKey::GetNumber` for `DeleteSpriteKey` (119 to 50), `XTimestamp::DaysSince` for `GenerateNewGoal` (48 to 38).

**What `AlignToPoints` of the toys shows** (`ToySprite.cpp`, 2027-01-02, matched)
- `if (y || x) roll = ArcTan(y, x);` and `roll = y || x ? ArcTan(y, x) : 0;` differ in one jump target only: the exe stores the register that holds 0 already, so no instruction for the 0 is seen. A store that a jump goes to, and not past, means a value for the other way. [certain]
- Which of two points is subtracted from the other in an inline `Distance(a, b)` decides the registers of the whole function; the result is the same, so only the order of the subtraction (`sub edi, eax` or `sub ecx, ebx`) tells. Try both orders of the arguments before anything else. [certain]

**What did not help `DoDefaultPhysics`** (117)
- Nine small calls are missing between the ledge and the question for `GetDropped`. Empty functions called there (C tried `Print`, `PrintAttitudes` and the like in 97, 112, 130 and 156: no function won) have no trace in the exe; in 117 they were not tried. `PointOf` and `Between` in `XPoint.h` instead of `AlpoSprite.cpp`: object 18 is no longer complete, `LoadDownloadedScripts` is lost.
## Field or its function, text or its function (2027-01-02)

Every parked function, each place alone: a field put for its small function and the other way round (`tools/work/swaps.py`, 1,668 forms), the text of any other inline function put for its call and the call for the text (some 2,000), and 46 new functions for what stands written out four times or more (`tools/work/repeated.py`).

- **Two win, and both are what the rest of the source does.** [P that they match] `GoalFierceInfant::Filter` asks `m_internals.m_dependentID == -1` directly, as the other `Filter`s do in their conditions; the function `GetDependentID()` stands there only inside `FindPet()`. `XBallz::DrawPaintBallz` asks `GetTexture()`, as `XLinez.cpp` and `XSex.cpp` do. So look first how the file's other functions ask the same thing.
- **No new function wins.** `GetType()` for `GetAdjValue((EAdj)0)` loses `GoalBurySprite`, `GoalRollOnGround` and `GoalSleep::Filter` (with `int` for `EType` `GoalPushWithNose::Filter` would match, but eight others differ); a function for "type 4 or 5" loses 31 functions; `PercentChance` as a macro loses 47; through `Random()` or `Rand(100)` nothing changes.
- **Calls of functions with an empty body** (`Personality::PrintAttitudes`, `Genome::Print`, `PetSprite::PrintAssociationMatrix`) between any two statements of the parked functions of 97, 112, 130 and 156: none wins.

**Functions that lack nothing but an amount** (`tools/work/amounts.py` finds them, `tools/work/ranges.py` gives the exact limits; trial only). `n` statements `x = 7;` switched off, about 3 nodes each, or `n` empty calls, at the start; tried to 40 and 25, so `40+` and `25+` are no limits. Source lines: recorded in the exe against ours. Their text is right as far as code can tell; what costs and leaves no code is missing:

| function | object | statements | calls | lines exe / ours | what the exe has in place and ours calls |
|---|--:|---|---|---|---|
| `Personality::GetBehavioralAttitude` | 97 | 1 to 40+ | none | 4 / 4 | nothing, only registers |
| `XBallz::CalcHalfWidth`, through `DoDynamicBallSizeMods` | 36 | 6 to 40+ | 9 to 25+ | 20 / 20 (the caller) | the other way round: called in the exe |
| `ThisPetIsStillHere` | 73 | 6 to 16 | 9 to 19 | 36 / 37 | `_destruct` near the end |
| `PetSprite::EventCursor` | 85 | 8 to 10 | 11 to 13 | 40 / 39 | the last `~XTSmartPtr` |
| `ScriptSprite::CloneCopy` | 56 | 8 to 22 | 11 to 25+ | 37 / 37 | `operator=` of the smart pointer |
| `PetzInfo::SaveAPet` | 142 | 9 to 20 | 12 to 22 | 31 / 33 when it matches | `checksumbuf` of the first sum |
| `CharacterSprite::GetAllToys` | 124 | 10 to 13 | 13 to 16 | 24 / 25 | the last `~pfvector` |
| `DoRestorePetColor` | 73 | 11 to 34 | 13 to 25+ | 23 / 24 | `_deallocate` in the first return |
| `PetSprite::HandleDisciplined` | 112 | 12 to 19 | 15 to 22 | 47 / 53 | one `Detach` of the last destructor |
| `GoalSpraySprite::Filter` | 99 | 13 to 29 | 16 to 25+ | 34 / 46 | not read |
| `GoalNewbornWriggle::Filter` | 99 | 16 to 40+ | 18 to 25+ | 17 / 25 | not read |
| `GoalTugOnSprite::Filter` | 99 | 16 to 40+ | 19 to 25+ | 34 / 34 | not read |
| `PetSprite::HandleSocialAwareness` | 108 | 18 to 40+ | 21 to 25+ | 63 / 59 | the destructor of the vector of mice |

- [P] In nearly all of them something near the **end** of the function stands in place in the exe and is called in ours: the budget there is too small. In all a call does less than a statement (about 3 more are needed), so own cost is what is missing, not calls.
- [P] No one number fits all: `EventCursor` takes 8 to 10 statements, `HandleSocialAwareness` 18 at least. 13 fits ten of them, 16 to 20 the three `Filter`s, `HandleDisciplined`, `SaveAPet`, `CloneCopy` and `DoRestorePetColor` at once. That is no proof of one cause.
- [P] `ThisPetIsStillHere`, `DoRestorePetColor` and `GetAllToys` have one source line more than the exe, all three with lists (`GetSize()`, `GetAlpoList`). Something there stood on one line, perhaps in a macro. Not looked into.
- Not tried, the next idea: **locals that are set and never read** (`int count = 0;`). They cost nodes, leave no code, no line record and no place on the stack. The `Filter`s prove that the authors left such variables in. Nothing but the match would show them, so they stay out unless a matched neighbour or the recorded lines speak for one.
- **Too few source lines: look for locals first** (`GetStrongestTerritoryMarking`, 124, 2027-01-02). 40 forms on one line had failed; with the number, the place and the distance in locals of their own, as the 17 recorded lines ask (ours had 14), 30 trials came to 5 lines and the next 51 held the match. `int` for `short` of the number leaves 4 lines. The same pointer is then based on the last field.
- `name_order.py` for 132, 139 and 142: 132 has no difference. In 139 the exe names `RemoveSpritesWeDontKnowAbout` and `RemoveRootedSprites` right behind `HandleLedgeHasMoved`, ours later (not explained); the rest of both are members of lists (constructors, `GrowSize`, `_deallocate`, `SafeDelete`), most likely what parked functions call in one version and have in place in the other; not followed one by one. Nothing there points to `SaveAPet`.
- Two functions that stay near but do not match with any amount: `UpdateAdoptedPets` (2 lines with 3 to 26 statements) and `GoalManager::SearchGoals` (3 lines with 2).

**Texts cannot show switched-off messages.** [P] Visual C++ at `/O2` leaves a text out of the object if it stands in `if (0 && ...)`, behind a `const bool` that is false, in `while (0)`, in `1 ? (void)0 : f("...")`, or goes to an empty inline function without `...`. And the exe has no unused one: of 1,825 named string constants every one is used (`".clo"` in 42 from its second letter). A function with `...` is never put in place, so `cprintf` and `dprintf` are calls in the exe and no hidden cost.

**Nearer but no match, each by one change alone** (distance before and after). Mostly this is an amount again, so none is in the source:

| function | change | lines |
|---|---|---|
| `StateMetascript::Execute` (86) | `PercentChance` written out in one of three places | 53 to 9 |
| `StateHeld::Execute` (86) | `PercentChance` written out everywhere | 125 to 86 |
| `GoalChaseSprite::Filter` (99) | the same | 88 to 23 |
| `GoalSpraySprite::Filter` (99) | the same | 56 to 17 |
| `StateBeOnLedge::Execute` (91) | `m_internals.m_0000` through a small function | 341 to 303 |
| `XFurInfo::Parse` (46) | `SetFilePosition` written out | 169 to 99 |
| `XSex::DoMixSpot` (59) | `GetPaintBall` written out in one of two places | 32 to 12 |
| `CharacterSprite::DetachSprites` (124) | `Abs` written out | 29 to 13 |
| `Filmstrip::LoadBMPFilmstrip` (44) | `GetLibraryList()` for the field | 38 to 13 |
| `PetSprite::GetLedgeNearby` (`Utility.cpp`) | `GetUBallPoint` written out in one place | 28 to 18 |
| `DirSpyTask::UpdateAdoptedPets` (74) | `m_size` for `GetSize()` in one place | 22 to 2 |
| `ImportAnyPetz` (132) | `memset` through a small function | 136 to 125 |

**How to work with these trials.**

- First `tools/work/survey.py`, and again after every change of `src/` or `include/`: it writes the distances the others compare with. Its copies under `build/sv/` are made once for each process; the script deletes them at its start. Without that the trials run on old sources and nothing tells you.
- The trial objects are compiled without `/Zi`, so they have no line records. Compare source lines with `tools/work/lines.py FILE NAME` on the form put into the worktree for a moment.
- A form that wins in one file is believed only after a run of `progress.py` over all files with the form in all places: `GetType()` won one function and lost three.
- Once a form matches, compare its recorded lines before putting it in. `SaveAPet` matched in two of 594 forms with 30 lines for 31.
- A run longer than ten minutes goes into the background; then look for its last line in the output file. Changing `src/` while it runs spoils it.
| function | object | matches with |
|---|--:|---|
| `Personality::GetBehavioralAttitude` | 97 | 1 to 20 statements |
| `XBallz::CalcHalfWidth` (through `DoDynamicBallSizeMods`) | 36 | 7 to 20 statements, or 12 calls |
| `PetzInfo::SaveAPet` | 142 | 9 to 20 statements, or 12 calls |
| `ThisPetIsStillHere` | 73 | 7 to 12 statements, or 12 calls |
| `ScriptSprite::CloneCopy` | 56 | 12 to 20 statements, or 12 calls |
| `DoRestorePetColor` | 73 | 12 to 20 statements |
| `CharacterSprite::GetAllToys` | 124 | 12 statements |
| `PetSprite::HandleDisciplined` | 112 | 12 statements |
| `PetSprite::EventCursor` | 85 | 12 calls |
| `PetSprite::HandleSocialAwareness` | 108 | 20 statements |
| `GoalNewbornWriggle`, `GoalSpraySprite`, `GoalTugOnSprite::Filter` | 99 | 20 statements |

## From `XDrawLine` and two published sources (43, 50, 4; 2027-01-02)

`XDrawPort::XDrawLine(LineRenderBlock *)` went from 392 to 117 lines by these, one after the other. [S unless said]
- **What comes from a small function is loaded before a virtual call that follows in the expression, a field read directly after it.** `corners.GetWidth() > Width(texture->GetBounds())` loads the width first, `corners.m_size.x > ...` afterwards. So the exe shows by the order whether a getter stood there.
- **Numbers that are loaded before a stretch of calls and used after it were arguments of a small function.** The start in the texture as a function with width and height as `int`: 392 to 174 at once.
- Elements of a local array written directly (`corners.m_points[i] += m_origin;`) leave the fields of `this` in registers over the loop; through a reference to the element they are loaded again each time.
- In the loops over the rows all that runs along stands in the head: `i--, row--, to += rowBytes`, and the number of rows counts down.
- One small function more around `Max()` changes the order of two loads in the caller, without a change of calls (`XFillOutlineCircle` matches so). Left out: it has one caller, and the same width stands written out 11 lines further up.
- A function that takes more steps into itself can make its caller better and another caller much worse: `InitCircle` with size and colour inside fits `XFillEmbossCircle` by its source lines (33), and breaks `XFillOutlineCircle`. Measure every caller.

**Published code as a source.** `XRotation::Orthogonalize` matches with the form of `MatrixOrtho.c` (Raible, Graphics Gems 1990) after about 1,000 forms without it: one step, "identify", as a function of its own. What the text gives is how the author cut it into functions; that is what the inliner counts and what cannot be seen in the exe. `WalkLine` is `DigitalLine.c` (Heckbert, the same book) step by step; it stood so already. `Euler` stands close to `EulerAngles.c` (Gems IV) with the matrix turned over; its functions match as they are. Looked at without use: `MatrixPost.c`, `MatrixInvert.c`, `Quaternions.c`, `DoubleLine.c` (another algorithm), and the other functions of `dsutil.c`, none of which looks like `CDxSound::Init`. So for a function that looks like a textbook one: search for the book first. Copies stay out of git, a line in our source names where it comes from.

**Traps of trials**
- A new local named `left`, `right` or `p` in a trial can hide a later one of the function: the form compiles and means something else. Use names that do not occur.
- `tools/work/lines.py` with a name still writes `docs/source_lines.md` anew: run it once more without a name, or take the file back, before committing.
- After a merge a row of `config/parked.csv` that one side set to `works` and the other moved can stand there twice without a conflict: `cut -d, -f2 config/parked.csv | sort | uniq -d` must print nothing. A row that one side deleted because the function matches can come back the same way; that only `progress.py` says (`STALE ROW`), so run it right after the merge.
- A helper in a header that is `static` and only called by an operator makes the operator small enough to be taken in place everywhere: the function itself is then gone from the object and every caller changes (`operator*` of `XRotation`).
## `ZOrder` (36): nearly solved (2027-01-02)

- **Few lines and a call too few point to the same place.** The exe records 43 source lines, ours had 49, and one small inline call more behind `ZShade` was enough to make `_fround` a call, as it is there. `Abs(z - m_depth[i])` and one function for the two limits (`Limit`, name guessed) give the call and take seven lines. In the source since then.
- **With three changes more it matches** [P: trial]:
  1. the exchange in the last loop is the macro of `XPolyRegion.cpp`, `((a) ^= (b), (b) ^= (a), (a) ^= (b))`. The three assignments in an inline function with the same order give other registers (91 lines against 66);
  2. `balls[j]` and `balls[j + 1]` are written out, `place[balls[j]]` first; in the sorting loop only `int b = m_zOrder[i];` is a local;
  3. two small inline calls more stand behind `ZShade`. Tried with empty functions; what they are is open.
- **Likely next:** a function that changes both tables at once, with the macro in it and two `int` by value, used by the last loop, makes all calls right and leaves 22 lines. The two blocks with the eyes cannot be that function: there the exe loads `m_linez` anew after each store, so their text stands written out, or in a macro. The line count speaks neither way: ours has 42 now, one below the exe, and such a function would take some lines more away, unless the two missing calls are statements of their own. Number 3 may also stand in those two blocks.
- **The lines are settled, the two calls are not** (piece A, later that day). With the three changes ours has 40 lines. `int balls[4];` and four statements that fill it make 43, as in the exe, and the trial still matches. So the two calls are within those lines. Any two to four do. `m_89e` and `m_89d` through an accessor each is one way, but no second function shows it (`GenerateDiffFrame` comes out the same with and without), so it is not in. `pfarray<int, 4>` for `balls` gives all calls and the 43 lines, but other registers in the last loop: 32 forms, none matches.

## Texts that no code uses (object by object, 2027-01-02)

None of the 1,825 named texts of the exe is unused, and our compiler drops a text in `if (0 && ...)`, `while (0)` or given to an empty inline function. So texts neither show nor rule out switched-off messages (measured by piece C).

## The order of a sum (`XRotation`, objects 50 and 36, 2027-01-02)
- **The order in which terms and factors are written changes nothing.** In `a * b + c * d + e * f` the compiler sorts factors and terms itself, by what the operands are made of. Names, unused locals, further declarations and empty inline calls change nothing either. So a wrong order of a sum is no question of the order in the source. [P for these sums: seven kinds of change, 27 sums]
- What does change it is **through what an operand is reached**: a field directly, `[]` that gives a value or a reference, `this` or a local reference, and whether that local stands before or behind the next object. [P]
- `const XRotation &a = *this;` as the first line brings all nine sums of `operator*` and all nine of `TransposeTimes` into the exe's order, behind `XRotation out;` eight of the nine; the same line brings the nine whole-number sums of `XIntRotation::TransposeTimes` (another file, other arithmetic) right. About 40 other ways gave 0 or 1 of 9, which is chance. [P that `this` is reached through a local; a pointer `a = this` gives the same in the first two; G: name and that it is a reference]
- `XIntRotation` has a written copy constructor with `CopyArray2`. The sign in the exe is a copy of a local onto itself (`lea esi, [esp + 0x1c]`, `lea edi, [esp + 0x1c]`, `rep movsd`): a temporary that lies in the place of what it is copied from. Look for a written `operator=` or copy constructor there, and ask a second function which: with `operator=` like the twin's `XIntRotation(const BallState &)` matches too, but `XBallz::SetBallTextureInfo`, which assigns, then calls `??_H` for one of its rotations where the exe does not. [P: both functions]
- To try many forms fast: put each into a namespace of its own in one small file, take the addresses of the members, and compare only the order of the products.
- **An invented local for an expression that is used several times** costs a match without being seen: the compiler keeps the value in a register either way, but takes other registers after it, and then the ends of two cases are no longer alike and not joined. `TryToTargetAnEdge6` (75) matches with `m_internals.m_0000 / 2` written out four times, as the same function writes `m_internals.m_0004 / 2 * 2`; with `int half` about 1,000 forms did not. So try each local of ours that stands for a field or a short sum without it. [P]
- **The same with invented helpers:** `CanISoundAdult` (115) matches with `age -= from; to -= from; if (to <= 0) to = 1;` written out instead of a guessed `GetPercent`, 17 lines for 16 recorded (the helper gave 14); nine forms of the last statement give the same. `GetHaulToPoint` (115) matches with `GetScreen()` in six places and the sum written out instead of guessed `RandomX` and `RandomY`; with `g_ShlGlobals->m_screen` in any of them it does not. Rows parked before `GetScreen()` and `IsSaverOn()` came are worth another try. [P that the helpers were not there, as far as one function can show it]
**A difference times a number is put together again** (`DrawFilmstripImageScaled`, 2027-01-02). `across = Width(r)` and later `Width(r) * bytes`, `(r.right - r.left) * bytes`, through a helper or by value: the compiler takes the first difference each time (about 340 forms). Only `r.right * bytes - r.left * bytes` is worked out anew, and then as `+ (left - right) * bytes`. Where the exe has the difference twice, one of the two did not come from the same fields of the same thing; not solved there. And `c >= 0 ? f(c) : 0` puts the zero behind the rest of the function, `c < 0 ? 0 : f(c)` in front of the call.

**A function that nobody calls may be in place where it is needed** (`DrawEyeball`, 2027-01-02). `CalcEyeDir` has a name of its own and no caller in the exe (`tools/calls.py`), and stands right in front of `DrawEyeball`. Used there instead of a guessed helper it took a third of the differing lines away. Before a helper is invented, look for one without callers in the same file. And `MakePoint(f(a), f(b))` works out b first: where the exe rounds x before y, the values stood in variables.

**Missing source lines name the form** (piece of 36 and 73, 2027-01-02). `GetRawOffset` and `GenerateBlendFrame` both had three lines fewer than the exe and resisted 780 forms of a shared `TurnY`: the turn is written out in each, `long z = ...; long x = ...; p.x = x; p.z = z;`, as in `sRotatePoint` of the same file, and both match. In `PreparePopupMenuOnStage` a `strcpy(text, one ? a : b)` was `if`/`else` with a `strcpy` in each: the ends are joined, and what gives it away is that the address of `text` is loaded before the jump. [P for the turn; likely for strcpy]

**Two blocks share a place on the stack only if neither lives in the other.** A frame too small by the size of one structure need not want another variable: in `DrawPetzInfo` the `RECT` and the `BITMAP` belong to the function (an early `return`), not to the block of the `if`. [P: all places right since]

**The address of an element worked out once for three values is a small function with a reference.** `lea eax, [..+0xe]` and then `add [eax+4], dx` in `GenerateDiffFrame`; the same lines written out load the base again for each: 106 to 30 lines (blind to registers). Arguments handed over directly (`AddToBounds(low, high, balls[i], radius[i])`) load the last one first. [L]
