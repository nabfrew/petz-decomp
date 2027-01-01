# Contributing

Bug reports, fixes and matched functions are welcome. This page says what goes in and how to test a change.

## The one measure

**Does it bring us closer to what the original source was?** Matching bytes are the proof, not the goal: with enough filler
almost anything can be made to match.

- No bytes in arrays, no `__asm` or `_emit`, no pieces of the original, no statements without effect. The tools refuse the
  first ones.
- A form that merely fits, with no reason to think that something like it was there, stays out, even if the function is
  parked for it. Good reasons: several independent functions ask for it, the number of source lines agrees, the same habit is
  proven elsewhere in the game, or a programmer would write it so anyway.
- A macro that leaves no code, but changes what the compiler puts in place, may stand in shared code on the same terms. It is
  marked as guessed and has a row in [What the compiler does](docs/compiler_habits.md).
- The original's bugs stay. If you come across one, add a line to [Oddities of the original](docs/original_oddities.md).
- Names are true, or marked as guessed.
- No leaked source code of the game or its libraries, not even to look something up.

## Set up

Follow "Check it yourself" in the [README](README.md).

## Work on a function

1. `python tools/disasm.py NAME` shows the original, `python tools/check.py FILE --diff NAME` both side by side.
2. Look into [What the compiler does](docs/compiler_habits.md); much that looks strange is explained there.
3. Functions stand in the order of the original, and earlier ones in a file can change later ones.
4. If it resists, leave your best version and a row in `config/parked.csv` with what you tried. `works` is only for a function
   whose every jump and every place on the stack was compared (`tools/jumps.py`, `tools/slots.py`); otherwise `open`.

## Functions that hang on their headers

The functions listed in `config/names.csv` match or not by how many names or inline functions their file has seen, which
the original does not show. A true change of a header may go in although one of these stops matching by it; `tools/names.py` checks that the
number is the only reason. Nothing goes in just to balance the number, and at the end all of them have to match. A new one goes on the list only when
the tool shows that it matches in full with some number, and its calls, jumps and constants are those of the original.

## Test

Before your change, and after it:

```sh
python tools/progress.py --save build/before.txt
python tools/progress.py --against build/before.txt
python tools/run_tests.py
```

The second says if a function that matched is lost: that must not happen. The third is the full check, which takes one to
three minutes and wants the game and the compiler. GitHub has neither and runs only the tests that work without them, so
**run the full check yourself**.

## Never commit

Anything taken from the original game or the compiler: files, pictures, sounds, object code, Windows headers. `orig/`,
`toolchain/` and `build/` are ignored by git for that reason. Run `python tools/fill_in.py --undo` before you commit, which
takes the two serial numbers out again.

The source is developed in a working copy and brought here in steps, so an accepted change is carried over there first and
then comes back with the next update.

## Find your way

[The documentation](docs/README.md) has a list of all pages and tables.
