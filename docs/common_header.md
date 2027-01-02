# The common header, `include/PetzCommon.h`

What every file of the game includes, and how far that is proven. Second round: part 2g, 2026-12-31. `tools/header_measure.py` measures all three traces that a header leaves in the exe.

## 1. Static members: solved
**Every declared static data member of a class takes exactly one number of the initialisers (`_$E`)**, whatever its type and whether it is used or not. Trials, with build 8447:

| Declared | Numbers |
|---|---|
| static data member; local static with a constructor in an inline function; static member of a template that is used | 1 |
| constant or static with code for its value or a constructor | 3 |
| the same with a destructor | 5 |
| reference bound to a temporary | 4 |
| constant without code, `extern` object, enum, class, plain local static, `throw`, string, table | 0 |

So an object's first number of its own, less 42, is the number of static members it has seen. `python tools/header_measure.py --statics` gives it for all 220 objects; 193 have no initialiser of their own and say nothing. **The base is 33.** The classes of the engine that have no reason to be missing give 33: `XApex` 4, `XDrawPort` 15, `XAbstractDraw`, `XLibraryList`, `XRotation`, `XIntRotation`, `XTexture::XTiled`, `XSkeleton`, `XSpeciesInfo` 2, `XSystem`, `XSound`, `XDownload` 2, `XDownloadBase`, `XBallzData` (in place of `XCursor`, which was guessed first; see below).

| Object | Seen | Beyond 33 | |
|---|---|---|---|
| 43 XDrawPort | 33 | 0 | all 8 numbers as in the exe, `Vertex4List` (3) in the .cpp |
| 48 XLibraryList, 50 XRotation, 52 CDataFile | 33 | 0 | right in a trial with their statics defined |
| 60 XSkeleton | 33 | 0 | so `XSkeleton` and `XSpeciesInfo`, both at home here, are in the 33; shown with a stand-in for the static |
| 47 XGUID | 34 | 1 | `XGUID::c_InvalidID`; object complete |
| 2 DxSound | 40 | 7 | `CDxSound` 6, `CSoundInfo` 1; both numbers as in the exe |
| 36 XBallz | 35 | 2 | `XBallGroupMaster`, `ClothingInfo::s_ClothType`; both numbers as in the exe |
| 68 Xtexture | 35 | 2 | `XCustomRemaping` 2; both numbers as in the exe |
| 51 XPhenotype | 35 | 2 | `FurColor` 1, `ClothingInfo::s_ClothType`; number as in the exe |
| 44 Filmstrip | 39 | 6 | `Filmstrip::Data` 1 (its body stands in the .cpp: 68 does not see it), `WarnErr` 5: the file includes WarnErr.h, and all ten initialisers then have their names |
| 64 XStage | 43 | 10 | unknown |
| 141, 128 | 49, 54 | 16, 21 | headers of Petz, not worked out |
| 137, 123, 117, 124, 127, 138, 146, 118 | 65 to 75 | 32 to 42 | the same |
| 71, 142, 144, 73 | 81 to 89 | 48 to 56 | the same |
| 87 SBehaviorRegistry | 176 | 143 | ours sees 160: 16 are missing from its other headers |

**`XBallzData` is among the 33, and one class that was guessed there is not [P]; that this one is `XCursor` is guessed [F].** `XIntRotation(BallState)` has the body of the inline `XBallz::sRotatePoint` in it, so object 50 saw the class `XBallz`, and with it its base `XBallzData`, which has one static member; and it sees no more than 33. Measured on all sources, which initialisers have another number than in the exe:

| common header | `ClothingInfo` | 36 | 50 | 51 | compiler-made that match | of the four that hang on the number of names |
|---|---|---|---|---|---|---|
| `XCursor.h` | apart from `Clothing.h` | right | one too high | right | 1,289 | 3 |
| `XBallz.h` in its place | apart | one too low | right | one too low | 1,288 | 4 |
| **`XBallz.h` in its place** | **seen by `Clothing.h`** | right | right | right | 1,291 | 4 |

The third is in the source. 36 and 51 alone cannot tell the first from the third: both use `Clothing.h` and `XBallz.h`, so one member less in the one and one more in the other cancel; 50 uses `XBallz.h` without `Clothing.h` and can. So 36 sees `XBallGroupMaster` and `ClothingInfo::s_ClothType` beyond the 33, 51 `FurColor` and `ClothingInfo::s_ClothType`.

