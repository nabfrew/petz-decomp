# The original compiler: what it is and how we know

All web pages read on 2026-12-31. Nothing was downloaded or run. Marks: **[C]** confirmed (measured in the files, or two sources that agree), **[L]** likely, **[U]** unverified. Page texts were read through a summarising reader; hashes used by the checker were read twice where marked in the table.

## Short answer
- **Visual C++ 6.0, Professional or Enterprise, with Service Pack 3**, without the Processor Pack. [C]
- The file that matters most is `c2.dll` 12.00.8447. **Only Service Pack 3 has it**; SP4, SP5 and SP6 have others. [C]
- `Petz 4.exe` needs no MFC, no separate Platform SDK and, by the evidence, no assembler and no separate DirectX SDK. See below for how sure each is.
- Warning: two projects say that the pressed SP3 CD does not have the new `c2.dll`; the web edition of SP3 does, under the name `msvcep.dll`. [L]

## The Rich header of `Petz 4.exe`
Names of ids: richprint's list [1]. Counts: measured, and compared with imports and symbols of the exe.

- **id 11, build 8447, 223 objects: C++**, "VS6 SP3" in [1]. Nearly all are the game's; at least one is start-up code from `msvcrt.lib`. [C]
- **id 10, build 8447, 11 objects: C**, same compiler. The small DLLs with only resources also have 4 of these, so at least some come from `msvcrt.lib`. [C] The JPEG library is not among them: its functions have C++ names.
- **id 4, build 8447, 4 objects**: made by linker 6.00.8447. Fits the import records of MSVCRT, one end mark and our own export file. [L]
- **id 4, build 8168, 2 objects**: import records of MSVCIRT. `msvcirt.lib` is the same file in the first release and SP3, which fits. Every module that imports MSVCIRT has these two. [L]
- **id 19, build 8034, 20 objects**: linker 5.12. Two for each of the ten Windows DLLs imported (10 x 2 = 20). Files built with plain Visual C++ 6.0 have the same id, so these are the libraries on the Visual C++ CD. [L]
- **id 2, build 7303, 3 objects**: linker 5.10 (Visual C++ 5.0 SP3). The import library of `verbassert.dll`: modules without that DLL do not have it, and the DLL itself was linked with 5.10. [C]
- **id 14, build 7299, 2 objects: MASM 6.13.** See "Assembler".
- **id 12, build 7291, 5 objects**: aliases from `oldnames.lib`. The exe uses exactly five such names (itoa, stricmp, strlwr, strnicmp, strrev). [C]
- **id 6, build 1735, 1 object**: `cvtres`, resources. SP3 has 5.00.1736.1, the first release 5.00.1720.1 [2]. The difference of one is also in [1], which gives id build 1735 (0x06c7) to "build 1736". [C]
- **id 1, 392**: imported functions in the new short form. Imports from MSVCRT, MSVCIRT and the ten Windows DLLs are 76 + 55 + 261 = 392, exactly. [C]
- **id 0, 31 objects**: made by tools that leave no mark. The 20 SMAPI, 1 UVocab and their 4 records are 25 of them; 6 are not explained. [L]

So 223 + 11 + 2 = 236 is not the number of the game's own source files; library objects are in it.

### Where the sources disagree
- [1] calls 8168 the first release, 8447 SP3, 8799 SP4, 8966 SP5, 9782 SP6, 9044 the Processor Pack for SP5. nolffan/toolchains [3] and msvc-compilers [4] give the same. In [1] a few lines carry labels like "SP6 build 8804" for id build 9782: 8804 is only what `cl.exe` prints.
- `cl.exe` still says **12.00.8168** with SP3. It did not change; [3] and [5] have the identical file for both. The version of `c2.dll` decides, not that of `cl.exe`.
- The two front ends `c1.dll` and `c1xx.dll` are 12.00.**8472** in SP3, by Microsoft's own list [2]. They leave no trace in the Rich header.
- The linker stays 6.00.8447 in later packs [6], so a linker number alone proves nothing.

### Edition
The Standard edition (earlier "Learning edition") has everything of Professional "except code optimizations", the profiler and static MFC [7]. Microsoft's compiler ids are also different: 21 and 22 for Standard, 23 and 24 for the compiler in books, 10 and 11 for Professional and Enterprise [1]. Our exe has 10 and 11. So **Standard, Learning and book ("Introductory") editions are out**. [C] for the ids and Standard; [L] for the book edition.

