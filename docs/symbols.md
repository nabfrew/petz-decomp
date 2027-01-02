# What the symbol table of `Petz 4.exe` tells us

Made by `python tools/make_map.py` (13 s, one process; `--check` compares instead of writing). Self-checks: `python -m unittest discover -s tools`. The game is looked for in `PETZ_GAME`, then `orig/`, then `../petz-re/game`. Addresses in the maps are those of the running program (0x00401000 up).

Each statement is marked **proven** (checked by the tools on the whole file), **likely** or **guess**.

## 1. The checksum

**Proven.** CRC-32 with the usual polynomial (0xEDB88320, reflected), register starting at 0, not inverted at the end. In Python: `zlib.crc32(data, 0xffffffff) ^ 0xffffffff`. It fits all 1,375 sections without relocations; the three neighbouring variants (start all ones, final inversion, both) fit none.

**Proven for all 6,040 sections, relocated ones included:** the checksum is that of the section as the compiler wrote it, with each relocated field holding only its addend, and with the filling `nop`s at the end included.

How the original fields are found (`tools/objbytes.py`):
- absolute addresses: listed in the exe's own `.reloc`;
- calls and jumps to outside the function, and calls to the function's own start (recursion);
- the zero in `fs:[0]`: it has a relocation too, against `__except_list`, whose value is 0. `.reloc` does not list it.

Their number equals the recorded number for all 6,040 functions (47,515 fields).

What stood in them: 0 for calls, for `fs:[0]`, for anything inside `.text` (jump tables too: 205 functions, 2,095 table entries), and for data the distance from the nearest named symbol at or below the address. This one rule, with no choice in it, fits **6,013 of 6,040**.

The other 27 needed a search, because the source named another symbol than the nearest:

| Functions | What was different | Chance of a false fit |
|---|---|---|
| 20 | one field, or all fields with the same nearest name | 0.000002 for all together |
| 5 | two of those | 0.00001 for all together |
| 2 | loops over arrays lying end to end, `cmp reg, end of array` | 0.0003 (`AdoptPetDlgProc`), 0.002 (`TravelDiaryDlgProc`) |

Typical cases: the end of an array (`&a[N]` is the address of the next variable), or `a[i-1]` (just before the start). The two loops are the weakest, but the pattern found is the natural one.

What this gives: for each function the original object bytes, the relocation places, and the symbol and addend of each. `build/map/relocs.csv` has them all (not committed: 3 MB, made again by the same command).

Limits:
- The checksum does not contain symbol names. The name comes from the address (target minus addend), so two names for one address cannot be told apart.
- A field whose original and linked value are both 0 is seen only through the number of fields.
- It covers one code section. Data, exception tables, funclets and compiler-made functions have no checksum.

## 2. The 271 groups

**Proven:** a record exists only for code sections **with source line numbers** (the smallest line count is 1). Code the compiler makes itself has none, so no record. That explains most of section 4.

| Group (from 0) | What it is |
|---|---|
| 0 | the export table the linker made (`.edata`): 5,719 name entries `$N...`, as many as there are exports |
| 1 | the converted resource file: 397 entries `$R...`, as many as there are resources |
| 2 to 221 | the 220 objects of the game, **last one first** |
| 222 to 270 | objects from libraries: runtime, import libraries |
| after them | all global symbols, sorted by address |

**The number.** Objects without a stamp have no `@comp.id`, so they start no group. The Rich header counts: 4 + 1 + 223 + 11 + 2 + 2 + 5 + 20 + 3 = 271 stamped objects, **exactly the number of groups** (proven as a sum). The other two entries are 392 short import objects, for which the table has exactly 392 marks `@id.comp`, and 31 objects without a stamp. The exe has 414 imports; the 22 not among the 392 come from old-style import libraries (`SMAPI` 20, `UVocab` 1, `verbassert` 1), and 22 + 3 x 3 for their heads and tails = 31 (likely).

