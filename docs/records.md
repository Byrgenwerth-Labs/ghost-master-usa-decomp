# What the records show and `src/` lacks

The debug info lists the variables and the blocks of each function, with the instructions that belong to them. `python tools/records.py` compares ours with the original's: 4,748 of 4,923 functions and copies that `src/` has agree. This file lists the other 175.

They match all the same: none of these blocks leaves an instruction. A block is recorded when something is declared in it or below it, also the `this` of an inline function. So the records tell that a pair of braces or an inline function stood somewhere, and seldom what it was for. Nothing was written into `src/` only to have the same records.

Numbers are lines of the original's file, `822-841` is a block from the one to the other; `Vector.h:253` is a line of a header.

## An `if` without braces round a macro: 39

Ours has one block more for each. SHUT_DOWN and its like bring their own braces, and the original has none besides: `if (!locator_p) SHUT_DOWN("...", 450);`. Our style always writes braces. Without them all 39 functions have the original's records (tested).

Game.cpp: Game::execute, Game::remove_current_level; MemCard.cpp: MemoryCard::initialise; SoundMgr.cpp: SoundMgr::load_sfx_bank; TextureMgr.cpp: load_mipmap_list_file; tim2.cpp: LoadTIM2; vif1.cpp: Vif1_packet::start_tag, Vif1_packet::end_packet; AIDefs.cpp: create_new_ai; AIGroupObject.cpp: AIGroupObject::add_actor_to_group; AIHuman.cpp: AIHuman::check_scared, AIHuman::find_cando_chased_away; BaseAI.cpp: BaseAI::set_target_entity; tga.cpp: decode_tga_rle, parse_tga_data; BaseWorld.cpp: BaseWorld::load_level; LevelData.cpp: GeometryObject::get_current_obj_template_p; SceneGraph.cpp: find_findpath_face_intersection; WorldPortal.cpp: WorldPortal::clip_portal; psys_load.cpp: run_effect, load_effect; BaseFileMgr.cpp: BaseFileMgr::validate_header; BaseTextureMgr.cpp: BaseTextureMgr::load_nelly, BaseTextureMgr::load_error_texture; CameraMgr.cpp: CameraMgr::create_cutscene_camera; NobFile.cpp: init_nob_file, open_nob_file; ObjectMgr.cpp: ObjectMgr::get_next_object, ObjectMgr::get_next_object_of_class; ScriptMgr.cpp: ScriptMgr::add_delayed_message_to_list, ScriptMgr::send_immediate_game_message_to_all_scripts; Text.cpp: TextContainer::load; ScriptObject.cpp: ScriptObject::send_delayed_message_to_self, ScriptObject::send_immediate_message, ScriptObject::send_delayed_message, ScriptObject::run_psys_effect, ScriptObject::get_hero_pos; fxscript.cpp: FxScript::compile; Mem.cpp: free_64k_scratchpad.

## Two pairs of braces round what stands under `if (!camera_mgr.get_cut_scene_camera_p())`: 11

The scenes of the objectives wait for each other with this condition, and what stands under it is one block deeper than it needs to be, at every place. A macro may have stood there. With `{ { ... } }` the records are the same (tested). IntroCameras and GameCameras of ObjectiveSummoners, and IntroCameras of ObjectiveABarracksTooFar and ObjectiveCuckoosNest, further down, have it as well.

ABarracksTooFar.cpp: ObjectiveABarracksTooFar::GameCameras; CalamityvilleHorror.cpp: ObjectiveCalamityvilleHorror::do_execute; FratHouse.cpp: ObjectiveFratHouse::IntroCameras, ObjectiveFratHouse::GameCameras; Haunting101.cpp: ObjectiveH101::IntroCameras, ObjectiveH101::GameCameras, ObjectiveH101::do_execute; MasterClass.cpp: ObjectiveMasterClass::IntroCameras; Tutorial.cpp: ObjectiveTutorial::IntroCameras, ObjectiveTutorial::GameCameras; circumstantial_evidence.cpp: ObjectiveCircumstantialEvidence::IntroCameras.

## Braces round the code of a `case`: 6

With braces the records are the same (tested).

NursesOnCall.cpp: ObjectiveCuckoosNest::do_execute; circumstantial_evidence.cpp: ObjectiveCircumstantialEvidence::GameCameras; ADoorAjar.cpp: PowerADoorAjar::execute; Kinesis.cpp: PowerKinesis::animate_objects; sleep.cpp: PowerSleep::execute; Trigger.cpp: Trigger::collision_check.

## A macro in LevelInit.cpp: 6

