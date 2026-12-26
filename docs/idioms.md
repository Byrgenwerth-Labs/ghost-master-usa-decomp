# What this compiler makes of C++, and how to read it back

The compiler is SN's GCC 2.95.3 (build 136), C++, `-G8 -fno-exceptions`, RTTI on, `-O0` for seven files and `-O2` for all others (`config/files.csv`).

- **Section 1 is this game's own:** each line was found in a function that matches, named in brackets.
- **Sections 2 to 6 are carried over from X-Men: Next Dimension**, whose compiler is build 114 of the same version, with `-G0`. The functions named there are that game's. What was compiled there as a small probe isn't compiled again here; nothing has contradicted it so far. `match` decides.
- With `-G8`, a variable of up to 8 bytes that the file itself defines is reached with one instruction through `$gp`. A static member of a class that another file defines takes `lui` and a second instruction (compiled as a probe), so an access through `$gp` tells where it is defined.

"Same" means the same instructions and registers. In the tables, `=` joins spellings that are the same, and `|` separates those that differ. Registers are written without `$`.

## 1. This game's C++

**Classes and headers**

- **A class with virtual functions has all its inline methods in one file:** the .cpp that defines its first virtual method that is neither inline nor pure. They are there whether somebody calls them or not (Item.h: 105 functions, all in Item.cpp). A class without virtual functions leaves a copy of an inline method only in files that call it and don't inline it (`Vec3`, `Vec4`, `Target`).
- **An inline function that is called shows in the lines:** `Vector.h:777` inside another function is `Vec3::operator/`. `python tools/inlines.py Vector.h` tells which function has which lines. A block with nothing but `Vec3 *this` in it is such a call.
- **The order in a header counts.** An inline function is only inlined where its body stands in front of the call. So a header includes the headers whose functions it uses, and a small function stands in front of those that call it (`RawText::set_raw` in ItemText.h).
- **`List<T>`:** the methods that are inlined say `inline` in types.h already; `IsEmpty`, `No`, `Reset`, `RemoveHead`, `RemoveItem`, `New`, constructor and destructor stay calls.
- `operator new` of a class is `dbg_malloc(0, size, LINE, __FILE__, "Class")`, `operator delete` is `dbg_free(mem_p)` (ItemContainer). `__FILE__` is the name as the including file writes it, so the spelling of the `#include` shows: `"../Items/Item.h"`.
- A method that returns a reference to its own member and is `const` needs a `const` result, which the records don't have: `config/results.csv`.
- **`const float` as the result of a function shows without optimisation,** where an assignment is used as a value: `if ((d = a.dot3(b)) > 0.0f)` is `jal; mov.s f1,f0; mov.s f0,f1; swc1 f0,d` and compares f0. With `float` it is `jal; swc1 f0,d; lwc1 f0,d` (FindpathStatus::check_point_in_a_corner). The compiler takes the short way only when the call has the very type of the variable.

- **Constants of the headers** are `static const ulong` in Object.h, entity.h, Actor.h, FileMgr.h, SimCam.h: each file that includes them has them in its records, in the order of its includes. They name the bits of m_flags, m_attribs and m_ent_flags.
- **The copies tell which headers a file includes.** MiniFindpath.h leaves copies of `List<a_node_t *>` (constructor, destructor, Reset) in each file that includes it, because its constructor is inline, and Item.h one of `List<Item *>::IsEmpty`. The spelling of `__FILE__` tells by which way Item.h came: `Managers/../UI/Items/Item.h` is CheatMgr.h's. `match` doesn't report a copy that is missing; the last line of `compare.py` counts them.
- **The order of the `#include`s shows:** the inline functions stand behind the file's own ones in that order (addresses in config/functions.csv). In `src/` a few stand elsewhere, above all the compiler's `__tf...`, because all classes stand in types.h, in front of the headers.
- **A function of a .cpp file that stands at the end, although its lines come earlier, was `inline`** (`BVol::sphere_intersects`, `RenderMgr::add_path3_enable_disable`): the compiler puts it off until something needs it.
- A block of the records without a local is often a macro's: `{ ... }` of SHUT_DOWN, `int __x` in one of newlib's `toupper(c)`. An `if` leaves a block for its condition and one for its braces when something is declared below it, so an `if` without braces has one fewer (check_waypoint_is_over_findpath).

**Vectors**

- `Vec3` has a fourth float that every constructor sets to 1.0f. So `lui 0x3f80` and a store at +0xC belong to a new `Vec3`, also to a temporary.
- **`ldl/ldr; sdl/sdr` (at -O2 also `ld/sd`) of 16 bytes is the copy constructor that the compiler makes:** `Vec4 point = v;`, an argument by value, `m_pos(pos)` in an initialiser list. An assignment, `point = v;`, is four `lwc1/swc1` or, at `-O0`, a call of `__as__4Vec4RC4Vec4` (AIHuman::set_waypoint_p, HumanData).
- `v / s` works out `1.0f / s` once, in its own parameter, and multiplies (`s = 1.0f / s;`, Vector.h 775 to 777); so does `v /= s` (170 to 177). `v.unit()` is `v / v.length()`, line 813.
- `m_area_size.set(x - m_pos.get().x, y - m_pos.get().y, 0.0f)` works out all of `m_pos.get()` twice: what a listing repeats was written twice (Item::set_area_end).
- `return a.get() + b;` builds the result in its own place: the hidden first argument (`$a0` at the start) is where the object goes, and `this` is `$a1`.