### Later packs and the Processor Pack
- SP4, SP5, SP6: other code generators, so not a replacement. How often they differ: Morrowind's project found 18 functions that match only with SP5 and not with the first release, the rest matched with both [8]. So another pack can serve for trying our tools, and the recorded checksum still tells which functions are truly right. [L]
- Processor Pack: replaces `c2.dll` by 13.00.9044 [9]. It would spoil it. [C]

## What the exe needs
Certain, from its imports and symbols:
- C runtime as a DLL (`/MD`), `msvcrt.lib` from SP3; old iostreams (`iostream.h`, `msvcirt.lib`), not the C++ standard library ones.
- Windows headers and libraries: kernel32, user32, gdi32, comdlg32, advapi32, shell32, ole32, winmm, msacm32, rpcrt4 (only UuidCreate and UuidEqual).
- **No MFC**: neither the import nor any MFC class is in `Petz 4.exe`. The brief's "MFC 4.2 as a DLL" is wrong for it. Of the game's modules only `Publisher.exe` (381 functions) and `UVocab.dll` use MFC. So MFC waits for the last part.
- **DirectSound only**, made through COM: ids CLSID_DirectSound, IID_IDirectSound, IID_IDirectSoundNotify. No DirectDraw, nothing linked from `dsound.dll`. Sound notify means DirectX 3 or later; a size field of 20 in `CDxSound::InitDSBuffer`, which I take for the buffer description, points to headers before DirectX 7 (36 there, from memory). [L] Visual C++ 6.0 has `dsound.lib` and `dxguid.lib` itself [3][5], so its own `dsound.h` should do. [L]
- JPEG library **6b of 27 March 1998** (its version text is in the exe), compiled as C++, with a changed error part `x_jerror.cpp`. Free source from the Independent JPEG Group. [C]

Can be done without:
- **IBM ViaVoice SDK**: 20 functions of `SMAPI.dll`, called by number. We can declare them ourselves and make the import library from the game's own DLL. IBM's old public folder [10] has no header or SDK by a clear name. Exact bytes at the end need import records in the old form, as id 0 above; our own tool can make them. [L]
- `UVocab.dll` and `verbassert.dll`: one function each, same way.

## Assembler
Probably **not needed**. [L] The two MASM 6.13 objects are most likely from `msvcrt.lib`: the stack check `__chkstk` is in the exe, next to the other runtime parts. Hundreds of small toys and clothes have exactly one such object each, DLLs with only resources none, and `Publisher.exe` also two. Microsoft's own MSVCRT.DLL has 65. The second one is not identified.
If it is needed after all: As I remember it, MASM 6.13 was a free patch for owners of MASM 6.11 [U]; I found no official page for it. The 6.14 patch (KB 228454, `ML614.exe`) says it updates 6.11 to 6.13; whether its old link works is not checked. The Processor Pack had 6.15.

## Running on Windows 11
The tools are 32-bit command-line programs, and can be copied without installing: wiki.tcl-lang [11] lists the files, itsmattkc/MSVC600 and isledecomp are such copies, and LEGO Racers' guide [12] tells Windows users to use one. [L] for Windows 11 itself: nobody says it outright, and we have not tried. Known trouble: paths with spaces. The old installer is what often fails on new Windows; we do not use it.

From the Visual C++ or Visual Studio CD 1: `VC98\BIN`, `VC98\INCLUDE`, `VC98\LIB`, `VC98\MFC`, and from `COMMON\MSDEV98\BIN`: `MSPDB60.DLL`, `RC.EXE`, `RCDLL.DLL`. Taken from the Enterprise CD [3][4]; that a Professional CD has the same folders is [L].
Then the SP3 files over them (`vc98\bin`, `include`, `lib`, `mfc`), and SP3's `msvcep.dll` as `BIN\c2.dll`.
On the CD some headers have short names (`ALGRITHM` for `algorithm`, `XCEPTION` for `exception`) [3]; the list is in the CD's setup file. We do that renaming.

## The missing file on the SP3 CD
- [3]: "The pressed SP3 disc lacks the new back end". [4] says the same in its script: the pressed CD omits it, so it is taken from the web edition on TechNet's August 1999 disc. The two projects may have learned it from each other. [L]
- Backed by a third, independent index of old discs [13]: `msvcep.dll`, 720 KB, dated 1999-03-23, is in `VS6SP3_1.EXE`, the first of ten parts of SP3's web edition, on several discs. The index has no copy from a pressed CD.
- Microsoft's list [2] says that SP3 updates `c2.dll` to 8447, without a word on this. The CD may hold it in a form the two projects missed. If you get the CD, look before giving up.
- MSDN's own SP3 disc of July 1999 (X04-88037) may be the same as the pressed CD or not. [U]

