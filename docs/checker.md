# The function checker: how to use it

For everybody who writes source in `src/`. What the compiler does and how the authors wrote: `docs/compiler_habits.md`.

## In short
```
python tools/disasm.py MakeGUID                       the original function with names
python tools/disasm.py --obj 47 --list                all functions of an object, in order
python tools/check.py src/Engine/XGUID.cpp            compile, compare every function
python tools/check.py src/Engine/XGUID.cpp --all      also the matched and the missing ones by name
python tools/check.py src/Engine/XGUID.cpp --diff MakeGUID      both versions side by side
python tools/progress.py                              the numbers of the whole project
python tools/run_tests.py                             the full check (see below), about a minute, more if the computer is busy
```
A check takes 1 to 2 seconds, under a second if nothing changed. All tools work from any worktree; they find the compiler and the game in the main checkout.

**In Git Bash**, first `export MSYS_NO_PATHCONV=1`, in every call. Otherwise it turns `/O2` into a folder name and the flag is silently lost. Look at the `flags:` line.

## The compiler
- `toolchain/vc6-8447` is Visual C++ 6.0 with Service Pack 3, the game's compiler. Every tool prints which build it used in its first line. Only this build counts.
- `toolchain/vc6-8168` is the first release, only to compare: `--build 8168`. Its output says that it does not count.
- Made with `python tools/toolchain.py make --sp3 FOLDER` (without `--sp3`: 8168). Nothing is installed. `PETZ_TOOLCHAIN` names another folder. `python tools/check_toolchain.py FOLDER` says if a folder is right.

## The same in every folder
In a file with classes of several bases, the compiler puts thunks (`??_E...@@WD...`) in an order that hangs on the length of every path it sees or works out, and on the size of its environment. First measured on 155, 175 and 192 with equal sources, one thing changed at a time; each of these gave other orders:
- the paths given for `/I`, `/Fd`, `/Fp`, `/Fo` and the file;
- with relative paths: the folder it works in, and the folder the headers lie in, because it works out their full paths;
- the folder of its own headers, and the variable `INCLUDE`;
- further variables in the environment, and the path of `cl.exe`.

Only lengths were seen to count, not letters. So `compile.py` keeps them all fixed: it works in a folder of `build/` whose path always has 175 letters (`WORK`), holding copies of just the files that the source may include; compiler and headers are copied once to a path of 150 letters (`TOOLS`, `build/vc-...`, 30 MB for each worktree); the environment is made new. With that all 163 files gave the same objects in checkouts of three depths, except for the name of the work folder in the debug section.

**`WORK` is picked by trial.** Of the 163 files of that day seven are like this: 155, 169, 172, 175, 187, 189, 192. Over the lengths 146 to 215 each of them has the original's order at about half of them and another at the rest, with no pattern seen; only 146 and 175 give it for all seven at once. What follows:
- "Functions in another order" for such a file says nothing against its source, and "in order" says only that the original's order is one of those that this source gives.
- A change of a header or of the source can turn a file round again, and with more such files no one number may fit all. Then the number of complete objects goes up or down by itself. `WORK` may be picked anew, after a look at all files; no function gained or lost its match at any length.
- Any further declaration in a header is enough, see "The order of the thunks" in `docs/compiler_habits.md`. Fixed paths make two checkouts alike, they do not hold the order over the next change.
- **A line of its own.** An object in which nothing but these thunks is out of order is shown by `progress.py` as "complete but for the order of thunks" and never added to the complete ones. It stands there only if every function, all data and every other order agree and the same source, compiled by `tools/thunk_order.py` in a folder with a path of another length (160 to 215), gives an object that is complete in everything. The result of that trial is kept in `build/kept/` under the hash of source, headers, flags, compiler, tools and exe. `--against` says "moved, not lost" between the two lines; an object that stands in neither any more is a loss.
- In the end the order has to be right for the linked program to be the same. A length for each file is one way to get it; that is to be decided in phase 6.

A checkout path longer than about 110 letters leaves no room, and the tools say so.

## Choosing a function

```sh
python tools/progress.py --save build/before.txt
python tools/remaining.py build/before.txt
python tools/triage.py build/before.txt
```

`build/remaining.csv` lists the outstanding records by size, including padding, with the notes from
`parked.csv` and any known sensitivity to headers. It needs only the snapshot and the repository tables.
`build/triage.csv` compares the current objects and sorts the same records by estimated instruction distance.
Use a snapshot of the same checkout. Distance ignores jump targets, so zero alone cannot prove a match.

## Tools for writing
```
python tools/classes.py CLASS --vtables               class from the exe: bases, slots, members
python tools/frames.py OUT.h CLASS..                  header with the frames of whole families
python tools/vary.py FILE NAME.. --with TEXT --top 10 try every mixture of the ways written in TEXT
python tools/inliner.py cost HEADER PARAMS CALL PART   what a small function costs the inliner
python tools/effort.py start NAME | stop | list       time record (build/effort.log)
python tools/header_measure.py [--add H] [--drop H] [--scan 64]   traces of the common header (docs/common_header.md); --statics: static members seen, per object
```
In TEXT: `@@ path`, the text as it stands, then each other way after a line `====`. About 4 to 10 variants a second. It changes nothing in the source. It helps for the last few lines, seldom before the statements are right.

