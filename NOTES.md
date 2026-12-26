# What is known about this game

Gravenville: Ghost Master Chronicles (USA), PlayStation 2, a build of 2004-05-07 whose executable still has the debug info. In its records the files stand in `C:/work/GhostMaster/` and `C:/work/Spirallib/`.

## State (2026-12-26)

- **4,347 of 4,355 functions match,** 1,196,928 of 1,209,452 bytes (98.96%). The compiler left 657 more copies of headers' functions (55,508 bytes); they aren't counted, but compared, and all of them match.
- **All 211 files are written,** with 109 headers. 203 are complete.
- **Eight functions are open,** 12,524 bytes: "The open functions" lists them, and `notes/open/` has the best version of each.
- `extract.py`: 1,019 types, 5,012 functions (the 657 copies included), 3,052 variables. `build.py --types`: all 4,630 checks of sizes and offsets pass, 3,706 of 3,706 functions get the original's mangled name from our headers, and 725 of 725 classes have the original's size, bases, members, methods and place of the virtual table. `rules`: no [match] finding.
- Left out: 160 units of Sony's libraries, the C library and the compiler's own, which have no debug info.

## What is in the executable

- **Debug info:** `.mdebug` with GCC's stabs in it, complete: types, classes with their methods and access, enumerations, parameters, locals with their place, source lines (of headers as well), blocks, file names.
- **Not in it:** `const` (only mangled names have it), `volatile`, macros, `inline`, default arguments (one that makes an object leaves a trace in the code: `config/defaults.csv`), which of a class's implicit methods the source had, whether something was a `class` or a `struct`, friends, the parameters of function pointers, and the names of parameters of functions without code.

| | files | functions of the .cpp files | bytes | functions of headers, one copy each | bytes |
|---|---|---|---|---|---|
| not optimised (`-O0`) | 7 | 386 | 179,908 | 190 | 17,844 |
| optimised (`-O2`) | 204 | 2,977 | 974,604 | 802 | 37,096 |

No file has functions of both kinds. The seven are Scenes, actor, InputMgr, AIHuman, BaseAI, Findpath and Fireball.

| folder | files | functions | bytes | of them not optimised |
|---|---|---|---|---|
| GhostMaster | 3 | 9 | 2,000 | 0 |
| GhostMaster/Game | 11 | 590 | 236,284 | 59,704 |
| GhostMaster/Game/Objective | 13 | 319 | 123,756 | 0 |
| GhostMaster/PS2 | 32 | 717 | 164,440 | 4,748 |
| GhostMaster/Shared/AI | 8 | 269 | 66,032 | 56,416 |
| GhostMaster/Shared/Engine | 19 | 508 | 163,652 | 72,644 |
| GhostMaster/Shared/Managers | 17 | 303 | 46,320 | 0 |
| GhostMaster/Shared/Objects | 45 | 919 | 230,096 | 0 |
| GhostMaster/Shared/Objects/Powers | 37 | 231 | 80,196 | 4,240 |
| GhostMaster/Shared/UI | 13 | 279 | 37,524 | 0 |
| GhostMaster/Shared, the rest (Debug, Misc, System) | 8 | 120 | 27,248 | 0 |
| Spirallib | 5 | 91 | 31,904 | 0 |

- **`Shared/`** was meant for several machines, and `PS2/T_*` has this one's part: `BaseCamera`, `BaseBody` and `BaseInputMgr` in `Shared` are the bases of the classes in `PS2`.
- **Written by others:** README.md lists it. Expect those authors' names and habits in these files.
- **Nearly equal functions:** `near families` finds 366 families with the same or nearly the same code, 2,122 functions with 207,168 bytes. Most are functions of headers and templates. 37 families lie in .cpp files, the large ones in the powers (DanceMacabre and SwallowedUp, Brainwave and three more), the objectives (TrapDoors and circumstantial_evidence, FratHouse and Haunting101) and the effects (GeomObj, LightRay, Ribbon, ShockWave).

### How much C++ it is

