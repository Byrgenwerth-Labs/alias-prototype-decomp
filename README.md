<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Alias. Europe, prototype of 2002. An earlier identity. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Alias*<br>
*(PlayStation 2, Europe): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **Alias** for the PlayStation 2, in the prototype of 5 November 2002, version 12.56 (`SLES_999.99`). Its executable still has the debug info, so types, names, source files and lines are the originals. It is C, and optimised.

**Progress: 1,742 of 1,775 functions** of the game's own code compile to the original's bytes, 557,220 of 588,508 bytes (94.68 %).

NOTES.md says how the compiler was found, what the executable holds, which odd forms the source has and why, and what is still open.

There is no link step, and the game was never run from this source: functions are compared one by one, with their constants and variables.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the prototype's executable, `SLES_999.99`, in `orig/` (7,718,948 bytes). SHA-1: `98bdc324db5df23c2f3e73b55dc080e77fbc3afa`
2. Get `ee-gcc2.95.3-114.tar.gz` and `ee-gcc2.9-991111a.tar.xz` from the release "compilers" of [decompme/compilers](https://github.com/decompme/compilers), unpack them into folders of their names under one folder in WSL, and enter it as "compilers" in `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL:

   | File | SHA-1 |
   |---|---|
   | `ee-gcc2.95.3-114/lib/gcc-lib/ee/2.95.3/cc1.exe`, SN's compiler | `0819a37abfb3b5b1b2aa6b9b52bbd1c9f1b1a86d` |
   | `ee-gcc2.95.3-114/lib/gcc-lib/ee/2.95.3/as.exe`, its assembler | `ed3d3d82c8f99608cd797a6b47bb0bcaaa8afaf0` |
   | `ee-gcc2.9-991111a/bin/ee-gcc`, Sony's, only as the preprocessor | `df20c0ccd691b54780edfd9c51c836d3b7deb0cc` |

   SN's programs are Windows ones and run through WSL as they are. The scripts are written for Windows; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 3,189 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` must say `1742 of 1775 functions match (557,220 of 588,508 bytes, 94.68%); the constants of 5 files can't be checked yet` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py Col_PtInOBB                # instructions with source lines, inlined functions, variables with registers
python tools/show.py thug.c                     # a file's functions, in order
python tools/texts.py Timer_InitSection         # the texts that a function, or a file, uses
python tools/compare.py --todo 20               # the smallest functions still to do
python tools/compare.py                         # the gate: build what changed and compare everything
python tools/records.py timer.c                 # variables and blocks in the debug info, ours against the original's (no file: all of src/)
python tools/inline_asm.py                      # the assembly of the headers against every place of the original
python tools/inlines.py                         # which inline function stands on which lines of a header
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/match Col_PtInOBB                     # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match timer.c                         # one line for each function in the file
build/bin/draft timer.c                         # the variables at the top of a file, with their values
build/bin/near Col_QuadAABBIntersect            # near-twins in this game (takes a few minutes)
build/bin/rules                                 # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the records of the lines suggest another form of source. In optimised code many of these lines come from inlined functions and mean nothing.
- `CONSTANTS`, `ORDER`, `VALUE` and `DECLARE` lines are about the constants and variables of a file as a whole. They count. `LATER` lines don't: nothing in the file refers to its constants, and the files next to it aren't complete.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` limits the parallel jobs.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares the same static variables. It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->1,742 of 1,775 functions matched (98.14%), 557,220 of 588,508 bytes (94.68%).

<!-- whole:figures -->With the libraries that the program contains: 2,282 of 2,402 functions (95.00%), 659,660 of 713,488 bytes (92.46%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/alias-prototype-decomp) shows these.

<!-- linked:figures -->Linked: 101 of 158 files, 199,640 of 588,508 bytes (33.92%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 588,508 of the 736,516 bytes of code in the executable (80%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 58 | 11,436 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 4,668 |  |

The programs for the vector units, 17,792 bytes, are here: 3 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLES_999.99 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 569 functions 540 match (102,440 bytes), with everything they refer to; 29 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>What counts</b></summary>

1,775 functions, 588,508 bytes, in 158 C files: all of the game's own code. GCC's library, newlib and Sony's libraries are not among them; `named/` has a part of these (NOTES.md, "What the executable holds").

The compiler isn't exactly the one that made the game: 33 functions (31,288 bytes) have a division at a place where every compiler at hand puts one instruction elsewhere. Their source is written, too: it is in `notes/open/`, differs by nothing else, and doesn't count as matched (NOTES.md, "The division").

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems ProDG for PS2, `ee-gcc2.95.3-114` (`cc1.exe`), C |
| Assembler | SN's `as.exe` of the same release |
| Preprocessor | Sony's `2.9-ee-991111` |
| Flags | `-O2 -g -G8 -ffast-math -fno-common` for all files, assembler `-g -G8` |

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C and the headers with inline functions, in the original's folders: `src/` is its `C:\code\` |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | what the game uses of other people's libraries: functions, registers and values. Written by hand |
| `include/names.h` | names of ours for numbers that several files use |
| `config/functions.csv`, `files.csv`, `headers.csv`, `header_lines.csv`, `variables.csv`, `symbols.csv` | generated by `extract.py` |
| `config/inlines.csv` | which inline function stands on which lines of a header; `tools/inlines.py` checks it against the functions that match |
| `config/accepted.csv`, `proposed.csv` | places with odd forms: those that are accepted, function by function, and an empty list for new ones |
| `config/toolchain.json` | compiler, flags, the original's folder, the encoding |
| `docs/idioms.md` | which C gives which instructions. The first section is about this game |
| `notes/open/` | the best version of each function that isn't in `src/`, `NAME.c` |
| `NOTES.md` | what is known about the game and the compiler, and what is open |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in every matching function and compares again: of 1,246 it noticed 1,215, 25 didn't compile, and the other six give the same code. NOTES.md, "Tests of the tools", has more.

The tools have tests of their own: `bash tools/selftest.sh FOLDER`, in WSL, where FOLDER is that of [Hard Hitter Tennis's decompilation](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp). They need that game's executable in its `orig/`, and its compiler, `ee-gcc2.96`, beside this game's.

</details>
<details>
<summary><b>Credits</b></summary>

The tools come from the earlier projects of the same series, Hard Hitter Tennis first. Much of the maths and of the intersection tests was found with the source of [XGRA](https://github.com/Byrgenwerth-Labs/xgra-prototype-decomp) and [XGIII](https://github.com/Byrgenwerth-Labs/xgiii-usa-decomp).

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts and tables that stand in the code are here, because the source doesn't match without them. They belong to their owners.
This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