**Trial scripts in `tools/work/`** (each begins with how to run it; those that change a file put it back, so let them end and run one at a time):

- `way_calls.py`, `way_take.py`: beside `tools/vary.py`. For each combination of ways the **calls** that differ, and putting a chosen combination into the source. Look at the calls first: lines only count once the calls agree.
- `order_one.py`, `order_all.py`, `template_order.py`: the order of functions in the objects against the exe; a witness for headers.
- `pad_source.py`, `pad_header.py`: how much inline code is missing in front of the source, or at a place in `PetzCommon.h`.
- `names_all.py`: whether a file hangs on the number of names alone. **Every "this header order makes it right" must pass this**: one of 24 counts of names gives the right order by chance (`CursorSprite.h` in `Baskets.cpp`).

Traps: `name_order.py` reads `build/link_all`, which may be old; after a change run `python tools/link_exe.py --links` and give `--folder build/link_check`. Merging `main` doubles rows in `config/parked.csv` without a conflict: `cut -d, -f2 config/parked.csv | sort | uniq -d`, keep the row with the newer marks. No source file may change while `run_tests.py` runs. `git checkout -- FILE` after a trial takes your own edits with it; keep a copy. Git Bash turns an argument that begins with `//` into `/`.

## Trying alternatives in one source file

`sweep.py` reads the same variant format as `vary.py`. Give it one target and one or more sections for
the same source file. Use `vary.py` for changes to includes or headers. For example, save these lines as
`build/ways.txt` to compare two ways to count through the bytes in `MakeGUID`.

```text
@@ src/Engine/XGUID.cpp
unsigned int i = 0; i < 16; i++
====
int i = 0; i < 16; i++
```

```sh
python tools/sweep.py src/Engine/XGUID.cpp MakeGUID --with build/ways.txt --json build/results.json
```

The first choice in each section is the current text and must occur exactly once. The numbers in a result
are the choices in section order, starting at zero. The search groups equivalent outcomes and ranks them by
fewest lost matches in the object, exact target match, shortest distance and most matches gained.
The JSON includes each choice, the names gained and lost, and any compile errors.

- `--first-win` tries the baseline, then single edits, then larger combinations. It stops at the first
  target match that retains every matched name and its count in this object. That can be the baseline.
- `--jobs N` sets the batch size. The rest of a batch may finish after a win. `--limit N` caps the number of choices.
- `--fresh` bypasses saved scores and objects. By default, the search keeps both in the shared store under
  separate keys from the checker. A second target in the same file can reuse the objects.
