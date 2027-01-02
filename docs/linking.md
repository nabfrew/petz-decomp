# Linking: from objects to `Petz 4.exe`

The original linker, fed with the original's 220 objects in the right order, gives the original's six sections byte for byte, except for time stamps and the entries on the debug information. Our own objects can take the place of any of the 220, and the game starts with them.

```
python tools/link_exe.py                               stand-ins only, compared with the original (8 s)
python tools/link_exe.py --no-standins                 all game objects from source, in build/link_src
python tools/link_exe.py src/Unknown/Obj196.cpp        with this object of ours in place
python tools/link_exe.py --all --out build/link_all    with every file of src/ that can stand in
python tools/link_compare.py "build/link/Petz 4.exe"   the comparison alone
python tools/link_run.py "build/link_all/Petz 4.exe" build/run/ours.png     start the game with it
python -m unittest test_link                           (in tools/) the checks; part of run_tests.py
```
In Git Bash, `export MSYS_NO_PATHCONV=1` before `--option "/OPT:REF"` or `--without "/FIXED:NO"`.

## Linking without stand-in objects

`--no-standins` compiles all sources and links the objects in the original order. It fails on a missing object or an unresolved external. It neither splits the original into objects nor fills in missing functions. To check the inputs, look at `build/link_src/link.rsp` and `Petz 4.map` in the same folder. The game is still needed for resources, exports and import libraries. Keep the resulting exe private, as with the other builds.

The last three unresolved symbols were the exported inline function `XBallz::CalcHalfWidth` and the virtual functions `PetSprite::RemoveSpritesWeDontKnowAbout` and `PetSprite::RemoveRootedSprites`. A successful link alone says nothing about which copy of each inline function was kept, byte equality or gameplay.

## Stand-ins are scaffolding
For the objects without source, `tools/link_split.py` cuts the original into 220 object files. They are pieces of the player's copy: only in `build/`, named `NNN.whole.standin.obj` or `NNN.rest.standin.obj`, their `.file` symbol says STANDIN, a `READ ME.txt` lies beside the exe, and the output begins with `MADE WITH STAND-INS: 219 of 220`. Nothing in them counts as matched. Resources, the list of exports and the import libraries of `SMAPI.dll`, `UVocab.dll` and `verbassert.dll` are made from the original too (`tools/link_inputs.py`). All other libraries are the compiler's own.

What the exe does not say and the splitter chooses:
- Filling after a piece of data is taken as part of it.
- Data that several objects may have brought goes to the first possible one.
- Line numbers are only counted. Their contents are unknown (warning LNK4200, not shown).
- The order in which an object names its symbols. It is worked out from the order of the import jumps.

A source file that lacks functions gets them from a stand-in of the rest, and the output says so. Its functions then stand before the rest, so everything behind them moves: such an exe runs but cannot be compared byte by byte. `Petz 4.map` names the object of every function. A file that has only some of the variables of a data block cannot stand in yet and is reported as LEFT OUT; the output names what is missing. A variable between two objects goes to the one whose initialiser `_$E..` builds or destroys it: `s_DLLsToFree` to 48, not 47, so `XGUID.cpp` can stand in. A static member goes to the only object with ordinary functions of its class: right for all 38 members of such classes whose object is certain, and what puts `s_ErrorPrologID` into 70, not 69. Both rules are for the stand-ins only; the checker does not use them.

## The options, and how they are known
Tried by leaving each out or adding it, all else the same:

| Option | Evidence |
|---|---|
| linker 6.00.8447 | version in the header, Rich header |
| `/DEBUG` | without it: no symbol table, unused functions dropped, `.text` 60 KB shorter |
| `/DEBUGTYPE:BOTH` | COFF: without it no symbol table. CodeView: the exe names a `.pdb` (NB10) |
| `/FIXED:NO` | without it: no `.reloc`, five sections instead of six |
| no `/OPT:REF`, no `/OPT:ICF` | with either, functions disappear. With `/DEBUG` both are off by themselves |
| no `/OPT:NOWIN98` | with it the sections stand every 512 bytes in the file, the original has 4,096 |
| no `/RELEASE` | with it the checksum field is filled, the original has 0 |
| no `/VERSION` | the original has 0.0 |
| no `/BASE`, `/STACK`, `/HEAP`, `/ALIGN` | the original has the usual values |
| `/OUT:".\Petz 4.exe"` | that text stands in the debug entry MISC. It is what Visual Studio's project files write |
| `/PDB` | `C:\Petz\Alpo\Testing\Petz 4.pdb`, in the CodeView entry |
| a `.def` file with numbers | 5,719 exports with numbers up to 7,066 and gaps |
| resources behind the objects; `msvcrt msvcirt oldnames`, then the Windows libraries, then the three small DLLs, `uuid dxguid` last | order of the Rich header, the import tables and the import jumps |