Which class goes: **not `XTexture::XTiled`.** Its static has its home in object 68, which therefore sees it in any case; were it not among the 33, 68 would see 36, and the exe has 35. Tried on all sources with `XCursor` kept: the two initialisers of 68 (`_$E77`, `_$E80`) are lost, all else is the same. `XCursor` has the weakest evidence of the rest: no object of the engine but its own (39) uses it, and 39 has no initialiser of its own that could tell.

**The functions of XStruct.cpp are declared in XStruct.h** (supported, not proven). The order of two loads in `start_pass_main` (17), `start_pass_1_quant` (31), `PlayCachedSound` (2) and `StreamOut` of `XFurInfo` (46) hangs on the number of declared symbols. With the true declarations that object 50 needs in `XRotation.h`, two of them were lost; with all 23 declarations of `XStruct.cpp` besides, not a chosen number, all four hold. Between 9 and 34 further names do it (12 fails), so this is one hint among several possible.

**What is proven and what not.** Proven: 33 members, all behind the constants (before them they would shift `_$E18` to `_$E39`). Very likely: which classes. Each of the 33 is in the exe, but another set of the same size cannot be ruled out by counting: one that nothing uses and nothing defines leaves no name. Not proven: the order of the headers, and whether they are included by the common header or by one that all these files have besides.

**What 68 says about `XTiled`.** 68 sees 35: the 33, and the two of `XCustomRemaping`. `XTexture::XTiled` has one static and is counted in the 33, so the number fits here exactly. It is no proof that every file sees `XTiled`: 68 needs its own class in any case.

**Names the exe shows and the common header lacked** (part 3a). All decorated names of the maps were compared with the classes of the headers that `PetzCommon.h` brings, and with the free names at home in their objects. Put in one after the other, in an order fixed before measuring; each line holds those above it:

| Step | Evidence | Lost of the four functions | Now |
|---|---|---|---|
| `XTexture.h` whole | names, vtable, bases | `start_pass_1_quant` | in |
| `pfvector::AddTail` | `GetAllVocab` matches; name guessed | `StreamOut` of `XFurInfo` | in |
| `GetPetzString` | at home in 7, called from 12 objects; which header is guessed | `PlayCachedSound`, `StreamOut` | in |
| `XTVector3::operator*=`, `/=` | compiled in 59 | none | in |
| `theCosTablePtr`, `theSinTablePtr` | external names of 66 | `start_pass_main` | out |
| `CXRGBColor` | at home in 66, used by 44 | `start_pass_1_quant` | out |

**The rule**: a name that only its own file uses has no evidence for a header; a class with a header of its own that a user includes by name has none for the common one. So the last two are out: the address of each pointer stands once in the exe, in `InitMath`, and only 66 and 44 use `CXRGBColor`. Out by the same rule: `PetzNew`, `PetzDelete` (42), `_g`, `_r` (43), `minmax`, `Average` (36), `XTLibraryListPtr` (134).

**What this is worth.** The rule was applied to the last two lines after the results were known. With all six in, 23 of 64 numbers of further names keep all four functions, so a state in which nothing is lost comes about by chance about once in three times. That nothing was lost then therefore supports neither these declarations nor the absence of the two. A later finding for either may go in, and may put the four functions out again. The matches themselves are real; only the place of the declarations is not proven. (With all six the four hold with 1 to 3, 5 to 14 or 24 to 33 further names.)

**Since then** the maintainer has allowed that these four, and no other, fail to match for a time (`CONTRIBUTING.md`, `config/names.csv`). True changes of other headers have moved the numbers: on 2026-12-31, with `main` 8c5d19e, `StreamOut` and `PlayCachedSound` match and `start_pass_main` and `start_pass_1_quant` do not. `python tools/names.py` shows with which numbers of further names each matches now; the numbers above are those of the day they were measured. No declaration goes in or comes out to balance them.

This way is used up. What the exe cannot show stays unknown: inline functions never compiled apart, fields, enumerators, `typedef`s and declarations that nobody defines.

## 2. Symbols: about right
`$T` numbers count what has been declared: 1 each for a function, `typedef`, enumerator, parameter and member, about 8 more for a class. First `$T` number of an object, the exe less ours:

| Object | before | engine headers | and `strstrea.h` |
|---|---|---|---|
| 65 XStateMachine | not measured | -36 | -213 |
| 154 SurfaceMap | +1,665 | +28 | -149 |
| 7 WSystem | not measured | +20 | -157 |
| 43 XDrawPort | not measured | +162 | -15 |
| 3 LinezCache | not measured | +115 | not measured |
| 2 DxSound | not measured | +346 | +169 |