- On a Unix host, `--wibo PATH` can point to a local [Wibo](https://github.com/decompals/wibo) executable
  to run VC6 experimentally. This requires a filesystem where the compiler can find headers regardless of case.
  Results from this mode have separate cache keys.

Review the source for a reason the authors would have written it that way. Apply a promising edit by hand,
check it with `python tools/check.py FILE --fresh --diff NAME` in the normal build environment, and run
`python tools/progress.py --against build/before.txt` to look for losses elsewhere.

### Screening many bodies of one method

For an ordinary out-of-line member function, the following search compiles up to 75 trial bodies per
object. Use the same choices file as above, with every edit inside the method body.

```sh
python tools/sweep.py src/Engine/XSex.cpp FindMyBallIndex --with build/ways.txt --pack-header include/XSex.h --pack-size 75 --jobs 5
```

The search makes private copies of the source and class header and adds renamed methods to them. Each
group includes a copy of the unedited method. If compilation fails, a copy is missing, or the control's
bytes or verdict change, the whole group goes through the usual individual search. Otherwise only possible
matches go through it. The normal score and object caches only see the individual builds. Use `--fresh`
to redo those too. The report counts groups in `packed_builds`, choices after the baseline in `screened`,
and choices sent back for an individual build after a group failed in `fallback_trials`.

Only the baseline and individually checked choices appear in the ranking. Renaming and compiling many
methods together can affect inlining, register allocation or the adjustment of `this`. Even a stable
control cannot rule out missed matches. Omit `--pack-header` for an exhaustive ranking, for `--first-win`
or for constructors, overloads, macros, static methods and templates. This mode assumes a single class
declaration with a body and the tree's usual unindented closing brace for methods.

## Adding a file
1. `docs/map/objects.csv` gives the object's number, folder (`run`) and file name: object 47 is `src/Engine/XGUID.cpp`. If the name is not known: `src/Unknown/ObjNNN.cpp` and a row with the number in `config/files.csv`.
2. Begin with `#include "PetzCommon.h"`, then the class's own header. That alone gives the eight initialisers `_$E18` to `_$E39`. A header that others need goes into `include/`.
3. Functions stand in the order of the original (`--obj N --list`).
4. Flags for all files are in the row `*` of `config/files.csv`; a row for one file adds (`/Op`), takes away (`-/YX`) or starts anew (`=`). Give the evidence in `reason`. `--try "/Op"` tries a flag without writing it down.

## The states
- **matched**: everything below agrees.
- **differs**: with the reasons. `--diff` shows where: `~` differs, `<` only ours, `>` only the original, `.` the same but moved.
- **not in the original**: no such name in this object. Often a wrong parameter type or `const`, which are part of the name, or an inline function that the original did not keep.
- **missing**: the object has it, the file does not yet.

Notes are hints and never decide: `11 source lines, original 10` says that the authors used another number of lines that make code.

Exit code: 0 all of the object's functions are there and matched; 3 all that is there is matched, some are missing; 1 something differs, does not belong, or stands in the wrong order; 2 not compiled, refused, no such file.

## What "matched" proves
- The same bytes as in the original's object file, the filling up to 16 included.
- Relocations at the same places, of the same kind, to the same name, with the same addend.
- With a recorded checksum (6,040 functions): the same checksum, number of relocations, and ordinary or inline.
- Without one (compiler-made functions, initialisers): bytes and relocations, and that ours is compiler-made, too.
- Static or not; the exception part and its tables, to the end.

**Complete object** also means: every function there, all data with content and place, the order, the object's own symbols.

Two faults were put right in part 1b, each with a test in `tools/test_check.py`:
- A jump with adjusted `this` (`??_E..@@W..`) has no recorded length; the linker's filling (0xcc) behind it was counted as part of it.
- The order of static symbols was compared with copies of inline functions that the linker had thrown away with their symbols.

Closed in part 2e, with tests:
- A variable that the exe leaves to two or more objects was not reported when it was missing. `config/data_owners.csv` now says whose it is, for the checker as for the splitter; one that is not in that table is named as "owner not decided" for every object it may belong to, and none of these counts as complete. Of 71 complete objects one was wrong: 122 lacked `BannerAble::s_BEvent` (added since). The reasons that begin with "likely" are not shown by a source; objects 37, 65, 67, 70, 154 (and 58, 66 for the script tables of 56) count as complete on them.
- A function with two lines in `config/parked.csv` stops `progress.py`, and so the full check.

## What it cannot prove
- A copy that the linker threw away. It is compared with the first object's copy and may rightly differ (`Clone` in object 99). Decided by the maintainer (part 1d): if the first object's copy is there and matched, a later copy that differs blocks nothing. `progress.py` shows the number of such copies in every output, and their names with `--later`: each may still point to a mistake in a header. A later copy that differs never counts itself, and a first copy that differs still blocks the later ones.
- That the source is the authors' source. Names of locals, fields and macros, comments, and forms that compile alike stay unknown.
- A name that nothing in the exe holds. Such names are marked as guessed.
- A name the compiler numbers (`$T123`, `$L45`) is compared by what it points to.
- `_$E43` against `_$E76` counts as another function, though the bytes may be equal: the number depends on what the headers declare, so it is a trace to follow, not an error of the checker.
- Inline functions that several objects have: the linker kept only the first object's. A copy in a later object is reported as `wrong object`, unless it is one the original has there.
- Nothing yet about linking: addresses, resources, imports.

## Not allowed
`__asm`, `_asm`, `__emit`, `_emit`, `__declspec(naked)`, code sections by hand and data between the code. The tools refuse the file, also when the word is in a header, glued together or in a flag. If the original truly had assembler, bring the evidence to the maintainer first.

## Data
A function can match, and count as `works`, over a table that holds other numbers: on 2027-01-02 `c_TClo_SpotOffs` of `Sprite_TClo.cpp` had its twin's numbers, and no function showed it. `python tools/data_check.py` compares the named data of all objects, whether their functions match or not: content, size (ours ends before the original's does), and for a function that differs the constants, texts and nameless tables it refers to, which have to be among those the original's function, or one it calls, refers to. `progress.py` says it too and fails on **wrong content, too short** and **used by a function that differs**, unless `config/data_wrong.csv` has a row with a reason; a row no longer needed fails as well. What is missing, too much, at another place or without a certain owner is only listed (`--all`). Not seen: a number written into the code (`tools/jumps.py`), and data the exe has under no name. Data of ours that runs over the next name of the original is "too long" (dk8827: a buffer of 100 bytes where the exe has 32, all zero, so the content said nothing); filling up to the alignment of the section is allowed.

## Parked functions
`config/parked.csv`: file, name, state, what was tried. `works` = does the same, does not match; to be said only after the places on the stack were compared line by line with `python tools/slots.py FILE [NAME]` (equal flow is not enough: the same text `[esp + 0x10]` is another place after a `push`, `pop` or call; `python tools/origins.py` helps; see `docs/compiler_habits.md`), and after `python tools/jumps.py FILE NAME`, which compares what the conditional jumps ask, where each value of a `switch` with a table leads, constants, fields, calls and constant arguments, and how often each constant is used (`NUMBER`: pushed, stored or chosen; compared; added; as bits; also from a register and in another order). What it finds is read until each line is explained, in both listings where the output does not say enough; then `--read` writes `jumps read` and a short hash of the findings into the row. The full check fails for a `works` row that is not `same` in jumps.py and has no such mark, or whose findings have changed since. What cannot be explained is `open`. `same` is no proof: two constants exchanged with each other, and values in registers that come from elsewhere, are not seen. `open` = not finished. They are never counted; `progress.py` says when one is matched after all. Try for a limited time, write down what you tried, go on.