`human_p->set_affinity_table(...); human_p->set_like_todo_table(...);` stands on one line of the original in the functions that make people, with a pair of blocks round it that the two calls alone don't leave. The two calls are written out, as nothing says what the macro was called.

LevelInit.cpp: cv_init_police, cv_init_witches, level_init_calamityville_horror, init_circumstantial_evidence_task1_done, init_circumstantial_evidence_task4_done, level_init_circumstantial_evidence. In gb_add_new_mortal and init_circumstantial_evidence_replacement_student the same.

## A pair of braces whose reason isn't known: 57

Often it goes round a `case`, an arm of an `if` or the whole rest of a function: a bare block, an `else { if ... }` where ours has `else if`, or a condition that left no code.

| file | function | the original has more |
|---|---|---|
| Game.cpp | Game::run_game | 822-841, 822-854 |
| LevelInit.cpp | cv_init_priest1 | 6673-6694 |
| LevelInit.cpp | init_circumstantial_evidence_actor_for_cellar | 6955-6960 |
| LevelInit.cpp | init_circumstantial_evidence_students_leave | 7008-7028, 7028-7042, 7042-7052 |
| LevelInit.cpp | gb_add_new_mortal | 7551-7619 |
| ABarracksTooFar.cpp | ObjectiveABarracksTooFar::IntroCameras | 201-207, 173-184, 164-171 |
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::cando_is_level_fwab_and_eating_pizza | 2225-2235 (twice) |
| NursesOnCall.cpp | ObjectiveCuckoosNest::GameCameras | 312-331 |
| NursesOnCall.cpp | ObjectiveCuckoosNest::setup_task | 1319-1389 |
| Summoners.cpp | ObjectiveSummoners::IntroCameras | 264-270, 251-259, 238-246, 229-236 |
| Summoners.cpp | ObjectiveSummoners::do_execute | 722-725 (twice), 720-761 |
| Panel.cpp | Panel::execute | 3036-3080, 2666-2693 |
| Panel.cpp | undangle_ghost | 5540-5564 |
| Scenes.cpp | Scene::setup_kinesis_objects | 1037-1056 |
| actor.cpp | Actor::init | 432-472 |
| actor.cpp | Actor::stop_findpath_if_needs_to_go_through_door_and_its_not_already_open | 3801-3815, 3800-3815 |
| DisplayMgr.cpp | DisplayMgr::swap_buffers | 284-320, 284-325 |
| FileMgr.cpp | FileMgr::tell_file | 999-1012 |
| FileMgr.cpp | FileMgr::seek_file | 1119-1145 |
| FileMgr.cpp | sync_loading | 1319-1335 |
| RenderMgr.cpp | RenderMgr::execute | 883-905 |
| RenderMgr.cpp | RenderMgr::add_mskpath3_texture_packet | 2235-2270, 2206-2282 |
| SoundMgr.cpp | SoundMgr::platform_play_sfx | 771-775, 748-775 (twice) |
| AIHuman.cpp | AIHuman::move_to_target | 3828-3835, 3823-3846 |
| AIHuman.cpp | AIHuman::init_run_scared | 4285-4316 |
| AIHuman.cpp | AIHuman::find_someone_to_talk_to | 5565-5599 |
| BaseAI.cpp | BaseAI::actor_move_turn_to_point | 1768-1789 |
| BaseAI.cpp | BaseAI::actor_turn_to_human | 1814-1846 |
| BaseAI.cpp | BaseAI::power_hit_human | 2080-2085, 2077-2085 (twice), 2071-2085 (twice), 2065-2085, 2055-2092, 2053-2141 |
| Findpath.cpp | FindpathStatus::calculate_forced_action2 | 5163-5184 |
| Findpath.cpp | FindpathStatus::create_char_intersect_list | 5612-5654 |
| Frustum.cpp | Frustum::sphere_intersects | 172-192 |
| LevelData.cpp | GeomObjBehaviour::execute | 2287-2625 |
| SceneGraph.cpp | SceneGraph::setup_geom_obj_behaviours | 1577-2003 |
| BaseTextureMgr.cpp | BaseTextureMgr::load_texture | 528-556 |
| MemCardInterface.cpp | MCInterface::save_game | 1310-1436 |
| Text.cpp | TextContainer::clear_if_just_ws | 119-128 (twice) |
| FrontEndObject.cpp | FrontEndObject::execute | 560-996 |
| Light.cpp | DynamicLight::execute | 332-338, 236-445 |
| ParticleSystem.cpp | ParticleSystem::set_lod_alpha | 930-980 |
| ParticleSystem.cpp | ParticleSystem::update_bounding_box | 1209-entity.h:153 |
| BanzaiStrange.cpp | PowerBanzaiStrange::execute | 246-270 |
| SwapPlaces.cpp | PowerSwapPlaces::execute | 264-276, 276-GhostPower.h:182 |
| TheCalling.cpp | PowerTheCalling::execute | GhostPower.h:182-171, 171-GhostPower.h:182 |
| Wasps.cpp | PowerWasps::execute | 177-365 |
| ShockWave.cpp | Shockwave::init | 192-213, 142-216 |
| SplineCamera.cpp | SplineCamera::update_position | 412-Vector.h:623 (twice) |
| SplineEffect.cpp | SplineEffect::behaviour_power_generic | 516-530 |
| SplineEffect.cpp | SplineEffect::behaviour_sparks | 580-594 |
| Template.cpp | TemplateFile::parse_me | 501-504, 513-516, 526-529, 538-Actor.h:162 |
| Template.cpp | TemplateFile::preload_resources | 1084-1089, 1096-1101, 1109-1114, 1121-1126 |
| particle_actions.cpp | pDomain::pDomain | 1333-1514 |
| heap.cpp | Heap::remove_heap_reference_node | 1089-1124 |
| Item.cpp | Item::process | 756-791, 701-702 |
| Label.cpp | Label::display | 214-219 |
| TestCutsceneScriptObject.cpp | TestCutsceneScriptObject::process | 75-95, 72-95 |
| test_script.cpp | TestScriptObject::process | ScriptMessage.h:90-70, 52-70, 50-70 |