In the numbers of the tool: 59,576 without and 59,753 with `strstrea.h`; the first round expected 59,500, "within about 200". The three files with the fewest headers of their own speak for leaving `strstrea.h` out. But our headers are not complete, so 200 is within the error.

`_WIN32_IE 0x0300` would take away 720, `NO_STRICT` 457 (not possible: the names have `HWND__`), `D3D_OVERLOADS` adds 340 and 120 units of code. None is put in.

**Two loads that hang on it.** `start_pass_main` (17) and `start_pass_1_quant` (31) match only for certain numbers of symbols modulo 64. With the engine headers alone the first is lost; with `strstrea.h` (177 symbols) both match. **More than half of all numbers do that for each, so it is no evidence for `strstrea.h`.** It is in because five objects use it and nothing is lost by it; it is marked as guessed.

## 3. Inline code before the constants: open
With `/YX` functions and initialisers are sorted by the place of their intermediate code, headers and source each counted from their own start. Unit: one function `za[1] = 2;`. With a pad between `_$E18` and `_$E21` the initialisers of object 18 stand as in the exe for **27 or 28 units more**, without `strstrea.h` (13 units) for 42 or 43; no other number from 0 to 59 does it. (With `/YXPetzCommon.h`, see below: 29 or 30, 43 or 44.) Whether the code belongs before or after `_$E18` is open.

**Filled (parts 2e and 2h).** Before the constants now stand, besides what was there: the free functions for points and rectangles and `_fround`, moved from `XDrawPort.h` and `XStruct.h` to `XPoint.h`, 18 units; and `SetNull` and `operator>` of `XTimestamp`, 2 units more. (Since part 3a `XTimestamp(time_t)` stands in the place of `SetNull`, whose name was guessed: the constructors and `StreamIn` of `AncestryInfo` prove it, and the amount is the same.) With them object 18 comes out whole. The amount is narrow: with one more of `Outset`, `Inset` or `Center` (2 or 3 units) it falls out again, and without the two of `XTimestamp` too.

- Proven: that something of about this amount stands there; what the two functions of `XTimestamp` do (both `GetAssociation` of `AssociationMatrix`); the name `_fround`.
- Supported: that these functions stand in these two headers. Two parts found them for different reasons and only together, with nothing added to fit, do they make the amount.
- Guessed: that no other set of the same size stood there; the names but for `_fround`; free functions and not members (as members `XDrawHackSpecular` does not match).

`Outset`, once put in by amount only, is back in `XDrawPort.cpp`. (The 27 or 28 above were measured with a pad; the functions moved are counted differently.) Whoever adds an inline function to one of the first five headers runs `python tools/header_measure.py` again.

Ruled out: `XPolyRegion.h` in front of the constants (30 units, but object 62 puts the functions of `XRegion` behind `_$E39`); `typeinfo.h` (30 on paper; with it object 18 does not come out). `XStruct.h` cannot stand there, it needs `twoPi`. `Exceptf.h` before or among the constants (3 units) and `myistrstream.h` before `_$E18` (14, 13 of them between) do not bring object 18 out.

A second finding: the precompiled header of some files ends behind `PetzCommon.h` and not at the last `#include`. Object 2 shows it: `Exceptf` is put out at its first use, not at the end. `/YXPetzCommon.h` does the same as `#pragma hdrstop` behind the include, and could be one flag for all instead of the pragma in `XBrain.cpp` and `XRotation.cpp`; tried, it matches the same functions but makes object 65 incomplete (`StateMachine` would have to be in the common header then). Decided since, see below. `/YX` with the name of a header that is not included does **not** explain the files without `/YX`: it acts like `/YX`.

Object 60 (`XSkeleton.cpp`, all 36 functions match) is the second with this gap, and object 18's units do not close it: with 2e's in the common header, 222 to 254 units (steps of 4) of code are missing in the source part, before the first function. The cause is that of object 2, code of its own headers. With `/YX` only code behind the last `#include` counts there; with `/YXPetzCommon.h` 184 to 216 units may stand in the headers behind `PetzCommon.h`. That fits the precompiled header ending behind `PetzCommon.h`. Its places in `.bss` are right, by the guessed name of one static.

