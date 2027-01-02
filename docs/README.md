# Documentation

| | |
|---|---|
| [The function checker](checker.md) | how to compile and compare, and what each result means |
| [What the compiler does](compiler_habits.md) | how Visual C++ 6.0 turns source into code, and how the game's authors wrote |
| [The original compiler](toolchain.md) | which one it was, and how that is known |
| [Source lines](source_lines.md) | how many source lines the original had for each function that does not match yet, and how many ours has: a list of what to try |
| [Symbols and objects](symbols.md) | what the game still says about its source: names, checksums, files |
| [Classes](classes.md) | the 974 classes, their sizes, members and virtual tables |
| [Calls](calls.md) | who calls whom |
| [The common header](common_header.md) | what every source file includes |
| [Linking](linking.md) | from objects to the program |
| [The JPEG library](jpeg.md) | the free library inside the game, and what was changed in it |
| [Order of work](order.md) | the first proposal of what to do in which order |
| [Oddities of the original](original_oddities.md) | bugs and surprises found on the way |

Tables made by the tools are in `map/` (functions, data, objects), `classes/` and `calls/`.

## Words used in these pages

- **Object** and a number, such as "object 47" or only "(47)": one of the 220 compiled source files of the game, in the order
  the program has them. [`map/objects.csv`](map/objects.csv) lists them.
- **Part** or a mark such as "2g" or "3a": a step of the work on this project. The working notes of these steps are not
  published, nor are the branches named `hold/...`.
- **petz-re**, **petz-modern**: the working copies of the faithful and the modern version in
  [Petz 4](https://github.com/nabfrew/petz). What `petz-re` says about the original is there in
  [`docs/reverse-engineering/`](https://github.com/nabfrew/petz/tree/main/docs/reverse-engineering).
- **[P]**, **[L]**, **[G]**: proven, likely, guessed.
