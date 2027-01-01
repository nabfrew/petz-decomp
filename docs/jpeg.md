# The JPEG library (objects 8 to 33)

Version 6b of the Independent JPEG Group (27 March 1998), compiled as C++ by the game's authors. This software is based in part on the work of the Independent JPEG Group. Its licence stands in `src/Engine/jpeg-README`, unaltered; all files but the ones below are unaltered, too.

## State
All 26 files are here. 25 objects are complete and every function matches. Object 18 is open only in the order of its initialisers: "What resists".

## Where the files are
- `jXXX.c` is `src/Engine/x_jXXX.cpp`. The name `x_jerror.cpp` is proven by the exe, the others follow it.
- Headers in `include/` under their own names (the exe shows nothing about these): `jinclude`, `jpeglib`, `jmorecfg`, `jpegint`, `jerror`, `jdct`, `jdhuff`, `jmemsys`, `jversion`. `jconfig.h` is `jconfig.vc` of 6b under its working name.

## Configuration
Everything as delivered: `jconfig.vc` for Visual C++, `jmorecfg.h` with its own options.
- `boolean` is `unsigned char`: `jconfig.vc` says so, and so do Windows' headers.
- On: all three inverse transforms (integer, fast, float), several scans, progressive, saved markers, block smoothing, scaling in the transform, merged upsampling, both colour quantizers.
- Off, as delivered: arithmetic coding (`get_dac`), `MEM_STATS` (`print_mem_stats`), `UPSAMPLE_SCALING_SUPPORTED`, `USE_WINDOWS_MESSAGEBOX`. RGB order, 3 bytes for a pixel. Memory manager `jmemnobs` (no temporary files).
- Flags: those of the row `*` in `config/files.csv`, `/YX` too. No row of their own.

## Changes to the original files
Every one is marked `Petz` in the file.

| File | Change | Why |
|---|---|---|
| all 26 `.cpp` | `#include "PetzCommon.h"` above `#include "jinclude.h"` | each object has the initialisers of the common header. Place guessed |
| `jmorecfg.h` | `INT32` only defined if Windows' `basetsd.h` has not done so | C++ refuses the second, different `typedef` (`long`, there `int`). How the authors solved it is not known |
| `x_jerror.cpp` | `error_exit`: instead of `exit`, sets `XApex::theirError` to 0x41, writes `%s(%d) : Petz Exception %d thrown` with file and line to `dprintf`, throws `theirError` | proven by the exe. A macro, since it is one source line; its name and its place, `PetzCommon.h`, are guessed. The number of the line, 82, is met |
| `x_jerror.cpp` | `output_message`: `dprintf(buffer)` instead of `fprintf(stderr, "%s\n", buffer)` | proven by the exe |

Nothing else had to be changed for C++. No other change by the authors exists: all other functions have the recorded checksums.

## What resists
**Object 18, `x_jdmarker.cpp`: every function matches, the order of the initialisers does not.** Original: `_$E18`, 16 functions, `_$E21` `24` `27`, one function, `_$E30` to `39`. Ours: `_$E18` to `30`, 2 functions, `33` `36` `39`, 15 functions. The common header lacks inline code: `docs/common_header.md`.

**Solved: `start_pass_main` (17) and `start_pass_1_quant` (31).** Two loads change places with the number of symbols declared before the function, modulo 64. Both match with the common header as it is now. That is no proof that the header is right: about half of all numbers do it (`tools/header_measure.py --scan 64`), and what tipped it was moving `XApex` and `dprintf` from `XMemory.h` to `PetzCommon.h`. A later change to the header can undo both; then this is the cause, not the wording.

## The common header
Moved to `docs/common_header.md`.

## The inliner
**The true source gives the same as the exe, without any trick, with build 8447 and our flags: each function below is called or put in place exactly as in the exe.** So compiler and flags are right, and where the game's own code differs, it is the wording of the source or its headers.

`Alone`: bytes of the function when nothing is put in place (`/Ob0`). `Written`: calls in the source of its own file. "No body": the function itself is not in the exe. The list of all functions is `jpeg_functions.csv`; those not here are reached only by pointer or from other files (`jpeg_fill_bit_buffer` and `jpeg_huff_decode` through macros, always called).