So of the 223 C++ objects 220 are the game's and 3 come from the runtime. The 11 C objects and 2 assembler objects are all in the runtime part (likely: `__chkstk` is one of the two). **The game itself has no C and no assembler object**: even the JPEG library was compiled as C++ (its functions have decorated names).

**The order. Proven:** addresses ascend from the last game group to the first, in each kind of section separately: code, constants, exception tables, initialiser pointers, data, zeroed data. Not one of the 5,403 static data symbols is out of order, nor any code. So link order = ascending address = `obj` 1 to 220 in the maps, and only the symbol table is turned round. The first copy of every shared function (section 3) lies in the lowest object, which independently shows that this is the linker's order. A linker that puts each new object at the head of a list would do this (guess).

Inside a group: first static data, then the code sections in address order, each followed by the static function's own name. Global names are not in the group; they are matched by address. In the runtime part the groups also run backwards within a library, while the import libraries follow each other forwards (likely).

## 3. The maps

- `docs/map/objects.csv`: one row per object: code range, numbers of functions of each kind, bytes, lines, relocations, data ranges, main classes, probable file.
- `docs/map/functions.csv`: every piece of `.text` with a name, 9,126, in link order. `kind`: `record`, `made` (compiler-made), `init` (static initialiser), `thunk` (import jump), `crt`. `size` is without filling. `proof` says how the checksum was met.
- `docs/map/any.csv`: shared functions and who else had them. `docs/map/funclets.csv`: exception code by function. `docs/map/data.csv`: named data. `docs/map/statics.csv`: see "Surprises".

**Source files.** 27 of 220 are proven: a function that is not inline holds the path in its `__FILE__` string. 109 are likely, 84 guesses, 75 of these with a description only, no name. The strongest help is that the objects stand in **alphabetical order of file names**, folder by folder, upper and lower case alike:

| obj | Folder |
|---|---|
| 1 to 68 | `Engine`; 8 to 33 are the 26 files of the JPEG library (`x_jcomapi` to `x_jutils`), in exact order |
| 69 to 74 | windows and menus, `Petz` |
| 75 to 116 | behaviour of the pets; only `Utility.cpp` (115) is proven, the others have no names |
| 117 to 159 | `Petz` |
| 160 to 195 | toys |
| 196 to 220 | 25 objects with nothing but the constants of a common header; names unknown |

`run` in the table is the real folder for proven files and my label for the others. The judgements are in `tools/source_names.csv`, one line each with the reason; correct them there. A log of failed assertions left in the resources of `Bunny.cat` also names `XLinez.cpp`, `XFurInfo.cpp` and `XSkeleton.cpp`, with line numbers of July 1999.

