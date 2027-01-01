# Who uses what, and which functions are alike

Made by `python tools/make_calls.py` (about 35 seconds, one process; `--check` compares). The order of work that follows from it: `docs/order.md`. **[P]** proven by a check over the whole file, **[L]** likely, **[G]** guess.

## Asking
```
python tools/calls.py XGUID::MakeGUID        callers, callees, data, family of one function
python tools/calls.py g_ShlGlobals           who uses a global variable
python tools/calls.py --obj 47               what an object needs, who needs it, its hardest functions
python tools/calls.py --class Fudger         a header: who needs it, which offsets and slots are used
```
Add `--all` for full lists. The first call in a new worktree makes `build/calls/` (35 seconds), after that it takes under a second.

## The files in `docs/calls/`
| File | One row for |
|---|---|
| `summary.csv` | each number in this text |
| `functions.csv` | each function: what was counted in it, points, family on each level, wave |
| `objects.csv`, `object_headers.csv`, `object_links.csv` | each object; what it takes from each header; what it uses of other objects |
| `headers.csv` | each header: home object, who needs it, when it is settled |
| `virtual.csv` | each slot of a virtual table that is called |
| `families.csv`, `family_kinds.csv` | each family; sums by sort |
| `dlls.csv`, `dll_families.csv` | each DLL; each group of equal functions with a DLL in it |
| `jpeg.csv`, `runtime.csv`, `imports.csv` | library functions |
| `pieces.csv` | each piece of the proposed work |

Large lists of single uses are in `build/calls/`, not committed: `edges` (28,000 calls), `data` (15,000 uses), `targets` (every function a slot can reach), `members` (24,000 uses of class members by offset, useful for writing headers).

## Calls
In the 6,859 functions of the game that have a source line or were made by the compiler (initialisers left out):

| Sort | Calls |
|---|---|
| straight to a function | 18,709, and 418 as a jump at the end |
| to an imported function | 6,615 |
| through a virtual table, target known | 9,752 |
| the same, class not known | 1,888 |
| through a pointer in a structure or class | 693 |
| through a global pointer | 89 |
| not known | 256 |
| destructors when an exception passes | 4,072 |

So the target is known for 84 % of the calls through virtual tables. For 9,106 of them only one function is possible in the exe; the DLLs can add others. "Known" means the class is known from a decorated name (7,592) or from how the same member is used elsewhere (2,160, marked `inferred`). In 115 calls the slot lies beyond the table of the class found: the object is of a derived class, and only the possible functions are given.

**How sure. [P]** Every relocated call and data field that `docs/symbols.md` proves is in the lists exactly once, or the tool stops. For virtual calls the test is the stack: a function takes a fixed number of arguments, so a wrong target usually leaves the stack uneven at the end. It is even at 9,193 returns, uneven at 7, and at 1,992 it could not be followed. Of the 7 some are calls of DirectX or functions that return a class, where the tool cannot count; in `PlanCarryPet::Execute` the cause is open, and one target there may be wrong. A wrong target that takes as many arguments as the right one is not noticed, so a single entry is likely, not proven.

## Difficulty
`points` in `functions.csv` is a sum: each thing counted times a weight from `tools/effort_weights.csv` (instructions, branches, loops, switch tables, floating point, exception parts, functions called, locals, inline functions). **The weights are my guess [G];** nobody has measured times yet. The middle function has about 4 points.