| Object, file | Function | Alone | Written | In the exe | Ours |
|---|---|---|---|---|---|
| 9 jdapimin | `default_decompress_parms` | 407 | 1 | in place, no body | same |
| 9 jdapimin | `jpeg_consume_input` | 187 | 1 | called | same |
| 10 jdapistd | `output_pass_setup` | 194 | 2 | called | same |
| 11 jdatasrc | `fill_input_buffer` | 116 | 1 | called | same |
| 12 jdcoefct | `start_iMCU_row` | 81 | 3 | in place, no body | same |
| 12 jdcoefct | `smoothing_ok` | 288 | 1 | in place, no body | same |
| 13 jdcolor | `build_ycc_rgb_table` | 188 | 2 | called | same |
| 15 jdhuff | `jpeg_make_d_derived_tbl` | 725 | 2 | called | same |
| 15 jdhuff | `process_restart` | 128 | 1 | in place, no body | same |
| 16 jdinput | `initial_setup` | 492 | 1 | in place, no body | same |
| 16 jdinput | `per_scan_setup` | 421 | 1 | called | same |
| 16 jdinput | `latch_quant_tables` | 172 | 1 | in place, no body | same |
| 16 jdinput | `start_input_pass` | 57 | 1 | in place | same |
| 17 jdmainct | `alloc_funny_pointers` | 173 | 1 | in place, no body | same |
| 17 jdmainct | `make_funny_pointers` | 326 | 1 | in place, no body | same |
| 17 jdmainct | `set_wraparound_pointers` | 270 | 1 | in place, no body | same |
| 17 jdmainct | `set_bottom_pointers` | 153 | 1 | in place, no body | same |
| 18 jdmarker | `get_soi` | 177 | 1 | in place, no body | same |
| 18 jdmarker | `get_sof` | 798 | 4 | called, joined into 1 | same |
| 18 jdmarker | `get_sos` | 783 | 1 | called | same |
| 18 jdmarker | `get_dht` | 866 | 1 | called | same |
| 18 jdmarker | `get_dqt` | 645 | 1 | called | same |
| 18 jdmarker | `get_dri` | 237 | 1 | in place, no body | same |
| 18 jdmarker | `examine_app0` | 651 | 2 | called | same |
| 18 jdmarker | `examine_app14` | 222 | 2 | called | same |
| 18 jdmarker | `skip_variable` | 158 | 1 | called | same |
| 18 jdmarker | `next_marker` | 268 | 3 | called | same |
| 18 jdmarker | `first_marker` | 155 | 1 | in place, no body | same |
| 18 jdmarker | `reset_marker_reader` | 43 | 1 | in place | same |
| 19 jdmaster | `use_merged_upsample` | 131 | 2 | called | same |
| 19 jdmaster | `jpeg_calc_output_dimensions` | 544 | 1 | called | same |
| 19 jdmaster | `prepare_range_limit_table` | 121 | 1 | in place, no body | same |
| 19 jdmaster | `master_selection` | 476 | 1 | in place, no body | same |
| 20 jdmerge | `build_ycc_rgb_table` | 188 | 1 | in place, no body | same |
| 21 jdphuff | `process_restart` | 135 | 4 | in place, no body | same |
| 29 jmemmgr | `out_of_memory` | 29 | 4 | in place, no body | same |
| 29 jmemmgr | `alloc_small` | 303 | 4 | called | same |
| 29 jmemmgr | `alloc_large` | 161 | 2 | called | same |
| 29 jmemmgr | `alloc_sarray` | 168 | 1 | called | same |
| 29 jmemmgr | `alloc_barray` | 176 | 1 | called | same |
| 29 jmemmgr | `do_sarray_io` | 154 | 2 | called | same |
| 29 jmemmgr | `do_barray_io` | 159 | 2 | called | same |
| 29 jmemmgr | `free_pool` | 252 | 1 | called | same |
| 31 jquant1 | `select_ncolors` | 231 | 1 | called | same |
| 31 jquant1 | `output_value` | 30 | 1 | in place, no body | same |
| 31 jquant1 | `largest_input_value` | 28 | 2 | in place, no body | same |
| 31 jquant1 | `create_colormap` | 350 | 1 | in place, no body | same |
| 31 jquant1 | `create_colorindex` | 317 | 2 | called | same |
| 31 jquant1 | `make_odither_array` | 102 | 1 | in place, no body | same |
| 31 jquant1 | `create_odither_tables` | 88 | 1 | in place, no body | same |
| 31 jquant1 | `alloc_fs_workspace` | 64 | 2 | in place, no body | same |
| 32 jquant2 | `find_biggest_color_pop` | 52 | 1 | in place, no body | same |
| 32 jquant2 | `find_biggest_volume` | 43 | 1 | in place, no body | same |
| 32 jquant2 | `update_box` | 1091 | 3 | called | same |
| 32 jquant2 | `median_cut` | 312 | 1 | in place, no body | same |
| 32 jquant2 | `compute_color` | 397 | 1 | called | same |
| 32 jquant2 | `select_colors` | 134 | 1 | in place, no body | same |
| 32 jquant2 | `find_nearby_colors` | 495 | 1 | in place, no body | same |
| 32 jquant2 | `find_best_colors` | 347 | 1 | called | same |
| 32 jquant2 | `fill_inverse_cmap` | 282 | 2 | called | same |
| 32 jquant2 | `init_error_limit` | 152 | 2 | called | same |

What can be read from it, without having the rule:
- Not the size alone: written once, `find_nearby_colors` (495 bytes) and `initial_setup` (492) are in place, `compute_color` (397), `find_best_colors` (347) and `select_ncolors` (231) are called.
- Not the number of calls alone: `process_restart` (135) is in place at four calls, `init_error_limit` (152) at none of two.
- The same function, `build_ycc_rgb_table` (188), is in place in `jdmerge` with one call and is called in `jdcolor` with two.
- None of them has the word `inline`, and none is in place at one call and called at another.
