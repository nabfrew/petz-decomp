# The classes of the exe

`docs/classes/*.csv` holds every class of `Petz 4.exe`, with bases, virtual tables, functions, sizes and
fields. `python tools/make_classes.py` makes it again (half a minute), `--check` compares. One class:

    python tools/classes.py XSprite              as a C++ declaration, with places, slots, sizes and reasons
    python tools/classes.py XSprite --vtables    every slot, inherited ones too
    python tools/classes.py XSprite --frame      a frame to copy into a header
    python tools/compare_headers.py [Goal.h]     the headers in include/ against this map
    python tools/make_header.py XSprite --spec F the declaration as a header has it, with what F knows by hand

## What is known, and how surely

| | number | how sure |
|---|---|---|
| names of classes and structs | 974, 702 of them not from templates | true, from RTTI and decorated names |
| of these with a class description (RTTI) | 533 | bases, their order, places, virtual or not: proven |
| only through functions / only named in signatures | 339 / 102 | bases of these are not described; a guess where given |
| virtual tables | 742 | every slot: function, name and declaring class proven |
| sizes | 728 proven, 48 likely, 198 unknown | see below; without templates 492, 42, 168 |
| fields | about 2,650 | place proven for 2,450; type proven for 290, likely 220, guess 430, else only the width |
| enums | 101 | names true; values known for 7 |

**Proof by the compiler.** `tools/prove_classes.py` writes the bases, virtual functions and sizes of 523
classes into one source in `build/` and compiles it with the original compiler. All 523 come out as in the exe:
17,164 slots in 737 vtables, 514 class descriptions, 137 tables of virtual bases. So the order of
bases, the order of virtual functions and the places of all bases are right. The proof says nothing about
single fields (filling there), and a size is proven by it only as far as another base stands behind the class.
Left out are the library's streams and the classes made from them (`chksum_ostream`, `chksum_streambuf`,
`myistrstream`, `ostrstream`) and `type_info`: their real headers come with the compiler.

**Sizes.** Proven: the number given to `operator new`, the step of arrays and of vectors, the place of a virtual base plus its size. Likely: a base or member with no room for
more between the last byte used and what follows. Unknown: `at_least` and `at_most` give the limits. No two
sources contradict each other.

VC6 rounds a class argument passed by value up to a multiple of four bytes. Two test structs of
three and four bytes both give `ret 4`. An argument occupying n bytes bounds the size to n−3 through n.
The three-byte color declarations in the headers satisfy that bound.

**Fields** come from the machine code: each access through `this`, or through a pointer whose class is known, is
put down to the class it belongs to. `type` is proven for members with a constructor or destructor of
their own; `likely` where a function returns the field or several uses agree; `guess` for one use. Names of
fields are never true: `name_by_function` is taken from GetX and SetX, `petz_re` is what petz-re says in its own
words (`tools/class_notes.csv`, collected once by `tools/import_notes.py`).
Of 365 places where petz-re says something, the code touches 300. In 26 of those petz-re names a width or a type:
all 26 agree with the code. One note lies beyond the end of its class (`GoalSleep` + 0x16c, probably the token).

## The tables

- `classes.csv`: size with reasons and limits, counts, home object, proposed header, result of the compiler.
- `bases.csv`: direct bases in the order of declaration. `pointer_at`: the pointer to the table of virtual bases.
- `slots.csv`: per vtable one line `all` with the number of slots, then only what the class declares or overrides.
- `functions.csv`: all functions and static members. `inline`: may stand in the header (compiled wherever used).
  `made`: made by the compiler, there is no written one. `only in X`: the name is only in a module of the game.
- `fields.csv`, `enums.csv`, `templates.csv`, `uses.csv` (class to objects), `headers.csv` (order of writing),
  `contradictions.csv`.

## What to keep in mind when writing headers

- Overloads of one name stand in the vtable in the opposite order of their declaration (proven again here for
  all classes). All other new virtual functions stand in the order of declaration.
- `XSmartObject` (12 bytes: vtable, next, previous, from `XDLink`) is a virtual base of `XSprite` and `Host`, and
  so stands once at the very end of every sprite. A method that overrides a function of such a part gets
  `this` pointing at the part: `~Host` starts from object + 0x21c. The offsets in our tables are those in the whole object.
- `AlpoSprite` = `ScriptSprite` at 0, `Host` at 0x3430, `BannerAble` at 0x364c. `PetSprite` = `CharacterSprite` at 0,
  `StateMachine` at 0x3d08. `DownloadArea` = `Area` at 0, `XSound` at 0x684, `BannerAble` at 0x7b4.
- `BehaviorToken` stands between `InteractionToken` and `GoalToken` / `PlanToken`.
- 38 slots are pure. All have names; 12 come from breeds and toys, since no class of the exe defines them:
  `InitBreedSprite`, `InitPersonalityBiorhythms`, `MapBreedSpecificAction` in `PetSprite`, and `NewNewCrum`,
  `NewNewSeed`, `PlayBugSound` and the like in `Sprite_*`. The access of these is that of the derived class.
- `DebugInfo` and `DebugStackInfo` are bases without bytes of their own, as far as the exe shows.
- Fields of a derived class are used in two base classes: `CharacterSprite::DetachSprites` and others read fields of
  `PetSprite`, `ScriptSprite::DoLocationClipping` one of `AlpoSprite`. The source must have cast `this` there.