Without evidence, because the result is the same with and without: `/INCREMENTAL:NO`, `/NODEFAULTLIB`. `/MACHINE` and `/SUBSYSTEM:WINDOWS` were not tried. The order inside groups of libraries is one that works, not a proven one.

The section `PFM_univ` is named `PFM_universal_Petz4` in the source: the string table has the whole name. It holds one number, `u_MoreDemonsFromHell` = 666, which nothing reads. It is from object 71, `WinMain32.cpp`: in the string table the name stands between the last functions of 71 and the first imports that 71 needs, and with the variable in our `WinMain32.cpp` it comes to the same place.

### What the order of the names shows
`tools/name_order.py` compares it, object by object. On 2027-01-02:
- In none of our 118 complete objects does a name stand elsewhere than in the original. That is a check of its own, for the names' order is not looked at when a function or an object is counted. Of the others 51 differ.
- Since the same day `link_exe.py --links` checks it, as part of the full check: a complete object with a name elsewhere fails, unless `config/name_order.csv` explains it. To look at one: `python tools/name_order.py N --folder build/link_check`. Only the order of class descriptions (`??_R1` to `??_R4`) among themselves is a notice and no fault: in 179 it is as in the exe with 10 of 24 numbers of further declarations in `PetzCommon.h`, like the thunks. [P]
- Every long name of the original is now in ours too. Ours has 8 more, all copies of inline functions (`AppendAllocate`, `_destruct` and the like), in objects with parked functions.
- The spelling of old C functions: `stricmp`, `strnicmp`, `strrev`, `strlwr` and `itoa` were written without `_`. `_stricmp` is first met in object 71 and `_strnicmp` in 73. No object of the original has `_strrev`, `_strlwr` or `_itoa` (our `Import.cpp` still writes `_strlwr`). Whether an object behind 71 has `stricmp` or `_stricmp` is not seen.
- It corrected three choices of `link_split.py`: the tables for throwing an `Exceptf` are from 2, not 1, those for an `ErrorType` from 3, not 2. Both objects had them already. And what was given to 220 is from 195, which also had it, and from 71.

## The linker's own runtime matters
`link.exe` sorts with `qsort` from `msvcrt.dll`. Entries that count as equal end up in an order that depends on the version of that DLL. With Windows 11's, 356 symbols get another place, mostly in the import table, and 4,653 bytes of `.text` and 1,024 of `.rdata` differ. With the `msvcrt.dll` from Service Pack 3 all of that is gone.

Windows always takes its own file for the name `msvcrt.dll`. So `link_exe.py` makes a private copy of the linker in `build/link/linker`, in which this one name reads `MSVCR6.dll`, with the Service Pack's DLL beside it. No other byte of the linker is changed, nor is anything in `toolchain/` or in Windows. `--windows-runtime` links with the untouched one.

## How near it is
Stand-ins only:

| Part | Result |
|---|---|
| `.text`, `.data`, `PFM_univ`, `.rsrc`, `.reloc` | equal, every byte |
| `.rdata` | 18 bytes differ: 17 in time stamps and the size of the `.pdb` path, 1 of chance (below) |
| header | equal but for the time stamp |
| Rich header, section list, imports, exports, relocations | equal |
| symbol table | 36,121 in both, all with the same name and value; 416 records are in another order |
| string table (long names) | 14,379, the same ones; only 978 in the same place |
| whole file | 5,582,096 bytes; ours is longer by the difference in the `.pdb` path. About 508,000 bytes differ, nearly all of them the string table's order and the places it is referred to |

The two that are not settled, neither of which the running program sees:
- **Order of the long names.** The linker writes a name when it first meets it, so this is the order of names in the 220 objects. Stand-ins do not have that order. With our compiled object 63 in place, the four names that are first met there come in the original's order. So I expect this to come right with real objects. Not proven for more than that one.
- **Pairs with the same address.** 207 pairs of `??_E` and `??_G` (two names of one destructor), and `__fltused` with `__ldused`, stand the other way round. This is again the sorting of equals, so it depends on the order in which the linker got them. Probably the same cause.