## Inline functions that left nothing, and what is mixed: 41

A block with a `this` and no instruction is a call of an inline function whose result nobody uses, or one with an empty body. `find_light_source`, `load_psys_body`, `save_psys_chunks`, `load_soft_body`, `create_body_root_matrix`, `~BaseBody` and `init_sce_camera` have such calls. A variable in both columns stands in another block, but for `TheItem`, whose type is written with its other name there.

| file | function | the original has more | ours has more |
|---|---|---|---|
| DebugDraw.cpp | draw_thought_bubble | `float new_w` |  |
| Fog.cpp | render_fog | 388 (6 times) |  |
| RenderMgr.cpp | RenderMgr::build_sprite_dma | `long index` (twice) |  |
| BaseApp.cpp | BaseApp::shutdown | 270 (6 times) |  |
| LevelInit.cpp | init_circumstantial_evidence_replacement_student | 7260, 7265-Actor.h:164, 7226, 7231-Actor.h:164, 7192, 7197-7209, 7158, 7163-7175 |  |
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::process_cutscenes | 829-836 (3 times), 643-647, `bool ret`, 647-Objective.h:228 (twice), 647-648 | 475-486, `bool ret`, 486-Objective.h:210 (twice), 486-487 |
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::is_jail_cell_unoccupied | 1055-1058, 1058-1074 | `ai_waypoint_s *waypoint_p`, 855-870 |
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::prisoner_ai_callback | 1224-1228, 1223-1228 | `BaseAI *this` |
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::officer_ai_callback | 1524-1560, 1522-1560 | `BaseAI *prisoner_ai_p`, `BaseAI *this` |
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::cando_pick_up_cell_key | 2127-2150 | entity.h:200-1831 |
| Haunting101.cpp | ObjectiveH101::init_camera_cut | 777, 777-779 |  |
| NursesOnCall.cpp | ObjectiveCuckoosNest::IntroCameras | `ScreenFadeObject *screen_fade_p`, 161, 155-161, 121 (twice), 121-136 (twice), 138 (twice), 138-153 (twice) | 82-86, 86 (twice), CameraMgr.h:71-70, 70 (twice), `ScreenFadeObject *screen_fade_p`, 98-115 |
| Summoners.cpp | ObjectiveSummoners::GameCameras | 447-514, 433-438, 421-426, 409-414, 388-400, 367-379, 350, 357, 336-357, 317-322, 302-307, 316-336 | 224-225 |
| Panel.cpp | Panel::display_panel_face | 4395, 4381-4395 (twice) |  |
| npc.cpp | Npc::init | 224, 128-225 |  |
| DebugDraw.cpp | test_draw_text | RenderMgr.h:79-470 | 256-350, 231-350 |
| DebugDraw.cpp | draw_world_space_matrix | 777, 739-777 |  |
| DebugDraw.cpp | draw_world_space_strip | 2611, 2451-2660 |  |
| DebugInfo.cpp | print_debug_info | 1066-1072, 1795, 1931-1936, 1926-1936, 1936-2083 |  |
| RenderMgr.cpp | RenderMgr::begin_scene | `RenderMgr *this`, 927, 923-968 |  |
| TextureMgr.cpp | TextureMgr::load_texture_into_slot | 375-Texture.h:90, 367-Texture.h:90 | 186-187, 241-244 |
| Shadow.cpp | Shadow::find_light_source | 374 (twice), 435-444, Vector.h:348 (twice) |  |
| LevelData.cpp | GeometryObject::prerender_execute | `int i` | `int i` |
| psys_load.cpp | load_psys_body | File.h:195 (5 times), `File *this` (twice), File.h:169 (3 times), File.h:169-File.h:195 (twice) |  |
| psys_load.cpp | save_psys_chunks | `File *this` (3 times), 355 (7 times), 336-355, 336-371 |  |
| psys_load.cpp | clear_all_effects | `psys_res_s TheItem` | `psys_res_t TheItem` |
| CameraMgr.cpp | CameraMgr::init_sce_camera | `CameraMgr *this`, 566, 566-637 |  |
| BaseBody.cpp | BaseBody::~BaseBody | `BaseBody *this`, 228 (twice), 219-267 |  |
| BaseBody.cpp | BaseBody::load_soft_body | `BaseBody *this` (twice), BaseBody.h:533 (4 times) | 177-181 |
| BaseBody.cpp | BaseBody::create_body_root_matrix | 908-925 (twice), `Shape3d *this` (twice), 899 (twice), 876 (twice), `Shape3d *shape_p`, `Matrix *base_mat_p`, 867-937 | `Shape3d *shape_p`, `Matrix *base_mat_p` |
| BaseBody.cpp | BaseBody::animate_body | 1203 (twice), 1140 (twice), 1140-1171 |  |
| BaseBody.cpp | BaseBody::calculate_body_joint_positions | `Matrix chr_matrix`, `Matrix scale_matrix`, 1409-1443 (twice) | `Matrix chr_matrix`, `Matrix scale_matrix` |
| ParticleSystem.cpp | ParticleSystem::maintain_particles | `Particle_s TheItem` | `Particle_t TheItem` |
| Faint.cpp | PowerFaint::init | entity.h:198-121 | entity.h:220-69 |
| GhostPower.cpp | init_ghost_power | 183-200 | 111-116 |
| StayKold_Power.cpp | PowerStayKold::execute | 134 (twice), 165-189, 214-220 | 71 |
| TrackCam.cpp | TrackCamera::execute | 188-211, Vector.h:253 |  |
| swish.cpp | SwordSwish::SwordSwish | `char filename[256]`, 59 (twice) | `char filename[256]` |
| Label.cpp | Label::set_text | 168 (twice) | 107 (twice) |
| Model3d.cpp | Model3d::process | Vector.h:776, Vector.h:776-166 |  |
| BVol.cpp | BVol::get_min | `Vec3 *this`, 774, 760-774 |  |