**Decided in part 3a: the precompiled header ends behind `PetzCommon.h` in every file (`/YXPetzCommon.h`), and `XSprite.h` (with `XPolyRegion.h`), `XStateMachine.h` and `XLinez.h` stand in the common header.** The two belong together; each alone spoils something.

- The flag [likely, by many objects]: with it alone 18 comes out whole, and 1, 2, 36, 44, 46, 49, 51 and 59 get nearer to the order of the exe, without a pad. `~XBallz` and `~XBallzQuick` match. The pragma in `XBrain.cpp` and `XRotation.cpp` has gone.
- What the flag alone spoils names the headers [likely, by the order in the exe]: the inline functions of `XSprite` (62), `XRegion` (55) and `StateMachine` (65) stand at the very end of their objects, as only those of the common header do.
- `XLinez.h` [supported]: 36 goes from 133 to 143 functions in place, 1 from 128 to 135, 60 from 24 to 27; `~XBallzDataBase` and `~XSex` match only with it. Against it: 49 goes from 98 to 90 and 59 from 80 to 77, see below.
- None of the three has a static member, so the 33 stay.
- In all: 3 functions and 2 compiler-made ones won, none lost, and all four functions of `config/names.csv` that hang on names match as it stands. Each of those does so for about half of all numbers, so they are weak evidence.

`ScriptSprite.h` is in since 2027-01-02 [likely]. 56 is its home and cannot do without it, yet with it in the source part 56 is about 70 places off; in the common header all its constants but one are in place and 107 functions stand in order for 99, 60 has 28 for 27 and 68 35 for 33. Against it: 1, which has 133 for 141. But it now lacks units like the others, and with 40 of them all its eight constants are in place, which no number did before. What it cost before (`~XBallzDataBase`, or functions that hang on names) it no longer costs: nothing is lost. `XStage.h` is not in: in front of it or behind it no order changes; and when it was tried first `GoalRunAwayFromSprite::Filter`, `StateUserTugToyTugging::Execute` and `LooksChromosome()` were lost.

**The order of functions read as a witness** (2027-01-02, second time; every object, `.text` against ours).
- `myistrstream.h` stands before the free functions in `PetzCommon.h` [supported]: object 1 puts `commaOptional` right before `dprintf`.
- `Filmstrip.h` is in the common header [likely]: 44 puts `GetBits`, `GetBounds` and `GetRowBytes` at its very end, as only inline functions of the common header stand.
- The members of `XTSmartPtr` (`XDLink.h`) have an order that all objects share: `_parentDied`, `Detach`, then constructor and destructor, all behind `operator=` [proven, 20 objects for and none against; ours had 97 against]. Members of a template come out in the order of their **definitions**, classes in the order in which they are instantiated, so in the order of the headers.
- With a pad of 450 units in front of `myistrstream.h` the constants stand in the right place in 56 (30 functions out of place, then 2) and nearly so in 43; but `LoadDownloadedScripts` and `BehaviorChromosome()` stop matching, 1,552 bytes fewer match, and 1, 44, 49 and 59 do not get better. So a large header may be missing between the constants and `XSprite.h` [supported by 56 alone]; which one is open. A pad is no source and is not in.
- Missing in front of the source after these changes: 1 about 70, 2 about 65, 44 30 to 50, 46 100 to 110, 49 90 to 120, 51 about 80, 59 110 to 120; 36, 43 and 56 none. This takes the place of the table below.

**What is still missing**, in units in front of the first function (steps of 10, measured with `ScriptSprite.h` in):

| Object | Missing | Remark |
|---|---|---|
| 2 `DxSound.cpp` | 70 | as before |
| 44 `Xflmstrp.cpp` | 20 | |
| 1 `Clothing.cpp` | 40 | measured again on 2027-01-02: all eight constants in place |
| 46, 49, 51, 59 | 80 to 90, 70, 110, 110 to 120 | all four need `XFurInfo.h`, no other measured object does; see below |
| 36, 43, 56 | 0 | |