## Our objects in place
- **Object 196** (`Obj196.cpp`): the exe has the same sections as with the stand-in. With `M_PI_2` changed to 1.625, only bytes of that one number in this object's place differ.
- **Object 63** (`XStack.cpp`, whole, real code): exactly 15 bytes differ, 6 in `Stack::Stack` and 9 in `Stack::RestoreState`, the two known from `config/parked.csv`. All else, also behind it, is in place. With `COMMAND_RAND` changed by one, exactly one more byte differs, in `Stack::Skip`.
- **Object 4** (`Wave.cpp`, not whole) and **48** (`XLibraryList.cpp`, not whole): with the rest from stand-ins.

`tools/test_link.py` checks the first three, that the linker complains if an object is missing, and that the comparison notices one changed byte in each section, in the symbols and in the names.

## Starting the game
`link_run.py` works in `build/run/petz4`, a copy of the installed game made by hand. The game must be called `Petz 4.exe`; under another name it refuses. The start-up boxes are answered as in petz-re, with the serial box's own Exit button.

Three exes went the same way, the same seven windows in the same order and at the same second, to the Adoption Center, and still took messages 25 seconds after the last box: the original, the one of stand-ins only, and the one with our objects 4, 48, 63 and 196. The pet on the screen is another one each time, also with the original. Not tried: playing on.

Once, on the very first start, the unchanged original stopped answering in its main window. It did not happen in the four later starts that reached that window: two of the original, two of linked exes. The screen was locked at the time; the cause is not known.

With all our files that can stand in (79 objects, 2026-12-31): the same seven windows and the Adoption Center. In 2 of 6 starts the main window no longer answered at the end; with the original, in the same row of starts, in 1 of 5. So the hanging on this computer is the original's too; whether ours hangs more often cannot be told from so few.

### All 220 objects from `src/` (2027-01-02, main at b1c7b0d)
None of the 220 objects is a stand-in any more. In the exe that was started, 202 were whole and 18 took something from a stand-in; for 2 and 220 that was a wrong choice of our tool (see "What the order of the names shows"). So 204 are whole, and **16 take the functions they lack from a stand-in**. No file is named `NOT FOR PLAYING`. The exe has 5,583,231 bytes, 1,135 more than the original; `.rsrc` and `PFM_univ` are equal.

What these 16 take from their stand-in, with the bytes in the exe (alignment included), and the parked functions that would have to call or hold it:

| Object | Functions | Other | Waits for |
|---|---|---|---|
| 1 `Clothing.cpp` | `_copy` of `PaintBallInfo` (240), `_destruct` of `AddClothingInfo` (48) and of `XMemory` (48) |  | `FlatClothingInfo::DoPutOn`, `Clothing::RemoveItemFromPet`, `ClothingInfo::InitFromFile` |
| 36 `XBallz.cpp` | `XBallz::CalcHalfWidth` (48), `ColorRamps::RampIndexFromColor` (48) |  | `XBallz::DoDynamicBallSizeMods`, `DrawPaintBallz` |
| 46 `XFurInfo.cpp` | `pfvector::Allocate` of `MarkingGroup` (400) |  | `XFurInfo::Parse` |
| 49 `XLinez.cpp` | `??_G` of `Clothing` (32) |  | `Linez::SetDefaults` |
| 54 `XPlatGlobals.cpp` | `XTRect::Set` (32) |  | constructor of `CShlGlobals` |
| 56 `XScrSprt.cpp` | `ScriptSprite::InitBallStates` (48), `??_G` of `XTSmartPtr<XBallz *>` (32) | table of virtual functions and type information of `XTSmartPtr<XBallz *>` (76) | constructor and destructor of `ScriptSprite` |
| 59 `XSex.cpp` | `pfarray<int, 15>::Set` (32), `operator*=` of `XTVector3<int, long>` (48) |  | `XSex::ResetBeforeMixTraits`, `CheckForExtraOffset` |
| 71 `WinMain32.cpp` | `_destruct` of `ShellRequest` (16) |  | `PetzApp::HandleShlRequests` |
| 73 `Wintrfce.cpp` | `_destruct` of `MouseSprite *` (16) |  | `DoRestorePetColor` |
| 88 `Obj088.cpp` | `GrowSize` of `GoalHistoryToken` (64) |  | `GoalManager::SetGoalHistory` |
| 97 `Obj097.cpp` | `Allocate` of `DataValue` (208) |  | constructor of `SpriteDescriptor` |
| 115 `Utility.cpp` | `PetSprite::RemoveSpritesWeDontKnowAbout` (448) and `RemoveRootedSprites` (432); `SetN` (288), `GrowSize` (64), `SetSize` (224) of the list of sprites | exception parts (36) and tables (80) of the two | the two themselves, held back (`config/parked.csv`) |
| 132 `Import.cpp` | constructor of `XTSmartPtr<PetzInfo *>` (32) |  | `CreatePet` |
| 136 `Match.cpp` | `_destruct` of `Match *` (16) |  | `MaxiMatch::Clone` |
| 142 `PetzInfo.cpp` | `_construct` of `CommentInfo *` (32) |  | `PetzInfo::StreamIn` |
| 171 `Sprite_Crpt.cpp` | `XTRect::GetTL` (32) |  | `Sprite_Crpt::CheckForUnroll` |