## Ours has more: 14

| file | function | ours has more |
|---|---|---|
| FreeWillyAndBilly.cpp | ObjectiveFreeWillyAndBilly::sergeant_ai_callback | `Actor *this` (13 times), `Npc *this` (4 times), `BaseAI *this` (3 times), BaseAI.h:23 (twice), `Npc *luke_p` |
| NursesOnCall.cpp | ObjectiveCuckoosNest::has_the_doctor_found_the_nurse_he_is_looking_for | 833-842 |
| Scenes.cpp | check_waypoint_is_over_findpath |  | 587-591 |
| FileMgr.cpp | FileMgr::open_file |  | `fm_handle_s *handle_p` |
| AIGhost.cpp | AIGhost::stand_wait | 79-95 |
| tga.cpp | save_tga |  | 318-322, 322-329, 329-335, 335-339 |
| SceneGraph.cpp | MeshDma::check_integrity |  | 180-192, 194-199 |
| BaseFileMgr.cpp | BaseFileMgr::read_file |  | 65-68, 54-57, 42-45 |
| BaseBody.cpp | BaseBody::new_animation | 487-500, 500-513 |
| SimCam.cpp | check_valid_floor_at_pos2 |  | 741-747 |
| SimCam.cpp | SimCamera::cant_see_target |  | 835-842 |
| fxscript.cpp | FxScript::load_all_resources | 98 |
| fxscript.cpp | FxScript::execute | 290 |
| fxscript.cpp | FxScriptFile::parse_me | `ulong var` (twice), `int var` (twice) |

A local that is recorded here and not there was probably set through a cast (`docs/idioms.md`, "What the records tell").
