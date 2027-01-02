# Petz 4 decompilation

C++ source code for *Petz 4* (PF.Magic, 1999), the virtual pets for Windows that were sold as *Catz 4* and *Dogz 4*,
rebuilt so that **the original compiler turns it back into the original program, byte for byte**. It is work in
progress: so far it covers the main program, `Petz 4.exe`. The game's own DLLs (toys, clothes, breeds and places) come
after it.

This is for reading, and for finding out how the game works. To play, see [Petz 4](https://github.com/nabfrew/petz),
with browser versions of the game.

**No file of the game and no compiler is included.** They are copyrighted, so you need your own copies to check the
source against the original.

## Progress

<!-- numbers -->
**76.2 % of the program matches, byte for byte**: 1,139,856 of 1,494,992 bytes, 5,738 of 6,040 functions, 118 of 220 source files complete.
State of 2 January 2027, 05:36.
<!-- /numbers -->

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/progress/bytes-dark.svg">
  <img src="docs/progress/bytes-light.svg" alt="Share of the bytes that match, over time" width="100%">
</picture>

### The game's 6,040 functions

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/progress/functions-dark.svg">
  <img src="docs/progress/functions-light.svg" alt="Functions over time: matching, same behaviour but other bytes, parked" width="100%">
</picture>

The compiler writes 2,662 more small functions by itself. They are checked too, but not shown here.

### Do the set-aside ones get solved?

Set aside means that a function behaves the same, as far as we can tell, but its bytes differ, or that it is parked with
open questions. [`config/parked.csv`](config/parked.csv) lists each of them, with what was tried.
<!-- set-aside -->
Of the 444 set aside more than 12 hours before this update, 182 match now (41%).
<!-- /set-aside -->

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/progress/set-aside-dark.svg">
  <img src="docs/progress/set-aside-light.svg" alt="Every function ever set aside, over time: solved since, same behaviour, parked" width="100%">
</picture>

### The source files

<!-- files -->
118 of 220 files are complete.
<!-- /files -->
Each rectangle is one file, and its area is the size of the file. The filled part is the share of its bytes that match.
Red means complete: every function, all data and their order are right, so a file can be filled and still not be complete.
Files without code of their own to count are not drawn.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/progress/files-dark.svg">
  <img src="docs/progress/files-light.svg" alt="The source files as rectangles by size, filled by the share that matches, the complete ones in red" width="100%">
</picture>

The numbers come from a script that compiles everything and compares it with the original, and are brought up to date
each time a finished part goes in.

## What counts as matched

- **A function** matches when the original compiler makes the same bytes from it, with the same references to other
  functions and data. The game still contains the compiler's own checksum of each of the 6,040 functions, so every one can
  be proven by itself.
- **A file** is complete when all its functions, its data and their order match.
- **The program** is done when the linked file is identical to the original.

Raw bytes, inline assembler or pieces of the original do not count. The original's bugs stay:
[Oddities of the original](docs/original_oddities.md) lists those found so far.

The names of functions and classes are mostly the true ones, as the game was shipped with its symbols. Names of local
variables and most fields are guessed; fields like `m_5bb7c` are known only by their place.

## Check it yourself

You need Windows and:

- **Python 3.10 or later**, and `pip install -r requirements.txt`
- **The game**, release 4.00.01, with both CDs, as installed: `orig/catz4/` and `orig/dogz4/`. `tools/unpack.py` of
  [Petz 4](https://github.com/nabfrew/petz/blob/main/tools/README.md) makes the two folders from the CDs, in its folder
  `game/`; copy them from there. `Petz 4.exe` must have SHA-256
  `6f11d4ffd630694096fe95b31d988a1c7a0c1a0c1a921e78577278a4408d3b79`.
- **Microsoft Visual C++ 6.0**, Professional or Enterprise, and its **Service Pack 3**. Other service packs make other
  code. [The original compiler](docs/toolchain.md) says what exactly is needed and how that is known. Nothing is
  installed, the files are only copied together.

Put the folders `VC98` and `COMMON` of the compiler's CD into `toolchain/cd/`, unpack the service pack into
`toolchain/sp3/files/`, and run from the root of this repository:

```sh
python tools/toolchain.py make --sp3 toolchain/sp3/files
python tools/fill_in.py
python tools/progress.py
```

The first puts the compiler together and says if it is the right one. The second puts in two serial numbers that are left
out of this repository (see [below](#left-out)). The third compiles everything and prints the numbers.

To look at one function beside the original:

```sh
python tools/check.py src/Engine/XGUID.cpp --diff MakeGUID
```

[The function checker](docs/checker.md) explains this and the other tools.

## Left out

`GetSerialNumber` in `src/Petz/Wintrfce.cpp` has two serial numbers of the game in the original. Here made-up numbers stand
in their place, so that function does not match until `tools/fill_in.py` has put the true ones in from your own copy. The
progress above is counted with them.

## Layout

```
src/        the source files, in folders as the original had them; Unknown/ where the name is not known
include/    the headers
config/     compiler flags, names, and the list of parked functions
docs/       how the compiler works, how the program is built up, tables of all functions and classes
tools/      compile, compare, measure
orig/       your copy of the game (not in git)
toolchain/  your copy of the compiler (not in git)
build/      everything the tools make (not in git)
```

## Contributing

See [CONTRIBUTING](CONTRIBUTING.md) for the rules and how to test a change, and [the documentation](docs/README.md) for what
is known about the program and the compiler.

## How it was made

This project is developed with AI assistance: AI tools do much of the reverse engineering and write much of the code. They
work from the shipped program alone; no leaked source code is used.

## Rights

This is an unofficial fan project, not connected with the game's authors or publishers. The game, its name, artwork,
sounds and texts belong to their respective owners.

This project's own work is under the [MIT licence](LICENSE). That does not cover anything taken from the original game,
nor what others wrote:

- The JPEG library in `src/Engine/` (the files that begin with `x_j`) and its headers are the Independent JPEG Group's release
  6b, under [its own terms](src/Engine/jpeg-README). [The JPEG library](docs/jpeg.md) lists what was changed.
- `src/Engine/WDib.cpp` and parts of `src/Engine/Xdib.cpp` follow Microsoft's sample program SHOWDIB, which the game's authors
  built on.