- **`Vec4 v = object_p->get_pos();`** (a Vec3 is returned): the call writes into a temporary, then the constructor `__4Vec4RC4Vec3`. `v = object_p->get_pos();` has the same constructor and then the assignment. The temporary often has the place of a local of a later block.
- **`Vec4 v = (Vec4 &) f();`** has no constructor: 16 bytes are copied from the temporary as they are (process_actor_findpath_navigation). `Vec4 &v = (Vec4 &) f();` keeps its address, and what is declared later can overwrite it (check_left_vector_intersection).
- `init(name_p, (Vec3 &) pos)` hands a Vec4 on as it is; without the cast there is a new Vec3 with its `lui 0x3f80`.

**What the records tell at `-O2`** (`python tools/records.py FILE.cpp` compares them)

- **A local without a record** is one of these: a `const` one with its value at the declaration (`const float x_fov = camera.get_fov();`, WorldPortal::get_worldspace_screen), a reference to an object, or one that is used once and has vanished (`Sector *sector_p = &m_sectors_p[i]; sector_p->load_gfx();`, Level::run_level_gfx). Its name is ours. A parameter that gets a new value has no new record either.
- **An inlined call in a condition has one block more than the same call in a statement or a declaration.** So `float d2 = v.length2(); if (d2 < r2)` and `if (v.length2() < r2)` are the same code and can be told apart (geom3d::sphere_sphere_collision).
- `v.length2()` and `v.dot3(v)`, `v.normalize()` and `v /= v.length()`, `ratio * direction` and `direction * ratio`: the same code, other blocks. `continue` and a nested `if` as well: the nested one has two blocks more.
- **A line without an instruction behind a `switch` that returns in every case** was a last `return` (BVol::get_min, get_max). It can change the code in front of it.
- **A static object in a function** (`static Vec4 workspace1[64];`) has a mark `_$tmp_0` that says whether its constructor has run. It comes from the compiler and has no record.
- **Lines of a class's header in `__static_initialization_and_destruction_0`** that store into a global object are its inline constructor, even if the class's record looks as if the compiler had made it (SceneGraph; `config/methods.csv`).
- **A default argument that makes an object** (`const Vec4 &colour = Vec4(...)`) is built with the line of the call and has room of its own on the stack, behind the locals of the function. Written out at the call it lands in another place (Entity::rotate_by, SwordSwish::enable; `config/defaults.csv`).
- **A pure virtual function shows in the type information:** a class whose first virtual functions are pure leaves a copy of `__tf...` in each file that needs it, one with a first function of its own only in that function's file (BaseResourceSet: four copies, in BaseBody, BodyAnim, fxscript and Template.cpp).
- **The order of a constructor's list shows in static objects:** `Vif1_packet` sets m_qword_size first; the other order changes 2 of the 10 instructions with which vif1.cpp sets up its own packet (0x224080).
- **A table of objects that a static constructor fills** lies in `.bss` (SimCam.cpp): it has no initial values in the file, and `match` says nothing about them.
- **Two cases with the same code** become one in the code, but both have their lines in the records: write both (FxScriptFile::parse_me, FX_SCR_LOOP and FX_SCR_PLAY_SFX).
- **Empty cases count in a jump table.** A table with more entries than there are cases with code has `case`s that only break: they decide whether the compiler makes a table at all (PowerKinesis::animate_objects, five entries, three of them empty; `config/accepted.csv`).
- **A line more or less can change the order of the instructions.** Two statements on one line of the original belong on one line in ours when the order differs otherwise: RibbonEffect::set_velocity stands on one line as a whole; split, 2 of 8 instructions change places. `match` shows the original's lines.

**Blocks that mean nothing**

The records have more blocks than ours in many functions that match. They leave no instruction, and nobody has to write them. What they were, as far as it is known:

- braces round a `case` without a variable of its own (Trigger::collision_check, Template.cpp, the `execute` of eight powers), sometimes with the `break;` behind the brace;
- an `if` whose braces ours has and the original hadn't, or the other way round (PowerFaint::init, init_ghost_power, TrackCamera::execute);
- a bare block round a variable (GFXSystem::execute, which has it in ours as well; PowerStayKold::execute, where it is left out), or round nothing;
- braces of a macro: thirty-one times the same pair of blocks round `set_affinity_table(..); set_like_todo_table(..);` on one line (LevelInit.cpp);
- calls of inline functions that left nothing. These stay unexplained (~BaseBody, load_soft_body, Shadow::find_light_source, SplineCamera::update_position, DynamicLight::execute, Shockwave::init, CameraMgr::init_sce_camera, Frustum::sphere_intersects).

**Loops and conditions in the records**

- `for (;;)` has one block more round its body than `while (true)` or `do` (Panel::draw_text_in_box). A declaration in a condition, `while (char *p = strchr(..))`, `if (T *p = f())`, is one block more.
- `if (!a || !b) { return; }` has two blocks fewer than `if (a && b) { ... }`. Two blocks that end and begin again in the middle are two `if`s with the same condition behind one another (display_panel_face).
- `for (T *p = first; p; p = p->next)`: the step has the line of the body's closing brace; a `while` has it on a line of its own.
- **`Actor *p = (Actor *) f();` leaves no record of p:** the cast makes it a copy. A local that is set inside a condition has a record only if it lives past the straight stretch of code (`Actor *mortal_p = NULL;` in front of the loop, BaseObjective::human_within_radius).
- **A call on a member at offset 0** (`particle_p->position.f()`) leaves `Vec3 *this` in the records when it was reached by a pointer, and none through a reference (PAAvoid_t::Execute and six others). The code is the same.
- An enumeration of the same name with other constants can stand in each file (`script_state_e` of the scripts): the records of each file have their own.

**Single statements at `-O2`**