- All bases are public: RTTI marks private and protected ones, and none is marked.
- No class is called struct in one name and class in another.

**`tools/make_header.py`** writes this declaration: bases, virtual functions in the declared order (overloads
turned round), inline functions in the order of their copies, the rest by address, access, statics, fields with
filling where nothing is known. A small text (`--spec`) adds what only a reader knows: types and names of fields,
bodies, what the compiler made and is to be left out. `NO BODY` marks inline functions still without a body. The
headers from `XSound.h` to `PetSprite.h` and the toys were written with it; they are now sources, to be changed by
hand. `tools/test_make_header.py` keeps their vtables equal to those of the exe.

## Against the headers of part 1b

Whole matched objects agree: `XBrain` (10 fields, 44 bytes), `StateMachine` (68), `SliderWindow` (924), `WatchWindow` (532).
`tools/compare_headers.py` measures every header of `include/` (374 classes, 924 of their fields are found in the code
too) and ends with an error if one cannot be measured. Nested classes are measured as `Outer::Inner`; static members,
references and bit fields have no place to ask for and are left out. Current differences follow. A size that the exe settled against the map
stands with its reason in `config/class_sizes.csv` and counts there:

| header | written | map | |
|---|---|---|---|
| XDrawPort.h `XRGBColor_tag` | 3 | 1 to 4 | a two-byte read at 0x0 overlaps green at 0x1 |
| Stack.h `DebugStackInfo`, XLibraryList.h `DebugInfo` | 1 | 0, likely | empty classes: no contradiction in fact, as a base they take no room |

`XBallzDataBase` and `XBallzQuick` are 2,440 (0x988) bytes, proven by the exe, the map is wrong:
- Functions of `XBallzDataBase` and `XBallzQuick` themselves use 0x188 of their own `this`, not only those of `XBallz`:
  `DoInitBallz`, `DoReloadLinezFile`, `LoadBallzHeader`, `FirstTimeBallMods`, and the constructor of `XBallzQuick`, which
  writes one size for each ball from there on (`lea ecx, [ebx+188]` at 0x105, `mov [ecx], esi`).
- What stands there is a `pfarray<int, 512>`: `?InitBallSize@XBallzData@@QAEXAAV?$pfarray@H$0CAA@@@@Z`. 0x188 + 512 * 4 = 0x988.
- In `XSex` the unwinding of the destructor has an `XBallzQuick` at 0x1e274 and the next member at 0x1ebfc: 0x988 between them.

Why the map took 0x188 for the end is guessed: it follows plain places, not an array behind a `lea`, and its next
sign was the first field of `XBallz`.

43 more only have no name in the exe: 26 of the JPEG library (jpeglib.h, jpegint.h), which is C and leaves none, and made-up
names: Filmstrip.h `FilmRect`, `FilmFrame`, `FilmHead`; PetzInternals.h `NoticedSprite`; XBallGroup.h `BallzHeader`, `BallzData`; PetzCommon.h `StackTraceInit`;
ScriptSprite.h `ScriptPlace`; Stack.h `StackState`; ViaVoice.h `SmArg`, `SmVocabWord`, `SmHeardWord`; XBallz.h `AddOffset`,
`BallSizeMod`, `XBallz::PaintCache`, `XBallz::AddGroupMask`; XLibraryList.h `XLibraryListSmall::Instances`.

## Which headers, in which order

`headers.csv` proposes 294 headers. The names are likely where a source file of that name is known, else
guesses, and whether several classes shared one header is not known. No two need each other in a ring. The
order puts first what most objects wait for:

1. `PfVector.h`, `XPoint.h`, `XDLink.h` (with `XTSmartPtr`, `XSmartObject`), `mystring.h`, `XMemory.h`: small, no needs but each other,
   and used by 13 to 118 objects each. This is the smallest useful step.
2. `xdownload.h`, `Wave.h`, `DxSound.h`, `XSound.h`, `XRegion.h`, `XSprite.h`.
3. `BallState.h`, `LoadInfo.h`, `ScriptSprite.h`, `BannerAble.h`, `Host.h`, `AlpoSprite.h`: 113 objects need `AlpoSprite` whole or
   something that does. The step that opens most of the program.
4. `CShlGlobals.h` (94 objects), `Oberon.h` (73), `XAbstractDraw.h`, `XDrawPort.h`, `Filmstrip.h`.
5. `CharacterSprite.h`, `XStateMachine.h`, the tokens, `PetzInfo.h` and what it holds, `PetSprite.h` (51 objects), then `State.h`, `Goal.h`, `Plan.h`.
6. `CursorSprite.h`, `ToySprite.h`, `Area.h`, `Match.h`, then each toy and area by itself.

## Open

- Sizes of 89 classes that have functions, among them `Oberon` (100 or 104), `PetzApp` (100 or 104), `XTexture`, `XSex`, `PetzInfoPOD`.
- 1,700 fields have only a width. Fields that nothing touches do not appear at all.
- Values of 94 enums (`UAction`, `EventName`, `PetGoalName` ...). The numbers of goals are constants in their constructors.
- About 560 of 6,400 functions where the stack could not be followed to the end give fewer fields than they could.