| | |
|---|---|
| classes with records | 725. Inheritance goes up to six steps: `Object`, `Entity`, `BaseBody`, `Body`, `Actor`, `Npc`. One class has two bases (`LayoutObject`) |
| virtual functions | in nearly every object of a level, with type information of the game's own (`m_class...`, `get_runtime_info`) besides the compiler's |
| vectors | objects with operators, passed by reference and returned by value, so an optimised function is full of inlined constructors |
| templates | two, `List<T>` and `Array<T>` |
| namespaces | one, `geom3d` |
| headers with inline functions | 128, 76 of them with functions that left a copy. 344 inline functions left neither copy nor name |
| exceptions | none |

## The compiler

**SN ProDG `ee-gcc2.95.3-136` (`cc1plus.exe`) with SN's assembler and preprocessor; `-O2 -g -G8 -fno-exceptions` for 204 files and `-O0 -g -G8 -fno-exceptions` for 7.**

Tested on 35 small functions, addresses included:

| compiler | unoptimised | optimised |
|---|---|---|
| **2.95.3-136** | **10 of 10** | **25 of 25** |
| 2.95.3-114 | 2 | 5 |
| 2.95.2-273a | 2 | 5 |
| 2.9-991111b | 0 | 16 |

- **Sony's compilers** are ruled out by the debug info: the range of `int` has 44 octal digits, and `long long` has 128 bits.
- **Exceptions are off:** with `-fexceptions` three of `List`'s fifteen functions (constructor, InsertNext, InsertPrev) stop matching. **RTTI is on:** the `__tf` functions are there. **`-ffast-math` is off:** it breaks a function. **`-G8`** fits the section of every variable.
- **The end of a function can depend on what was compiled before in the same file.** Without optimisation, behind a function with a `switch`, every function that returns nothing gets two jumps in front of its end, until one that returns a local variable was compiled. So a function of an unoptimised file is judged in the whole file.
- **The preprocessor is the game's own, too:** `cpp.exe` of build 136. It leaves a path as it is written, `C:/work/GhostMaster/Shared/Managers/../UI/Items/Item.h`; the one of 2.9-991111 takes the `..` out, and 16 texts of the game have it. `tools/cc.sh` gives it `WORK/../` for the original's `C:/work/` and puts the names back.
- **The assembler** dropped the lines of declarations. The linker added a second record without a line to each function, which the tools skip.

What the compiler makes of each form: `docs/idioms.md`.

## Headers of the original

- **The records name a function of a header only where a copy was left.** 344 inline functions in `src/` have no name and no copy there (`python tools/headers.py --nameless` lists them). They were written from the lines in their callers, in the order of the class's declarations. Some are proven by a function that matches with them (`Vec3::set`, `Vec3Animator::set_end`, `EntityAnimator::set_pos`, `RawText::set_raw`, the setters of ItemColour); for the others the functions that use them are the proof.
- **Which header a function stands in** is known from the line records. `python tools/inlines.py` lists all headers with functions: Vector.h leads, with lines in 129 files.
- **What the debug info doesn't say** stands in `config/`, each entry with its evidence: `methods.csv` (methods that a class has or hasn't, virtual ones that are pure, and which of `List`'s say `inline`), `defaults.csv` (default arguments), `results.csv` (methods that return a `const` reference), `friends.csv`, `pointers.csv` (parameters of function pointers), `labels.csv` (labels of the vector units' programs that C++ takes the address of), `constants.csv` (what is `const`, and the values of a class's constants that have no storage of their own;
  six room numbers of ObjectiveFreeWillyAndBilly have no value there, as nothing shows them), and in `game.json` three arrays that the original declared without their size and two functions whose first line belongs to another header.
