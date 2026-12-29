# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

What counts: every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. The aim is source that a programmer of 2004 could have written and that reads well; the bytes are its proof. Ask before you stretch a rule, and before any new setting, macro or odd form.

- **Compiler and dialect:** SN ProDG `ee-gcc2.95.3-136`, C++ (`cc1plus.exe`), with SN's assembler, `-g -G8 -fno-exceptions`, RTTI on; seven files at `-O0`, all others at `-O2` (column `optimised` of `config/files.csv`). The seven are Scenes, actor, InputMgr, AIHuman, BaseAI, Findpath and Fireball.
  `long` is 64 bits, `long long` 128, pointers and `int` 32, `bool` 4 bytes. NOTES.md has the evidence. Compile only through `tools/build.py`, `tools/compare.py`, `tools/headers.py` or `match`. If a difference points to the compiler or a flag, report it with the instructions as evidence.
- **Annotation format:** none for matched functions. There are no stubs: a function that isn't finished is simply absent. Nothing that doesn't match, or that matches only with a form that isn't accepted, stands in `src/`; the best version goes to
  `notes/open/NAME.cpp`, with a paragraph `OPEN:` that says what differs, why it stays open and what was tried.
- **Drafts:** `build/bin/draft NAME` is for the seven unoptimised files, `python tools/small.py NAME` for short functions of the others. A draft's `??` marks and the word "draft" go before the function counts.
- **Commands:** (C tools: put `wsl.exe -e` in front) `python tools/show.py NAME`; per-function check `build/bin/match NAME` or `match FILE.cpp`; rules `build/bin/rules [FILE]` (exit code 0); gate `python tools/compare.py` (exit code 0, and no function that matched is lost); inline functions of headers `python tools/headers.py [HEADER.h]`;
  types `python tools/build.py --types`; recorded variables and blocks `python tools/records.py FILE.cpp`; after changing a tool `bash tools/selftest.sh`, in WSL.
- **Tooling language:** write new tools in C (built with the host `gcc` in WSL). The existing Python scripts stay.

## Names, numbers, comments

- **Naming style:** recorded. Functions, methods, parameters, locals, globals, classes, members and enumerations are in the debug info and are kept verbatim, odd spellings and the `m_`, `_p` and `_fp` habits included. A name that no record has is ours: plain, in the style of the file, and marked `// our name`.
  In an optimised file the records leave out locals that the compiler merged or removed. Parameters of functions without code have no name in the records either.
- **Constants:** where the type is an enumeration, write its constant (`TARGET_ACTOR`, not 3). The constants of headers, of a class or of a namespace that the records have (`OBJ_FLAG_REMOVE_ME`, `geom3d::TO_DEG`, `MgcMath::PI`) are used wherever the same is meant. Macros left no names: a constant of ours needs proof of its meaning and several places that use it, and stands in `include/names.h`,
  or with `// our name` in the only file that uses it. A number without proof stays a number. Hardware registers and values of Sony's libraries have the names of Sony's manuals and stand in `include/library.h`.
- **Comments** say what the code means. No addresses, dates, tool names or history in `src/`: those belong in NOTES.md. A guess about the meaning says so: `guess:`. A mistake of the original stays, with a `// BUG:` comment where the code proves it. A local that is set and never read, or that nothing uses, says `// never read` or `// never used`.
- **Banner:** each function of a .cpp file has one, and one to three plain sentences where the name doesn't say it all. For a method it has the class. A short inline function of a header has a comment in front of it only where its name isn't enough.

```
/*
================
SceneGraph::pos_to_unique_sector

Finds the sector that this place lies in. NULL when it lies in none or in several
================
*/
```

- **Layout style:** four spaces, function brace on its own line, other braces on the same line, always braced, `//` comments. Code lines have at most 150 columns; the generated headers are longer. The original's layout is unknown but for a few lines, and it left out braces round a single macro; this is a choice. Functions stand in the order of
  the original's lines, not of their addresses.
- **Texts and tables** that the game's own source had are source. Nothing else from the executable stands in the project.

## C++

What this compiler makes of each form is in `docs/idioms.md`. Where two forms give the same instructions, the shorter one is the rule here.

- **Classes** stand only in `include/types.h`, which `tools/extract.py` writes from the records. Change the script or `config/*.csv`, not the file. The compiler records every class, struct and union, used or not, so one that the records don't have isn't in the source either.
  `class` or `struct` as `extract.py` writes it: the records don't say which word the original had.