**What 46, 49, 51 and 59 lack: where it stands is narrowed down, what it is is open** (2027-01-02, 20 minutes).
- It is not `XLinez.h` in the wrong place, though it looks so: with that header in the source part the four are nearly right (off by 1, 1, 8 and 8 places for 2, 90, 19 and 28). But 1, 36 and 56 are then far too heavy (30, 71 and 75 places), and all three need the class `Linez` (without the header they do not compile). So `XLinez.h` stands in the common header [likely, by three objects].
- So the missing 70 to 120 units go with `XFurInfo.h`, which the four need and the others do not: inline functions in it, or in a header that it includes. Possible too: part of what we have in `XLinez.h` and `TextureInfo.h` stood there. Nothing shows which.
- Functions with a record in the exe and no caller (`AverageFatList` was one): every one of them in these four and in 1, 2, 36 and 44 is an ordinary function in our sources already. None is left.
- Functions of the exe that our object does not have, because they are put in place everywhere, in these four: `pfvector<MarkingGroup>::Allocate` (46) and `pfarray<int, 15>::Set` (59). Both are called in the exe, so it is the budget, not the header.
- Every header of `include/` was tried behind the last `#include` of the four. None serves all. `Match.h` puts all constants of 46 in place, `Host.h` those of 59, and both bring the others nearer; but nothing in these four uses them, and it is the amount alone. Left out.

**Functions behind the constants come from unused inline functions** [P: trial]. In 55, 60, 62 and 68 only template functions stand wrong, at the end. If a header has an inline function that nobody uses but that itself uses a class template (`pfvector<...>`: its constructor, `SetN`, `operator=`), the template is instantiated all the same, and that counts at the end of the source part. Members of a template type alone do nothing. With 6 such functions in the common header 62 is wholly in order, 55 to 24 of 25; 18, 36 and 2 do not change. So 62, 55, 60 and 68 lack such inline functions in a header. Every header of `include/` was tried for it at the end of the common one: the effect is greatest with `XFurInfo.h` and `LinezCache.h` together (62 whole, 55 24 of 25, 60 27 of 29), but this was without the flag and is no proof; with it `XFurInfo.h` makes 46 and 59 worse. Those with static members are ruled out by the 33.

**In 36 the amount decides matches** [P: trial]: with the pad `~XBallz` and `~XBallzQuick` match, for only then is `~XDLink` compiled before them and known not to throw. (Since the flag they match without a pad.)

**`_fround` is a template** [proven]: `DrawEyeball` (36) compares the rounded value with a 4-byte `0.0f`, so the parameter is a `float` there, while everywhere else it is a `double`; and 36 has it among the templates at the end of the object. As a template it no longer counts in front of the constants, and 18 then lacks exactly 6 or 7 units. What fills them was found without regard to the amount:

- `Distance(const XTPoint<int> &, const XTPoint<int> &)`: thirteen files had the same function of their own, most with `a - b`, `y * y + x * x` and `_fround`. One form in `XPoint.h` serves all: the root stands in a local (`MouseSprite::IsMouseInDanger` needs it), and `CharacterSprite.cpp` names its two points in the other order. 3 units.
- `Center(rect, in)`: three files had it. With `Move` instead of `+=`, which `Sprite_Hart::Draw` needs. 3 units.

With both, 18 is whole; with neither, or with one alone, it is not. Supported: that they stand in this header. They stand there since 2027-01-01, by decision of the maintainer: sixteen files with the same function are evidence of their own. `GoalGiveGiftSolo::Filter` and `StateUserTugToyTugging::Execute` stopped matching by it and are in `config/names.csv`. Guessed: their names. With one more small function (`IsEmpty`, which two files have; 2 units) 18 falls out again. 

**Functions that turn with the number of inline functions in front** (further ones, 0 to 31, with the two in the header; a trial, like `tools/names.py`): `StateUserTugToyTugging::Execute` matches with 3, 5 to 12, 14, 15 and 26 to 31; `GoalGiveGiftSolo::Filter` with all but 0 and 21; `GoalHairball::Filter` with all but 1 to 3 and 22 to 25. Any of them can fall with the next true function in a common header. Both turn with the number of names as well.

**Their numbers are no trail to what is missing** (2027-01-02, all six on the same source, further inline functions 0 to 31):

| Function | Object | Matches with |
|---|---|---|
| `BehaviorChromosome()` | 130 | 5 to 16, 26 to 31 |
| `LooksChromosome()` | 130 | 17, 18 |
| `GoalRunAwayFromSprite::Filter` | 99 | 7 to 15, 29 to 31 |
| `GoalGiveGiftSolo::Filter` | 99 | all but 20 |
| `GoalHairball::Filter` | 99 | 3 to 20, 25 to 31 |
| `StateUserTugToyTugging::Execute` | 113 | 3, 5 to 12, 14, 15, 26 to 31 |

No number serves all six. The two of object 130 have none in common, though one compilation has to make both match, so for them a number of functions in front cannot be the whole answer. Without `LooksChromosome()` the other five share 7 to 12, 14, 15 and 29 to 31, but that is a third of all numbers, and a range that wide says little. So nothing is looked for by it.