- **An enumeration of one name with other constants in two files** (`script_state_e`) isn't in types.h: each file has its own, and `rules` compares it with the records of that file.
- **Which headers a file included** shows in the copies of inline functions, and their order is the order of the `#include`s (docs/idioms.md). Where the original leaves the order open, or our types.h changes it, `src/` has an order of ours.
- **`__FILE__`** is spelled as the including file has it. Item.h has four spellings (`Items/../Items/Item.h`, `Managers/../UI/Items/Item.h`), so the text of an `operator new` tells how the file includes the header.
- **Constants of the headers** that the records have (`OBJ_FLAG_...`, `ENT_ATTRIB_...`, `PSYS_ATTRIB_...`) are used by name. Macros left no names: `include/names.h` has names of ours for the numbers whose meaning the code shows. A number without proof is a number in `src/`, too.

## Accepted forms

The goal is source that a programmer of 2004 could have written, and equal instructions are its proof. A few places can't be written that way, because the original's code shows that something stood there and not what. `config/accepted.csv` lists each of them with its evidence, and `rules` compiles most of them without the form, too: an entry that nothing needs is an error. Such a form holds for its place alone. AGENTS.md has the rules for them.

**What the instructions show directly**

- **An empty branch in the unoptimised files,** where every statement leaves instructions. `rules` checks that they are there:

  | place | address | what the original shows |
  |---|---|---|
  | `FindpathStatus::turn_mid_move`, Findpath.cpp | 1679C0 | `b` to the next statement with a `nop` behind it, at the end of the arm for a path that goes on: an `else` with nothing under it |
  | `AIHuman::sleep`, AIHuman.cpp | 195B5C, 195B64 | `bc1f 0x195B6C`, and in front of it, with a line of its own (4495), `b 0x195CC0` with a `nop`: the arm for `sleep < 0.0001f` only jumps behind the `else` |
  | `AIHuman::move_to_target`, AIHuman.cpp | 19400C to 194034 | the value of the waypoint's `anim_info` is loaded and compared with 3, then two jumps to the next statement with lines of their own (3722, 3727): a `switch` whose `case CANDO_SIT_WATCH_TV:` and `default:` only break |
  | `Vec4::set_length`, Vector.h | 1A11E0 to 1A11F4 | `mtc1 zero,f0; c.olt.s f0,f20; bc1f` to the next statement with a `nop` behind it: `if (new_length > 0.0f)` with nothing under it |