- **Methods** are defined as `Class::Method`, in the .cpp file of the original, or in the header that the line records name: `inline`, not in the class body.
- **Members** without `this->`. It stays where a local or parameter has the member's name.
- **`this`** is passed on, compared and returned, but not read through a cast: `*(int *) this` is an offset cast (R4). A cast to a base or derived class is none.
- **Constructors:** members are set by assignments in the body. Use an initialiser list only where the line records show it (its store has the line of the constructor's head), where the class has a reference as a member (HumanData), or for a base class with arguments.
- **Implicit methods** (default and copy constructor, `operator=`, destructor) are written only where `config/functions.csv` has them as functions of the game.
- **Virtual functions:** a call goes through the object, `item_p->process()`. Never index a table by hand. `Class::Method()` on an object is a direct call: only where the original has a direct `jal` and the object isn't a variable of the class itself.
- **Static members** are defined in the file that the records name, `Type Class::m_name;`. A static method is called as `Class::Method()`.
- **`const`** only with evidence: a mangled name, a place in `.rodata`, `config/constants.csv` or `config/results.csv`, or a value that the code shows as constant (docs/idioms.md). The debug info has no `const`.
- **Casts** in C style, `(int) f`. Only where C++ asks for one or the value changes. No cast of a function pointer: give its parameters to `config/pointers.csv`.
- **References** where the record has one (`float &`); the mangled name decides.
- **`bool`** takes `true` and `false`, and is tested as `if (b)`. `lbool` is an int: 0 and 1, as the original's instructions have it, or a comparison.
- `NULL` for pointers, `f()` and not `f(void)`, `Type` and not `struct Type`, `for (int i = 0; ...)` only where the records give the variable a block of its own around the loop's (`show.py`).
- **Declarations at the top of their block,** in the order of the records. A value in the declaration shows in the lines (`match`, `structure:`). A local object with a constructor may stand where the original constructs it.
- **Overloads and default arguments:** a number or a pointer that equals the default leaves the same code, and no record has defaults: write such an argument. For a class object a default argument leaves traces of its own: it is built with the line of the call and has room of its own on the stack. Where that shows, the default stands in `config/defaults.csv` (Entity::rotate_by, SwordSwish::enable), and the call leaves it out.
- **Templates:** only `List<T>` and `Array<T>` of Spirallib/List.h and Array.h. **Namespaces:** only `geom3d`. No exceptions, `static_cast`, `typeid` or `dynamic_cast`.
- **Inline functions of headers:** one that the original called stays a call. When a function's lines name a header, use the header's function and don't write its body again. `python tools/inlines.py HEADER.h` lists a header's functions with their lines and users.

## Forms that need a decision

A form accepted for one place holds for that place alone. `config/accepted.csv` lists such places (function, form, text, evidence); **propose an entry, don't make it yourself**. It can be accepted when the original's instructions or records show the form, it was tried with and without, more natural forms don't match, and it invents the least of all that do.
Contents that have to be guessed only where something surely stood, marked `guess:`. Contrived code, and a form for which only the choice of the registers speaks, stays in `notes/open/`, with the instructions as evidence.

- **Other compiler settings,** for the project or for one file. No workarounds.
- **Our own macros:** an expression that repeats so often that the original surely had a macro may get one, marked as our name. Use it only where compiling confirms it. There are these: LOG_TEXT, LOG_FORMAT, SHUT_DOWN and SHUT_DOWN_WITH (`Shared/Debug/logging.h`) wherever the original has these lines; ABS (`include/library.h`, without brackets round its argument, as the original's) where the code works a value out twice;
  those of obbtri.cpp, SET_START_VALUES of ParticleSystem.cpp, HEAP_SHUT_DOWN and CHECK_HEAP of heap.cpp, SWAP of tga.cpp in their file only; SYNC(), EI() and COPY_QWORD (`include/library.h`), where the original has these instructions.
- **`volatile`:** a global or member needs a `// volatile: <evidence>` note, which says what the code does, and an entry in `config/accepted.csv`. A volatile local isn't allowed. A hardware register is written with the name of Sony's manual, not as a cast of its address.
- **R17 in the seven unoptimised files,** and in functions of headers that stand unoptimised in them: an empty branch or loop, and code behind a `return` or `break`, may stand in the source where the original's own instructions show it. Without optimisation the compiler keeps every statement, so the instructions are direct evidence.
  Each place is listed in `config/accepted.csv` (`empty` or `return`, one entry for each function, with the number of its places) with its address and evidence (`python tools/places.py` writes both), and has a short comment: `// nothing under this test in the release`, `// nothing under these cases in the release`, `// nothing in this loop in the release`, `// never reached`. Don't invent what was removed.
  **It does not cover** values, conditions or bodies that have to be guessed, optimised files, or assembly: those are decided one by one, and so is a `switch` whose cases only break.
- **R17, an empty `if` in an optimised file:** it may stand where leaving it out changes instructions and the original still makes the comparison, or its records have the block of the condition. Form `if`, same comment. The rule covers no value, condition or body that has to be guessed.
- **R17, the rest:** `if (0) { }`, `do { } while (0)` outside a macro, a statement without effect, `x = x`, an empty block, a local that is never read, a macro that leaves an empty loop, and in an optimised file code behind a `return`. Each place needs an entry, in the unoptimised files as well. A form with several statements is tried without each of them, and what changes nothing goes.
  - A local that the records list and nothing uses may stand, with a comment that says so.
- **A header of ours that is only there for what it does to the code,** and a stand-in for an inline function that nobody calls: each file needs a decision.
- **`*(int *) &x`**, an object read or written as a number: use the members. Each function that needs the other form has an entry (`bits`, with the number of places). Accepted in general for Sony's structures for registers of the graphics chip in framebuf.cpp, DisplayMgr.cpp and Texture.h, where the original reads or writes 64 bits with one instruction.
- **R18, single instructions that C can't give:** `sync` and `ei`, as `SYNC()` and `EI()` of `include/library.h`, where the original has them.
- **R18, a block of assembly in a C++ function:** only where the original has instructions that C can't give, only for the stretch that has them, and each function needs its entry (`asm`).
- **A function written in assembly as a whole** is reported, not matched, and isn't counted.
- **Texts that no code reads** go into `config/lost_texts.csv`, never into invented code. A variable whose size or type differs in one file is reported.

## What the rules check

`build/bin/rules` prints `FILE:LINE: FUNCTION: RULE [match] or advisory, text`. A [match] finding means that the function doesn't count, whatever its bytes are. An advisory one is a question: fix it, or know why not. NOTES.md, "The rule checker", has what is special here and what it doesn't see.