**The 1,933 "any" sections. Proven rule:** the linker took each from the first object, in link order, that had it. For all 1,933 the object that has it uses it itself (1,198 by its code, 735 through a vtable), and no earlier object uses it. The same holds for 817 of the 819 compiler-made functions; the other two (`??_H`, `ostrstream`'s deleting destructor) were made and then not used by their object.

Who else had a copy: every object whose code uses the function, or that had a copy of another shared function or vtable that uses it. 876 of the 1,933 were in one object only, the others in 4 more on average. This list is a lower limit: a use inside a function that was thrown away for another reason is not seen.

**Data.** Of 11,365 named data symbols of the game 10,078 have one object: static ones certainly; strings, constants and vtables by the same first-user rule (740 vtables and the 71 floating point constants without a single break in order, the strings with one break in 1,248); the RTTI of a class with its vtable, and neighbours in between. For the other 1,287 `first` and `last` give certain limits.

## 4. The 164,618 bytes of `.text` without a record

To the byte (`docs/map/text.csv`; the tool stops if there is a hole):

| What | Pieces | Bytes | Filling |
|---|---|---|---|
| Static initialisers `_$E..` | 1,843 | 36,409 | 20,135 |
| Compiler-made functions (deleting destructors, implicit destructors, constructors and assignments, adjusting jumps) | 819 | 34,317 | 3,219 |
| Exception funclets: unwinding steps | 4,209 | 44,265 | |
| Exception funclets: handler stubs | 1,178 | 11,780 | 11,097 (both) |
| Import jumps | 410 | 2,460 | 36 |
| Runtime library code | 14 | 899 | 1 |

Each of the 220 objects has at least 8 initialisers. The common ones come from constants such as `pi`, `halfpi`, `twoPi` in a header that every file includes.

Of the 1,494,992 bytes with a record 1,450,931 are code and tables, 44,061 are the filling that the compiler adds up to a multiple of 16.

## 5. The other modules

**Yes, they all have section records.** Distinct files only, both CDs together:

| Kind | Files | Code | Records | Bytes in records | "any" | Fit by the rule | By search | Open |
|---|---|---|---|---|---|---|---|---|
| Scenes `.env` | 18 | 277,968 | 967 | 211,168 | 400 | 967 | 0 | 0 |
| Toys `.toy` | 145 | 685,596 | 2,057 | 305,184 | 456 | 2,055 | 2 | 0 |
| Clothes `.clo` | 168 | 549,141 | 1,188 | 134,560 | 12 | 1,188 | 0 | 0 |
| Cats `.cat` | 11 | 68,816 | 152 | 14,960 | 10 | 141 | 11 | 0 |
| Dogs `.dog` | 11 | 81,402 | 201 | 26,400 | 39 | 190 | 11 | 0 |
| Resource DLLs | 6 | 2,676 | 12 | 192 | 0 | 12 | 0 | 0 |
| `Publisher.exe` | 1 | 380,650 | 1,606 | 170,612 | 360 | 1,604 | 0 | 2 |

The search in the breed files is always one table indexed from a number other than 0. In all eleven dogs
`MapBreedSpecificAction` uses the breed's action table with an addend of −2,480. In `Sheepdog.dog` it does so
twice. Only `_SheepdogUActionMapping` gives the recorded checksum when tried as the base of both references.

`Publisher.exe` has no `.reloc`, so its address fields were guessed from their values; two functions have the wrong count. Per file: `docs/map/modules.csv`.

## Corrections to the brief

- `Petz 4.exe` does **not** use MFC: it imports from 15 DLLs, and `Mfc42.dll` is not one. It has its own `operator new`, and its own window and string classes. `Publisher.exe` does use MFC 4.2.
- The sections with relocations are proven, not just expected.
- The symbols are in reverse link order; see section 2.
- "One record per function compiled into a section of its own": only for those with source lines.
- Not 236 objects of the game (223 + 11 + 2) but 220.
- "27 source files": 27 `.cpp` paths and one header (`DownloadInfo.h`), plus the `.pdb`.

## Surprises, useful later

- **130 static functions keep records from the object file** (`docs/map/statics.csv`): their exact size, and the place of their line numbers **in the object file**. The distance between two such places is the sum of everything between them. After code, relocations and lines there remain 119 bytes or more per function, which fits debugging information with the names of parameters and local variables (likely). A compiled object can be compared with this, as a check of a whole file that goes beyond the code.
- The size without filling (final `nop`s taken off) agrees with the recorded one for all 130 of them.
- No two names share an address except deleting destructors (`??_E` is an alias of `??_G`) and `__chkstk` / `__alloca_probe`: identical functions were **not** merged, although 2,011 functions share their checksum with another.
- The exports include 8 string constants (`??_C@...`), which `__declspec(dllexport)` cannot do. So the exports were given at least partly in a list (a `.def` file or linker options), probably made by a tool (likely). If whole classes had been marked for export, the compiler should have put inline functions into objects that do not use them, and none has any (likely; to be tried with the compiler).
- Compiler-made functions show which classes had no written destructor, constructor or assignment.