A function here is missing in our object, which does not mean that it is not matched: most are copies of inline functions that another function of the object would have to call.

Started in turns with the original, one at a time, the boxes answered as above, nothing patched:

| Starts of each | Looked at after the last box | Ours, no answer at the end | Original, no answer at the end |
|---|---|---|---|
| 5 | 25 seconds | 1 | 0 |
| 10 | 15 seconds | 1 | 0 |
| 24 | 15 seconds | 0 | 1 |
| 39 together | | 2 | 1 |

- **Windows and picture** (the first five of each): the same seven windows, in the same order but for one start of the original, which had the first two exchanged. The Adoption Center looks the same: toys, menus, signs. The pet and the line of advice differ from start to start, also with the original.
- **No crash**, in none of the 78 starts. Not tried: playing on.
- 2 against 1 in 39 is no difference that could be told from chance.

**The hanging is the original's own.** Two of the three hangs were looked into, one of ours and one of the original, and the main thread stands at the same place: in `CDxSound::PlayCachedSound`, waiting for the critical section `s_CS`. In the original's hang the owner written in `s_CS` is a thread that no longer exists. For ours the owner was not read.

The likely cause is in `CDxSound::doStream`, which matches byte for byte: on its stop or die event the sound thread returns without `LeaveCriticalSection`, so it ends owning `s_CS`, and the next sound waits for ever. (`CreateStreamSound` can also end such a thread with `TerminateThread`.) Which of these happened was not watched, and neither was why it goes well most times. As a bug of the original it stays.

## The trial link in the full check
`run_tests.py` runs `link_exe.py --links`. It first links without stand-ins in `build/link_src`, then with stand-ins in `build/link_check` for the name order check. It fails if the compiler or either link fails; differences do not matter there. Files that cannot stand in are named with the reason. A file whose data is complete but whose initialisers are not is one of them.
- Initialisers have numbered names (`_$E221`), and ours have other numbers. `link_split.remainder` tells them by the variables they build or destroy, not by name.
- Known gap: if a file lacks functions, the rest from the stand-in can bring its own copy of the variables they use (`pi` and others), and nothing sets that copy: the initialisers set ours. Those functions then compute with 0. It is no matter for linking, but such an exe is not for playing on; `link_exe.py` names the files (`NOT FOR PLAYING`).

## What can only be copied, as it looks now
- The time stamp 0x37D8390C (1999-09-09 22:47:40 UTC), in four places: header, three debug entries. The export table has 0x37D8390A, two seconds earlier.
- The `.pdb`'s signature 0x37D7DA5D (a time) and its count 2.
- One byte 0xF4 at 0x197716, in the filling behind the debug entries. Nothing refers to it; ours is 0. I take it for what was in the linker's memory by chance. The three filling bytes in the MISC entry are of the same kind: 0 in the original, `52 19 00` in one of ours.

The path of the `.pdb` need not be copied: a build in `C:\Petz\Alpo\Testing` should write it. Not tried, it lies outside the project.

## What phase 4 needs
1. All 220 objects whole, with functions, data and symbols in the original's order. Objects that are matched function by function but in another order will shift the exe.
2. The files must be linked in the order of `docs/map/objects.csv`.
3. The linker with the Service Pack's `msvcrt.dll`, as above.
4. Sources for what is now taken from the original: resources (`.rc`), `.def`, the three import libraries.
5. A decision by the maintainer on the bytes that can only be copied: set the time stamps, signature and chance bytes afterwards and say so, or compare without them.
6. Then the order of long names and of the 207 pairs, looked at again with real objects.