- Inline functions show in two ways: a virtual table of another class is stored (that class's constructor or destructor was put in place; seen in 767 functions), and more bytes for each source line than the usual 19 (`excess`).
- A function counts less when one like it is done already: 5 % if equal, 10 % if only names differ, 35 % for the same shape, 65 % for a relative. Guesses, too.
- With real times: `python tools/make_calls.py --fit times.csv` (columns `name` or `addr`, and `minutes`) prints the weights that fit best. Put them into the weights file and run `make_calls.py`: the waves follow. The four factors for copies must be changed by hand.
- Everything alone: 61,480 points. In the proposed order, copies counted less: 53,701.
- 75 functions are longer than 2,000 bytes; together 259,932 bytes, 17.5 % of the code. The hardest by points are `AlpoSprite::DoDefaultPhysics` (10,085 bytes), `ScriptSprite::PopScript` (11,797) and the three `SBehaviorRegistry::RegisterDefault...`.

## Families
Four levels, each looser: `equal` (same checksum, length and number of relocations), `masked` (same bytes, other names), `shape` (same operations, other registers and numbers), `kin` (same function name in another class, 60 % in common). `joined` puts together what touches.

| | Families | Functions | Of these with a checksum | Bytes | Bytes that repeat |
|---|---|---|---|---|---|
| equal | 213 | 2,009 | 2,009 | 101,779 | 81,851 |
| masked | 254 | 2,816 | 2,114 | 128,061 | 106,886 |
| shape | 310 | 3,538 | 2,776 | 167,829 | 137,786 |
| all joined | 388 | 3,871 | 3,097 | 253,638 | 192,374 |

So more than half of all functions are in a family, but only 13 % of the bytes repeat: families make the number of functions rise fast, the bytes slowly.

What can be done in one go, largest first ("repeat" = bytes beyond the longest member):

| Family | Functions | Bytes | Repeat |
|---|---|---|---|
| `Clone` of the goals and plans | 229 | 21,297 | 21,204 |
| deleting destructors: come by themselves with the class | 483 | 15,216 | 15,175 |
| constructors of goals and plans | 215 | 7,681 | 7,620 |
| constructors of states | 297 | 7,425 | 7,400 |
| `Clone` of the states | 78 | 6,630 | 6,545 |
| destructors of toys | 32 | 4,652 | 4,432 |
| all templates (`pfvector` and its kin, smart pointers), 83 families | 717 | 48,450 | 38,844 |
| very short functions (get, set, return a constant), 52 families | 504 | 3,413 | 2,747 |

- The first six are written once as a pattern for a class (likely a macro in the original [G]) and then repeated.
- 2,011 functions share a checksum, 2,009 are equal: the constructors of `XDib` and `XDownload` share theirs by nature, not by chance. One stores 0, the other an address whose field is 0 in the object file.
- `equal` does not say that the names in the relocations are the same.

## The DLLs
359 distinct files, 4,577 recorded functions, 659,778 bytes (without `Publisher.exe`, which uses MFC).

| | Functions | Bytes |
|---|---|---|
| equal to a function of the exe | 1,200 | 21,832 |
| the same but for names | 3 | 18 |
| the same as one in an earlier DLL | 2,166 | 238,491 |
| same shape as one of the exe | 39 | 740 |
| new | 1,169 | 398,697 |

- Written once, 1,270 functions with 401,976 bytes remain.
- Clothes: 168 files with 126,075 bytes hold only 7,082 bytes of new code. They are one source with other names.
- Toys: 188,662 bytes are new. Scenes: 176,935, half of it (89,585) in `Editor.env`.
- What the DLLs share with the exe are short things: templates, `new` and `delete`, destructors.

## The JPEG library, objects 8 to 33
Compared with the function names of version 6b, **written down from memory**; no source was at hand (`jpeg.csv`).

- Only the decompressing half is there, 26 files. Nothing is there that 6b does not have.
- 29 internal functions are not there by themselves: small ones, or used in one place, which `/Ob2` puts in place [L]. Two more exist in 6b only under a condition (`get_dac`, `print_mem_stats`).
- **Changed for certain:** `jerror`: `error_exit` calls the game's `dprintf` and throws a C++ exception instead of ending the program; `output_message` uses `dprintf`. The type `boolean` is `unsigned char` [P, from the names], and all files are C++.
- Everything else calls nothing outside the library but the C runtime. `jinit_memory_mgr` still reads the setting `JPEGMEM`.
- The game calls 7 of its functions, from objects 40 and 44. Ten public ones are used by nobody and stayed all the same.

**The order in an object is not the order in the source.** Ordinary functions stand in the order of the source [L: fits the order I remember of 6b in all nine files with more than one]. A static function comes after the first function that uses it [P: true for all 130 static functions of the exe, 20 of them the game's own]. So when `--obj N --list` shows a static function, its place says nothing about where it stood in the source.

## The runtime
14 pieces with 899 bytes (`runtime.csv`). The game's code itself uses four: `__chkstk` (19 functions with more than a page of locals), `atexit` (38), and the two for arrays of objects, `??_L` (10) and `??_M` (16). The rest is start-up code. They come with the compiler's `msvcrt.lib` and are not to be written. Imports by library: `imports.csv`.

## Not done, not sure
- Which class a member has is known for 307 of 5,900 members seen. Part 0c can add more; then more of the 1,888 open calls get a target.
- Uses inside functions that the linker threw away are not seen.
- "Needs in full" is read from the code: a member used, a function called, a table stored. A class held as a member of another class shows only if its members are used through the outer one, so a header can need more than the table says. Bases are known only for classes with virtual functions; `pfvector` and other plain classes may have some that are not listed.
- `kin` compares with the first member of a family only.