**`GetIdealColor` is in `XDrawPort.h`** since 2027-01-02, by decision of the maintainer; its place in the header is open. Five files had it (`WDraw`, `XDrawPort`, `XStruct`, `Xflmstrp`, `winmenu`). It reads the palette of `XAbstractDraw`, and that class stands in `XDrawPort.h`, so the header is hardly in doubt [likely]; also in favour, `XDrawPort::ColorDistance`, an inline function of that header by the way the linker took it, does the same twice. But tried as a member, right behind the class and at the end of the header, the order of 17 objects is the same each time. (36 seemed to gain one place at the end. That is the order of two thunks, which turns with any function in any of five headers, and with the folder the file is compiled in.) In each place `GoalHairball::Filter` stops matching and the same three objects (169, 186, 187) come into the right order of thunks. So nothing decides the place. It stands behind the class.

What would decide the rest:
- Object 2 needs about 68 units more (from the distances between its functions, about 6 units each) between the common header and its first function: which header of its own is missing.
- Any whole `/YX` file with many small functions and few headers narrows the place of the constants, as 18 and 2 do.
- Object 51: which one static member it sees besides.

## What is known of each header
| | Header | Evidence |
|---|---|---|
| proven | `windows.h`, `mmsystem.h`, `math.h`, `fstream.h` or what they contain | used by the header itself or needed for the numbers 18, 21 ... |
| proven | not `WIN32_LEAN_AND_MEAN` | 25,000 symbols fewer |
| proven | not `<string>`, `<vector>`, `<list>` | they change the numbers 18, 21 ... |
| proven | `XDLink`, `XSmartObject`, `XRefCountSmartObject`, `mystring` between `s_StackTraceInitializer` (guessed name) and `M_PI` | used early in objects 1, 36, 44, 56 but put out between `_$E18` and `_$E21` |
| proven | `cprintf`, `dprintf` after the constants; `XRegion`, `XSprite`, `StateMachine` behind them too, there or in later headers | put out after `_$E39` in objects 1, 4, 62, 65 |
| proven as a set, behind the constants | the engine headers of the section above | numbers of the initialisers |
| guessed | `strstrea.h` | used by objects 1, 3, 46, 49, 132; nothing shows that all have it |
| likely | `dsound.h` (brings `ddraw.h`, `d3dtypes.h`) | objects 2 and 61, which play sound, declare less beyond the common part than `dsound.h` has |
| likely | `shlobj.h` (brings `commctrl.h`) | the only header found with the right size, about 9,600 |
| likely not | `mmreg.h`, `msacm.h`, so not `vfw.h` either | object 4 has them on top; the exe uses no video function |
| likely not | `iomanip.h` | 83 units: `_$E18` would come at 418 |
| likely not | `comdef.h`, `<algorithm>`, `<map>`, `_WIN32_WINNT` 0x0400 or more | too large beside the others |
| no trace | `STRICT`, `INC_OLE2`, `NOMINMAX`; `stdlib.h`, `string.h`, `ole2.h`, `winsock.h`, `shellapi.h`, `commdlg.h` | change no number, or are in `windows.h` already |
| guessed | `stdio.h`, `time.h`; place of `XPoint.h`, `XTimestamp`, `XApex`, the macro `PETZ_THROW` | plain, but nothing proves them |

All these headers came with Visual C++ 6.0. **No DirectX SDK is needed for the common header.**

## 3. What the sources of Petz see besides (part 2g)
Objects 117 (`AlpoSprite.cpp`), 124 (`CharacterSprite.cpp`) and 127 have all seen 70 static members. Two lists that were made apart, each from what its own file uses, came to 57 and 59. What each lacked the other had: 117 lacked `DataValue.h`, `Personality.h`, `DownloadInfo.h` and `VoiceRec.h` (10), 124 `DxSound.h` and `XCursor.h` (8). Three members that the exe names were missing in our headers: `Allele::cBitsDontCareValue`, `DataValue::c_DefaultCenteringRate`, `DownloadInfo::s_DownloadedUserArea`. With these both come to 70, and all their initialisers have the numbers of the exe. [P: the count, twice; L: these classes. 127 has tested the count: with the headers of 117 its first own initialiser is `_$E112`, as in the exe, so it too has seen 70; which classes they are stays likely.] 138 has seen 71 and 146 74, so they probably have the same set and one to four of their own.