**What two functions touch** (2027-01-02). `python tools/touches.py FILE NAME` compares for each `works` row, whatever the registers: which fields are read and written with which size, what is done with each value (multiplied, asked, shifted, pushed, stored), signed and unsigned, calls and floating-point operations. Its rules can hide a field of another thing at the same offset where one cannot be followed to where it comes from, a field read once more or less often, `b - a` for `a - b`, and all that stands on the stack (the tool's own text has the measured shares). The full check fails for a difference that is not marked as read: after a change of a function read each line of the output in both listings, then `python tools/touches.py FILE NAME --read` writes `touches read` and a short hash at the end of the row, or the row becomes `open`.

**Where each value comes from** (2027-01-02). `python tools/origins.py FILE [NAME]` answers what `jumps.py` and `touches.py` leave out: which local stands at a use. Every value, in a register or on the stack, carries what it was made from (call, field, parameter, global, number, or the call that was given its address), and what reaches each question, argument, stored field and return is compared. It reports 42 of 222 rows `works` (`--parked`, about 30 seconds with four processes); the readings stand below. **In the full check** since `FixupAddBalls`, the last row without a mark, matches. `WAY`: a jump leads to other stores, calls or questions than in the exe. `--read` writes `origins read` and a hash into the row once both listings were read, `--check` fails for rows without it.
- It found: gravity for weight in `DoDefaultPhysics` as it stood before that day (line `asked 50`), and in `AlignToPoints` a store that ours jumped over; with that and two arguments in the exe's order the function matched. Its row had said "only places on the stack". A line that `check.py --diff` marks `.` (only the jump target moved) can be such a fault: look where it goes.
- It finds 253 of 368 faults planted in the exe's code of 70 functions (one read of a local, or one address, exchanged for another; 248 before the false alarms below were taken out, the same functions) and 73 of 268 jumps planted with another target. The functions are drawn from the rows `works`, so a later run draws others. Missed: two locals with the same origin (two counters from 0), objects whose constructor is taken in place, values with more than 24 origins or four steps of pointers, uses that one side alone has.
- Known false alarms: a function called on one side and in place on the other, for what it asks, its `this` and its arguments (`Match(0)`, `ZeroBase`, `XTRect::Set`, `DoesIsect`, `GetTL`, `GrowSize`); two equal ends joined on one side, for arguments and for `WAY` (`PopScript`, `WinMain`); values of an earlier variable in the same place. No longer reported: `returned` of a function without a result, second `ret`, catch blocks, results of virtual functions through a hidden argument, halves of doubles. Operators of `XTRect` are treated alike only where one side calls them more often: always alike hid the fault in `Draw`.
- Rules are measured with `tools/work/origins_rows.py`, `origins_plant.py 70` and `origins_rules.py`, in this order.

The rows first reported, 61, and the later ones, 2027-01-02.
1. Read in both listings at the place reported, no fault: `IsSpriteJuxtaposedWithShelf1` (a second `ret`), `GoalCatNap::Execute` (1 and 3 from registers), `DoDefaultPhysics` (see 5, a second look found a fault). `AlignToPoints` was a fault, and is matched; `FixupAddBalls` too, see 3.
2. Read in both listings by D, every marked line, no fault. Ends and registers placed otherwise: `GoalSleep::Execute` (0x1c0 and 0x1c1 on the same ways), `PlanSuckleSprite::Execute` (three ends with the call at 0x68 joined in ours), `StateGimmeSpace::Execute`, `ZOrder` (both indexes of the last loop), `CheckForPetToComeOut`, `DoWndProc` (two jumps to another `return 0`). Called on one side and in place on the other, with the same values: `InitOberon` (`XSmartObject`), `FixRects` of `Sprite_Door` and `RunGoalDiagnostics` (`SafeDeleteVector`, `~XDLink`; the two null pointers of one call are made in the other order), `Parse` of `AddClothingInfo` (`_destruct`; the order of all numbers read is the same), `MakePetzPix` (`ZeroBase`), `CShlGlobals()` and `DoWM_DISPLAYCHANGE` (`XTRect::Set`), `WinMain` (the catch variable lies at `ebp+0x10` in the exe), `SetGoalHistory` (`GrowSize`, `_construct`), `GetFavoriteSprite`, `RealExitArea` and `RunClicksDropped` (`Match`), `MoreAwayFrameTo` (target minus own middle on both sides), `CheckForUnroll` (`GetTL` of the draw rectangle). `RunClicks` of `Sprite_CClo` had a fault, see 5.
3. **To be read again** (2027-01-02, 12:30). `FixupAddBalls` stood in list 1 as "no fault: the size lies in the place of a double". That was wrong: the exe multiplies all three offsets by the factor of x, ours y by that of y (found by dk8827, pull request 6). Both tools had named it, `slots.py` with one line, `origins.py` with two values among twelve that ours lacks. Since then `origins.py` prints below each line what one side alone has, and **"read, no fault" stands only for a row read with these values shown**; every older such remark, here and in the rows, and every older mark is from before.
   - Gone through since: of the 73 rows `works` with 1 to 6 differing stack places every line of `slots.py`, and the one-sided values of `origins.py` of all rows; no further fault. In both listings, at the places reported: `SetGoalHistory` (whole), `HandleEvents`, `PlanMate::Execute`, `XFillOutlineCircle`, `PreparePopupMenu`, `DoPasswordCheck`, `LoadJPGFilmstrip`, `PutOnNearestEmptySlot`, `PrepareDrawFrame`, `InitPlatformScreenPort`, `PushEventToAllPetz`, `BuildTransition`, `CreatePetzPalette`, `MakePictureFromRect`, `CanISoundAdult`, `FixRects` of `Sprite_Cabn`, `RunUpdate` of `Sprite_Toss` and `Sprite_Crab`. Of the others only the lines themselves.
   - **Not read again: the 70 rows with more than 6 differing stack places**, by object, with their number of lines in `slots.py`. 1: `AddClothingInfo::Parse` 48, `Clothing()` 30, `FlatClothingInfo::DoPutOn` 37; 3: `LinezCache::_parseFile` 8; 6: `XDrawPort::CreateVGAITable` 96, `XDrawPort::XCopyBitsTransparent` 72; 36: `XBallz::DrawEyeball` 106, `XBallz::MorphAddedBallz` 15, `XBallz::ZOrder` 16, `pfvector<XPointRot3_16>::SetBallTextureInfo` 18; 40: `XResizeDib` 33; 43: `XDrawPort::XDrawClipCircle` 128, `XDrawPort::XDrawLine` 34, `XDrawPort::_initStaticCircleLookup` 11; 44: `Filmstrip::DrawFilmstripImage` 243, `Filmstrip::DrawFilmstripImageScaled` 103, `Filmstrip::GetScaledRect` 7, `Filmstrip::InternalLoadNonPetzPalettePix` 52, `Filmstrip::InternalLoadPicture` 62, `Filmstrip::Update` 19; 46: `XFurInfo::Parse` 20; 49: `Linez::AverageTextureInfo` 17, `PaintBallInfo::Update` 8; 54: `FindFiles::_FindFiles` 32; 55: `XRegion::RealAppend` 13; 59: `TestMate` 7, `XSex::CheckForExtraOffset` 50; 64: `XStage::CopyTilePort` 19; 72: `WinMenu::BuildGotoMenu` 48; 75: `PetSprite::CountHoardedObjects` 20; 86: `StateHeld::Execute` 46, `StateMetascript::Execute` 9; 90: `PetSprite::GenerateNewGoal` 53, `PetSprite::RunGoalDiagnostics` 176; 92: `StatePerformLocomote::Execute` 7; 94: `MouseSprite::DoMouseWaitInHole` 12; 97: `AssociationMatrix::DeleteSpriteKey` 25, `Personality::GetFavoriteSprite` 22, `Personality::ReinforceAssociation` 10; 99: `GoalCatNap::Execute` 9, `GoalChaseSprite::Filter` 30, `GoalFollowSprite::Filter` 27, `GoalNewbornWriggle::Filter` 25, `GoalPushWithNose::Filter` 31, `GoalSleep::Execute` 8, `GoalSpraySprite::Filter` 24, `GoalWatchObject::Filter` 80; 101: `PlanSuckleSprite::Execute` 12; 104: `PetSprite::FindSniffableToy` 12; 115: `PetSprite::GetHoardingSprite` 11, `PetSprite::GetLedgeNearby` 12; 117: `AlpoSprite::DoDefaultPhysics` 175; 118: `Area::LoadAreaLoc` 13; 121: `Area_ScreenSaver::RealExitArea` 7; 123: `BannerSprite::Draw` 8; 124: `CharacterSprite::GetHoleToDigUp` 20, `CharacterSprite::GetPillowWeWereDroppedOn` 8; 127: `pfvector<DictionaryWordToken>::Allocate` 11; 130: `Genome::StreamIn` 29; 131: `Host::GetHostList` 10; 139: `PetSprite::CreateHeadShot` 84, `PetSprite::RunUpdate` 7; 142: `PetzInfo::StreamIn` 96; 144: `Sprite_Adpt::FixRects` 23; 146: `Sprite_Case::InitCase` 10, `Sprite_Case::SetUsed` 8; 148: `Sprite_Door::FixRects` 9; 155: `ToySprite::MoreAwayFrameTo` 8; 171: `Sprite_Crpt::CheckForUnroll` 44; 172: `Sprite_Danc::RunUpdate` 67.
4. Read in both listings by C, 2027-01-02, every reported line; which value it is on each side:
   - `GetStrongestTerritoryMarking` (124): **matched** now. All four fields were the right ones, the tool named only the other base of the pointer (`m_place` in ours, `m_strength` in the exe). But 14 source lines for 17: the number, the place and the distance stand in locals of their own.
   - `Clothing()`, no fault: `this` of `BallAttachInfo::Init` is `info` + 0xdc on both sides, of `InitFromLnz` the same `info`; the six fields that `ClearBeingWorn` sets in the exe are those ours sets in place, with the same values.
   - `AddClothingInfo::DoPutOn`, no fault (`FlatClothingInfo::DoPutOn` is `same`): all lines are the list `balls`, which the exe fills through `_copy` and ours in place; the same slots `[esp+0x18]` and `[esp+0x1c]` at each use.
   - `Personality::ReinforceAssociation` (97), no wrong value: the second sprite of the token after it was cleared (`Detach` called or in place), and the goal attitudes, from `GetGoalAttitudes` called or in place. The exe asks once more whether the sprite is 0 before it clears it; the value asked is the same.
   - `~PetzInternals` (139), no fault: the number of elements of the two lists, asked by the loop of `_destruct` in place in the exe, and handed to it as an argument in ours; `[this+0xd8]` is asked in place in ours and inside `~XDLink` in the exe.
   - `SaveAPet` (142), no fault: `ofstream` lies 4 bytes lower in the exe, whose frame has one slot more; the other two values are the ends of the buffer of `checksumbuf`, in place there.
   - `PetzInfo::StreamIn` (142), no fault: `GrowSize` in place in the exe for the list of comments and the third list of history, called in ours; the byte read into the place of the argument is `isPregnant` on both sides; `returned` in a function without a result.
   - `GetVisualBreedFromBreedName` (74), no fault: the number of files of toys and of areas, asked by `FindLoadInfo` in place in ours and called in the exe. All five ways of the table lead to the same list.
   - `BuildGotoMenu` (72), no fault: `returned` without a result; the temporary `mystring` lies in ours where earlier a number was. The two flags (more at home, more on the way) have each other's place and are set and asked alike.
5. Read in both listings by D, 2027-01-02:
   - both `Draw` of `Sprite_CClo` and `Sprite_TClo`: **fault**, the floor of a spot was taken from `place.bottom`, the exe subtracts `place.top` (`[esp+0x34]`). Corrected; with one `i`, `piece` and `place` for all loops both are **matched**.
   - both `RunClicks`: **fault**, `m_waits.SetZero()` stood inside the question for the first piece; the jumps of the exe lead to before the `rep stosd` (0x491, 0x544). Corrected, one instruction's place is left. The output for `Sprite_CClo` had been taken for a false alarm.
   - `AlpoSprite::DoDefaultPhysics`: **fault**, the ledge found is set to 0 at the top (0x4d, read at 0x247b); ours left it unset and cleared the size of the list instead. Corrected.
   - `RunUpdate` of `Sprite_Danc`, no fault: earlier contents of the place for a result, and the high half of a double. Apart from that x is now asked before y.
   - `PlanMate::Execute`, no fault: the argument is y on both sides, the height of the stack was wrong between two virtual calls.
   - `StateHeld::Execute`, no fault: `operator=` and `~XTSmartPtr` in place on one side; the four flags and both sums are the same.
   - `StateMetascript::Execute`, no fault: the places for the results of `SetDrawPoint` and `SetVelocity`.
   - `PopScript`, no fault: 0x10d5 and 0x10e1 join the skipping of the last of six elements with another end, 0x18a5 and 0x1940 the clearing of the pointer at 0x3378.
6. Read in both listings, every reported line, no wrong value (2027-01-02, piece A):
   - `DrawFilmstripImage`: the colour asked -2 is the argument or the converted one on both sides; the five arguments of `Rectangle` are left, top, right + 1, bottom + 1. The names of the places were 4 off between the four `GetOrigin` calls, on both sides; `slots.py` is corrected (a call that gives an object back takes the place for it, whatever a later call needs), and the lines of `Rectangle` now differ by `SetNull` only, called or in place. Form corrected: both clip tests and the key.
   - `DrawFilmstripImageScaled`: the exe's rectangle for the last `GetBounds` is its own, ours lies in the place of `GetScaledRect`'s. Form corrected: the key, and `bytes` is 1 before it is asked.
   - `LoadJPGFilmstrip`: `this of virtual 8` is what is left in ecx at a C call through a pointer.
   - `DoMixSpot`: the ramp's base called, or index and (index + 1) * 10 in place: the same sum.
   - `MakePictureFromBuffer`, `MakePictureFromRect`: `returned` is the address behind a catch block; `GlobalLock` gets `GlobalAlloc`'s result on both sides; the height from a register or read back from the field just stored.
   - `XCopyBitsTransparent`: `+=` of `XTRect` called in the exe, in place in ours; all later values the same.
   - `CreatePetzPalette`: red, green and blue are bytes 0, 1, 2 of the same colour, stored in the same fields; once from memory, once shifted.
   - `Parse` of `XFurInfo`: unused results in exchanged temporaries; `AppendAllocate` called or in place.
   - `Linez::StreamOut`: the address of the handler, and two added fields loaded in the other order.
7. Read in both listings, every line that differs or whose jump target moved and not only the reported ones, 2027-01-02 (B): ten functions, all false alarms, no fault.
   - `Filter` of `GoalChaseSprite`, `GoalNewbornWriggle`, `GoalPushWithNose`: the question is that of `Detach` ("am I alone in the ring", next against itself), in place on one side and called on the other, and the temporaries have changed places (0x14 and 0x24 in ChaseSprite, 0x18 and 0x28 in PushWithNose). In NewbornWriggle the answer of `second != g_EmptySprite` lies in al there, in a byte on the stack here.
   - `Filter` of `GoalFollowSprite`, `GoalWatchObject`: the further questions are the one for 0 in `operator=` of a smart pointer, in place there; its value is `g_EmptySprite` on both sides, and what is stored in `second` is the same. In FollowSprite `je` jumps over the loading of `g_EmptySprite` only where eax is that 0 already.
   - `FilterGoal`, `GenerateNewGoal`, `EventPet`: `returned` in functions that return nothing. The tables of the `switch` in `EventPet` lead to the same cases.
   - `EventUnfamiliarSprite`: the same question, once for each of the two smart pointers to a ledge in the temporary token (0x11c there, 0x12c here); the other one is called.
   - `XDrawClipCircle`: followed local by local (size 0x3c there and 0x50 here, row 0x30 and 0x2c, width 0x24 and 0x20, first 0x2c and 0x28, last 0x38 and 0x30, clipRow 0x28 and 0x24, clipThick 0x34 and 0x3c, innerWidth 0x4c and 0x44, innerDelta 0x50 and 0x48, delta 0x54 and 0x4c, i 0x20 and 0x54): the same sums, questions, colours and steps in all three loops. The origins differ because `getOffsetTable` is a call there, so its result has another name. The `WAY` line: ours stores at `esi + ecx` before `inc ecx`, the exe at `esi + ecx - 1` behind it, the same byte.

**After a change in `tools/`.** To every key of the shared store come all of `tools/*.py` but the tests, so any change there, a comment too, empties it: the next full check makes everything anew (2 minutes alone, 8 to 9 with others at work). And `jumps.py` and `touches.py` stand on `slots.py`: after a change of it run both with `--check`, and look at each row whose findings have changed in both listings before `--read`. On 2027-01-02 that were 8 rows and then one more. A frame with `push ebp` in front has the number of the exception state at `loc-8`, which `jumps.py` does not leave out: such a `NUMBER ... stored` is no finding (`GoalSpraySprite::Filter`).

**The height of the stack** (`slots.heights`, used by all three) is no longer lost in any row `works` or `open`, and in 19 of 6,426 functions of the exe, all of them matched or from the library. What had been missing: frames that end with `mov esp, ebp`, `__chkstk`, calls through a register that holds an import (`call esi`), tables of a `switch`, the further argument of constructors of iostream classes, and for calls through tables the rule that a later call with known arguments, or `add esp`, shows what they did not take. If one is lost again, look for an instruction of this kind first.

The first run found one real fault in 209 rows: `DeliverOffspring` set the time at 0x18 of the family record for 0x14. It also reports `XCopyBitsTransparent` as it stood before that day, with y for x, which a line-by-line reading had passed.

**The `open` rows read with both tools** (2027-01-02). `python tools/touches.py --parked open` lists those with differences. 23 became `works`; one fault came out, `GoalChaseSprite::Filter` had the factor 1.0 for 10.0. What the tools and a reading of their lines say about the rest (the rows themselves are not marked for it):
- Only the inliner or registers, so `works` after `slots.py` and a reading of each line: `MoveFrameRectBall`, `SetStackedSprite`, `DoDynamicBallSizeMods`, `GetCartesianCoordinates`, `GenerateDiffFrame` (36; the last two have the exe's number of source lines since 2027-01-02); `CatzExtendLegLength` (41: `VectorLength` in place once more, `VectorAdd` called once more); `ThisPetIsStillHere`, `PreparePopupMenuOnStage`, `DoNameAndAdoptPetDialog`, `DoRestorePetColor`, `SplashDlgProc`, `UpdateVoiceRecPracticeDialog`, `PaintTextToDlgItemHANDLE` (73); `CreatePet`, `ImportAnyPetz`, `ReadColorFromLnz`, `GetDogColor` (132); `DetachSprites` (124).
- Cleared up by reading both listings (2027-01-02, piece A). `HitColorGroupTest`: a fault, matched now. The exe steps only the counter and not the place of the spot, so every round asks the last spot (a mistake of the original); ours went through all of them. What showed it was the one line `ONLY ours constant: 0x90`: **a step that one side alone has is a fault until the other side's loop is read**. `jumps.py` has a line of its own for it, `STEP`. It names 11 rows, all read in both listings, no fault: a copying or clearing loop in place on one side and called on the other (`DoPutOn`, both `operator=` in object 1, `~PetzInternals`), or the same address by `add` or by `lea` (`Parse` of `XFurInfo`, `XResizeDib`, `InternalLoadPicture`, `Allocate` and `SetSize` of the list of `DictionaryWordToken`), or the same sum outside the loop (`CheckForPetToComeOut`). `DrawEyeball`: the four pushes were a wrong height of the stack and are gone; but a fault none of the three tools reports: the exe keeps `turn` before its sign is turned and takes a third of that one, ours of the turned one. `works` now. `AreRawFramesEquivalent`: no fault, `works`.
- `DrawPetzInfo` (73): the 16 bytes were no further rectangle: `place` and `info` belong to the function, not to blocks, so they share no place with `area`. Only x and y in each other's register are left.
- `DisplayBallzFrame` (36) was NOT only the inliner: `XCopyBits` stood the wrong way round (the picture behind was copied onto the screen instead of the screen into it). Corrected 2027-01-02; `origins.py` shows it as `this` and argument 1 exchanged. The same on both sides since.
- `operator*` and `TransposeTimes` of `XRotation` (50): match since 2027-01-02, see "The order of a sum" in `docs/compiler_habits.md`.
- Not read in full: `FindFetchToy`, `FindRideableToy`, `StateBeOnLedge::Execute`, `ReactToVoiceInterpretation`, `ConstructGenome`, `DrawSprites`, `RemoveItemFromPet`, `~Oberon`, the constructor and destructor of `ScriptSprite`, the destructors of the two closets.

## Progress
`progress.py` compiles everything that changed, 4 at a time, and compares anew. No list by hand goes in. A function counts once, and not if another file has a copy that differs (one exception: a copy the linker threw away, see above). Before a merge: `--save FILE` on the old state and `--against FILE` on the new one; exit code 1 and `LOST` if a matched function is gone. Changing a common header can do that. It also prints `notice, functions in a worse order` for each object in which more functions than before stand in another place than in the original (as many as have to be taken out so that the rest is in order). That is no failure, because headers turn it at times, but read it before a change is believed: on 2027-01-02 an order of classes that made two functions match and lost none was refuted by it.

An object from `build/` is only used if source, headers, flags, compiler and the object itself are unchanged.

## The full check
`python tools/run_tests.py` is all of it: every test, the tables of `make_map.py`, `make_calls.py` and `make_classes.py` made again and compared, `progress.py --fresh`, whose numbers it prints, `jumps.py --check` (see above) in three parts, `touches.py --check` in two, and a trial link of all sources (`docs/linking.md`). Running those by themselves as well adds nothing. `--list` names every test.

How many parts run at once is measured before each start (`tools/room.py`, `Room` in `run_tests.py`): 2 processors and 3 GB of memory stay free, at most 12 processes, at least 4 however busy the computer is, 1 if memory is short. `-j` is not needed. Full checks of several worktrees run one after another (`room.turn`): a second one prints what it waits for, and goes on by itself when the other ends or is killed, or after 30 minutes. A part that fails with a line of Windows, Python or the compiler that memory or resources ran out (`room.LACK`, such as WinError 1450) is run once more, alone, at the end; the second result counts, and the output says `AGAIN`. The trial link and the parts of `jumps.py --check` and `touches.py --check` wait for `progress.py --fresh` and take the objects made there in the same run. With others at work the processors are the limit, not the order: then little is gained.

- A new test class in `tools/test_*.py` is found by itself. The number of tests that ran must be the number in the source, and a skipped test counts as failed.
- Three things are kept between runs. One is `build/original.pickle`, whose key covers the exe, the tools that make it, Python and capstone; `make_map.py` and `test_map.py` do not use it.
- The second is `build/kept/` (`tools/kept.py`): the evidence on the classes, the analysis of the calls, the functions and names of the modules, and the stand-ins. The files each was made from are not listed by hand but noted as they are opened, with hashes; a change in one of them, in any `tools/*.py` but the tests, in the exe or in Python makes it anew. The tables themselves are made and compared in every run. After a change in `tools/` a run costs about 50 processor seconds more. To be sure of a doubt: delete `build/kept/`.
- The third is `build/shared/` of the **main checkout** (`tools/store.py`), which all worktrees share: compiled objects, trials included, and the comparisons of `jumps.py`. Both are found under the hash of the source, its headers, flags and compiler, a comparison else under its two listings; to both come all of `tools/` but the tests, the exe, Python and capstone. So after a merge, or while others check the same, nothing is compiled or compared twice. Each file begins with its own hash and is put in its place whole; what was not used for 3 days goes.
- **What shows that the shared objects are right is `progress.py --fresh`**: it compiles every source anew in every run, never looks there first, and fails if the object under the same key is not the same. `fresh=True` in a tool means just that. The tests of the cache, of the compiler in any folder and of compilers side by side (`SHARED = False`) do not share either. The other tests compile their changed copies only if nobody has yet; what they test is the checker.
- The two parts in need of the same large result (`TOGETHER` in the file) share one process. Two of them at once would also write the same `build/classes/skeleton.cpp`.
- `flow.py` and `evidence.py` go over all functions three times. A function whose questions about types of fields get the same answers as the time before is not followed again.

## Easy parts for later
- Objects 53, 77, 105 and 197 to 220 have nothing but the initialisers of the common header, as 196, which is complete.
- Objects 8 to 33 are the JPEG library 6b of the Independent JPEG Group, free source, compiled as C++. It is not on this computer.

**The size of the register counts with a constant** (2027-01-01). `and dl, 0x36` beside `and edx, 0x36` is another number, as the upper bits stay: `GoalGreetUser::Execute` chose 0x28e for 0x18e in a row marked `works`. `jumps.py` knows the difference since then (`NUMBER`). A first run over all 354 parked functions found four mistakes in three of them: `GoalReactToYesNo::Execute` set `m_139` to true for false (`works`; it matches now), `PreparePopupMenuOnStage` had both questions after `m_isCockroach` turned round, `PetzInfo::SaveAPet` asked `good()` for `!fail()` (the exe tests `state & 6`, so the end of the file is no failure). The turned questions came out as `UNSURE`, since both ways lead to the same next question: read those too.

**What a `catch` catches stands only in the exception tables** (2027-01-01). `catch (...)` for `catch (ErrorType)` changes the program and not one byte of its code. `tools/catches.py` reads the tables of both sides, `jumps.py` shows a difference as `CATCH`, and `jumps.py --check` refuses a `works` row that has one, marked as read or not. A first run found five in rows marked `works`, all corrected: `CDxSound::Init` (not const), `MakePictureFromBuffer` and `MakePictureFromRect` (everything), `InitPetSprite` (`ErrorType`), `WinMain` (`ESSEarlyAbortError`); none in the rows marked `open`.