- **Independent stores come out in another order: the last one of the source first.** `m_a = a; m_b = b; m_c = c;` gives c, a, b, with b in the slot of the `jr` (BaseBody::set_fade_data, GFXSystem::set_life, ItemColour::set_argb).
- `li; and; ori; movn` is `m_flags = (m_flags & ~8) | (flag ? 0 : 8);`; the form with the whole expression in both arms has branches (Item::show, Item::set_flash).
- **The order in `x | CONSTANT | a` shows:** the compiler puts the constant and `a` together first, whatever the brackets say. `m_flags = (m_flags & ~3) | 0x40000 | alignment;` is right in Item::set_alignment; with `alignment | 0x40000` 5 of 8 instructions differ, with brackets round the two 2.
- **A constructor's list and its body can be told apart:** `Vec3::Vec3() : fuckwad(1.0f) { }` against the store in the body changes 16 of 293 instructions of Menu::find_nearest_item_in_dir, and nothing in any other function so far. `Vec3Animator::Vec3Animator() : m_flags(1)` sets the flags in front of m_end (Item::Item).
- **A helper that calls a helper shows in the records:** `get_raw() { return get(); }` leaves one block more than `return m_text_p;`. `set_colour` assigns (`m_colour = colour;`, by the constructor from a number), it doesn't call set_argb (Item.h, ItemText.h).
- `sra; xori 1; andi 1` is `!(m_flags >> 3 & 1)` (Item::is_visible).
- `addiu v,x,-3; sltiu v,2` is `x == 3 || x == 4` for two constants of an enumeration (Target::get_actor).
- `li 1; c.ole.s; bc1t; move v0,zero` is a comparison as a value, `return m_timer <= 0.0f;` (BaseAI::timer_finished, at both levels).
- One store behind both arms of a `?:`, the other one in the slot of the jump: `set_raw(p ? game_text.get(p) : NULL);` (Text::set).
- `a.x = a.y = a.z = 0.0f;` stores z, y, x in this order.
- `q + n - 1` adds n times the size and then takes one off; `&q[n - 1]` takes one off first (WorldPortal::convert_verts_to_planes).
- An old macro without brackets shows in the signs: `d1 - d2 > 0.0f ? d1 - d2 : -d1 - d2` was `ABS(d1 - d2)` (Vec4::inf_line_intersects, BVol.cpp's line_line_dist).
- A method that does nothing and returns nothing though its head has a result: the `return` is missing in the source (HumanData::operator=).

**Conditions and switches at `-O2`**

- **A small `switch` that begins in the middle of its tree at an odd place:** when all its values lie between -1 and 127, the compiler estimates how often each letter comes (digits and letters 16, signs and the space 8, 11 and 12 one; another control character switches this off). `case 51: case 40: case 11:` therefore begins with 51 and `slti 52`, without any further case (cando_pickup_evidence_func). Look at this before you add an empty case.
- A jump table that begins with 0 though the first case is 1 (no `addiu -1` in front of the `sltiu`): a case for 0 stands in front of `default:` (create_new_ai). `beq 1; slti 2` with the cases 0 and 1: `case 2: break;` (AIGhost::init_move_to_target).
- `slti v,x,3; beqz; blez x` is `case 1: case 2:`. `beq 8; beq 9` are two arms with the same code; `x == A || x == B` is `addiu; sltiu` (Panel::display_panel_face).
- **A `switch` with one case as the last arm of an `if` chain** loads its value again, and its lines leave room for `{` and the `case` (Panel::display_help, PS_DANGLE_GHOST and PS_MOVE_GHOST; nine other forms differ).
- `x++; if (!(x & 1))` is `xori; andi; beqz`, `x % 2 == 0` and `(x & 1) == 0` are `andi; bnez` (Panel::render).
- The operand that is loaded first shows how a comparison was written: `max_ghosts > num_ghosts` against `num_ghosts < max_ghosts` (free_trapped_ghost).
- `f(...) == -1` is `nor v0,zero,v0; sltiu v0,v0,1` (BaseObjective::play_speech). `!a.nearlyEquals(b, 0.0001f)` is `xori v0,1` behind the comparison (Bat::execute).
- **`goto`:** a jump back without the `nop` that the compiler puts at the start of every loop, and one block fewer in the records than any `while`, `do` or `for` gives (ParticleSystem::init_pos_vel).

**Values and copies at `-O2`**

- **A copy of a Vec4 or Vec3:** `ldl/ldr; sdl/sdr` is `Vec4 pos = other;`, four `lwc1/swc1` are an assignment to one that exists (Panel::execute, BaseObjective::human_within_radius). A parameter `Vec4 pos` by value is copied by the function that gets it, not by its caller (cando_attach_camera).
- `mtc1` or `cvt.s.w` of a value that was just stored: the source reads the member that it has just set, not the local (Panel::reset_bar_pos).
- `x + -0.15f` is `add.s`, `x - 0.15f` `sub.s`; `+ 0.0f` stays as an `add.s` (Panel::render_clock).
- `float m = a < b ? b : a;` has its `mov.s` in the delay slot; `m = a; if (m < b) { m = b; }` hasn't (Panel::execute).
- `a->n = count; count++;` stores the register that was loaded, `a->n = count++;` its copy. `x = --y;` stores x first, `y = x = y - 1;` y first (LevelSelect::process).
- `flags += CONSTANT` is `addiu`/`daddiu` where `|=` has an `ori` (ParticleSystem::init_particle). `flags |= 2` on a local that is known to be 0 is `li 2` (cut_camera_to_entity).
- Behind `if (x == -1)`, `m_a = -1;` looks like `m_a = x;`: the compiler takes a value that it knows from the register that has it. So does `last_mood = mood;` with mood still 0 (BaseObjective::update_music).
- `static const int` in a class: no storage and no definition in the records means a value in the class; storage, but the number in the code, means a `const` definition in the .cpp file (LevelSelect).
- Two functions of a header of which one calls the other: whether the second is inlined into the first depends on which stands first in the header (EntityAnimator::set_rot in front of set_start_rot and set_end_rot).

**What is left of deleted code at `-O2`** (none of it is written without an entry in `config/accepted.csv`)

- `c.olt.s` without a branch, and lines without code behind it: `if (a < x) { v = ..; } else if (a < y) { v = ..; }` whose v is overwritten later. A single `if` leaves nothing (cando_start_talk_speech).
- A frame that nothing uses, a local with its place, and line numbers behind the function's last instruction: code behind an early `return` (cando_rotate_180, create_axe_object).
- A variable that is 0 on every way and still tested: `if (c) { x = 0; } else { x = 0; }` (Panel::execute). The code doesn't tell what the condition was.
- An address or a global that is read in front of a `switch`, though only one case uses it: a local that nothing reads (Panel::display_panel_face).
- The constant of a comparison that is gone, used by the next one: an empty `if` in an inline function (File::BytesRemaining in load_effect).

**Without optimisation**

- `const float r = 1.0f / s;` against `float r`: other registers. The records don't tell (Vec4::operator/=, InputMgr).
- **Two jumps in a row in front of the end** (`b; nop; b; nop`) of a function that returns nothing: a `switch` stands in it or in a function before it, and no function that returns a local variable (`return len;`) was compiled since. A file begins in this state, and Vector.h ends it. In Findpath.cpp initialise_new_findpath or retrigger_findpath ends it as well, though both return nothing; why isn't known (not an array, a call, the first use of `List<T>::AddToHead` or of an inline function: compiled as probes). Nothing is written for it. So when a function differs only in these four instructions, a function in front of it is missing or wrong (compiled as probes; BaseAI.cpp from execute_current_state to actor_get_human_busted, actor.cpp from check_y_offset to magnitude).
- **A cast from one known class to another takes one register more:** `move s1,v0; move v0,s1` behind the call. `move v1,v0; move v0,v1` in the same place is a cast that changes no class: over `void *`, or to a class that was only declared up to there. `(Actor *) (void *) object_mgr.get_object_ptr(handle)` in Target::get_actor; Actor::get_attached_weapon_p has the first form.
- **A call through a pointer in a table without any cast** loads it with the member's offset, `addu v0,v0,v1; lw v1,0x250(v0)` (AIHuman::check_scared). With a cast at the call the code is another one, so the pointer's parameters belong into `config/pointers.csv`.
- `slt` and then `sltu` on an address and a table are comparisons as numbers: `(int) p >= (int) table && (int) p <= (int) table + sizeof(table)`. The `sizeof` makes the second one unsigned (AIHuman::am_i_scared).
- A `switch` whose cases only break leaves its load, its tests and one `b` for each `break;` (AIHuman::move_to_target; `config/accepted.csv` lists such places).
- `if (...) { return a; } else { return NULL; }` has a jump over the `else` behind the first `return`; without the `else` it is missing (Target::get_actor).
- **One register more, `move s1,v0; sw s1,x`, behind a call that returns a pointer** is a written cast, also one to a base class that C++ doesn't ask for: `Entity *weapon_p = (Entity *) get_attached_weapon_p();` (Actor::get_equipped_weapon).
- `(this->*table[i].init_fp)();` and `delete m_ai_p;` are what the draft writes out as tables, offsets and a second argument of 3 (Actor::change_state, remove_ai).
- `b` to the next instruction at the end of an arm is an `else` with nothing in it (FindpathStatus::turn_mid_move; `config/accepted.csv`).
- An assignment as a condition, `if ((edge_p = f()) != NULL)`, and a chain, `a = b = f();`, stand where the value isn't loaded again (vector_collision_with_walls_and_doors, relocate_pointers).
- An object defined at the end of a file counts as having an initial value of 0, one at the top doesn't: `InputMgr input_mgr;` stands at the top.
- **The tables of things to do keep functions as ints** (`can_dos_s::data`), so a call needs a cast, and so does the table: `((lbool (*)(Actor *, int)) cando_p->data)(actor_p, cando_p->data2)`, `{ CANDO_FUNC, (int) cando_wait, 0 }`. The third kind, `can_dos_first_s`, has a third parameter, the waypoint.
- `(this->*m_state_fp)()` is the long pattern with `__index`, `__delta` and a table: two loads of the pointer, a test of its number, a call. The draft writes it out: replace it.

## 2. C++: spellings that make no difference

At `-O0` and at `-O2` alike. The code can't tell them apart, so AGENTS.md decides which one stands in `src/`.

| what | the same |
|---|---|
| member | `m_a` = `this->m_a` = `(*this).m_a` |
| call | `p->f()` = `(*p).f()`; a static method: `Obj::Count()` = `p->Count()` = `gObj.Count()` |
| static member | `Obj::s_n` = `p->s_n` |
| operator | `v[1]` = `v.operator[](1)` |
| constructor | `m_n = 1;` in the body = `: m_n(1)`; with and without `: Base()`. Six mixtures of both: one code. The line records differ, see section 6 |
| object | `Base o;` = `Base o = Base();` |
| cast | `(int) f` = `int(f)` = `static_cast<int>(f)` = no cast; `(int *) p` = `reinterpret_cast<int *>(p)` |
| parameter | `Obj &o` = `const Obj &o` = `Obj *o` = `const Obj *o`: only the mangled name tells |
| pointer | `!p` = `p == NULL`; `p->m_p = NULL` = `(int *) 0`; `const V *` = `V *` for a local |
| `bool` value | `return a == 1;` = `? true : false` = `(bool) (a == 1)`; `b = true` = `b = 1`; `if (b)` = `if (b != false)` |
| `bool` from an int | `return a;` = `a != 0` = `!!a` = `(bool) a`: `sltu v0,zero,a0` |
| enumeration | the constant = its number = the number with a cast; `(KIND) a` = `KIND(a)` |
| default argument, a number or a pointer | written = left out. One that makes an object is different: section 1 |
| declaration | `int k = a;` = `int k(a);` = `int k; k = a;`; in the middle of a block = at its top; `for (int i = 0;` = `int i; for (i = 0;` |
| prototype | `f()` = `f(void)` |
| conditions | `if (a && b)` = `if (a) { if (b) { ... } }` without an `else` |
| loops | `for (o = p; o; o = o->m_next)` = `while (o)` with the step written last; `i++` = `++i` = `i += 1` as a step. The lines tell `for` from `while`: the step of a `for` has the line of the closing brace, that of a `while` a line of its own |
| nothing at all | `{ }`, `a;`, `p->m_a;` and an unused `int k;` leave no instruction, so no comparison can show that they were there |

## 3. C++: spellings that differ

| code | source |
|---|---|
| `lw t,N(obj); lh d,8k(t); lw f,8k+4(t); addu a0,obj,d; jalr f` | a virtual call, `p->Draw()`. An entry has 8 bytes: what to add to `this`, and the function |
| `jal Draw__3Obji` on an object whose class has the function as virtual | the object is a variable, `gObj.Draw()`, or the class is named, `p->Obj::Draw()` |
| `beqz p`, then the table's destructor entry with `li a1,3` | `delete p;`: it tests `p` itself. At `-O0` a written `if (p)` in front shows as a second test |
| a direct `jal _$_3Obj` with `li a1,2` | the end of a local object's life. Nothing is written for it |
| `la v0,_vt$3Obj; sw` behind the call of the base's constructor | every constructor of a class with virtual functions. Nothing is written for it |
| `xori; sltu` for a value | `return a == 1;` |
| `li 1; bne; ...` for the same at `-O0` | `if (a == 1) { return true; } return false;`. At `-O2` the two are the same |
| `li v1,1; bne b,v1` | `if (b == true)`. `if (b)` is one `beqz` |
| `xori v,1` alone | `b = !b`. With a `sltu v0,zero,v` behind it, `b ^= 1`; `b ? false : true` has a branch at `-O0` and `sltu v,v,1` at `-O2` |
| `sltu` behind the load of a `bool` that goes to an int | `n = b ? 1 : 0` at `-O2` (a branch at `-O0`). `n = b` only copies |
| `sltu; sltu; and` | `b1 & b2` on two `bool`s. `b1 && b2` branches |
| `ldl/ldr; sdl/sdr` | a structure of floats copied with `=` (one aligned to 8 would need only `ld/sd`; not compiled). Member by member gives `lwc1`/`lw` pairs; a vector's loop, four stores and `a = b = c` all differ |
| at `-O0` one more load of a pointer that lies on the stack | a local reference or pointer to the object. At `-O2` it is the same as the direct access |
| at `-O0` `li v0,5; sw`, and later `addu v0,v1,5` | `const int k = 5;`. With `int k = 5;` each use loads it, and a plain 5 has no store. `const int k = a;` and `int k = a;` differ as well. At `-O2` all of them are the same |
| `V v = makev(); gV = v;` against `gV = makev();` | the same at `-O0`, not at `-O2` |

**Class data.** Each class with virtual functions has a table `_vt$3Obj`, and `__tf3Obj` and `__ti3Obj` for its type information. A static object with a constructor has `_GLOBAL_$I$...` and `_GLOBAL_$D$...`. All of these come from the compiler.
`const` objects stand in `.rodata`; `const char *x[]` is a table that isn't `const` and stands in `.data`. At `-O2` a `const` number that nothing reads vanishes, also from the symbols.

## 4. Without optimisation (`-O0`)

| code | source |
|---|---|
| `lw v0,x; andi v1,v0,1; beqz v1` | `if (x % 2)`; `x & 1` has the two registers the other way round. The same with `bnez` for `x % 2 == 0` and `(x & 1) == 0` |
| `xori v0,v1,1; andi v1,v0,1; beqz` | `!(x & 1)`. At `-O2`, too |
| `sra 31; srl 31; addu; sra; sll; subu; li 1; bne` | `x % 2 == 1` |
| `li v1,-16; and` against `lui 0xffff; ori 0xfff0; and` | `& ~0xF` = `& -16` against `& 0xFFFFFFF0`. At `-O2`, too |
| `slt v1,v0,0; beqz` | `x <= -1`; `x < 0` is one `bgez`. At `-O2` both are `bgez` |
| one more load of the pointer in front of `lw; addu 1; sw` | `p->m_a++;`. `p->m_a += 1;` hasn't got it. On a global they are the same |
| `sra 31; srl 31; addu; sra 1` against one `sra 1` | `x / 2` against `x >> 1`. At `-O2`, too |
| `mult v0,v1,v0` against `mult v0,v0,v1` | `a * (b + 1)` against `(b + 1) * a`: the operands stand as written. At `-O2` they are the same |
| the registers of an `addu` the other way round | the sum the other way round. In navi_character_list `sel + count / 2` matches inside a `?:`, `count / 2 + sel` doesn't. In a plain assignment, `s = b / 2 + s`, the two were the same |
| `div.s` | a written division. Against `-O2`: `/ 2.0f` becomes `* 0.5f` there, `/ 5.0f` stays a `div.s` |
| `fptodp; dpmul; dptofp` | a constant without its `f`: `x * 0.5`. At `-O2`, too |
| `c.le.s; bc1t` | `if (!(a <= b))`; `if (a > b)` is `c.lt.s; bc1f`. At `-O2`, too |
| `bnez x,on; b end; on:` | `if (!x) { return; }`; `if (x) { ... }` is one `beqz` over the block. At `-O2` they are the same |
| two `b` in a row behind an arm that returns | `return a; } else {`: the `else` leaves its own jump |
| a loop's head: test, `b out`; its end: step, `b` back | `for`, or `while` with the step written last: see section 2 |
| two `b` at the head of a loop, one of them into it | `while (1)`. `for (;;)` has only the jump back; with `if (a) { break; }` at its end it is the same as `do { ... } while (!a);` |
| a loop's body ends in two jumps, back and out | `do { ... } while (1);` |
| a value kept in `v0` over several compares, with an `slt` between | `switch`. An if chain loads the variable each time |
| a jump more at the end of a `switch` | `default: break;` |
| `b; nop; b; nop` in front of the epilogue | the end of any function that returns nothing. NOTES.md, "The compiler", has the exception |
| `li v1,-2` against `lui 0xffff; ori 0xfffe` | `~1` against `~1u`. At `-O2`, too |
| a jump over statements, without a test | a condition that is constant, `if (0)` or `if (type & 0)`: the two are the same (find_distancing) |
| jumps in a `switch` that nothing reaches | `case -6: break; case -7: break;`: the cases go to one place, and the `break;`s of the others stay (InsertCombo) |
| a first arm with nothing in it that jumps to the end of a loop | `if (a) { continue; }` and a plain `if` behind it. Try it before an empty branch (New_Process_Background) |
| `beqz; nop; b; nop` over a call of `__assert` | the C library's `assert`: `c ? (void) 0 : __assert(__FILE__, 110, "c");`. No empty branch (PS2_ScreenCapture) |
| a loop that ends in a test of two conditions and a jump back, all of it on one line | `do { ... } while (!a && !b);`, not a `break` in a `for (;;)` |
| other instructions than ours for `t * 3` | `t += t + t;` or `(t << 1) + (t << 2)`, as written (pxAnimate.cpp) |
| the low word of a `long` is loaded for an index or an `int` argument | `selected[i]`, `f(i)` with a `long i`. No cast (vers_func) |
| `lbu; lbu; dsll; or; andi` | a member of a packed structure, `p->biBitCount` |
| a call, `beqz v0` to the next instruction | `if (f(x)) { }` with nothing under it. navi_character_list has four, and it matches with them. In the original, 4 of the 820 functions have a branch to the next instruction |

**What leaves code at `-O0` and nothing at `-O2`:** `if (a) { }`, `if (0) { ... }`, `do { ... } while (0)`, `p->m = p->m;` and `int k = a;` without a use. So a match proves such a form in the seven unoptimised files, and proves nothing about it in the others.

`vec4 v = {0.0f, 0.0f, 0.0f, 0.0f};` is one `sq` of zero, four assignments are four `sw`, `{1.0f, 2.0f, 3.0f, 4.0f}` four `li.s; s.s`, and `memset` a call: at both levels.

## 5. Optimised (`-O2`)

- **The same here, though not at `-O0`:** `if (!p) { return; } x();` = `if (p) { x(); }`; `for (;;)` = `while (1)` = `do { } while (1)`, with a `break` in it; `else` behind a `return` or not; `p->m++` = `+= 1`; `x % 2` = `x & 1` as a test; `* (b + 1)` in either order; `const` numbers;
  a local reference or pointer to the object; `s >= n ? s - n : s + n` = the same as `if`/`else`; a `switch` with and without `default: break;`.
- **Different at both levels:** `return a ? 1 : 2;` is `li 2; li 1; movz`, the form with two `return`s `li 1; li 2; movn`. `return a && b;` isn't the form with `if`. A `switch` isn't an if chain. `if (a == b) { b1 = true; } else { b1 = false; }` branches, `b1 = a == b;` doesn't.
- **Order of float operations:** without `-ffast-math`, `x * 0.05f * (20.0f - y)` keeps its order, and `x * (0.05f * (20.0f - y))` is other code. So write constants and brackets as the instructions have them. (XGRA was compiled with the flag, which regroups them.)
- `x < 0.0f ? -x : x` stores always; `if (x < 0.0f) { x = -x; }` stores in the branch.

### What single statements look like (from functions that match)

**Conditions and branches**

- `(x & 1) == 0` is `andi; bnez`, `!(x & 1)` is `xori; andi; beqz` (Array_GetNewMember). `if (!(a >= b))` on floats gives `c.le; bc1t`, `if (b > a)` `c.lt; bc1f`.
- When only two loads have changed places, turn the comparison around: `x > y` and `y < x` load in the order written (ReadIPUHeader).
- `sltu v,b,a; bnez` behind `if (a == b) { } else if` is `a <= b`, `sltu v,a,b; beqz` is `a < b` (CheckForRoundEnd).
- One `sltiu` for a range is `x >= 0 && x <= 2` in brackets of its own; without them, after another `&&`, there are two branches (Hide_Unhide_Extras_Objects).
- `x = a; if (b) { x = c; }` is `beqz b; lw x,a; lw x,c`. With both arms, `bnel` stands for `if (!b) { x = a; } else { x = c; }` and `beql` for `if (b)`. The first two instructions tell the three apart.
- `li 1; movn` is `flag = x ? 0 : 1;`, `sltiu` is `if (x) { flag = 0; } else { flag = 1; }` (UpdateSuperBar4). `movn a2,v1,v0` with `move a2,zero` in front is `if (p != X) { a = p; } else { a = NULL; }` (MEFile::GetUserDataCount).
- `x--; if (x == 0 && p) { ... } if (x == 0) { ... }`: the first branch jumps over the second test. With `if (--x == 0 && p)` it goes to it (FX_BASTION_GameTaskUpdate).
- `beql` over a condition to the last branch of a chain: the second test begins with the same condition, `else if (p && a)`, `else if (p && b)` (MEFile::GetVertex).
- `addiu v,x,-1; sltiu v,168` in front of a jump table whose first entry leads to the end: a `case 1: break;` (Do_Triggers). `beq x,1; slti x,2; bnez` for the values 0 and 1: there is a third `case` that only breaks (Position_Camera2).
- A jump table where ours compares: five ranges make a table, and cases that do what `default` does were listed (get_wall_reaction_type). When its jumps all go to the end, each case has its own `return` (check_perimeter2).

**Equal ends, and returns**

- Equal statements at the end of two arms become one copy, with the line of the last arm. Written once behind the `if`, other constants leave the loop around it, and other registers are saved. The line of an arm's `b` is that of its last statement, also when its instruction has moved
  into a delay slot. So a `b` whose line lies far behind the arm's own code means that the statements stood in both arms (InitWideScreenObjects, CheckPointsToLine).
- The last arm of a chain merges its last instruction with those of the others, an inner one doesn't. Equal ends that stay separate tell which arm stood last (UpdatePadInfo).
- `if (!p) { return NULL; }` at the top puts `move v0,zero` at the end of the function; `if (p) { ...; return p; } return NULL;` puts it behind the test (StartObjectMindControl).
- `move v0,v1` in front of the first load of the epilogue: a second `return val;` stood at the end of an arm (get_angle; 18 of 141 instructions).
- A loop entered by a jump to a call at its end is `p = f(); while (p) { ...; p = f(); }`: the two calls were merged (EffectSystem_DestroyEffect).
- A loop whose test isn't copied to its end leaves with `break;`, not `return;` (Particle_Destroy_Generator).

**Loops**

- A counter that goes down to 0 though the source counts up: the compiler turns `for (i = 0; i < n; i++)` round when only the number of rounds matters (check_throw). A loop written downwards has other registers.
- `lui; addiu` of an address one element further on in the loop's head, and the counter from 0: `for (i = 0; i < 2; i++) { f(&G_Objects[i + 1]); }`, not a loop from 1 (Draw_All).
- `if (i == 0)` in a loop over `p = &table[i + 1]` becomes a compare of two pointers. With `for (i = 1; ...)` and `i == 1` the counter stays (Position_Camera).
- What leaves a loop depends on the number of its instructions before dead code goes. An index form has more of them than a pointer that moves on (InitialiseControllers).
- The order of `i++` and `p++` in the first loop that moves two variables shows in the order of values hoisted much later (CheckObjectLineOfSight).
- `while (*REG & 0x100);` with a lone semicolon has no copy of its test in front of the loop, with `{ }` it has.

**Locals that leave no record**

- `T *p = (T *) member;` behind `member = call();`, a pointer to an element, `&table[i]`, set in front of a loop, and the result of a call that is compared right away: the code goes on with the first register. An address worked out early, or one that is loaded once where ours loads it twice, is such a
  local (TextureManager.cpp, FX_ParticlesUpdate, DisplayTransitionInfo). The other way round, `T *p = call(); member = p;` has a record.
- A result passed on through a local, `p = f(a); g(p, q);`, differs from `g(f(a), q)`: arguments are worked out from the last to the first, and what stands in the call mixes with the other loads (videoDecFlush; 40 of 74 instructions).
- A sum of floats that goes into an argument as an `int`: `iPos_x = (int) (a + b);` as a statement of its own (Do_Practice_Options).
- `int k = p->n & 0x7F;` at a declaration is worked out in front of the first call; the same as an argument at its call (viBufRestartDMA). Members of a parameter that are loaded in front of the first call are such declarations.
- When a loop behind other loops differs in its registers alone, try the values in the declarations, `int i = 0;`, against `for (i = 0; ...)`.
- A structure in a register has a record only as `T x = f();`. As `T x; x = f();` it has none (DustSystem::TriggerDust).
- A local at the same place of the stack as an array of a block in front of it was declared behind that block. At `-O0`, too: Render3DFont doesn't match with all its locals at the top.
- Only the places of hoisted values on the stack differ: a statement is missing that left nothing, for example a value at a declaration (Spline_TimeTranslateGS).

**Arithmetic**

- Products and sums keep their order: `a * (b * sizeof(T))`, `a * b * sizeof(T)` and `b * sizeof(T) * a` differ in the operands of `mult`; `(start + used - 1 + n) % n` is `addiu -1; addu`, `(start + used + n - 1) % n` `addu; addiu -1` (viBufAddDMA).
- `a - (b - 2)` and `a + 2 - b` are exchanged by the compiler; `a - b + 2` stays (playback_combo). `x += 6 - i;` is `addiu v,x,6; subu x,v,i`, `x = x + 6 - i;` isn't (Do_Practice_Options). `-2 - x` is `li -2; subu`, `-x - 2` `negu; addiu`.
- `-(a * f(x)) >> 16` is `mult; negu; sra`, `-a * f(x) >> 16` puts the `negu` in front of the call (hit_distancing).
- `x * 2.0f` is `add.s x,x`; a division by a power of two is a `mul.s` with the reciprocal. `y + -1000.0f` is `add.s` with -1000, `y - 1000.0f` a `sub.s` (Nightcrawler_Bamf). `neg.s; neg.s; sub.s` is `m1 * -1.0f - m2 * -1.0f` (Intersect_Lines).
- `lh; andi; sra` is `(x & 0xFF00) >> 8`, `lhu; srl` `(x >> 8) & 0xFF`, `lhu; sll 16; sra 24` `x >> 8` on a `short` (InitPlayer1Character).
- `bne` with two `lbu` is `flag = a ^ b; if (!flag)` on two `char`s; `a == b` loads with `lb` (AdjustReactionDirection).
- `lbu; sll 24; sra 24` where a `char` is read, or `ld; dsll32; dsra32` where a `long` goes to an `int`: the variable is `volatile` (Memcard.cpp). So are two stores in the order of the lines where ours are exchanged, and an empty slot behind `jr` (the player of Sony's sample).

**Assignments and data**

- One value for several: `a = b = c = d = v;` stores the first, then the last to the second (Physics_Final_Arena_Setup). With two, `a = b = v;` stores a, then b.
- `sq zero` to 16 bytes is `{ 0.0f, 0.0f, 0.0f, 0.0f }` or 0 for a member of 128 bits (TR_Set_Trail).
- `memcpy` of a matrix is `lq; sq` where both sides are known to be aligned to 16, for a global by its declaration, `__attribute__((aligned(16)))`. Otherwise it is `ldl/ldr; sdl/sdr`.
- `p = (int *) s; *p++ = first;` and `*p++` in the loop gives other registers than `s->first = ...; p = (int *) &s->second;` (MEFile::ExpandVariableData).
- `(char *) &p[n + 1]` is `sll; addiu 4; addu`, `(char *) p + (n + 1) * sizeof(int)` `addiu 1; sll; addu` (Tweak.cpp).
- `printf("%d", n++)` has a `move` between load and `addiu`, `++n` hasn't (movie).
- Two flags of a structure whose alignment is 16 are tested together, `ld; ori; dsll32; and`, and two neighbouring chars with one `lhu`: `(p->flags & A) || (p->flags & B)` and `!p->a && !p->b` as written. No assembly (CheckObjectLineOfSight).
- A table with a variable in it is filled by `__static_initialization_and_destruction_0`: such an element is built on the stack and copied, the constant ones are copied from `.rodata`. In the source it is a plain table (fe_spr_lst.cpp). `static const float LOG_2 = logf(2.0f);` is a global that is
  loaded once and kept over calls.
- The compiler forgets the constants that it knows after every 1,000 instructions, thrown away ones included. In a long function the places where they are loaded again count the statements (Init_moves_to_anims).

**Dead code that leaves a trace**

- An `if` at the end of a computation that nobody uses leaves its comparison, `c.lt.s` without a branch (Uncollide). A dead load, or the constant of a test without the test, is what stays of an arm that set two or more locals (Do_Triggers).
- An address that is worked out, and nothing is loaded from it: a load whose value nobody reads (Do_Practice_Toggle_Confirm).

## 6. What the records tell

- **Each instruction has its source line,** `python tools/show.py NAME`. A line without code only stays in the records at some places.
- **Constructors:** an assignment in the body has a line of its own. What an initialiser list does has the line of the constructor's head, wherever the list stood (compiled with the list on its own lines). VarLink, MEFile, GamePhysic and DustSystem set their members in the body.
- **`for (int i = 0; ...)`** gives `i` a block of its own around the loop's block, at both levels. With `int i;` at the top, the variable stands in the function's block.
- **Where a declaration stood isn't known.** The compiler writes the line of each, but the assembler dropped it: none of the 103,958 records of types and variables has one.
- **A line in brackets, `| 335 [333]`,** has no code: the opening brace of the function, or of a block that has a declaration somewhere inside, on a line of its own. A declaration without a value leaves nothing (compiled as a probe). So such a line proves that the block declares something, and not where.
- **Blocks show early returns.** An `if` with something declared somewhere under it leaves two blocks. So `if (!a) { return; } ...` and `if (a) { ... }` around the rest, or `continue;` and an `if` in a loop, have the same instructions and other records.
- **`for (i = 0; x; i++)`** opens its block in front of the start value's instruction, `i = 0; for (; x; i++)` behind it. The step has the line of the loop's closing brace.
- **An empty block** is an inline function whose parameters are gone, a macro with braces of its own, or a block whose locals have all gone: `case X: { int n = arg; f(n); break; }` (FX_TOAD_ProcessEffectTrigger). A `short` never loses its record.
- **The locals of a block stand in front of its opening mark,** so a list in the order of the records shows them one level too far out.
- **The original has its braces on lines of their own.** Between two arms there are three lines (`}`, `else`, `{`), and the number of lines behind the last statement tells how many blocks end there. `}` and `else if` on two lines isn't an `else { if`: that has one line more, and one more at its end.
- **A line at the end of an arm that has no code** is often the `break;` of a `switch`, also with one `case` and `default: break;` (MagnetoAnimControl).
- **The constants of a file** stand in the order of its functions, so a `.rodata` that begins too late means a function at the wrong place.
- **A parameter recorded as `pxVec4f (*x)`** was written as an array, `pxVec4f x[]`.
- **Asserts:** the text of an assert is the original's condition, letter by letter. Its names are the original's, too.
- **Every class, struct and union has a record,** used or not, also one declared inside a function. Each record lists the implicit methods (`operator=`, copy and default constructor), whether the source had them or not.
- **Not recorded:** `const`, `volatile`, macros, `inline`, default arguments, `class` or `struct`, a constructor's initialiser list as such, the parameters of function pointers.
- A `short` parameter on the stack is recorded as `int`; the mangled name has the right type.
- `static int t[] = { ... }` in a function and enumerations' constants have records. `rules` compares both.