- **An empty `if` in an optimised file,** where the comparison is still there or the records have the block of the condition, and leaving it out changes other instructions as well: `Matrix::invert` (0x234B50; 64 of 303 instructions differ without it, and that it was an `if` is a guess), `BVol::intersects_tri` (0x2301B0), `TrackCamera::execute` (0x15BF60; 15 of 603), `Matrix::r_gluInvertMatrixf` (0x1296A8 in `Camera::generate_camera_matrices`; 3 of 230, as in SGI's gluInvertMatrix) and `File::BytesRemaining` (0x184558 in `load_effect`; 6 of 154).
- **An object read or written as one number** (`bits`), `*(u_long *) &x`, where the original does it with one instruction and the records have no union: a float in `FxScriptFile::write(float)` (0x133DFC), and the structures that Sony's headers have for the registers of the graphics chip: `view_vram` (0x10C2F4, 0x10C300), `Body::render`, `SetDispBuffers` (0x211B0C and seven more), `SetDrawBuffersSmall` (0x211D58 and five more), `PutDispBuffer` (0x211F70 to 0x211FD8), `DisplayMgr::set_bg_colour` (0x20FA08 to 0x20FA48), `Texture::get_tex0` and `get_tex1` (0x2205F0, 0x220600),
  `DMASelectMipMap` (0x2218C0) and `DMAselectTIM2`. With the members one by one these functions come out longer, SetDispBuffers with 287 instructions instead of 132.
- **Cases that only break** in `PowerKinesis::animate_objects`: its jump table (0x293BE0) has entries for 0, 2 and 3. Without them there is no table, and 256 of 635 instructions differ.
- **Code that nothing reaches, whose lines are in the records:** `return m_origin + m_extents;` behind a `switch` that returns in every case, in `BVol::get_max` (lines 791 and 794; 6 of 30).
- **The registers of the hardware are `volatile`** in `include/library.h`, as in Sony's eeregs.h. The original stores into them in the order of the lines and works out each address anew, and it reads them again in each turn of a loop that waits: `Vif1_packet::send_packet_vif0` and `send_packet_vif1` (0x223600 to 0x22362C; 27 of 42 instructions differ without it), `send_micro_code_vif0` and `_vif1` (23 of 28), `display_vif_stat` (16 of 305),
  `TextureMgr::kick_dma_chain` (0x220AB0 to 0x220B4C; 58 of 54, and its loop would never end), `MoveRG2BA` and `FogSprite` (0x2115F4 to 0x21161C; 12 each), `PutDispBuffer` (71 of 84).
- **`volatile`,** which the debug info never records, for three variables of sound.cpp and one pointer. A comment at each says who else writes there:

  | what | what the original shows | without it |
  |---|---|---|
  | `SOUND_FastLoad` (0x32D628) | a thread of its own writes it, others wait for it in loops; every store stands in the source's order, and every read is a load | 37 of 111 instructions of SOUND_InitIOP differ, and five more functions |
  | `SOUND_FLoad` | 0x21C8D0 `lbu; sll 24; sra 24`, where the compiler reads a plain char with `lb` | 21 of 31 of SOUND_GetFastLoadInfo, 6 of 75 of SOUND_FASTLOAD_RPC |
  | `SOUND_TransFlag` | `lw v0; jr ra; nop` in SOUND_CheckRPCStatus, where a plain int is loaded behind the `jr`. SOUND_JP clears it in an interrupt | 3 of 3 |
  | `volatile int *ssp` in SOUND_CheckForUpdate | 0x21BFCC and 0x21BFE0 read the same address, and nothing is written between. The I/O processor writes it | 12 of 14 |

- **Assembly** in the fast loops of `memset` (0x22C238 to 0x22C254) and `memcpy` (0x22C2E8), which write 16 bytes at a time: they count with `addi`, which this compiler never writes and which stands nowhere else in the game's functions, `bne` has its registers the other way round, and each loop is one line of the source. In C 17 and 25 of 40 instructions differ.
- **Two masks that change nothing** in `SOUND_CopyIOPBuffer`: `(sbuff2[count + 4] >> 31) & 1` and `(sbuff2[count + 8] >> 16) & 0xFFFF`. The numbers have no sign, so no instruction is left of the masks, but without either one 33 of 496 instructions differ. The lines around them take their fields out of a word in the same way, with masks that are needed.
- **`goto try_again;`** in `ParticleSystem::init_pos_vel` (0x146F3C), back to the `switch`: no loop leaves out the `nop` that stands in front of it. With a loop 3 of 141 instructions differ at best. The label's name is ours.

**What is partly a guess.** The compiler threw statements away, late enough that a trace is left. That something stood there is certain, what it was isn't, and a comment that begins with `guess` says so in the source:

| function | what stands there | what shows it |
|---|---|---|
| `Body::render` | `renderer = 1;` in front of `renderer = 2;`, the value | without a statement there the compiler makes a conditional move where the original has a branch; 13 of 403 instructions |
| `create_axe_object` (0x1220B0) | code behind `return 0;` | room on the stack for a `Vec3` that the records have and nothing uses, and three texts that no code reads |
| `get_arrow_object_p` (0x13E15C) | `arrow_handle = 0;`, a value for the parameter that nobody reads | 2 of 13 |
| `ScriptMgr::send_immediate_game_message_to_all_scripts` | the condition `type & MSG_IS_GAME == 0`, always false | the text of a message that no instruction reads, the room for its buffers and their records; 12 of 35 without the branch |
| `GhostPower::find_next_human`, `find_next_ghost`, `get_num_humans` | the start value `actor_p = NULL` | 13 of 93, 4 of 78, and in the third one only the record of the variable |
| `Panel::display_panel_face` (0x1F9368, 0x1F93DC; lines 4381 and 4413) | two locals `turn` that nothing reads, and their formulas | their parts are worked out in front of the `switch`, which only then decides whether they are used; 8 and 22 of 2,385 |
| `Panel::execute` (lines 3585 and behind 3615) | `if (...) { calm = 0; } else { calm = 0; }`, twice: the conditions | a variable that is 0 on every way and is still tested; 16 and 75 of 3,340. Sixteen pairs of conditions were tried, and the code doesn't tell which it was |
| `cando_start_talk_speech` (0x1DA22C) | a chain of two `if`s whose value is overwritten: both values and the second condition, after its sister functions | the first comparison is there and nothing looks at it, and the lines 2353 to 2360 have no code; 20 of 64 |
| `cando_rotate_180` (0x1D9488) | the turn behind `return 1;`, the angle | room on the stack that nothing uses, and the records of `dir` and of the calls |
| `ObjectiveGhostBreakers::animate_aura` | `float yr = app_timer.get_frames_passed();`, replaced before it is read | the records have two such calls in front of the loops; that this one went into yr is a guess; 7 of 379 |
| `RenderMgr::build_world_dma` (0x216B24) | the start value `light_data_p = &zero_light_matrix` | without one the compiler gives the registers out in another way, 60 of 415. The branch behind it sets the same |
| `BaseRenderMgr::render_opaque_sprite_dlist` (0x101E98), `render_trans_sprite_dlist` (0x101F28) | a `switch` over the kind of the sprite whose cases all draw it in the same way: which cases | the comparisons in the middle of a `switch` are there, with ten lines without code; 28 of 32 and 30 of 36 differ without it |
| `draw_world_space_bar` (0x20A2B0), `draw_thought_bubble` (0x20AC18) | the distance is multiplied by 0.01 and limited to 1, and nothing uses it: both numbers | a line without code behind the distance, the register of the root, and the record of `dist_to_pos`; 5 of 601 and 5 of 378 differ without the limit. Any other numbers do as well |
| `dbg_mallocs_to_file` (0x2295A4) | `start = next_address;` | line 246 has room for one statement, and the records have `start` in a register of its own; 25 of 160 instructions differ without the statement, and 20 with `next_address` in the place of `start` |
| `BaseGibLimb::execute` | what stands under `if (0)`: a bounce off the level | the records have the block of a condition without instructions between the lines 2516 and 2562, with a `Vec3 n` and seven calls of inline functions, and the frame (0x125BB0) is 32 bytes larger than the code needs; 21 of 121 |

## Macros

The executable has no macros, only what they leave: the same statements at many places on one line of the source, with the same buffers and blocks in the records. The names are ours.

- **LOG_TEXT, LOG_FORMAT, SHUT_DOWN, SHUT_DOWN_WITH** (`Shared/Debug/logging.h`): a line for a log that the release doesn't write (21 places in Mem, BaseApp, BaseFileMgr and Logfile), and stopping the game with a message, which has such a line in it (about 150 places in about 95 functions). Each stands on one line of the original, with its buffers `arse` and `bum` in blocks of their own. The number of the line is an argument, because it stands in the text.
- **ABS** (`include/library.h`), where the code works a value out twice, once with each sign. It has no brackets round its argument, which shows in the signs: `ABS(d1 - d2)` is `-d1 - d2` below 0, one of the original's mistakes.
- **DOT, SUB, CROSS** and the tests of an axis in obbtri.cpp: each is one line in the original. With them all 296 records of the file agree, written out 272.
- **SET_START_VALUES** (ParticleSystem.cpp): the 22 statements that both constructors and `copy_particle_system` begin with, on one line each time.
- **HEAP_SHUT_DOWN, CHECK_HEAP** (heap.cpp): an error of the heaps, and the two tests that 36 functions begin with. Tests, calls and endless loops together have one line of the source each time (`Heap::free`, line 1881).
- **COPY_QWORD** (`include/library.h`): copies 16 bytes with `lq $6; sq $6`, as Sony's inline functions do. `Font::add_line` (0x1781F4, 0x178260) and `test_draw_text` (0x205BF0, 0x205C78) have it, twice each. In C++ the compiler takes a register of its own choice: 14 of 221 and 46 of 319 instructions differ.
- **SWAP** (tga.cpp): eight exchanges of two bytes, each on one line and with a block of its own in the records.
- **SYNC(), EI()** (`include/library.h`): the instructions `sync` and `ei`, which C++ can't give, in six functions.

## Lost texts

`config/lost_texts.csv` lists texts of the original that no code reads and whose place in the source is gone, so `src/` can't have them. `compare.py` and `match` check that they stand where the list says. There is one: 39 asterisks in heap.cpp (0x299310), between the texts of the lines 2343 and 2345, from a line of a report that was taken out.

## The open functions

The numbers are the instructions that differ from the original with the version in `notes/open/`, which says what was tried.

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

## Mistakes of the original

`// BUG:` marks 125 places in `src/` (`grep -rn "BUG:" src`). They are read from the code, not seen in the running game. The clearest:

| file | what goes wrong |
|---|---|
| actor.cpp | a neighbour that was looked at before ends the whole search for a way, so the edges behind it are left out |
| AIGroupObject.cpp | takes the first of the others, not the nearest: it compares the actor's own distance each time |
| AIHuman.cpp | floor and room have changed places in an assignment; a list of doors is read by a number that no longer fits once a room was left out |
| Animator.cpp, BVol.cpp, Vector.cpp, waveform.cpp, FreeWillyAndBilly.cpp, Objective.cpp | the missing brackets of ABS: a negative distance comes out wrong. The triangle of the waves goes from -3 to -5 in its first half, and somebody on a higher floor counts as near |
| BaseFileMgr.cpp | read_file forgets the place that the caller gave for the memory's address and reads into the first word of the new memory |
| BodyAnim.cpp, BVol.cpp | the last user of an animation doesn't free it; a ray that begins between the two x of a box counts as beginning inside it |
| App.cpp, CheatMgr.cpp, LevelInit.cpp, LoadIcon.cpp | one error is reported with the name of another; `%d` for a float; Belinda gets Harold's name; the first texture register is taken in the place of the second one |
| entity.cpp, ScriptMgr.cpp | a child that is taken away keeps its parent; a script that is removed goes on running, only its handle is gone |
| Findpath.cpp | a cosine of degrees is multiplied where the angle should be divided, so everybody who moves out of the way goes the same way; two directions are read after another variable has taken their place on the stack; start and target are mixed up; a step's edge is replaced by a wall, which has no entry point |
| FrontEndObject.cpp, Text.cpp | `delete` for what `new[]` gave; the memory of the texts goes into a local with the name of the member, so later a pointer is freed that was never set |
| fxscript.cpp | writes more than it has: the size of the head too much |
| GFXSystem.cpp, Hand.cpp, Shadow.cpp | tests a pointer after everything was written through it; reads through NULL without a hand; uses a node that it has just deleted, and adds a radius that should be subtracted, so near equals far |
| GhostPower.cpp, Kinesis.cpp | asks whether the wrong person sleeps, looks at another fetter than the one it was given, lets the number behind the last one pass; writes in front of a table |
| heap.cpp, Replacement.cpp | a block that is made smaller is copied with its old size; memset returns the end of the memory instead of its start when it takes the fast way |
| Image.cpp | turns y with the x that was turned already, so the picture is bent |
| LevelData.cpp | a counter is never set back, so what should come now and then comes in each frame after the first 80; the opposite of a rotation is made wrongly |
| Matrix.cpp, particle_actions.cpp | the inverse is wrong for a matrix that rotates and moves: its translation is only right without a rotation; vectors are multiplied number by number where a dot product was meant, six times |
| MemCard.cpp | asks one card for the day of a file and another one for the year |
| Menu.cpp | goes two steps back where one was meant, and only one step on when the next item can't be chosen |
| MgcMath.cpp | outside -1 to 1 the arc sine has the wrong sign |
| MiniFindpath.cpp | a shorter way to a room that waits in the list is never taken |
| ObjectMgr.cpp, ScriptMgr.cpp | search a free place without end when all 256 are taken |
| Parse.cpp, PreProc.cpp | one slash is enough for a comment; at the end of a text two loops go on for ever; the length of a name is counted from in front of it, and the length of what it stands for isn't tested |
| ParticleSystem.cpp, Sphere.cpp, SplineEffect.cpp, SplineList.cpp | width for height; too few corners; the wrong end of a curve is moved, forth and back; a direction points backwards |
| ps2controls.cpp, ResourceMgr.cpp, sound.cpp | the number behind the last one passes; the last entry of a list is never looked at; the search for a free stream doesn't end when there is none, and SOUND_MemFreeAll frees the same block again and again |
| Scenes.cpp | a search in a name begins at the start each time, and never ends when the first P isn't the right one |
| SceneGraph.cpp, SimCam.cpp, WorldPortal.cpp | tables of 128 places are tested when the 129th was written already, and one of 16 as if it had 32; switching a room's lights loses their other flags |
| BaseRenderMgr.cpp, RenderMgr.cpp, TextureMgr.cpp | a bit that is set once is never taken away again; a floor is used without a value when a name isn't valid; the texture with the number 0 is never left; a pointer is used after the block of its text has ended |
| DebugDraw.cpp, DebugInfo.cpp | the third corner of a triangle gets the depth of the second; a count ends at -1 when there is no texture |
| Texture.cpp, tga.cpp, tim2.cpp, vif1.cpp | a free place in a list is never found, a picture with too many colours is handled as one with 256, and the logarithm of 8 is 2; a row is taken for shorter than it is, and a file is used that nothing loads; a number is printed that was never set; two bits are compared without moving them down, so the test finds only 0 |
| TrackCam.cpp | asks for a number that is below 0.1 and above it, and again with 5: it never is |
| DisplayMgr.cpp, FileMgr.cpp, GameEntityData.cpp, Image.cpp, InputMgr.cpp, LevelSelect.cpp, MemCard.cpp, SceneGraph.cpp, ScriptMgr.cpp, SoundMgr.cpp, Template.cpp, Text.cpp | functions that promise a result and don't return one on every way |

## The tools

They come from the decompilations of Hard Hitter Tennis, Go Go Golf, XGRA and X-Men: Next Dimension. For this game they learned templates, namespaces, `const` results, friends, default arguments, the copies of headers' functions, and the inline functions without a name. Every NAME may be readable (`Item::set_flash`) or mangled (`set_flash__4Itemb`); one that fits several functions lists them.

- **`extract.py`** writes the types, classes with their methods in the order of need, prototypes from record and mangled name together, and the checks for both.
- **`compare.py` and `match`** give the same verdict for every function. Each file has to leave exactly the original's set of functions: one too many is reported as EXTRA. An address in two halves is put together also when a `move` brought the upper half to another register (`level_init_summoners_folly`, 0x1DF7F0), and an upper half that no instruction reads (`Panel::execute`, 0x1F77CC) is compared with the next lower half of the same symbol.
- **`draft`** writes a first version of an unoptimised function out of its instructions and records: 254 of the 386 functions in these files match without a change (95,892 of 179,908 bytes), and 31 don't compile. It can't do calls through a pointer to a method, tables of classes, and objects that the compiler made for a moment.
- **`small.py`** does the same for short optimised functions, the methods that read or set a member.
- **`headers.py`** compiles small files that make the compiler write the inline functions of a header out, and compares them with the original's copies: 685 of 692 match there. The others match in their .cpp files only, which define their static members or give the text of `__FILE__`. The methods of `List<T>` and `Array<T>` are compared in the files that use them.
- **`inlines.py`** lists what the line records tell about the functions of a header.
- **`records.py`** compares the recorded variables and blocks as trees and says what one side has more.
- **`near`** finds near-twins, **`places.py`** the statements without effect that an unoptimised function shows.

## The rule checker

`tools/rules.c` reads the C++ of `src/` with its own parser, compares declarations, locals, order and constants with the records, and looks for forms that only serve the match.

- **Functions of headers** are judged by the header's own lines, and as unoptimised where they stand in one of the seven files.
- **An accepted place** (`config/accepted.csv`) is compiled with and without its form on every run. It has to match with it, and its instructions have to differ without it; otherwise that is a [match] finding. Two forms can't be tested, and `rules` says so: `record` (only the debug records show it) and `guess` (a condition whose wording nothing shows). Where the evidence says "guess", a comment at the place has to say so, too.
- **It doesn't check the bodies of a template's functions** (List.h, Array.h) and says which those are: only the comparison judges them.
- **It doesn't see** whether a comment or a name is right, a value that is set and never used when the variable is read elsewhere, or a test that left no code. A clean run is no proof of good source.
- **Values that nobody reads:** for those clang's analyser went over all 211 files once. It found 91. 73 stand in the unoptimised files, where each has its instructions, and 11 in `config/accepted.csv`. The other seven were taken out one by one: without six of them instructions differ (`draw_screen_space_disc`, `bob_draw_screen_space_disc`, `geom3d::ray_tri_intersect`), and the seventh takes the result of a call that the original makes (`cando_blessing`).

## Not checked

- **The game was never run.** Comments that say what something is for, names of ours and the mistakes of the original come from reading the code.
- There is no link step: functions are compared one by one, with the constants and variables of their file, and no complete executable is built.
- **What the records show and `src/` lacks:** `docs/records.md`. 175 of 4,923 functions have other blocks or variables in their records. One of them has a form that the records contradict: `GeometryObject::prerender_execute` (LevelData.cpp) matches with `int i;` beside `col`, in front of the last loop, and the original has `i` one block further in. With `for (int i = 0; ...)` the records agree, but two places on the stack have changed, 5 of 419 instructions. No form was found that has both.
- **The fourth number of the effects' `set_colour`** (alpha) leaves no trace where the function ignores it: 255 is written everywhere.
- **Eight of the nine colours of the debug drawing** (`DBG_...`, `config/constants.csv`): DBG_BLUE is proven to be `const`, the others are taken to be the same.
- **Calls that left nothing:** `m_geom_obj_p->get_geometry_object_p()` in line 126 of Model3d::process, and three empty functions of File in save_psys_chunks. The records show their blocks, the code is the same without them, and the arguments of the latter are unknown, so they aren't written.
- The prototypes of the library functions in `include/library.h` are from general knowledge. The calls confirm how many parameters there are and which are floats, nothing more. The parameters of function pointers in `config/pointers.csv` come from the functions that the tables hold.
- The names in `include/names.h` and all that say `// our name` are ours.
- `rules` has 130 advisories, notes that don't count against a function.
- The `structure:` and `layout:` notes of `match` on matching functions were not settled one by one.

## Tests of the tools

- **The self-test** (`tools/selftest.sh`): the rule checker gives exactly the 36 findings that its examples ask for, and no other in their 157 functions. Both comparison programs accept the right declarations, constants, extra functions and halves of addresses of the examples, and report each planted mistake.
- **Planted mistakes** (`build/bin/mutate -s src -n 1 -r 7`, with 4,346 functions and 657 copies in `src/`): of 2,362 changes 2,236 compile, and `match` noticed all but 12, which change no instruction: `while (2)` for `while (1)` (App.cpp, VideoPlayer.cpp), `641 / 64` for `640 / 64` (FogSprite), another element or a table of the same length in a `sizeof` (`debug_cando_output`, `am_i_scared`, `FlyCamera::user_control`), 200 and 201 or 32 and 33 where the number is halved (LightRay.cpp, three times), `>= 1` for `>= 0` in an absolute value (`MgcMath::IAbs`), the last place of a number that is rounded away (`NoiseMgr::gain`), and the code behind a `return` in `create_axe_object`. `mutate` prints two more: where two functions share a name, it changed the one and names the other, and `match` reports the changed one.
