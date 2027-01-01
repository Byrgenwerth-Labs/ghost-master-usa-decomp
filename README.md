<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Gravenville. Ghost Master Chronicles, 2004. Some are still restless. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Gravenville: Ghost Master Chronicles*<br>
*(PlayStation 2): C++ that the original compiler turns back*<br>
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

A byte-matching decompilation of **Gravenville: Ghost Master Chronicles**, PlayStation 2, a build of the American version of 2004-05-07: C++ source that the compiler of the time turns into the original's exact instructions, and that a programmer can read.
The build's executable still has its debug info, so types, names, source files and lines are the originals. The game is C++ through and through: 725 classes, inheritance over up to six steps, virtual functions, two templates, and vectors with operators. 204 of its files are optimised, 7 aren't.

**Progress: 4,347 of 4,355 functions** compile to the original's bytes, 98.96% of 1,209,452 bytes. All 211 files are written, with 109 headers, and 203 of them are complete, constants included. The 657 other copies that the compiler left of headers' functions match as well.
Eight functions are open: `notes/open/` has the best version of each, and "Not done yet" below lists them.

NOTES.md says how the compiler was found, which odd forms the source has and why, which mistakes the original has, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the build's executable in `orig/` as `SLUS_204.66` (23,163,112 bytes). SHA-1: `39464f3b464ceb4c55f6c0380d5516e3b0496caa`. An executable with another SHA-1 is another build and doesn't do: the scripts read names, types and lines out of this one.
2. Get `ee-gcc2.95.3-136` from the release "compilers" of [decompme/compilers](https://github.com/decompme/compilers), in a folder of its name under `~/ps2-compilers` in WSL. It is SN Systems' GCC, for Windows. These are used, all in `lib/gcc-lib/ee/2.95.3/`:

   | File | | SHA-1 |
   |---|---|---|
   | `cc1plus.exe` | the compiler | `2e7192cd633a2a04f2a78fe84e4ac0fdbd6867ad` |
   | `Ps2EeAs.exe` | the assembler | `b49b032e8fe028f4c98fff0de7282ab93e295147` |
   | `cpp.exe` | the preprocessor | `32253abc944ebcdcd9d328fb2e037d35ba8a03c2` |

   For another place, change "compilers" in `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. The scripts are written for Windows and run the compiler in WSL, which starts SN's Windows programs as they are; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 4,630 checks of sizes and offsets must pass, 3,706 of 3,706 functions must get their mangled name, and 725 of 725 classes their record.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` (some minutes) must say `4347 of 4355 functions match` and `657 of the 657 other copies of headers' functions`, and end with exit code 0. `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py Item::set_flash                    # the original: instructions with source lines, blocks, variables with registers
python tools/show.py GhostMaster/Game/Game.cpp          # a file's functions, in order
python tools/small.py Item::get_id                      # a first version of a short function, if it is simple enough
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
python tools/headers.py Item.h                          # the inline functions of a header against the original's copies
python tools/inlines.py Item.h                          # which functions a header has, their lines, and who uses them
python tools/records.py Game.cpp                        # variables and blocks in the debug info, ours against the original's (no file: all of src/)
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front; in Git Bash `MSYS_NO_PATHCONV=1 wsl.exe -e`:

```
build/bin/match Item::set_flash                         # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match GhostMaster/Game/Game.cpp               # one line for each function in the file
build/bin/draft NAME                                    # a first version, for the 7 files that aren't optimised
build/bin/near NAME                                     # near-twins of a function in this game
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- A function has two names: the readable one, `Item::set_flash`, and the compiler's mangled one, `set_flash__4Itemb`. The tools take both; of overloads the mangled name tells which.
- Below a MATCH, `structure:` means that the bytes are right but the records of the lines suggest another form of source.
- `headers.py` compiles a header without the file that uses it. Two functions of Item.h match only in their file, and `compare.py` finds them right.
- `CONSTANTS`, `ORDER`, `VALUE` and `DECLARE` lines are about the constants and variables of a file as a whole. `EXTRA` is a function that our file has and the original's hasn't.
- To try an open function, copy its code from `notes/open/NAME.cpp` into its file, at the place that its comment names.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for the Python scripts. `HH_JOBS` limits the parallel jobs.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares the same static variables. It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.
In a few places the original only shows that something stood there, not what: a comment that begins with `guess` says so, and NOTES.md, "Accepted forms", lists these functions.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->4,347 of 4,355 functions matched (99.82%), 1,196,928 of 1,209,452 bytes (98.96%).

<!-- whole:figures -->With the libraries that the program contains: 5,282 of 5,537 functions (95.39%), 1,377,584 of 1,440,844 bytes (95.61%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/ghost-master-usa-decomp) shows these.

<!-- linked:figures -->Linked: 60 of 211 files, 141,904 of 1,209,452 bytes (11.73%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 1,209,452 of the 1,508,444 bytes of code in the executable (80%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 166 | 23,176 | part of every PS2 game |
| Copies of inline functions, which the source has once | 657 | 55,508 | `copy` in `config/functions.csv` |
| Without a name: the space between functions, and small pieces of the libraries |  | 11,824 |  |

The programs for the vector units, 20,176 bytes among the data, are here: 4 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_204.66 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: the C library (newlib 1.8.2) and GCC's own functions, not all of them; and those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 1,016 functions 935 match (180,656 bytes), with everything they refer to; 81 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. newlib and GCC's library are other people's work under their own licences: `named/newlib/COPYING.NEWLIB`, `named/newlib/COPYING.GCC` and the heads of the files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Which files</b></summary>

`src/` is the original's `C:/work/`: `GhostMaster/Game` has the game itself, with the objectives of the levels in `Objective`; `GhostMaster/Shared` what was meant for several machines (people and ghosts, effects, cameras, menus, finding the way), with the ghosts' powers in `Objects/Powers`; `GhostMaster/PS2` what is this machine's own; and `Spirallib` the mathematics and the lists. The files keep the spelling of the debug info.
An inline function of a header stands in that header; its class stands in `include/types.h`. The compiler leaves a copy of such a function in every file that needs one. One copy counts; the 657 others are compared as well.

**In `named/`:** part of the C library and of the compiler's own functions. **Left out:** the rest of them and Sony's libraries, which have no debug info.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems' ProDG for PS2, `ee-gcc2.95.3-136` (`cc1plus.exe`), C++ |
| Assembler, preprocessor | SN's own, `Ps2EeAs.exe` and `cpp.exe` of the same release |
| Flags | `-g -G8 -fno-exceptions`, with `-O2` for 204 files and `-O0` for 7 (`config/files.csv`); assembler `-g -G8` |

NOTES.md has the evidence. There are no workarounds in the compiler.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C++ and the headers with inline functions, in the original's folders |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | what the game uses of other people's libraries: functions, registers and values; and our macros. Written by hand |
| `include/names.h` | names of ours for numbers whose meaning the code shows. Written by hand |
| `config/functions.csv`, `files.csv`, `headers.csv`, `variables.csv`, `symbols.csv` | generated by `extract.py` |
| `config/methods.csv`, `defaults.csv`, `results.csv`, `friends.csv`, `pointers.csv`, `labels.csv`, `constants.csv` | what the debug info doesn't say about classes, functions and variables, each with its evidence; `extract.py` reads them |
| `config/accepted.csv` | single places with a form that a rule forbids, each with its evidence. `rules` checks them |
| `config/lost_texts.csv` | texts of the original that no code reads, so `src/` can't have them |
| `config/toolchain.json`, `game.json` | compiler and flags; the executable, and a few corrections |
| `docs/idioms.md` | which C++ gives which instructions, compiled with this compiler |
| `docs/records.md` | the functions whose recorded variables or blocks differ from the original's, and why |
| `notes/open/` | the best version of each function that isn't in `src/`, `NAME.cpp` |
| `NOTES.md` | what is known about the game's source and the compiler, and what is open |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in every matching function and compares again. One round over the source (`mutate -s src -n 1 -r 7`) planted 2,362 mistakes. 2,236 of them compiled, and 12 of these still matched. All were read, and none is a hole: they compile to the same code. NOTES.md, "Tests of the tools", names them.

`bash tools/selftest.sh`, in WSL (`wsl.exe -e bash tools/selftest.sh`, some minutes), tests the tools: the rule checker must give exactly the findings that the examples in `tools/tests/rules` ask for, and `compare.py` and `match` must accept the right examples of the other folders and report each planted mistake.
The examples have the names and types of the game, but most of their function bodies are made up; they aren't its source.

</details>
<details>
<summary><b>Not done yet</b></summary>

- Eight functions are open. NOTES.md, "The open functions", says what is known about each; the numbers are the instructions that differ:

  | function | file | differ | why it is open |
  |---|---|---|---|
  | `draw_wire_frame_collision_mesh` | SceneGraph.cpp | 10 of 215 | two registers have changed places; the records have one more call behind the loop, which left nothing |
  | `BaseBody::skin_body` | BaseBody.cpp | 6 of 556 | the places of three counters on the stack |
  | `GFXSystem::create_dma_chain` | GFXSystem.cpp | 8 of 590 | four numbers have other places on the stack |
  | `LightRay::create_verts` | LightRay.cpp | 8 of 495 | the address of a local is worked out in another order |
  | `MCInterface::show_message` | MemCardInterface.cpp | 10 of 166 | two registers have changed places |
  | `loading_icon_display` | LoadIcon.cpp | 2 of 209 | two instructions stand the other way round |
  | `Panel::render` | Panel.cpp | 36 of 792 | the original multiplies by a number that is known to be 1, and the compiler leaves that out of ours |
  | `MemoryCard::get_dir_size` | MemCard.cpp | 41 of 115 | a form that matches is there, but it is contrived, so it doesn't count |

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The names of some locals, inline functions, macros and constants are ours, because the debug info doesn't have them. They say `// our name`, or stand in `include/names.h`.
- Several forms of source can give the same optimised code. In 175 of 4,923 functions the debug info lists other blocks than ours, or another variable: `docs/records.md`.

</details>
<details>
<summary><b>Written by others</b></summary>

The game's own source has code that its makers took from elsewhere, and ours follows it:

- `Shared/Objects/particle_actions.cpp`: David McAllister's Particle System API. Our version was written with that library in mind, from memory.
- `Shared/Managers/NoiseMgr.cpp`: Ken Perlin's noise.
- `Shared/Engine/MgcMath.cpp`, `MgcVector3.cpp`: Magic Software's library (David Eberly).
- `do_gluLookAt` and `r_gluInvertMatrixf` in `Spirallib/Matrix.h`: SGI's GLU.
- `PS2/T_Movies`, `framebuf.cpp`, `tim2.cpp`, `vrview.cpp`: samples of Sony's.

</details>
<details>
<summary><b>Credits</b></summary>

The tools come from the decompilations of [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), Go Go Golf, [XGRA](https://github.com/Byrgenwerth-Labs/xgra-usa-decomp) and X-Men: Next Dimension. The compilers are kept by [decompme](https://github.com/decompme/compilers).

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game's executable. The texts that stand in the code are here, because the source doesn't match without them. They belong to their owners.
This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