## Expected files
SHA-256 from [4] (read twice). Git ids and sizes from [3] and [5]: a git id is sha1 of `blob <size>`, a zero byte and the content. Both kinds are in `tools/check_toolchain.py`, which has the full values.

SP3, what we want:
- `cl.exe` 12.00.8168, 65,536 bytes, sha256 `d9220fdf...`, git `b6acabe6...` (same as first release)
- `c1.dll` 12.00.8472, 675,889, `d1b25d84...`, git `d30b9e38...`
- `c1xx.dll` 12.00.8472, 1,196,083, `28c35549...`, git `162a457e...`
- `c2.dll` 12.00.8447, 737,329, `a0cc45f8...`, git `2208e0c8...`
- `link.exe` 6.00.8447, 462,901, `9672e578...`, git `4a7f8fe0...`
- `cvtres.exe` 5.00.1736.1, 15,632, `83b602ed...`, git `e029f908...`
- `mspdb60.dll` 6.00.8168, 180,276, `7c90b80d...`, git `3d05a9bc...`
- `msvcrt.lib` 189,676, git `cf8dca4a...` (same in [3] and isledecomp's SP3 copy)
- `msvcirt.lib` 102,160, git `c02a36ba...`; `oldnames.lib` 65,372, git `5632efd9...`; `kernel32.lib` 175,226, git `5558c7ce...`; `dxguid.lib` 56,332, git `0a314063...`
- `mfc42.lib` 2,158,228, git `1d189e64...` (only for Publisher, read once)

First release, to be recognised as wrong: `c2.dll` **also 737,329 bytes**, `45187b0b...`; `link.exe` also 462,901, `08d3a4c9...`; `c1.dll` 667,697, `ee14a260...`; `c1xx.dll` 1,183,795, `4095e9e8...`; `msvcrt.lib` also 189,676, git `ebbb4847...`. So size alone does not tell.

Disc images (SHA-256, [3] and [4] agree): Enterprise CD 1 `fbcc23765fd3377b8e05f4c1f90151e2f7b3c928b1d4f2595242c92ebe99fab8`; SP3 CD `92122f31beb62d99eb6a0545f5af0366caaa940b46515cd393ca15fe03741814`; TechNet August 1999 `f3eefbd0b7d7958a44ef63c2bb28bcf75ef8d5adcd2e65082f54fb399004a928`.

Limit: the hashes of the SP3 files come from copies made by these projects, not from Microsoft. The final proof is a compiled function that matches.

## Open
1. Does the pressed SP3 CD, or MSDN's disc 18, have the new `c2.dll` in some form?
2. Is the second MASM object from the runtime?
3. Do the CD's own `dsound.h` and Windows headers give the right bytes? Only a trial tells.
4. Six objects with id 0.

## Sources
1. raw.githubusercontent.com/dishather/richprint/master/comp_id.txt
2. Microsoft KB 230733, SP3 readme part 9, copy: ftp.zx.net.nz/pub/Patches/ftp.microsoft.com/MISC/KB/en-us/230/733.HTM (parts 1 and 4: 230722, 230727)
3. github.com/nolffan/toolchains (README, `fetch.sh`, file list)
4. github.com/second-impressions/msvc-compilers (README, `scripts/extract-msvc-6.00-*.sh`)
5. github.com/isledecomp/MSVC600-8168 and MSVC600-8447 (file lists)
6. github.com/HorvathAlteisen/msvc600sp6 (also explains `msvcep.dll`: the Enterprise/Professional code generator)
7. techshelps.github.io/MSDN/VCEDIT/HTML/VCEditns.HTM, and Microsoft Learn aa261791 (VS.60)
8. github.com/smokingonthatgeorgebush/morrowind-decomp, issue 835 and docs/toolchain.md
9. github.com/rethiocantalt/c2scope
10. public.dhe.ibm.com/software/viavoicesdk/
11. wiki.tcl-lang.org/page/How+to+create+a+minimal+Visual+C%2B%2B+install
12. github.com/isledecomp/racers
13. discmaster.textfiles.com, searches "msvcep.dll" and "vs6sp3"
14. learn.microsoft.com/visualstudio/subscriptions/software-download-list
15. learn.microsoft.com/en-us/previous-versions/aa718362(v=msdn.10)
16. learn.microsoft.com/en-us/previous-versions/aa336441(v=msdn.10)
17. walbourn.github.io/directx-sdks-of-a-certain-age
18. Part numbers: computerhistory.org/collections/catalog/ 102741871, 102778958, 102777293, 102779013; archive.org/details/msvs6sp3 (label)
