// LevelInit.cpp -- the start of each level: who is there, what each of them likes to do, and how the ghosts, the panel and the clock begin

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Object.h"
#include "Actor.h"
#include "npc.h"
#include "BaseAI.h"
#include "entity.h"
#include "game.h"
#include "Objective.h"
#include "BaseBody.h"
#include "List.h"
#include "MiniFindpath.h"

// Three kinds of table tell the AI what a human does:
//     like_todos: one thing after the other, and from the start again
//     first_todos: what goes before that as soon as it can be done in the room: what it is, a test (or 0), and a number for the test
//     affinities: the rooms it likes to be in: floor, room, and how much, in per cent
can_dos_e nancy_like_todos[2] = { CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO };
can_dos_first_s nancy_first_todos[1] = { { CANDO_UNLOCKED_CHEST, (int) cando_is_mortal_within_radius, 100 } };
can_dos_first_s null_first_todo = { CANDO_NULL, 0, 0 };

can_dos_first_s summoners_first_todos[5] = {
    { CANDO_LOCKED_CHEST, (int) cando_can_mortal_open_chest, 100 },
    { CANDO_PICK_UP_AXE, (int) cando_are_trap_doors_ready, 0 },
    { CANDO_CHOP_AXE, (int) cando_are_trap_doors_NOT_ready, 0 },
    { CANDO_SUMMONERS, (int) cando_is_it_time_for_the_summoning, 1 },
    { CANDO_SUMMONERS_TWO, (int) cando_is_it_time_for_the_summoning, 2 }
};

can_dos_first_s summoners_bruce_first_todos[6] = {
    { CANDO_OPEN_TD, (int) cando_should_bruce_open_the_trap_door, 100 },
    { CANDO_LOCKED_CHEST, (int) cando_can_mortal_open_chest, 100 },
    { CANDO_PICK_UP_AXE, (int) cando_are_trap_doors_ready, 0 },
    { CANDO_CHOP_AXE, (int) cando_are_trap_doors_NOT_ready, 0 },
    { CANDO_SUMMONERS, (int) cando_is_it_time_for_the_summoning, 1 },
    { CANDO_SUMMONERS_TWO, (int) cando_is_it_time_for_the_summoning, 2 }
};

can_dos_e frat_boyz_like_todos[3] = { CANDO_SLEEP_LEFT, CANDO_SIT_WATCH_TV, CANDO_PLAY_PINBALL };
can_dos_e frat_boyz_like_todos2[3] = { CANDO_SLEEP_RIGHT, CANDO_SIT_WATCH_TV, CANDO_PLAY_PINBALL };

can_dos_e frat_girl_like_todos[4] = {
    CANDO_WITCH_SLEEP_LEFT, CANDO_SIT_WATCH_TV, CANDO_LOOK_MIRROR, CANDO_WATCH_PINBALL
};

can_dos_e frat_girl_like_todos2[4] = {
    CANDO_WITCH_SLEEP_RIGHT, CANDO_SIT_WATCH_TV, CANDO_LOOK_MIRROR, CANDO_WATCH_PINBALL
};

can_dos_e frat_boyz_like_todos_gregg[2] = { CANDO_PLAY_MUSIC, CANDO_LOOK_MIRROR };
can_dos_first_s frat_girl_first_todos[1] = { { CANDO_WAKE_WITCH, (int) cando_check_witch_wake, 0 } };

affinity_s frat_boyz_affinities[4] = {
    { 1, 1, 80.0f },
    { 1, 2, 10.0f },
    { 1, 3, 5.0f },
    { 1, 4, 5.0f }
};

can_dos_first_s summoners_doc_first_todos[1] = { { CANDO_DRKRUZ, 0, 0 } };
can_dos_e ghost_breakers_visitor_like_todos[3] = { CANDO_VISITOR_SIT, CANDO_VISITOR_STAND, CANDO_VISITOR_LOOK };
can_dos_e ghost_breaker_like_todos[2] = { CANDO_BREAKER_ONE, CANDO_BREAKER_TWO };
can_dos_e girl1_like_todos[3] = { CANDO_SLEEP_RIGHT, CANDO_SIT_WATCH_TV, CANDO_PLAY_MUSIC };
can_dos_e girl2_like_todos[3] = { CANDO_SLEEP_RIGHT, CANDO_SIT_WATCH_TV, CANDO_PLAY_MUSIC };

can_dos_e girl3_like_todos[5] = {
    CANDO_SLEEP_LEFT, CANDO_SLEEP_RIGHT, CANDO_SIT_WATCH_TV, CANDO_PLAY_MUSIC, CANDO_LOOK_MIRROR
};

can_dos_e summoners_girl8_like_todos[4] = { CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_OPEN_TD };

can_dos_e summoners_boy1_like_todos[6] = {
    CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_MED_SLF, CANDO_SRC_CHST_OF_DRAW, CANDO_OPEN_TD
};

can_dos_e summoners_boy2_like_todos[6] = {
    CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_UNDER_BED, CANDO_SRC_WARDROBE, CANDO_OPEN_TD
};

can_dos_e summoners_boy3_like_todos[6] = {
    CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_CHST_OF_DRAW, CANDO_SRC_UNDER_BED,
    CANDO_OPEN_TD
};

can_dos_e summoners_girl8_like_todos_basement[4] = {
    CANDO_SEARCH_BOXES, CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO
};

can_dos_e summoners_boy1_like_todos_basement[6] = {
    CANDO_SEARCH_BOXES, CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_MED_SLF,
    CANDO_SRC_CHST_OF_DRAW
};

can_dos_e summoners_boy2_like_todos_basement[6] = {
    CANDO_SEARCH_BOXES, CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_UNDER_BED,
    CANDO_SRC_WARDROBE
};

can_dos_e summoners_boy3_like_todos_basement[6] = {
    CANDO_SEARCH_BOXES, CANDO_CHECK_SHELF, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_CHST_OF_DRAW,
    CANDO_SRC_UNDER_BED
};

can_dos_e summoners_Krauss_like_todos[4] = {
    CANDO_DRCURIOUS_ONE, CANDO_DRCURIOUS_TWO, CANDO_DRCURIOUS_THREE, CANDO_DRCURIOUS_FOUR
};

affinity_s summoners_Krauss_affinities[1] = { { 0, 1, 100.0f } };
can_dos_e tutorial_like_todos1[1] = { CANDO_IDLE2 };
can_dos_e tutorial_like_todos2[1] = { CANDO_IDLE1 };
can_dos_e masterclass_girl1_like_todos[1] = { CANDO_CURIOUS_ONE };
can_dos_e masterclass_girl2_like_todos[1] = { CANDO_CURIOUS_ONE };
can_dos_e masterclass_girl3_like_todos[1] = { CANDO_CURIOUS_ONE };
can_dos_e masterclass_girl4_like_todos[1] = { CANDO_CURIOUS_ONE };
can_dos_e masterclass_girl5_like_todos[1] = { CANDO_CURIOUS_ONE };

can_dos_e commander_barracks_too_far_like_todos[6] = {
    CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_WARDROBE, CANDO_SRC_UNDER_BED, CANDO_SLEEP_RIGHT,
    CANDO_LOOK_MIRROR
};

can_dos_e corp_barracks_too_far_like_todos[6] = {
    CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_WARDROBE, CANDO_SRC_UNDER_BED, CANDO_SLEEP_RIGHT,
    CANDO_LOOK_MIRROR
};

can_dos_e corp_oreilly_barracks_too_far_like_todos[7] = {
    CANDO_WALKTO_TWO, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SRC_WARDROBE, CANDO_SRC_UNDER_BED, CANDO_SLEEP_RIGHT,
    CANDO_LOOK_MIRROR
};

can_dos_e serg_barracks_too_far_like_todos[2] = { CANDO_ARMY_PATROL_ONE, CANDO_ARMY_PATROL_TWO };

can_dos_e serg_williams_barracks_too_far_like_todos[3] = {
    CANDO_WALKTO, CANDO_ARMY_PATROL_ONE, CANDO_ARMY_PATROL_TWO
};

affinity_s ghost_breakers_affinities[1] = { { 1, 1, 100.0f } };
affinity_s ghost_breakers_sally_affinities[1] = { { 0, 12, 100.0f } };
affinity_s ghost_breakers_harry_affinities[1] = { { 0, 13, 100.0f } };

affinity_s summoners_girl8_affinities[4] = {
    { 1, 1, 80.0f },
    { 1, 5, 10.0f },
    { 1, 7, 5.0f },
    { 1, 8, 5.0f }
};

affinity_s summoners_boy1_affinities[3] = {
    { 1, 4, 80.0f },
    { 1, 5, 10.0f },
    { 1, 6, 10.0f }
};

affinity_s summoners_boy2_affinities[4] = {
    { 1, 3, 80.0f },
    { 1, 1, 10.0f },
    { 1, 7, 5.0f },
    { 1, 6, 5.0f }
};

affinity_s summoners_boy3_affinities[4] = {
    { 1, 4, 80.0f },
    { 1, 5, 10.0f },
    { 1, 6, 5.0f },
    { 1, 7, 5.0f }
};

affinity_s summoners_girl8_affinities_basement[5] = {
    { 0, 1, 70.0f },
    { 1, 1, 10.0f },
    { 1, 5, 10.0f },
    { 1, 7, 5.0f },
    { 1, 8, 5.0f }
};

affinity_s summoners_boy1_affinities_basement[4] = {
    { 0, 1, 70.0f },
    { 1, 4, 10.0f },
    { 1, 5, 10.0f },
    { 1, 6, 10.0f }
};

affinity_s summoners_boy2_affinities_basement[5] = {
    { 0, 1, 70.0f },
    { 1, 3, 10.0f },
    { 1, 1, 10.0f },
    { 1, 7, 5.0f },
    { 1, 6, 5.0f }
};

affinity_s summoners_boy3_affinities_basement[5] = {
    { 0, 1, 70.0f },
    { 1, 4, 10.0f },
    { 1, 5, 10.0f },
    { 1, 6, 5.0f },
    { 1, 7, 5.0f }
};

affinity_s masterclass_girl1_affinities[2] = {
    { 1, 3, 80.0f },
    { 1, 4, 20.0f }
};

affinity_s masterclass_girl2_affinities[2] = {
    { 1, 4, 80.0f },
    { 1, 3, 20.0f }
};

affinity_s masterclass_girl3_affinities[2] = {
    { 1, 3, 80.0f },
    { 1, 4, 20.0f }
};

affinity_s masterclass_girl4_affinities[2] = {
    { 1, 4, 80.0f },
    { 1, 3, 20.0f }
};

affinity_s masterclass_girl5_affinities[2] = {
    { 1, 5, 80.0f },
    { 1, 4, 20.0f }
};

affinity_s test_affinities[2] = {
    { 1, 3, 80.0f },
    { 1, 0, 20.0f }
};

affinity_s girl1_affinities[4] = {
    { 1, 5, 70.0f },
    { 1, 2, 10.0f },
    { 1, 0, 10.0f },
    { 1, 3, 10.0f }
};

affinity_s girl2_affinities[3] = {
    { 1, 5, 40.0f },
    { 1, 0, 10.0f },
    { 1, 3, 50.0f }
};

affinity_s girl3_affinities[4] = {
    { 1, 5, 30.0f },
    { 1, 0, 20.0f },
    { 1, 6, 30.0f },
    { 1, 3, 20.0f }
};

affinity_s girl4_affinities[4] = {
    { 2, 0, 10.0f },
    { 2, 6, 20.0f },
    { 1, 3, 5.0f },
    { 2, 4, 65.0f }
};

affinity_s girl5_affinities[4] = {
    { 2, 0, 10.0f },
    { 2, 5, 30.0f },
    { 0, 5, 5.0f },
    { 2, 4, 55.0f }
};

affinity_s girl6_affinities[4] = {
    { 1, 3, 10.0f },
    { 2, 0, 20.0f },
    { 2, 3, 30.0f },
    { 2, 4, 40.0f }
};

affinity_s girl7_affinities[3] = {
    { 1, 3, 10.0f },
    { 2, 0, 20.0f },
    { 2, 7, 70.0f }
};

affinity_s girl9_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s girl10_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s boy4_affinities[1] = { { 0, 0, 100.0f } };

affinity_s boy5_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s boy6_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s boy7_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s boy8_affinities[4] = {
    { 0, 0, 80.0f },
    { 0, 1, 10.0f },
    { 0, 2, 5.0f },
    { 0, 3, 5.0f }
};

affinity_s boy9_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s boy10_affinities[4] = {
    { 0, 4, 80.0f },
    { 0, 3, 10.0f },
    { 0, 2, 5.0f },
    { 0, 1, 5.0f }
};

affinity_s tutorial_affinities1[1] = { { 1, 2, 100.0f } };
affinity_s tutorial_affinities2[1] = { { 1, 1, 100.0f } };

can_dos_first_s barracks_too_far_Morgan_first_todos[2] = {
    { CANDO_BRIEF, (int) cando_check_level_task, 16 },
    { CANDO_READ_EVIDENCE, (int) cando_check_level_task, 4 }
};

can_dos_first_s barracks_too_far_Williams_first_todos[3] = {
    { CANDO_SIT_AND_WAIT, (int) cando_check_level_task, 8 },
    { CANDO_PICKUP_PAPER, (int) cando_check_level_task, 2 },
    { CANDO_PUTDOWN_EVIDENCE1, (int) cando_check_carry_evidence, 0 }
};

can_dos_first_s barracks_too_far_Ermey_first_todos[3] = {
    { CANDO_SIT_AND_WAIT, (int) cando_check_level_task, 8 },
    { CANDO_PICKUP_PAPER, (int) cando_check_level_task, 2 },
    { CANDO_PUTDOWN_EVIDENCE2, (int) cando_check_carry_evidence, 0 }
};

can_dos_first_s barracks_too_far_OReilly_first_todos[2] = {
    { CANDO_SIT_AND_WAIT, (int) cando_check_level_task, 8 },
    { CANDO_STAND_BY_GRAVE, (int) cando_check_level_task, 32 }
};

can_dos_first_s barracks_too_far_Pierce_first_todos[3] = {
    { CANDO_SIT_AND_WAIT, (int) cando_check_level_task, 8 },
    { CANDO_PICKUP_PAPER, (int) cando_check_level_task, 2 },
    { CANDO_PUTDOWN_EVIDENCE3, (int) cando_check_carry_evidence, 0 }
};

can_dos_first_s barracks_too_far_Mulcahy_first_todos[1] = { { CANDO_BLESS_GRAVE, 0, 0 } };

affinity_s Barracks_Morgan_affinities[3] = {
    { 1, 17, 80.0f },
    { 1, 13, 10.0f },
    { 1, 10, 10.0f }
};

affinity_s Barracks_Williams_affinities[4] = {
    { 1, 1, 80.0f },
    { 1, 40, 10.0f },
    { 1, 42, 5.0f },
    { 1, 43, 5.0f }
};

affinity_s Barracks_Ermey_affinities[4] = {
    { 1, 13, 80.0f },
    { 1, 40, 10.0f },
    { 1, 42, 5.0f },
    { 1, 44, 5.0f }
};

affinity_s Barracks_OReilly_affinities[4] = {
    { 1, 12, 80.0f },
    { 1, 40, 10.0f },
    { 1, 42, 5.0f },
    { 1, 43, 5.0f }
};

affinity_s Barracks_Pierce_affinities[4] = {
    { 1, 10, 80.0f },
    { 1, 34, 10.0f },
    { 1, 33, 5.0f },
    { 1, 37, 5.0f }
};

affinity_s Barracks_Mulcahy_affinities[3] = {
    { 1, 13, 90.0f },
    { 1, 46, 5.0f },
    { 1, 48, 5.0f }
};

can_dos_s cando_boo_howl_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_HOWL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_boo_thunderclap_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER2, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_THUNDERCLAP },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cogjammer_sparks_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SPARKS },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cogjammer_cutlights_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_CUT_LIGHTS },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_whirlweird_swallowed_up[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SWALLOWED_UP },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_clatterclaws_swarm_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SWARM },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_clatterclaws_moan_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_HOWL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_clatterclaws_flower_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FLOWER },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_clatterclaws_secret_door[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SECRET_DOOR },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_banzai_strange_power[9] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 120, 0 },
    { CANDO_SOUND, SFX_HAUNTER_BANZAI_THUD_1, 255 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_SOUND, SFX_HAUNTER_BANZAI_THUD_2, 255 },
    { CANDO_WAIT_COUNT, 75, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_BANZAI_STRANGE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_strange_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STRANGE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_banzai_vines_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_VINES },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_banzai_tremor_power[9] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 120, 0 },
    { CANDO_SOUND, SFX_HAUNTER_BANZAI_THUD_1, 255 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_SOUND, SFX_HAUNTER_BANZAI_THUD_2, 255 },
    { CANDO_WAIT_COUNT, 75, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_TREMOR },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_moonscream_shapeshifter_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SHAPE_SHIFTER },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_moonscream_dancemacabre_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 78, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_DANCE_MACABRE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_moonscream_kinesis_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_KINESIS },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_whirlweird_chillout[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_CHILLOUT },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stormtalon_northwind_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_NORTH_WIND },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wendel_frozenstiff_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FROZEN_STIFF },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wendel_fireball_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 330, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FIREBALL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_brigit_leak_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_LEAK },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_brigit_stench_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER2, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_STENCH },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_raindancer_blood_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_BLOOD },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_raindancer_scare_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_HOWL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_darkling_shapeshifter_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SHAPE_SHIFTER },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_darkling_dansemacabre_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_DANCE_MACABRE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_aether_foolserrand_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FOOLS_ERRAND },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_aether_magic_attract_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_MAGIC_ATTRACT },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_whisperwind_faint_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FAINT },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_quiver_footsteps_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FOOTSTEPS },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_painter_reveal_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_REVEAL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_terroreyes_adoorajar_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_A_DOOR_AJAR },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_electrospasm_sleep_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SLEEP },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_electrospasm_wake_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_WAKE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_electrospasm_kinesis_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_KINESIS },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_electrospasm_fireball_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_FIREBALL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_raindancer_swap_places_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SWAP_PLACES },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_painter_the_calling[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_THE_CALLING },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_harriet_laughter[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_LAUGHTER },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wisakejack_blow_fuse[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_BLOW_FUSE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_whirlweird_brainwave[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_BRAINWAVE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_apparition[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_APPARITION },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_blairwisp_sleep[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_SLEEP },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_blackout_power[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_BLACKOUT },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_shivers_charm[5] = {
    { CANDO_START_ANIM, ANIM_DO_POWER1, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_CHARM },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

power_t boo_powers[2] = {
    { POWER_HOWL, 0.0f, cando_boo_howl_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_THUNDERCLAP, 0.0f, cando_boo_thunderclap_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t cogjammer_powers[2] = {
    { POWER_CUT_LIGHTS, 0.0f, cando_cogjammer_cutlights_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SPARKS, 0.0f, cando_cogjammer_sparks_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t lucky_powers[2] = {
    { POWER_LEAK, 0.0f, cando_brigit_leak_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_STENCH, 0.0f, cando_brigit_stench_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t clatterclaws_powers[2] = {
    { POWER_SWARM, 0.0f, cando_clatterclaws_swarm_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SECRET_DOOR, 0.0f, cando_clatterclaws_secret_door, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t banzai_powers[2] = {
    { POWER_SPARKS, 0.0f, cando_cogjammer_sparks_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_TREMOR, 0.0f, cando_banzai_tremor_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t moonscream_powers[2] = {
    { POWER_KINESIS, 0.0f, cando_electrospasm_kinesis_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_DANCE_MACABRE, 0.0f, cando_moonscream_dancemacabre_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t stormtalon_powers[4] = {
    { POWER_SPARKS, 0.0f, cando_cogjammer_sparks_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_NORTH_WIND, 0.0f, cando_stormtalon_northwind_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_CUT_LIGHTS, 0.0f, cando_cogjammer_cutlights_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_VINES, 0.0f, cando_banzai_vines_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t wendel_powers[2] = {
    { POWER_FROZEN_STIFF, 0.0f, cando_wendel_frozenstiff_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_FIREBALL, 0.0f, cando_wendel_fireball_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t brigit_powers[2] = {
    { POWER_FAINT, 0.0f, cando_whisperwind_faint_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_FROZEN_STIFF, 0.0f, cando_wendel_frozenstiff_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t raindancer_powers[2] = {
    { POWER_LEAK, 0.0f, cando_brigit_leak_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SWAP_PLACES, 0.0f, cando_raindancer_swap_places_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t darkling_powers[3] = {
    { POWER_FIREBALL, 0.0f, cando_wendel_fireball_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SHAPE_SHIFTER, 0.0f, cando_darkling_shapeshifter_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_DANCE_MACABRE, 0.0f, cando_darkling_dansemacabre_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t aether_powers[3] = {
    { POWER_MAGIC_ATTRACT, 0.0f, cando_aether_magic_attract_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_MAGIC_ATTRACT, 0.0f, cando_aether_magic_attract_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_MAGIC_ATTRACT, 0.0f, cando_aether_magic_attract_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t whisperwind_powers[2] = {
    { POWER_FAINT, 0.0f, cando_whisperwind_faint_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_FIREBALL, 0.0f, cando_wendel_fireball_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t quiver_powers[1] = {
    { POWER_FOOTSTEPS, 0.0f, cando_quiver_footsteps_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t painter_powers[2] = {
    { POWER_FLOWER, 0.0f, cando_clatterclaws_flower_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SWAP_PLACES, 0.0f, cando_raindancer_swap_places_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t bluemurder_powers[2] = {
    { POWER_FAINT, 0.0f, cando_whisperwind_faint_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_FROZEN_STIFF, 0.0f, cando_wendel_frozenstiff_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t terroreyes_powers[2] = {
    { POWER_CHILLOUT, 0.0f, cando_whirlweird_chillout, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_BRAINWAVE, 0.0f, cando_whirlweird_brainwave, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t electrospasm_powers[2] = {
    { POWER_KINESIS, 0.0f, cando_electrospasm_kinesis_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_FIREBALL, 0.0f, cando_electrospasm_fireball_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t harriet_powers[2] = {
    { POWER_LAUGHTER, 0.0f, cando_harriet_laughter, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_STENCH, 0.0f, cando_brigit_stench_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t wisakejack_powers[1] = {
    { POWER_BLOW_FUSE, 0.0f, cando_wisakejack_blow_fuse, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t weatherwitch_powers[2] = {
    { POWER_A_DOOR_AJAR, 0.0f, cando_terroreyes_adoorajar_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_NORTH_WIND, 0.0f, cando_stormtalon_northwind_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t scarecrow_powers[2] = {
    { POWER_VINES, 0.0f, cando_banzai_vines_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_THUNDERCLAP, 0.0f, cando_boo_thunderclap_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t whirlweird_powers[2] = {
    { POWER_CHILLOUT, 0.0f, cando_whirlweird_chillout, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_BRAINWAVE, 0.0f, cando_whirlweird_brainwave, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t knuckles_powers[2] = {
    { POWER_SWARM, 0.0f, cando_clatterclaws_swarm_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_VINES, 0.0f, cando_banzai_vines_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t shivers_powers[2] = {
    { POWER_CHILLOUT, 0.0f, cando_whirlweird_chillout, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_CHARM, 0.0f, cando_shivers_charm, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t sparkle_powers[2] = {
    { POWER_FLOWER, 0.0f, cando_clatterclaws_flower_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_MAGIC_ATTRACT, 0.0f, cando_aether_magic_attract_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t blairwisp_powers[2] = {
    { POWER_CHILLOUT, 0.0f, cando_whirlweird_chillout, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SLEEP, 0.0f, cando_blairwisp_sleep, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t flash_powers[2] = {
    { POWER_TREMOR, 0.0f, cando_banzai_tremor_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_SPARKS, 0.0f, cando_cogjammer_sparks_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t blackcrow_powers[2] = {
    { POWER_FAINT, 0.0f, cando_whisperwind_faint_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_FIREBALL, 0.0f, cando_wendel_fireball_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t nightstalker_powers[1] = { { POWER_HOWL, 0.0f, cando_boo_howl_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 } };

power_t static_powers[1] = {
    { POWER_SPARKS, 0.0f, cando_cogjammer_sparks_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t ghost_breakers_static_powers[2] = {
    { POWER_BLACKOUT, 0.0f, cando_blackout_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_STRANGE, 0.0f, cando_strange_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t daydreamer_powers[2] = {
    { POWER_BRAINWAVE, 0.0f, cando_whirlweird_brainwave, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_CHARM, 0.0f, cando_shivers_charm, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

power_t ghastly_powers[2] = {
    { POWER_VINES, 0.0f, cando_banzai_vines_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_THUNDERCLAP, 0.0f, cando_boo_thunderclap_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

ghost_s ghost_boo = {
    0, 0, "Boo", 1,                             // tex_id, old_not_used, name, active
    0, NULL, FETTER_INSIDE, 0,                  // bound, bound_to_p, fetter, npc_handle
    0, 15.0f, 2, boo_powers,                    // power_place, power_place_angle, num_powers, power_p
    80.0f, 35.0f, 0.0f,                         // dangle_y_offset, fx_y_offset, render_y_offset
    0, 0, 0, 0, 0, 0,                           // room, floor, bound_, power_, move_ and particle_handle
    100.0f, 100.0f, 0, 0.0f, 0.0f,              // life, max_life, near_human, idle_time, doing_power_time
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,            // power_turn_radius, old_, move_, goto_ and bench_icon_size, dest_room
    0.0f, 0.0f, 0.0f, 0.0f,                     // limbo_count, calm, calm_count, offscreen_x_pos
    "", "", 0,                                  // attached_particle_effect, attached_particle_effect_limb, dont_render
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, // extra_bar_pos, extra_old_bar_pos
    0, 0, 0, 0                                  // movement_type, hand_flags, moving, cursor_moveto_handle
};

ghost_s ghost_cogjammer = {
    0, 0, "Cogjammer", 1,
    0, NULL, FETTER_ELECTRICAL, 0,
    0, 15.0f, 2, cogjammer_powers,
    40.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_clatterclaws = {
    0, 0, "Clatterclaws", 1,
    0, NULL, FETTER_INSIDE, 0,
    0, 15.0f, 2, clatterclaws_powers,
    10.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_banzai = {
    0, 0, "Banzai", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, banzai_powers,
    30.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    2, 0, 0, 0
};

ghost_s ghost_moonscream = {
    0, 0, "Moonscream", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, moonscream_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_stormtalon = {
    0, 0, "Stormtalon", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 4, stormtalon_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_wendel = {
    0, 0, "Wendel", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, wendel_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_brigit = {
    0, 0, "Brigit", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, brigit_powers,
    115.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_raindancer = {
    0, 0, "Raindancer", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, raindancer_powers,
    50.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "RAINDANCER_BUBBLES", "MDL-jnt-neck_rotX", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_darkling = {
    0, 0, "Darkling", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 3, darkling_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_BIG_darkling = {
    0, 0, "Darkling_Big", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 3, darkling_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    500.0f, 500.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_aether = {
    0, 0, "Aether", 1,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 3, aether_powers,
    40.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_whisperwind = {
    0, 0, "Whisperwind", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, whisperwind_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_quiver = {
    0, 0, "Quiver", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 1, quiver_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_painter = {
    0, 0, "Painter", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, painter_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_bluemurder = {
    0, 0, "BlueMurder", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, bluemurder_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_terroreyes = {
    0, 0, "TerrorEyes", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, terroreyes_powers,
    75.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    2, 0, 0, 0
};

ghost_s ghost_electrospasm = {
    0, 0, "Electrospasm", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, electrospasm_powers,
    70.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    2, 0, 0, 0
};

ghost_s ghost_lucky = {
    0, 0, "Lucky", 1,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, lucky_powers,
    30.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    2, 0, 0, 0
};

ghost_s ghost_harriet = {
    0, 0, "Harriet", 1,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, harriet_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_wisakejack = {
    0, 0, "Wisakejack", 1,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 1, wisakejack_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_weatherwitch = {
    0, 0, "Weatherwitch", 1,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, weatherwitch_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_scarecrow = {
    0, 0, "Scarecrow", 1,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, scarecrow_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    2, 0, 0, 0
};

ghost_s ghost_whirlweird = {
    0, 0, "Whirlweird", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, whirlweird_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "WHIRLWEIRD", "MDL-jnt-neck_rotX", 1,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    1, 0, 0, 0
};

ghost_s ghost_knuckles = {
    0, 0, "Knuckles", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, knuckles_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_shivers = {
    0, 0, "Shivers", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, shivers_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_sparkle = {
    0, 0, "Sparkle", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, sparkle_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    1, 0, 0, 0
};

ghost_s ghost_blackcrow = {
    0, 0, "BlackCrow", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, blackcrow_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_NightStalker = {
    0, 0, "WindWalker", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 1, nightstalker_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_BlairWisp = {
    0, 0, "BlairWisp", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, blairwisp_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_Flash = {
    0, 0, "Flash", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, flash_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_Static = {
    0, 0, "Static", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 1, static_powers,
    35.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_DayDreamer = {
    0, 0, "DayDreamer", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, daydreamer_powers,
    60.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_breakers_Static = {
    0, 0, "Static", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, ghost_breakers_static_powers,
    35.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

ghost_s ghost_ghastly = {
    0, 0, "Ghastly", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, ghastly_powers,
    80.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    100.0f, 100.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

power_t ghost_StayKold_powers[2] = {
    { POWER_BLACKOUT, 0.0f, cando_blackout_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 },
    { POWER_STRANGE, 0.0f, cando_strange_power, 0.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0 }
};

ghost_s ghost_StayKold = {
    0, 0, "StayKold", 0,
    0, NULL, FETTER_OUTSIDE, 0,
    0, 15.0f, 2, ghost_StayKold_powers,
    35.0f, 0.0f, 0.0f,
    0, 0, 0, 0, 0, 0,
    500.0f, 500.0f, 0, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f, 0.0f,
    "", "", 0,
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
    0, 0, 0, 0
};

human_s human_nancy = {
    0, "Nightiegirl", "Nancy", 0,                                             // tex_id, icon_name, name, npc_handle
    1, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_NONE },                            // num_fears, fear_place, fear
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,                                             // busted, busted_count, scared, face_size, bar_pos, old_bar_pos
    0.0f, 250.0f, 0.0f, 0.0f,                                                 // health, resistance, display_sleep, sleep
    0.0f, 0.0f,                                                               // power_turn_radius, old_power_turn_radius
    0.0f, 0.0f, 0.0f, 0,                                                      // calm, calm_count, offscreen_x_pos, plasm_add
    0.0f, 0.0f, 0.0f,                                                         // bored_count, bored, bored_factor
    0.0f, 0.0f, 0, 0,                                                         // hungry_count, hungry, toilet_count, toilet
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,                        // old_rooms, old_rooms_index
    0, CANDO_NULL, 100.0f, 0,                                                 // carrying_objects, mind_control_cando, freaked_out, scared_react
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },    // ai_waypoint
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },    // talk_waypoint
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),         // run_from_room, attracted, attract_pos, attract_dir
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },                                     // talking_to, npc_talked_to_handle
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f }, // talk_count
    0, 0, 0,                                                                  // thought_bubble_id, display_thought_bubble, scare_reaction_flags
    0, 0.0f, 0.0f,                                                            // witch, witch_attack_count, witch_detect_count
    0.0f, 0.0f, 0,                                                            // witch_defend_count, witch_defend_delay, defend
    "", 0.1f, 0,                                                              // thought_bubble_glow_item and _adder, display_thought_bubble_old_state
    1, -1,                                                                    // can_talk, cando_floor_check
    NULL, 0,                                                                  // m_power_hit_callback_fp, thought_bubble_mission_complete
    CANDO_NULL, CANDO_NULL,                                                   // got_to_do_cando, old_cando
    0, 1, 0, 0.0f,                                                            // urgency, attractable, display_highlight, charmed_life
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,                             // mind_control_first_todo_p, thought_bubble_clear_cando, saved_todo_p
    2, 0, -1, 0, 0                                                            // gender, speechseq, last_hit_power, vital, slight_urgency
};

human_s human_tootie = {
    0, "Nightiegirl2", "Tootie", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    1750.0f, 2750.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_joanna = {
    0, "SororityGirl1", "Joanna", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_cindy = {
    0, "SororityGirl2", "Cindy", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Sarah = {
    0, "ResearcherA", "Sarah", 0,
    1, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Richard = {
    0, "ResearcherB", "Richard", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Bruce = {
    0, "ResearcherC", "Bruce", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Sanchez = {
    0, "FilmStudentC", "Mike", 0,
    1, 0, { POWER_TYPE_MIND, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Krauss = {
    0, "Professor", "Dr Krauss", 0,
    1, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_CHASE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Marmalade = {
    0, "FratBoy5", "Gregg", 0,
    2, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_CHASE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Tupulo = {
    0, "FratBoy6", "Tony", 0,
    2, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_CHASE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Fuller = {
    0, "SororityGirl4", "Karen", 0,
    2, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_CHASE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Highwater = {
    0, "SororityGirl2", "Helen", 0,
    2, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_CHASE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Jill = {
    0, "TeenWitch1", "XXXJill", 0,
    2, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_CHASE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_frat_ted = {
    0, "FratBoy1", "Ted", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_frat_matt = {
    0, "FratBoy2", "Matt", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_frat_gregg = {
    0, "FratBoy3", "Gregg", 0,
    1, 0, { POWER_TYPE_MIND, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_frat_tony = {
    0, "FratBoy4", "Tony", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_frat_karen = {
    0, "TeenWitch1", "Karen", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_frat_helen = {
    0, "TeenWitch2", "Helen", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_frat_natasha = {
    0, "TeenWitch3", "Natasha", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_frat_betsy = {
    0, "Medium", "Betsy", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    2, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_masterclass_nancy = {
    0, "Nightiegirl", "Nancy", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 250.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_masterclass_joanna = {
    0, "SororityGirl1", "Joanna", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_masterclass_Jill = {
    0, "TeenWitch1", "Jill", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_C_O_Morgan = {
    0, "Morgan", "Morgan", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Sergeant_Williams = {
    0, "Williams", "Williams", 0,
    1, 0, { POWER_TYPE_RESIST, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Gunner_Ermey = {
    0, "Ermey", "Ermey", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Corporal_OReilly = {
    0, "OReilly", "O'Reilly", 0,
    1, 0, { POWER_TYPE_MIND, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Sergeant_Pierce = {
    0, "Pierce", "Pierce", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Father_Mulcahy = {
    0, "Mulcahy", "Mulcahy", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    3, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Willy = {
    0, "Willy", "Willy", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Billy = {
    0, "Billy", "Billy", 0,
    1, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_OfficerHaid = {
    0, "Haid", "Officer Haid", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_OfficerSutton = {
    0, "Sutton", "Officer Sutton", 0,
    1, 0, { POWER_TYPE_RESIST, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_DrBegley = {
    0, "Begley", "Dr Begley", 0,
    1, 0, { POWER_TYPE_ATTRACT, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_SgtProsky = {
    0, "Prosky", "Sergeant Prosky", 0,
    1, 0, { POWER_TYPE_MIND, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Diane = {
    0, "Diane", "Diane", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Luke = {
    0, "Luke", "Luke", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    2, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Norris = {
    0, "FratGeek2", "Norris", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    2, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Bobby = {
    0, "Bobby", "Bobby", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Carol_Anne = {
    0, "CarolAnne", "CarolAnne", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Steve = {
    0, "Steve", "Steve", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Gregg = {
    0, "Gregg", "Gregg", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Handyman = {
    0, "Handyman", "Handyman", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Marcia = {
    0, "Marcia", "Marcia", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Russo = {
    0, "Russo", "Russo", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Franz = {
    0, "Franz", "Franz", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Father_Kennedy = {
    0, "Priest", "Priest", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Cher = {
    0, "Cher", "Cher", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Bobby1 = {
    0, "FratBoy1", "Bobby", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Kevin = {
    0, "FratBoy2", "Kevin", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Vince = {
    0, "FratBoy3", "Vince", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Mandy = {
    0, "SororityGirl1", "Mandy", 0,
    1, 0, { POWER_TYPE_MIND, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Jennie = {
    0, "TeenWitch1", "Jennie", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Norman = {
    0, "FratGeek2", "Norman", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    2, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Harold = {
    0, "Priest", "Harold", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    3, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Belinda = {
    0, "TeenWitch1", "Belinda", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Robby = {
    0, "FratBoy4", "Robby", 0,
    1, 0, { POWER_TYPE_RESIST, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Iain = {
    0, "FratBoy5", "Iain", 0,
    1, 0, { POWER_TYPE_MIND, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Randy = {
    0, "FratBoy6", "Randy", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Kay = {
    0, "SororityGirl2", "Kay", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_DrGreenwood = {
    0, "Greenwood", "Greenwood", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_NurseWhinnery = {
    0, "Whinnery", "Whinnery", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_NurseWalker = {
    0, "Walker", "Walker", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_NurseHodge = {
    0, "Hodge", "Hodge", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_NurseKeenan = {
    0, "Keenan", "Keenan", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_InspectorMerkin = {
    0, "Merkin", "Merkin", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Mary = {
    0, "Mary", "Mary", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_FatherScott = {
    0, "Scott", "Priest", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    3, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Namash = {
    0, "Shaman", "Namash", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    5, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Sam2 = {
    0, "Shaman", "Sam", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    5, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Ralph = {
    0, "Ralph", "Ralph", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    4, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Gerhard = {
    0, "Gerhard", "Gerhard", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    4, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Michael = {
    0, "Michael", "Michael", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    4, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Tomas = {
    0, "Tomas", "Tomas", 0,
    0, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    4, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Sally = {
    0, "Sally", "Sally", 0,
    1, 0, { POWER_TYPE_NONE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    1, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Harry = {
    0, "Harry", "Harry", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Bob = {
    0, "Bob", "Bob", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Cheryl = {
    0, "Cheryl", "Cheryl", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Marion = {
    0, "Marion", "Marion", 0,
    1, 0, { POWER_TYPE_RESIST, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

human_s human_Alan = {
    0, "Alan", "Alan", 0,
    1, 0, { POWER_TYPE_TAMPER, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Keiron = {
    0, "Keiron", "Keiron", 0,
    1, 0, { POWER_TYPE_RESIST, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Sam = {
    0, "Sam", "Sam", 0,
    1, 0, { POWER_TYPE_CHASE, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    1, 0, -1, 0, 0
};

human_s human_Lindsay = {
    0, "Lindsay", "Lindsay", 0,
    1, 0, { POWER_TYPE_RESIST, POWER_TYPE_NONE },
    0, 0.0f, 0, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0,
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0, 0,
    { { -1, -1, -1, 0, 0 }, { -1, -1, -1, 0, 0 } }, 0,
    0, CANDO_NULL, 100.0f, 0,
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0, CANDO_NULL, "" },
    0, 0, Vec4(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f),
    -1, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f },
    0, 0, 0,
    0, 0.0f, 0.0f,
    0.0f, 0.0f, 0,
    "", 0.1f, 0,
    1, -1,
    NULL, 0,
    CANDO_NULL, CANDO_NULL,
    0, 1, 0, 0.0f,
    &null_first_todo, { CANDO_NULL, 0, 0 }, NULL,
    2, 0, -1, 0, 0
};

affinity_s circumstantial_evidence_all_affinities_cellar[1] = { { 0, 1, 0.0f } };

affinity_s circumstantial_evidence_bobby1_affinities[5] = {
    { 1, 3, 0.0f },
    { 1, 6, 0.0f },
    { 1, 8, 0.0f },
    { 1, 1, 0.0f },
    { 1, 4, 0.0f }
};

affinity_s circumstantial_evidence_kevin_affinities[5] = {
    { 1, 7, 0.0f },
    { 1, 1, 0.0f },
    { 1, 4, 0.0f },
    { 1, 3, 0.0f },
    { 1, 6, 0.0f }
};

affinity_s circumstantial_evidence_vince_affinities[6] = {
    { 1, 6, 0.0f },
    { 1, 4, 0.0f },
    { 1, 7, 0.0f },
    { 1, 3, 0.0f },
    { 1, 1, 0.0f },
    { 1, 8, 0.0f }
};

affinity_s circumstantial_evidence_mandy_affinities[6] = {
    { 1, 3, 0.0f },
    { 1, 5, 0.0f },
    { 1, 4, 0.0f },
    { 1, 6, 0.0f },
    { 1, 1, 0.0f },
    { 1, 8, 0.0f }
};

affinity_s circumstantial_evidence_robby_affinities[7] = {
    { 1, 3, 0.0f },
    { 1, 5, 0.0f },
    { 1, 1, 0.0f },
    { 1, 4, 0.0f },
    { 1, 8, 0.0f },
    { 1, 6, 0.0f },
    { 1, 7, 0.0f }
};

affinity_s circumstantial_evidence_iain_affinities[6] = {
    { 1, 3, 0.0f },
    { 1, 4, 0.0f },
    { 1, 1, 0.0f },
    { 1, 6, 0.0f },
    { 1, 7, 0.0f },
    { 1, 5, 0.0f }
};

affinity_s circumstantial_evidence_randy_affinities[6] = {
    { 1, 1, 0.0f },
    { 1, 8, 0.0f },
    { 1, 3, 0.0f },
    { 1, 4, 0.0f },
    { 1, 7, 0.0f },
    { 1, 6, 0.0f }
};

affinity_s circumstantial_evidence_kay_affinities[6] = {
    { 1, 3, 0.0f },
    { 1, 4, 0.0f },
    { 1, 5, 0.0f },
    { 1, 1, 0.0f },
    { 1, 6, 0.0f },
    { 1, 8, 0.0f }
};

affinity_s circumstantial_evidence_jennie_affinities[6] = {
    { 1, 5, 0.0f },
    { 1, 7, 0.0f },
    { 1, 1, 0.0f },
    { 1, 8, 0.0f },
    { 1, 3, 0.0f },
    { 1, 4, 0.0f }
};

affinity_s circumstantial_evidence_jennie_affinities_end[9] = {
    { 0, 1, 0.0f },
    { 1, 1, 0.0f },
    { 1, 6, 0.0f },
    { 1, 7, 0.0f },
    { 1, 8, 0.0f },
    { 1, 4, 0.0f },
    { 1, 2, 0.0f },
    { 1, 5, 0.0f },
    { 1, 3, 0.0f }
};

affinity_s circumstantial_evidence_norman_affinities[1] = { { 0, 1, 0.0f } };

affinity_s circumstantial_evidence_norman_affinities_end[9] = {
    { 1, 1, 0.0f },
    { 1, 7, 0.0f },
    { 1, 5, 0.0f },
    { 1, 6, 0.0f },
    { 1, 4, 0.0f },
    { 1, 2, 0.0f },
    { 1, 8, 0.0f },
    { 1, 3, 0.0f },
    { 0, 1, 0.0f }
};

affinity_s circumstantial_evidence_harold_affinities[1] = { { 0, 1, 0.0f } };

affinity_s circumstantial_evidence_harold_affinities_end[9] = {
    { 1, 4, 0.0f },
    { 1, 1, 0.0f },
    { 1, 7, 0.0f },
    { 0, 1, 0.0f },
    { 1, 3, 0.0f },
    { 1, 2, 0.0f },
    { 1, 8, 0.0f },
    { 1, 6, 0.0f },
    { 1, 5, 0.0f }
};

affinity_s circumstantial_evidence_wesley_affinities[1] = { { 0, 1, 0.0f } };

affinity_s circumstantial_evidence_wesley_affinities_end[9] = {
    { 1, 5, 0.0f },
    { 0, 1, 0.0f },
    { 1, 1, 0.0f },
    { 1, 7, 0.0f },
    { 1, 4, 0.0f },
    { 1, 3, 0.0f },
    { 1, 2, 0.0f },
    { 1, 8, 0.0f },
    { 1, 6, 0.0f }
};

can_dos_first_s circumstantial_evidence_first_todos[7] = {
    { CANDO_BOOK_LAND, (int) cando_is_book_there, 1 },
    { CANDO_TRAPD_WAIT_ONE, (int) cando_gather_at_trap_door, 8 },
    { CANDO_TRAPD_WAIT_TWO, (int) cando_gather_at_trap_door, 8 },
    { CANDO_TRAPD_WAIT_THREE, (int) cando_gather_at_trap_door, 8 },
    { CANDO_TRAPD_WAIT_FOUR, (int) cando_gather_at_trap_door, 8 },
    { CANDO_UNLOCKED_CHEST, (int) cando_is_student_within_radius, 16 },
    { CANDO_PLANS_LAND, (int) cando_tape_playing, 32 }
};

can_dos_e circumstantial_evidence_cellar_like_todos_all[2] = { CANDO_SEARCH_BOXES, CANDO_SEARCH_BOXES_TWO };

can_dos_e circumstantial_evidence_bobby1_like_todos[6] = {
    CANDO_SIT_AT_DESK_RIGHT, CANDO_SRC_MED_SLF, CANDO_CURIOUS_TWO, CANDO_SRC_UNDER_BED, CANDO_CURIOUS_ONE,
    CANDO_SRC_CHST_OF_DRAW
};

can_dos_e circumstantial_evidence_kevin_like_todos[6] = {
    CANDO_CURIOUS_ONE, CANDO_SRC_UNDER_BED, CANDO_SRC_MED_SLF, CANDO_SIT_UPRIGHT, CANDO_SRC_CHST_OF_DRAW,
    CANDO_SRC_WARDROBE
};

can_dos_e circumstantial_evidence_vince_like_todos[5] = {
    CANDO_SRC_WARDROBE, CANDO_SIT_UPRIGHT, CANDO_CURIOUS_ONE, CANDO_SRC_UNDER_BED, CANDO_CURIOUS_TWO
};

can_dos_e circumstantial_evidence_mandy_like_todos[7] = {
    CANDO_SRC_UNDER_BED, CANDO_SRC_MED_SLF, CANDO_SIT_AT_DESK_RIGHT, CANDO_CURIOUS_TWO, CANDO_SRC_CHST_OF_DRAW,
    CANDO_CURIOUS_ONE, CANDO_SRC_WARDROBE
};

can_dos_e circumstantial_evidence_robby_like_todos[4] = {
    CANDO_SRC_WARDROBE, CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF, CANDO_SIT_UPRIGHT
};

can_dos_e circumstantial_evidence_iain_like_todos[3] = { CANDO_SIT_UPRIGHT, CANDO_SRC_WARDROBE, CANDO_CURIOUS_TWO };
can_dos_e circumstantial_evidence_randy_like_todos[3] = { CANDO_SRC_WARDROBE, CANDO_CURIOUS_ONE, CANDO_SIT_UPRIGHT };
can_dos_e circumstantial_evidence_kay_like_todos[3] = { CANDO_SIT_UPRIGHT, CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF };

can_dos_e circumstantial_evidence_jennie_like_todos[7] = {
    CANDO_SRC_UNDER_BED, CANDO_SIT_AT_DESK_LEFT, CANDO_SRC_WARDROBE, CANDO_SRC_MED_SLF, CANDO_CURIOUS_TWO,
    CANDO_SRC_CHST_OF_DRAW, CANDO_CURIOUS_ONE
};

can_dos_e circumstantial_evidence_jennie_like_todos_end[9] = {
    CANDO_CURIOUS_ONE, CANDO_SRC_UNDER_BED, CANDO_SRC_WARDROBE, CANDO_SEARCH_BOXES, CANDO_SEARCH_BOXES_TWO,
    CANDO_SRC_CHST_OF_DRAW, CANDO_SRC_MED_SLF, CANDO_CURIOUS_TWO, CANDO_SIT_AT_DESK_LEFT
};

can_dos_e circumstantial_evidence_norman_like_todos[4] = {
    CANDO_CURIOUS_TWO, CANDO_SEARCH_BOXES, CANDO_SEARCH_BOXES_TWO, CANDO_CURIOUS_ONE
};

can_dos_e circumstantial_evidence_norman_like_todos_end[7] = {
    CANDO_SEARCH_BOXES, CANDO_SEARCH_BOXES_TWO, CANDO_SRC_UNDER_BED, CANDO_SIT_UPRIGHT, CANDO_SRC_CHST_OF_DRAW,
    CANDO_CURIOUS_ONE, CANDO_SRC_MED_SLF
};

can_dos_e circumstantial_evidence_harold_like_todos[4] = {
    CANDO_SEARCH_BOXES, CANDO_CURIOUS_TWO, CANDO_SEARCH_BOXES_TWO, CANDO_CURIOUS_ONE
};

can_dos_e circumstantial_evidence_harold_like_todos_end[7] = {
    CANDO_CURIOUS_TWO, CANDO_SRC_UNDER_BED, CANDO_SRC_MED_SLF, CANDO_SIT_UPRIGHT, CANDO_SEARCH_BOXES,
    CANDO_SRC_CHST_OF_DRAW, CANDO_SEARCH_BOXES_TWO
};

can_dos_e circumstantial_evidence_wesley_like_todos[4] = {
    CANDO_CURIOUS_ONE, CANDO_SEARCH_BOXES_TWO, CANDO_CURIOUS_TWO, CANDO_SEARCH_BOXES
};

can_dos_e circumstantial_evidence_wesley_like_todos_end[9] = {
    CANDO_SEARCH_BOXES, CANDO_SRC_UNDER_BED, CANDO_SRC_MED_SLF, CANDO_SIT_AT_DESK_RIGHT, CANDO_SEARCH_BOXES_TWO,
    CANDO_CURIOUS_TWO, CANDO_SRC_CHST_OF_DRAW, CANDO_SIT_UPRIGHT, CANDO_CURIOUS_ONE
};

lbool h101_girls_flag = 0;
int current_camera_handle;
int sim_camera_handle;

/*
================
load_global_psystems

Loads the effects, textures and scripts that every level uses
================
*/
void load_global_psystems()
{
    Vec4 test_pos(0.0f, 0.0f, 0.0f);

    load_effect("Ghost_Appear", test_pos, 0, NULL);
    load_effect("Spark", test_pos, 0, NULL);
    load_effect("Elec_Point", test_pos, 0, NULL);
    load_effect("Plasm", test_pos, 0, NULL);
    load_effect("Swarm", test_pos, 0, NULL);
    load_effect("FLOWER_POWER", test_pos, 0, NULL);
    load_effect("FrontEnd", test_pos, 0, NULL);
    load_effect("MediumZeds", test_pos, 0, NULL);
    load_effect("RAINDANCER_BUBBLES", test_pos, 0, NULL);
    load_effect("MUSICALNOTE", test_pos, 0, NULL);
    load_effect("MIST", test_pos, 0, NULL);
    load_effect("FLAME", test_pos, 0, NULL);
    load_effect("Stench", test_pos, 0, NULL);
    load_effect("Stench2", test_pos, 0, NULL);
    load_effect("Fountain", test_pos, 0, NULL);
    load_effect("Whirlweird", test_pos, 0, NULL);
    load_effect("GenAppear", test_pos, 0, NULL);
    load_effect("GenDisappear", test_pos, 0, NULL);
    load_effect("LightTrail", test_pos, 0, NULL);
    load_effect("HandDisAppear", test_pos, 0, NULL);
    load_effect("BigLeaf", test_pos, 0, NULL);
    load_effect("OpenChest", test_pos, 0, NULL);
    load_effect("LEAF1", test_pos, 0, NULL);
    load_effect("Spray", test_pos, 0, NULL);

    texture_mgr.load_texture("StandAloneTex\\CHAINLINK.TEX", 0, false, NULL);
    texture_mgr.load_texture("StandAloneTex\\SUBRING.TEX", 0, false, NULL);
    texture_mgr.load_texture("StandAloneTex\\Vines.TEX", 0, false, NULL);
    texture_mgr.load_texture("StandAloneTex\\FetterTether.TEX", 0, false, NULL);
    texture_mgr.load_texture("StandAloneTex\\PsCord3.TEX", 0, false, NULL);

    preload_fx_script("GhostCursor");
    preload_fx_script("BatHit2");
    preload_fx_script("Howl");
    preload_fx_script("BatHit");
    preload_fx_script("Frozen");
    preload_fx_script("IceRing");
    preload_fx_script("IceEffect");
    preload_fx_script("Tremor");
}

/*
================
preload_panel_human_icon

Loads the face that the panel shows for this human. The file has the icon's name or the human's own
================
*/
void preload_panel_human_icon(human_s &input_human_data, lbool use_icon_name)
{
    char filename[64];

    if (use_icon_name) {
        sprintf(filename, "StandAloneTex\\%s.tex", input_human_data.icon_name);
    } else {
        sprintf(filename, "StandAloneTex\\%s.tex", input_human_data.name);
    }
    input_human_data.tex_id = texture_mgr.load_texture(filename, TEXTURE_PRELOADED, false, NULL);
}

/*
================
add_human_to_panel_array

Copies the human behind the others in humans[], and loads its face. Returns the copy
================
*/
human_s &add_human_to_panel_array(human_s &input_human_data, lbool use_icon_name)
{
    human_s &human = humans[num_humans++];                // our name

    memcpy(&human, &input_human_data, sizeof(human_s));
    preload_panel_human_icon(human, use_icon_name);
    return human;
}

/*
================
level_init_haunting101

Haunting 101. Nancy and Tootie are in it from the beginning; init_h101_girls and init_h101_witch bring the others
================
*/
void level_init_haunting101()
{
    Npc *human_p;

    preload_character_resources("NightieGirl", 0);
    preload_character_resources("NightieGirl2", 0);
    preload_character_resources("SororityGirl1", 0);
    preload_character_resources("SororityGirl2", 0);
    preload_character_resources("TeenWitch1", 0);
    preload_character_resources("Boo", 1);
    preload_character_resources("Lucky", 1);
    preload_character_resources("CogJammer", 1);

    memcpy(&ghosts[0], &ghost_boo, sizeof(ghost_s));
    memcpy(&ghosts[1], &ghost_lucky, sizeof(ghost_s));
    memcpy(&ghosts[2], &ghost_cogjammer, sizeof(ghost_s));
    num_ghosts = 3;
    max_ghosts = 3;

    memcpy(&humans[0], &human_nancy, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 20.0f;

    memcpy(&humans[1], &human_tootie, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 0.0f;
    humans[1].sleep = 30.0f;

    memcpy(&humans[2], &human_joanna, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 40.0f;

    memcpy(&humans[3], &human_cindy, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 30.0f;

    memcpy(&humans[4], &human_Jill, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 0.0f;
    num_humans = 5;

    Vec3 nancy_start_pos(117.0f, 75.0f, -129.0f);

    human_p = new Npc;
    human_p->set_name("NightieGirl");
    object_mgr.add_object(human_p);
    human_p->init("NightieGirl", nancy_start_pos, 1, 8.0f, "Human", 1, NULL);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(girl1_affinities, 4);
    human_p->set_like_todo_table(nancy_like_todos, 2);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.4f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor

    Vec3 pos(-275.0f, 75.0f, -65.0f);

    human_p = new Npc;
    human_p->set_name("NightieGirl2");
    object_mgr.add_object(human_p);
    human_p->init("NightieGirl2", pos, 1, 8.0f, "Human", 1, NULL);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(girl2_affinities, 3);
    human_p->set_like_todo_table(girl3_like_todos, 5);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.4f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    current_floor = 1;
    sound_mgr.play_music_stream("level_start_1", true);
    h101_girls_flag = 0;

    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 1;
    display_plasm = 0;

    g_panel_p->load_ghost_human_panel_level_resources();
    preload_panel_human_icon(human_nancy, 1);
    preload_panel_human_icon(human_tootie, 1);
    preload_panel_human_icon(human_joanna, 1);
    preload_panel_human_icon(human_cindy, 1);
    preload_panel_human_icon(human_Jill, 1);

    // the others wait until the objective calls them
    num_ghosts = 2;
    num_humans = 2;
    floor_access[0] = 0;
    floor_access[2] = 0;
}

Vec4 pointaa(0.0f, 55.0f, 800.0f, 0.0f);
Vec4 pointbb(30.0f, 55.0f, 880.0f, 0.0f);
Vec4 pointbb_witch(30.0f, 55.0f, 800.0f, 0.0f);

/*
================
init_h101_girls

Brings Joanna and Cindy into Haunting 101, and opens the floors 0 and 2
================
*/
void init_h101_girls()
{
    Npc *human_p;

    num_humans = 4;

    human_p = new Npc;
    human_p->set_name("SororityGirl1");
    object_mgr.add_object(human_p);
    human_p->init("SororityGirl1", pointaa, 1, 8.0f, "Human", 1, NULL);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(girl2_affinities, 3);
    human_p->set_like_todo_table(girl3_like_todos, 5);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.4f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;

    human_p = new Npc;
    human_p->set_name("SororityGirl2");
    object_mgr.add_object(human_p);
    human_p->init("SororityGirl2", pointbb, 1, 8.0f, "Human", 1, NULL);
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(girl2_affinities, 3);
    human_p->set_like_todo_table(girl3_like_todos, 5);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.4f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;

    humans[0].cando_floor_check = -1;      // all floors
    humans[1].cando_floor_check = -1;
    floor_access[0] = 1;
    floor_access[2] = 1;
}

/*
================
init_h101_witch

Brings Jill, the witch, into Haunting 101
================
*/
void init_h101_witch()
{
    Npc *human_p;

    memcpy(&humans[4], &human_Jill, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 25.0f;
    num_humans = 5;

    human_p = new Npc;
    human_p->set_name("TeenWitch1");
    object_mgr.add_object(human_p);
    human_p->init("TeenWitch1", pointbb_witch, 1, 8.0f, "Human", 1, NULL);
    humans[4].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(girl2_affinities, 3);
    human_p->set_like_todo_table(girl3_like_todos, 5);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.4f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;

    g_panel_p->load_ghost_human_panel_level_resources();
}

HumanData The_Doc_and_Norris[2] = {
    HumanData(human_Krauss, "Professor", 10.0f, 4.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, summoners_Krauss_like_todos, 4, NULL, NULL),
    HumanData(human_Norris, "FratGeek2", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, summoners_boy1_like_todos, 6, NULL, NULL)
};

lbool summoners_doctor_flag;

/*
================
init_summoners_doctor

Brings Professor Krauss into Summoners Folly, once, and onto the floor below the starting place
================
*/
void init_summoners_doctor()
{
    Npc *human_p;

    if (summoners_doctor_flag) {
        return;
    }
    summoners_doctor_flag = 1;

    memcpy(&humans[4], &human_Krauss, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 100.0f;
    num_humans = 5;
    g_panel_p->load_ghost_human_panel_level_resources();

    Vec4 start_pos(100.0f, -60.0f, 490.0f, 1.0f);

    human_p = new Npc;
    human_p->set_name("Professor");
    object_mgr.add_object(human_p);
    human_p->init("Professor", start_pos, 1, 8.0f, "Human", 1, NULL);
    humans[4].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_Krauss_affinities, 1);
    human_p->set_like_todo_table(summoners_Krauss_like_todos, 4);
    human_p->set_like_todo_first_table(summoners_doc_first_todos, 1);
    humans[human_p->m_panel_index].bored = 4294967296.0f;       // never
    humans[human_p->m_panel_index].bored_factor = 0.0f;
    humans[human_p->m_panel_index].toilet = 0;
    humans[human_p->m_panel_index].hungry = 4294967296.0f;

    The_Doc_and_Norris[0].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&The_Doc_and_Norris[0]);
    The_Doc_and_Norris[0].m_object_handle = human_p->get_handle();

    // onto the floor
    {
        Vec3 human_pos = human_p->get_pos();
        Vec4 pos = human_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;
        zone_polygon_s *zone_poly_p;

        pos.y += 20.0f;
        pos2.y -= 20.0f;
        zone_poly_p = human_p->get_findpath_p()->find_findpath_face_below_points_i(pos, pos2, &intersection)->zone_poly_p;
        human_pos.y = zone_poly_p->centroid.y;
        human_p->set_pos(human_pos);
    }
}

/*
================
init_summoners_Norris

Brings Norris into Summoners Folly, who follows Professor Krauss. So init_summoners_doctor has to run first
================
*/
void init_summoners_Norris()
{
    Npc *human_p;

    memcpy(&humans[5], &human_Norris, sizeof(human_s));
    humans[5].health = 100.0f;
    humans[5].resistance = 100.0f;
    num_humans = 6;
    g_panel_p->load_ghost_human_panel_level_resources();

    Vec4 start_pos(-530.0f, -60.0f, -980.0f, 0.0f);

    human_p = new Npc;
    human_p->set_name("FratGeek2");
    object_mgr.add_object(human_p);
    human_p->init("FratGeek2", start_pos, 1, 8.0f, "Human", 1, NULL);
    humans[5].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy1_affinities, 3);
    human_p->set_like_todo_table(summoners_boy1_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 4294967296.0f;       // never
    humans[human_p->m_panel_index].bored_factor = 0.0f;
    humans[human_p->m_panel_index].toilet = 0;
    humans[human_p->m_panel_index].hungry = 4294967296.0f;

    The_Doc_and_Norris[1].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&The_Doc_and_Norris[1]);
    The_Doc_and_Norris[1].m_object_handle = human_p->get_handle();
    ((HumanData *) human_p->get_user_data_p())->follow_target(humans[4].npc_handle);

    game.objective()->set_game_cams(6);
}

/*
================
level_init_the_darkling

Takes the player's ghosts away and puts the Darkling in the place of the first one, where Professor Krauss stands (CANDO_DRKRUZ)
================
*/
void level_init_the_darkling()
{
    for (int i = 0; i < num_ghosts; i++) {
        if (ghosts[i].npc_handle) {
            Entity *entity_p = (Entity *) object_mgr.get_object_ptr(ghosts[i].npc_handle);    // our name

            trigger_appear_effect((Vec3 &) entity_p->get_rendered_centre());
            object_mgr.remove_object(ghosts[i].npc_handle, __FILE__, 4284, 0);
            ghosts[i].npc_handle = 0;
        }
    }

    memcpy(&ghosts[0], &ghost_darkling, sizeof(ghost_s));

    Vec3 darkling_pos;
    Room *current_room_p = &current_scene_p->floors_p[0].rooms_p[1];
    for (int i2 = 0; i2 < current_room_p->num_things_todo; i2++) {
        if (current_room_p->ai_waypoint_p[i2].anim_info == CANDO_DRKRUZ) {
            darkling_pos.x = current_room_p->ai_waypoint_p[i2].point_x;
            darkling_pos.y = current_room_p->ai_waypoint_p[i2].point_y;
            darkling_pos.z = current_room_p->ai_waypoint_p[i2].point_z;
        }
    }

    Npc *ghost_p;
    DynamicLight *light_p;

    ghost_p = new Npc;
    ghost_p->set_name(ghosts[0].name);
    object_mgr.add_object(ghost_p);
    ghost_p->init(ghosts[0].name, darkling_pos, 1, 8.0f, NULL, 1, NULL);

    Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("GLight1");
    object_mgr.add_object(light_p);
    light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
    ghost_p->add_child_entity(*light_p);

    Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("GLight2");
    object_mgr.add_object(light_p);
    light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
    ghost_p->add_child_entity(*light_p);

    ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
    ghost_p->set_fade(0.0f);
    ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

    if (object_mgr.get_object_ptr(ghosts[0].bound_particle_handle)) {
        ParticleSystem *psys_p = (ParticleSystem *) object_mgr.get_object_ptr(ghosts[0].bound_particle_handle);    // our name
        if (psys_p) {
            psys_p->delete_particles();
            object_mgr.remove_object(ghosts[0].bound_particle_handle, __FILE__, 4333, 0);
        }
    }

    {
        Vec3 pos;

        pos = ghost_p->get_pos();
        pos.y += ghosts[0].fx_y_offset;
        ghosts[0].bound_particle_handle = run_effect("Ghost_Appear", pos, NULL);
        ghost_p->add_child_entity(*(Entity *) object_mgr.get_object_ptr(ghosts[0].bound_particle_handle));
    }

    ghosts[0].npc_handle = ghost_p->get_handle();

    Vec4 pos = ghost_p->get_pos();
    get_floor_room_based_on_pos(pos, ghosts[0].floor, ghosts[0].room);

    Vec3 dir = ghost_p->get_dir();
    dir.rotate(110.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    ghost_p->set_dir(dir);

    {
        Vec3 pos;

        pos = ghost_p->get_pos();
        pos.y += ghosts[ghost_panel_slot].fx_y_offset;
        run_effect("Ghost_Appear", pos, NULL);
    }
}

/*
================
level_init_summoners_folly

Summoners Folly: four researchers in a house in the woods. The Weatherwitch waits outside; init_summoners_doctor and init_summoners_Norris
bring the last two people
================
*/
void level_init_summoners_folly()
{
    Npc *human_p;

    preload_character_resources("Lucky", 1);
    preload_character_resources("Moonscream", 1);
    preload_character_resources("Weatherwitch", 1);
    preload_character_resources("Scarecrow", 1);
    preload_character_resources("Whirlweird", 1);
    preload_character_resources("Darkling", 1);
    preload_character_resources("FratGeek2", 0);
    preload_character_resources("Professor", 0);
    load_char_anim_bank("RESEARCHERB");
    load_char_anim_bank("RESEARCHERA");

    memcpy(&ghosts[0], &ghost_lucky, sizeof(ghost_s));
    memcpy(&ghosts[1], &ghost_scarecrow, sizeof(ghost_s));
    memcpy(&ghosts[2], &ghost_whirlweird, sizeof(ghost_s));
    memcpy(&ghosts[3], &ghost_moonscream, sizeof(ghost_s));
    memcpy(&ghosts[4], &ghost_weatherwitch, sizeof(ghost_s));
    num_ghosts = 5;
    max_ghosts = 5;

    // the Weatherwitch, a ghost that the player has to free
    {
        Npc *ghost_p;
        DynamicLight *light_p;

        ghost_p = new Npc;
        ghost_p->set_name(ghosts[4].name);
        object_mgr.add_object(ghost_p);
        ghost_p->init(ghosts[4].name, Vec3(-600.0f, -50.0f, 260.0f), 1, 8.0f, NULL, 1, NULL);
        ghosts[4].npc_handle = ghost_p->get_handle();

        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight1");
        object_mgr.add_object(light_p);
        light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight2");
        object_mgr.add_object(light_p);
        light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
        ghost_p->set_fade(0.0f);
        ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

        Vec3 dir = ghost_p->get_dir();
        dir.rotate(220.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
        ghost_p->set_dir(dir);

        // onto the floor
        Vec3 ghost_pos = ghost_p->get_pos();
        Vec4 pos = ghost_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 20.0f;
        pos2.y -= 20.0f;

        FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                ghost_pos.y = zone_poly_p->centroid.y;
                ghost_p->set_pos(ghost_pos);
            }
        }
    }
    num_ghosts = 4;

    memcpy(&humans[0], &human_Sarah, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[0].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }

    memcpy(&humans[1], &human_Richard, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[1].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }

    memcpy(&humans[2], &human_Bruce, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[2].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }

    memcpy(&humans[3], &human_Sanchez, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[3].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }
    num_humans = 4;

    Vec4 point0(-530.0f, -60.0f, -980.0f, 0.0f);

    human_p = new Npc;
    human_p->set_name("ResearcherA");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherA", point0, 1, 8.0f, "Human", 1, NULL);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_girl8_affinities, 4);
    human_p->set_like_todo_table(summoners_girl8_like_todos, 4);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 180.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 2;
    humans[human_p->m_panel_index].hungry = 300.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_spraycan_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "LOD0_11O_R7_INSECTISIDE");
    humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor

    human_p = new Npc;
    human_p->set_name("ResearcherB");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherB", point0, 1, 8.0f, "Human", 1, NULL);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy1_affinities, 3);
    human_p->set_like_todo_table(summoners_boy1_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 120.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 180.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    human_p = new Npc;
    human_p->set_name("ResearcherC");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherC", point0, 1, 8.0f, "Human", 1, NULL);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy2_affinities, 4);
    human_p->set_like_todo_table(summoners_boy2_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_bruce_first_todos, 6);
    humans[human_p->m_panel_index].bored = 180.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 240.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_key_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "KEY01");
    humans[human_p->m_panel_index].cando_floor_check = -2;

    human_p = new Npc;
    human_p->set_name("FilmStudentC");
    object_mgr.add_object(human_p);
    human_p->init("FilmStudentC", point0, 1, 8.0f, "Human", 1, NULL);
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy3_affinities, 4);
    human_p->set_like_todo_table(summoners_boy3_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_book_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "OLDBOOK");
    humans[human_p->m_panel_index].cando_floor_check = -2;

    current_floor = 2;
    sound_mgr.play_music_stream("level_start_1", true);
    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;

    // the wasps' nest becomes an object of its own, so that the wasps can come out of it
    {
        Sector *check_sector_p = get_sector_from_floor_and_room(1, 9);
        if (check_sector_p) {
            for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                GeometryObject &object = check_sector_p->m_objects_p[i];    // our name

                if (stristr(object.m_name, "HIVE")) {
                    GeomObj *go_p;
                    Vec3 pos = object.m_centre;

                    go_p = new GeomObj;
                    go_p->set_name(object.m_name);
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);
                    object.m_flags &= ~GEOM_HIDDEN;            // the level goes on drawing it
                    summoners_wasp_nest = go_p->get_handle();
                    init_wasps((Actor *) object_mgr.get_object_ptr(summoners_wasp_nest), POWER_WASPS, 1, 9);
                }
            }
        }
    }

    // the light at the trap doors
    Vec4 colour(220.0f, 220.0f, 220.0f, 1.0f);
    Vec4 trap_door_pos(100.0f, -20.0f, 400.0f, 1.0f);
    DynamicLight *light_p;

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(4, trap_door_pos, 130.0f, colour, 0);
    summoners_light_handle = light_p->get_handle();
    summoners_trap_doors.init();

    hours_before_midnight = 3;
    g_panel_p->load_ghost_human_panel_level_resources();
    preload_panel_human_icon(human_Krauss, 1);
    preload_panel_human_icon(human_Norris, 1);
}

/*
================
update_summoners_for_basement

Lets the four researchers go into the basement: they get the tables that include it
================
*/
void update_summoners_for_basement()
{
    Npc *sarah_p = (Npc *) object_mgr.get_object_ptr(humans[0].npc_handle);    // our name
    sarah_p->set_affinity_table(summoners_girl8_affinities_basement, 5);
    sarah_p->set_like_todo_table(summoners_girl8_like_todos_basement, 4);
    humans[sarah_p->m_panel_index].cando_floor_check = -1;      // all floors

    Npc *richard_p = (Npc *) object_mgr.get_object_ptr(humans[1].npc_handle);    // our name
    richard_p->set_affinity_table(summoners_boy1_affinities_basement, 4);
    richard_p->set_like_todo_table(summoners_boy1_like_todos_basement, 6);
    humans[richard_p->m_panel_index].cando_floor_check = -1;

    Npc *bruce_p = (Npc *) object_mgr.get_object_ptr(humans[2].npc_handle);    // our name
    bruce_p->set_affinity_table(summoners_boy2_affinities_basement, 5);
    bruce_p->set_like_todo_table(summoners_boy2_like_todos_basement, 6);
    humans[bruce_p->m_panel_index].cando_floor_check = -1;

    Npc *sanchez_p = (Npc *) object_mgr.get_object_ptr(humans[3].npc_handle);    // our name
    sanchez_p->set_affinity_table(summoners_boy3_affinities_basement, 5);
    sanchez_p->set_like_todo_table(summoners_boy3_like_todos_basement, 6);
    humans[sanchez_p->m_panel_index].cando_floor_check = -1;
}

/*
================
level_init_asylum

The asylum, where Banzai is the only ghost and nobody else is there. guess: a level for trying things out
================
*/
void level_init_asylum()
{
    preload_character_resources("Banzai", 1);

    memcpy(&ghosts[0], &ghost_banzai, sizeof(ghost_s));
    num_ghosts = 1;
    max_ghosts = 1;

    Vec4 test_pos(0.0f, 0.0f, 0.0f);
    load_effect("Banzai_Appear", test_pos, 0, NULL);
    load_effect("Banzai_Power", test_pos, 0, NULL);

    current_floor = 1;
    num_humans = 0;
    g_panel_p->load_ghost_human_panel_level_resources();
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 1;
}

/*
================
level_init_frat_boyz

The level of the fraternity house: Ted, Matt, Gregg and Tony of the fraternity and the girls Karen, Helen, Betsy and Natasha. Sparkle is in the
house and has to be freed
================
*/
void level_init_frat_boyz()
{
    Npc *human_p;

    preload_character_resources("GHASTLY", 1);
    preload_character_resources("Shivers", 1);
    preload_character_resources("Banzai", 1);
    preload_character_resources("BlackCrow", 1);
    preload_character_resources("Sparkle", 1);
    preload_character_resources("FratBoy1", 0);
    preload_character_resources("TeenWitch1", 0);

    memcpy(&ghosts[0], &ghost_ghastly, sizeof(ghost_s));
    memcpy(&ghosts[1], &ghost_shivers, sizeof(ghost_s));
    memcpy(&ghosts[2], &ghost_banzai, sizeof(ghost_s));
    memcpy(&ghosts[3], &ghost_blackcrow, sizeof(ghost_s));
    memcpy(&ghosts[4], &ghost_sparkle, sizeof(ghost_s));
    max_ghosts = 5;
    num_ghosts = 5;

    memcpy(&humans[0], &human_frat_ted, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 100.0f;
    humans[0].sleep = 70.0f;

    memcpy(&humans[1], &human_frat_matt, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 100.0f;
    humans[1].sleep = 50.0f;

    memcpy(&humans[2], &human_frat_gregg, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 100.0f;

    memcpy(&humans[3], &human_frat_tony, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 100.0f;
    humans[3].sleep = 40.0f;

    memcpy(&humans[4], &human_frat_karen, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 100.0f;
    humans[4].sleep = 70.0f;

    memcpy(&humans[5], &human_frat_helen, sizeof(human_s));
    humans[5].health = 100.0f;
    humans[5].resistance = 100.0f;
    humans[5].sleep = 50.0f;

    memcpy(&humans[6], &human_frat_betsy, sizeof(human_s));
    humans[6].health = 100.0f;
    humans[6].resistance = 100.0f;
    humans[6].sleep = 40.0f;

    memcpy(&humans[7], &human_frat_natasha, sizeof(human_s));
    humans[7].health = 100.0f;
    humans[7].resistance = 100.0f;
    humans[7].sleep = 40.0f;
    num_humans = 8;
    g_panel_p->load_ghost_human_panel_level_resources();

    // Sparkle, a ghost that the player has to free
    {
        Npc *ghost_p;
        DynamicLight *light_p;

        ghost_p = new Npc;
        ghost_p->set_name(ghosts[4].name);
        object_mgr.add_object(ghost_p);
        ghost_p->init(ghosts[4].name, Vec3(273.0f, -75.0f, 230.0f), 1, 8.0f, NULL, 1, NULL);
        ghosts[4].npc_handle = ghost_p->get_handle();

        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight1");
        object_mgr.add_object(light_p);
        light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight2");
        object_mgr.add_object(light_p);
        light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
        ghost_p->set_fade(0.0f);
        ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

        Vec3 dir = ghost_p->get_dir();
        dir.rotate(90.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
        ghost_p->set_dir(dir);

        // above the floor
        Vec3 ghost_pos = ghost_p->get_pos();
        Vec4 pos = ghost_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 20.0f;
        pos2.y -= 20.0f;

        FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                ghost_pos.y = zone_poly_p->centroid.y + 40.0f;
                ghost_p->set_pos(ghost_pos);
            }
        }
    }
    num_ghosts = 4;

    Vec4 point0(90.0f, 68.0f, -303.0f, 0.0f);
    Vec4 point1(-100.0f, 68.0f, 120.0f, 0.0f);
    Vec4 point2(233.0f, -74.0f, -300.0f, 0.0f);
    Vec4 point3(272.0f, 68.0f, -280.0f, 0.0f);
    Vec4 point4(37.0f, 68.0f, -308.0f, 0.0f);
    Vec4 point5(-154.0f, 68.0f, 112.0f, 0.0f);
    Vec4 point6(-385.0f, 68.0f, 302.0f, 0.0f);
    Vec4 point7(394.0f, 68.0f, -312.0f, 0.0f);

    human_p = new Npc;
    human_p->set_name(humans[0].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[0].icon_name, point0, 1, 8.0f, "Human", 1, humans[0].name);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_boyz_like_todos2, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 180.0f;

    human_p = new Npc;
    human_p->set_name(humans[1].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[1].icon_name, point1, 1, 8.0f, "Human", 1, humans[1].name);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_boyz_like_todos2, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name(humans[2].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[2].icon_name, point2, 1, 8.0f, "Human", 1, humans[2].name);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_boyz_like_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;

    human_p = new Npc;
    human_p->set_name(humans[3].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[3].icon_name, point3, 1, 8.0f, "Human", 1, humans[3].name);
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_boyz_like_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 60.0f;

    human_p = new Npc;
    human_p->set_name(humans[4].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[4].icon_name, point4, 1, 8.0f, "Human", 1, humans[4].name);
    humans[4].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_girl_like_todos, 4);
    human_p->set_like_todo_first_table(frat_girl_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 300.0f;

    human_p = new Npc;
    human_p->set_name(humans[5].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[5].icon_name, point5, 1, 8.0f, "Human", 1, humans[5].name);
    humans[5].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_girl_like_todos, 4);
    human_p->set_like_todo_first_table(frat_girl_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 240.0f;

    human_p = new Npc;
    human_p->set_name(humans[6].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[6].icon_name, point6, 1, 8.0f, "Human", 1, humans[6].name);
    humans[6].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_girl_like_todos, 4);
    human_p->set_like_todo_first_table(frat_girl_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 2;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name(humans[7].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[7].icon_name, point7, 1, 8.0f, "Human", 1, humans[7].name);
    humans[7].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(frat_boyz_affinities, 4);
    human_p->set_like_todo_table(frat_girl_like_todos2, 4);
    human_p->set_like_todo_first_table(frat_girl_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 2;
    humans[human_p->m_panel_index].hungry = 60.0f;

    // the pinball machine has two lights of its own
    Vec4 colour(220.0f, 220.0f, 220.0f, 1.0f);
    Vec4 pin_ball_machine_pos(243.0f, 21.0f, 230.0f, 1.0f);
    DynamicLight *light_p;

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(8, pin_ball_machine_pos, 130.0f, colour, 6);
    pinball_machine_bottom_light_handle = light_p->get_handle();

    DynamicLight *light2_p;
    Vec4 colour2(220.0f, 0.0f, 0.0f, 1.0f);
    light2_p = new DynamicLight;
    light2_p->set_name("Light");
    object_mgr.add_object(light2_p);
    light2_p->init(8, pin_ball_machine_pos, 130.0f, colour2, 6);
    pinball_machine_back_light_handle = light2_p->get_handle();

    {
        Sector *check_sector_p = get_sector_from_floor_and_room(1, 3);
        if (check_sector_p) {
            for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                GeometryObject &object = check_sector_p->m_objects_p[i];

                if (strcmp(object.m_name, "LOD0_13O_R3_PINGLASS_ALP") == 0) {
                    object.m_data_segment[2] = pinball_machine_back_light_handle;
                    object.m_data_segment[3] = pinball_machine_back_light_handle;
                    object.m_flags |= 0x3000;
                }
                if (strcmp(object.m_name, "LOD0_11O_R3_PINGLASS2") == 0) {
                    object.m_data_segment[2] = pinball_machine_bottom_light_handle;
                    object.m_data_segment[3] = pinball_machine_bottom_light_handle;
                    object.m_flags |= 0x3000;
                }
                if (stristr(object.m_name, "LOD0_11F1_R3_FETTER_PBALL0")) {
                    object.m_flags |= GEOM_HIDDEN;
                }
            }
        }
    }

    current_floor = 2;
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 1;
}

/*
================
level_init_tutorial

The tutorial: Boo and one human, who waits far below the house until init_tutorial_guy
================
*/
void level_init_tutorial()
{
    Npc *human_p;

    preload_character_resources("Boo", 1);
    preload_character_resources("RESEARCHERA", 0);
    preload_panel_human_icon(human_nancy, 1);

    memcpy(&ghosts[0], &ghost_boo, sizeof(ghost_s));
    num_ghosts = 1;
    max_ghosts = 1;

    memcpy(&humans[0], &human_Sarah, sizeof(human_s));
    humans[0].health = 50.0f;
    humans[0].resistance = 50.0f;
    num_humans = 1;

    Vec4 point0(-590.0f, 1000.0f, -490.0f, 0.0f);

    human_p = new Npc;
    human_p->set_name("ResearcherA");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherA", point0, 1, 8.0f, "Human", 1, NULL);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);

    human_p->get_ai_p()->Pause_AI(true);
    g_panel_p->load_ghost_human_panel_level_resources();

    Vec4 test_pos(0.0f, 0.0f, 0.0f);                      // never used

    current_floor = 1;
    sound_mgr.play_music_stream("low_music", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = global_max_plasm;
    plasm_level_regen = global_max_plasm;
    hours_before_midnight = 1;
}

/*
================
init_tutorial_guy

Puts the human of the tutorial into the house and lets it walk to the room where Boo is
================
*/
void init_tutorial_guy()
{
    Npc *human_p;

    human_p = (Npc *) object_mgr.get_object_ptr(humans[0].npc_handle);

    Vec4 point0(-590.0f, 40.0f, -490.0f, 0.0f);
    human_p->init("ResearcherA", point0, 1, 8.0f, "Human", 1, NULL);

    if (ghosts[0].room == 2) {
        human_p->set_affinity_table(tutorial_affinities1, 1);
        human_p->set_like_todo_table(tutorial_like_todos1, 1);
    } else if (ghosts[0].room == 1) {
        human_p->set_affinity_table(tutorial_affinities2, 1);
        human_p->set_like_todo_table(tutorial_like_todos2, 1);
    }

    humans[human_p->m_panel_index].bored = 599940.0f;         // 9999 minutes: never
    humans[human_p->m_panel_index].bored_factor = 1.0f;
    humans[human_p->m_panel_index].toilet = 9999;
    humans[human_p->m_panel_index].hungry = 599940.0f;

    human_p->get_ai_p()->Pause_AI(false);
    humans[0].health = 50.0f;
    humans[0].resistance = 50.0f;
}

bool tutorial_human_run = false;

/*
================
update_tutorial_guy

Sends the human of the tutorial from the room where Boo is to the other one
================
*/
void update_tutorial_guy()
{
    Npc *human_p;

    human_p = (Npc *) object_mgr.get_object_ptr(humans[0].npc_handle);

    if (ghosts[0].room == 2) {
        human_p->set_affinity_table(tutorial_affinities2, 1);
        human_p->set_like_todo_table(tutorial_like_todos2, 1);
    } else if (ghosts[0].room == 1) {
        human_p->set_affinity_table(tutorial_affinities1, 1);
        human_p->set_like_todo_table(tutorial_like_todos1, 1);
    }

    tutorial_human_run = true;
}

/*
================
level_init_masterclass

The masterclass. The house is empty until level_init_masterclass_part1. Whirlweird is a ghost that has to be freed
================
*/
void level_init_masterclass()
{
    preload_character_resources("NightieGirl", 0);
    preload_character_resources("SororityGirl1", 0);
    preload_character_resources("TeenWitch1", 0);

    preload_character_resources("Boo", 1);
    memcpy(&ghosts[0], &ghost_boo, sizeof(ghost_s));

    preload_character_resources("Lucky", 1);
    memcpy(&ghosts[1], &ghost_lucky, sizeof(ghost_s));

    preload_character_resources("Weatherwitch", 1);
    memcpy(&ghosts[2], &ghost_weatherwitch, sizeof(ghost_s));

    preload_character_resources("Moonscream", 1);
    memcpy(&ghosts[3], &ghost_moonscream, sizeof(ghost_s));

    preload_character_resources("Whirlweird", 1);
    memcpy(&ghosts[4], &ghost_whirlweird, sizeof(ghost_s));

    num_ghosts = max_ghosts = 5;
    num_humans = 0;

    g_panel_p->load_ghost_human_panel_level_resources();
    preload_panel_human_icon(human_masterclass_nancy, 1);
    preload_panel_human_icon(human_masterclass_joanna, 1);
    preload_panel_human_icon(human_masterclass_Jill, 1);

    num_ghosts = 4;
    current_floor = 1;
    sound_mgr.play_music_stream("low_music", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = global_max_plasm;
    plasm_level_regen = global_max_plasm;
    hours_before_midnight = 1;
}

/*
================
level_init_masterclass_part1

Brings Nancy and Joanna into the masterclass
================
*/
void level_init_masterclass_part1()
{
    Vec4 start_pos(320.0f, 50.0f, -654.0f, 0.0f);
    Vec4 start_pos2(369.0f, 50.0f, -664.0f, 0.0f);
    Npc *human_p;

    memcpy(&humans[0], &human_masterclass_nancy, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 100.0f;

    memcpy(&humans[1], &human_masterclass_joanna, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 100.0f;

    num_humans = 2;

    human_p = new Npc;
    human_p->set_name("NightieGirl");
    object_mgr.add_object(human_p);
    human_p->init("NightieGirl", start_pos, 1, 8.0f, "Human", 1, NULL);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(masterclass_girl1_affinities, 2);
    human_p->set_like_todo_table(masterclass_girl1_like_todos, 1);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 59999940.0f;       // 999999 minutes: never
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 999999;
    humans[human_p->m_panel_index].hungry = 59999940.0f;

    human_p = new Npc;
    human_p->set_name("SororityGirl1");
    object_mgr.add_object(human_p);
    human_p->init("SororityGirl1", start_pos2, 1, 8.0f, "Human", 1, NULL);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(masterclass_girl2_affinities, 2);
    human_p->set_like_todo_table(masterclass_girl2_like_todos, 1);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 59999940.0f;       // 999999 minutes: never
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 999999;
    humans[human_p->m_panel_index].hungry = 59999940.0f;

    g_panel_p->load_ghost_human_panel_level_resources();
}

/*
================
level_init_masterclass_part2

Brings Jill into the masterclass
================
*/
void level_init_masterclass_part2()
{
    Vec4 start_pos(340.0f, 50.0f, 210.0f, 0.0f);
    Npc *human_p;

    memcpy(&humans[2], &human_masterclass_Jill, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 100.0f;
    num_humans = 3;

    human_p = new Npc;
    human_p->set_name("TeenWitch1");
    object_mgr.add_object(human_p);
    human_p->init("TeenWitch1", start_pos, 1, 8.0f, "Human", 1, NULL);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(masterclass_girl5_affinities, 2);
    human_p->set_like_todo_table(masterclass_girl5_like_todos, 1);
    human_p->set_like_todo_first_table(nancy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 59999940.0f;       // 999999 minutes: never
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 999999;
    humans[human_p->m_panel_index].hungry = 59999940.0f;

    g_panel_p->load_ghost_human_panel_level_resources();
}

/*
================
init_priest_over_monument

Puts Father Mulcahy at the monument, half visible and without an AI that runs. Returns the handle
================
*/
int init_priest_over_monument()
{
    Npc *human_p;
    Vec4 mulcahy_start_pos(835.0f, -165.0f, -1341.0f, 0.0f);

    human_p = new Npc;
    human_p->set_name("Priest");
    object_mgr.add_object(human_p);
    human_p->init("Priest", mulcahy_start_pos, 1, 8.0f, "Human", 1, "Mulcahy");
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->get_ai_p()->Pause_AI(true);
    human_p->set_fade(0.0f);
    human_p->set_fade_data(0.01f, 0.0f, 0.3f);
    human_p->set_bar_drawing(0);

    // onto the floor
    FindpathStatus *findpath_p = human_p->get_findpath_p();    // our name
    if (findpath_p) {
        Vec3 human_pos = human_p->get_pos();
        Vec4 pos = human_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 20.0f;
        pos2.y -= 20.0f;
        FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
        if (fpface) {
            zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

            human_pos.y = zone_poly_p->centroid.y;
            human_p->set_pos(human_pos);
        }
    }
    return human_p->get_handle();
}

can_dos_e doctor_like_todos[3] = { CANDO_DOCTOR_ONE, CANDO_NURSE_TASK_THREE, CANDO_DOCTOR_TWO };

can_dos_e nurse_like_todos[5] = {
    CANDO_NURSE_TASK_ONE, CANDO_NURSE_TASK_TWO, CANDO_NURSE_TASK_THREE, CANDO_NURSE_TASK_FOUR, CANDO_NURSE_TASK_FIVE
};

can_dos_e inspector_like_todos[2] = { CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO };
can_dos_e patient_like_todos[2] = { CANDO_PATIENT_ONE, CANDO_PATIENT_TWO };
can_dos_e kraus_and_norris_like_todos[3] = { CANDO_KRAUS_ONE, CANDO_KRAUS_TWO, CANDO_KRAUS_THREE };

can_dos_e ghostbreakers_like_todos[6] = {
    CANDO_GHOSTBREAKER_ONE, CANDO_GHOSTBREAKER_TWO, CANDO_GHOSTBREAKER_THREE, CANDO_GHOSTBREAKER_FOUR,
    CANDO_GHOSTBREAKER_FIVE, CANDO_GHOSTBREAKER_SIX
};

can_dos_e shaman_like_todos[5] = {
    CANDO_OUTSIDE_ONE, CANDO_OUTSIDE_TWO, CANDO_OUTSIDE_THREE, CANDO_OUTSIDE_FOUR, CANDO_OUTSIDE_FIVE
};

can_dos_first_s patient_first_todos[1] = { { CANDO_WAIT_EXAMINATION, 0, 0 } };

can_dos_first_s inspector_first_todos[3] = {
    { CANDO_STAYKOLD_CHEST, 0, 0 },
    { CANDO_TRY_DOOR, (int) cando_check_try_door, 0 },
    { CANDO_CAUGHT_KISS, (int) cando_check_caught_kiss, 0 }
};

/*
================
level_init_CuckoosNest_patients

Brings the patients Mary and Father Scott into Over the Cuckoo's Nest and turns them round
================
*/
void level_init_CuckoosNest_patients()
{
    Npc *human_p;

    human_s &Mary = add_human_to_panel_array(human_Mary, 1);    // our name
    Mary.health = 100.0f;
    Mary.resistance = 60.0f;

    human_p = new Npc;
    human_p->set_name("TeenWitch2");
    object_mgr.add_object(human_p);
    human_p->init("TeenWitch2", Vec4(-130.0f, -628.0f, 859.0f, 0.0f), 1, 8.0f, "Human", 1, Mary.name);
    Mary.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(patient_like_todos, 2);
    human_p->set_like_todo_first_table(patient_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    Vec3 dir = human_p->get_dir();
    dir.rotate(180.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    human_p->set_dir(dir);

    human_s &Scott = add_human_to_panel_array(human_FatherScott, 1);    // our name
    Scott.health = 50.0f;
    Scott.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name("Priest");
    object_mgr.add_object(human_p);
    human_p->init("Priest", Vec4(-62.0f, -628.0f, 862.0f, 0.0f), 1, 8.0f, "Human", 1, Scott.name);
    Scott.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(patient_like_todos, 2);
    human_p->set_like_todo_first_table(patient_first_todos, 1);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    dir = human_p->get_dir();
    dir.rotate(180.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    human_p->set_dir(dir);
}

/*
================
level_init_CuckoosNest_Dr_Kraus

Brings Professor Krauss, Norris and the big Darkling into Over the Cuckoo's Nest. The Darkling is ghosts[5], behind the five that the player has;
the number of ghosts is raised only while it is made
================
*/
void level_init_CuckoosNest_Dr_Kraus()
{
    Npc *human_p;
    Npc *ghost_p;

    human_s &Krauss = add_human_to_panel_array(human_Krauss, 1);    // our name
    Krauss.health = 100.0f;
    Krauss.resistance = 60.0f;

    human_p = new Npc;
    human_p->set_name("Professor");
    object_mgr.add_object(human_p);
    human_p->init("Professor", Vec4(0.0f, -421.0f, 44.0f, 0.0f), 1, 8.0f, "Human", 1, Krauss.name);
    Krauss.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(kraus_and_norris_like_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_s &Norris = add_human_to_panel_array(human_Norris, 1);    // our name
    Norris.health = 100.0f;
    Norris.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("FratGeek2");
    object_mgr.add_object(human_p);
    human_p->init("FratGeek2", Vec4(0.0f, -421.0f, 44.0f, 0.0f), 1, 8.0f, "Human", 1, Norris.name);
    Norris.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(kraus_and_norris_like_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    max_ghosts = num_ghosts = 6;

    preload_character_resources("Darkling_Big", 1);
    memcpy(&ghosts[5], &ghost_BIG_darkling, sizeof(ghost_s));

    ghost_p = new Npc;
    ghost_p->set_name(ghosts[5].name);
    object_mgr.add_object(ghost_p);
    ghost_p->init(ghosts[5].name, Vec3(-22.0f, -421.0f, 343.0f), 1, 8.0f, "Darkling_Big", 1, NULL);
    ghosts[5].npc_handle = ghost_p->get_handle();

    // onto the floor
    Vec3 ghost_pos = ghost_p->get_pos();
    Vec4 pos = ghost_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;

    pos.y += 20.0f;
    pos2.y -= 20.0f;

    FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
    if (findpath_p) {
        FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
        if (fpface) {
            zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

            ghost_pos.y = zone_poly_p->centroid.y;
            ghost_p->set_pos(ghost_pos);
        }
    }

    max_ghosts = num_ghosts = 5;
}

/*
================
level_init_CuckoosNest_ghost_breakers

Brings the three Ghostbreakers Ralph, Gerhard and Michael into Over the Cuckoo's Nest. They are always in a hurry
================
*/
void level_init_CuckoosNest_ghost_breakers()
{
    Npc *human_p;

    load_char_anim_bank("GHOULSRUS_FAT");

    human_s &Ralph = add_human_to_panel_array(human_Ralph, 1);    // our name
    Ralph.health = 100.0f;
    Ralph.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Fat");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Fat", Vec4(77.0f, -663.0f, 1802.0f, 0.0f), 1, 8.0f, "Human", 1, Ralph.name);
    Ralph.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(ghostbreakers_like_todos, 6);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].urgency = 2;

    human_s &Gerhard = add_human_to_panel_array(human_Gerhard, 1);    // our name
    Gerhard.health = 100.0f;
    Gerhard.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Thin");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Thin", Vec4(0.0f, -663.0f, 1795.0f, 0.0f), 1, 8.0f, "Human", 1, Gerhard.name);
    Gerhard.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(ghostbreakers_like_todos, 6);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].urgency = 2;

    human_s &Michael = add_human_to_panel_array(human_Michael, 1);    // our name
    Michael.health = 100.0f;
    Michael.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Fem");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Fem", Vec4(-136.0f, -663.0f, 1784.0f, 0.0f), 1, 8.0f, "Human", 1, Michael.name);
    Michael.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(ghostbreakers_like_todos, 6);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].urgency = 2;
}

/*
================
update_CuckoosNest_DrKraus

guess: makes Professor Krauss a medium who does what the shaman does
================
*/
void update_CuckoosNest_DrKraus(Actor *actor_p)
{
    if (actor_p) {
        Npc *human_p = (Npc *) actor_p;                   // our name

        humans[human_p->m_panel_index].witch = 5;
        human_p->set_like_todo_table(shaman_like_todos, 5);
    }
}

/*
================
level_init_CuckoosNest_shaman

Brings the shaman Namash into Over the Cuckoo's Nest, where the Ghostbreakers come in, too
================
*/
void level_init_CuckoosNest_shaman()
{
    Npc *human_p;

    human_s &Namash = add_human_to_panel_array(human_Namash, 0);    // our name
    Namash.health = 100.0f;
    Namash.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name(Namash.icon_name);
    object_mgr.add_object(human_p);
    human_p->init(Namash.icon_name, Vec4(77.0f, -663.0f, 1802.0f, 0.0f), 1, 8.0f, "Human", 1, Namash.name);
    Namash.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(shaman_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].urgency = 2;
}

/*
================
level_init_CuckoosNest_Staykold

Brings the ghost StayKold into Over the Cuckoo's Nest, half visible. It is ghosts[6], behind the five that the player has and the Darkling;
the number of ghosts is raised only while it is made
================
*/
void level_init_CuckoosNest_Staykold()
{
    Npc *ghost_p;
    DynamicLight *light_p;

    max_ghosts = num_ghosts = 7;

    preload_character_resources("Staykold", 0);
    memcpy(&ghosts[6], &ghost_StayKold, sizeof(ghost_s));

    ghost_p = new Npc;
    ghost_p->set_name(ghosts[6].name);
    object_mgr.add_object(ghost_p);
    ghost_p->init(ghosts[6].name, Vec3(-5.0f, -628.0f, 860.0f), 1, 8.0f, "StayKold", 1, NULL);
    ghosts[6].npc_handle = ghost_p->get_handle();

    Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("GLight1");
    object_mgr.add_object(light_p);
    light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
    ghost_p->add_child_entity(*light_p);

    Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
    light_p = new DynamicLight;
    light_p->set_name("GLight2");
    object_mgr.add_object(light_p);
    light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
    ghost_p->add_child_entity(*light_p);

    ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
    ghost_p->set_fade(0.0f);
    ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

    // onto the floor
    Vec3 ghost_pos = ghost_p->get_pos();
    Vec4 pos = ghost_p->get_pos();
    Vec4 pos2 = pos;
    Vec4 intersection;

    pos.y += 20.0f;
    pos2.y -= 20.0f;

    FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
    if (findpath_p) {
        FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
        if (fpface) {
            zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

            ghost_pos.y = zone_poly_p->centroid.y;
            ghost_p->set_pos(ghost_pos);
        }
    }

    max_ghosts = num_ghosts = 5;

    Vec3 dir = ghost_p->get_dir();
    dir.rotate(180.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    ghost_p->set_dir(dir);
}

HumanData cuckoos_nest_people[6] = {
    HumanData(human_DrGreenwood, "Doctor", 10.0f, 4.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, doctor_like_todos, 3, NULL, NULL),
    HumanData(human_NurseWhinnery, "Doctor_Female", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, nurse_like_todos, 5, NULL, NULL),
    HumanData(human_NurseWalker, "Nurse", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, nurse_like_todos, 5, NULL, NULL),
    HumanData(human_NurseHodge, "Nurse", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, nurse_like_todos, 5, NULL, NULL),
    HumanData(human_NurseKeenan, "Nurse", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, nurse_like_todos, 5, NULL, NULL),
    HumanData(human_InspectorMerkin, "LABTECHNICIAN", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, inspector_like_todos, 2, NULL, NULL)
};

/*
================
level_init_CuckoosNest_inspector

Brings Inspector Merkin, who has the key, into Over the Cuckoo's Nest and shows all humans in the panel
================
*/
void level_init_CuckoosNest_inspector()
{
    Npc *human_p;

    human_s &Merkin = add_human_to_panel_array(human_InspectorMerkin, 1);    // our name
    Merkin.health = 50.0f;
    Merkin.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name("LABTECHNICIAN");
    object_mgr.add_object(human_p);
    human_p->init("LABTECHNICIAN", Vec4(-126.0f, -663.0f, 948.0f, 0.0f), 1, 8.0f, "Human", 1, Merkin.name);
    Merkin.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(inspector_like_todos, 2);
    human_p->set_like_todo_first_table(inspector_first_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor
    humans[human_p->m_panel_index].thought_bubble_id = bubble_key_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "LOD0_12O_R4_KEY01");

    Vec3 dir = human_p->get_dir();
    dir.rotate(180.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
    human_p->set_dir(dir);

    cuckoos_nest_people[human_p->m_panel_index].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&cuckoos_nest_people[human_p->m_panel_index]);
    cuckoos_nest_people[human_p->m_panel_index].m_object_handle = human_p->get_handle();

    g_panel_p->load_ghost_human_panel_level_resources();
}

/*
================
level_init_CuckoosNest

Over the Cuckoo's Nest: Dr. Greenwood and the four nurses of the mental hospital, and DayDreamer, a ghost that has to be freed.
The functions in front of this one bring the patients and the visitors
================
*/
void level_init_CuckoosNest()
{
    load_char_anim_bank("DOCTOR");
    load_char_anim_bank("DOCTOR_FEMALE");
    load_char_anim_bank("DARKLING_BIG");
    preload_character_resources("LABTECHNICIAN", 0);

    preload_character_resources("Scarecrow", 1);
    memcpy(&ghosts[0], &ghost_scarecrow, sizeof(ghost_s));

    preload_character_resources("Brigit", 1);
    memcpy(&ghosts[1], &ghost_brigit, sizeof(ghost_s));

    preload_character_resources("Cogjammer", 1);
    memcpy(&ghosts[2], &ghost_cogjammer, sizeof(ghost_s));

    preload_character_resources("Painter", 1);
    memcpy(&ghosts[3], &ghost_painter, sizeof(ghost_s));

    preload_character_resources("DayDreamer", 1);
    memcpy(&ghosts[4], &ghost_DayDreamer, sizeof(ghost_s));

    num_ghosts = 5;
    max_ghosts = 5;
    num_humans = 5;

    // DayDreamer, a ghost that the player has to free
    {
        Npc *ghost_p;
        DynamicLight *light_p;

        ghost_p = new Npc;
        ghost_p->set_name(ghosts[4].name);
        object_mgr.add_object(ghost_p);
        ghost_p->init(ghosts[4].name, Vec3(-190.0f, -835.0f, 250.0f), 1, 8.0f, NULL, 1, NULL);
        ghosts[4].npc_handle = ghost_p->get_handle();

        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight1");
        object_mgr.add_object(light_p);
        light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight2");
        object_mgr.add_object(light_p);
        light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
        ghost_p->set_fade(0.0f);
        ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

        // onto the floor
        Vec3 ghost_pos = ghost_p->get_pos();
        Vec4 pos = ghost_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 20.0f;
        pos2.y -= 20.0f;

        FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                ghost_pos.y = zone_poly_p->centroid.y;
                ghost_p->set_pos(ghost_pos);
            }
        }

        Vec3 dir = ghost_p->get_dir();
        dir.rotate(-90.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
        ghost_p->set_dir(dir);

        {
            Vec3 pos = ghost_p->get_pos();

            pos.y += 50.0f;
            ghosts[ghost_p->m_panel_index].cursor_moveto_handle = run_effect("Heart1", pos, NULL);
        }
    }

    Vec4 greenwood_start_pos(186.0f, -628.0f, -30.0f, 0.0f);
    Vec4 whinnery_start_pos(326.0f, -628.0f, -40.0f, 0.0f);
    Vec4 walker_start_pos(-366.0f, -628.0f, -525.0f, 0.0f);
    Vec4 hodge_start_pos(426.0f, -628.0f, -493.0f, 0.0f);    // never used, and so is the next: all three nurses start at walker_start_pos
    Vec4 keenan_start_pos(-227.0f, -628.0f, -36.0f, 0.0f);
    Npc *human_p;

    memcpy(&humans[0], &human_DrGreenwood, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 30.0f;

    memcpy(&humans[1], &human_NurseWhinnery, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 70.0f;

    memcpy(&humans[2], &human_NurseWalker, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 20.0f;

    memcpy(&humans[3], &human_NurseHodge, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 60.0f;

    memcpy(&humans[4], &human_NurseKeenan, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 60.0f;

    human_p = new Npc;
    human_p->set_name("Doctor");
    object_mgr.add_object(human_p);
    human_p->init("Doctor", greenwood_start_pos, 1, 8.0f, "Human", 1, humans[0].icon_name);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(doctor_like_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor

    cuckoos_nest_people[human_p->m_panel_index].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&cuckoos_nest_people[human_p->m_panel_index]);
    cuckoos_nest_people[human_p->m_panel_index].m_object_handle = human_p->get_handle();

    human_p = new Npc;
    human_p->set_name("Doctor_Female");
    object_mgr.add_object(human_p);
    human_p->init("Doctor_Female", whinnery_start_pos, 1, 8.0f, "Human", 1, humans[1].icon_name);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(nurse_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    cuckoos_nest_people[human_p->m_panel_index].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&cuckoos_nest_people[human_p->m_panel_index]);
    cuckoos_nest_people[human_p->m_panel_index].m_object_handle = human_p->get_handle();

    human_p = new Npc;
    human_p->set_name("Nurse");
    object_mgr.add_object(human_p);
    human_p->init("Nurse", walker_start_pos, 1, 8.0f, "Human", 1, humans[2].icon_name);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(nurse_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    cuckoos_nest_people[human_p->m_panel_index].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&cuckoos_nest_people[human_p->m_panel_index]);
    cuckoos_nest_people[human_p->m_panel_index].m_object_handle = human_p->get_handle();

    human_p = new Npc;
    human_p->set_name("Nurse");
    object_mgr.add_object(human_p);
    human_p->init("Nurse", walker_start_pos, 1, 8.0f, "Human", 1, humans[3].icon_name);
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(nurse_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    cuckoos_nest_people[human_p->m_panel_index].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&cuckoos_nest_people[human_p->m_panel_index]);
    cuckoos_nest_people[human_p->m_panel_index].m_object_handle = human_p->get_handle();

    human_p = new Npc;
    human_p->set_name("Nurse");
    object_mgr.add_object(human_p);
    human_p->init("Nurse", walker_start_pos, 1, 8.0f, "Human", 1, humans[4].icon_name);
    humans[4].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_like_todo_table(nurse_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    cuckoos_nest_people[human_p->m_panel_index].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&cuckoos_nest_people[human_p->m_panel_index]);
    cuckoos_nest_people[human_p->m_panel_index].m_object_handle = human_p->get_handle();

    g_panel_p->load_ghost_human_panel_level_resources();
    num_ghosts = 4;
    current_floor = 1;
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 3;
}

HumanData barracks_priest_and_co[2] = {
    HumanData(human_C_O_Morgan, "MB_Colonel", 10.0f, 9.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, commander_barracks_too_far_like_todos, 6, NULL, NULL),
    HumanData(human_Father_Mulcahy, "Priest", 10.0f, 4.0f, 10.0f, Vec3(235.0f, -40.0f, 235.0f),
            NULL, 0, corp_barracks_too_far_like_todos, 6, NULL, NULL)
};

/*
================
level_init_a_barracks_too_far

A Barracks Too Far: Morgan, Williams, Ermey, O'Reilly, Pierce and Father Mulcahy in an army camp, and Brigit, a ghost that has to be freed
================
*/
void level_init_a_barracks_too_far()
{
    load_char_anim_bank("MB_COLONEL");

    preload_character_resources("Scarecrow", 1);
    memcpy(&ghosts[0], &ghost_scarecrow, sizeof(ghost_s));

    preload_character_resources("Whirlweird", 1);
    memcpy(&ghosts[1], &ghost_whirlweird, sizeof(ghost_s));

    preload_character_resources("Raindancer", 1);
    memcpy(&ghosts[2], &ghost_raindancer, sizeof(ghost_s));

    preload_character_resources("Lucky", 1);
    memcpy(&ghosts[3], &ghost_lucky, sizeof(ghost_s));

    preload_character_resources("Brigit", 1);
    memcpy(&ghosts[4], &ghost_brigit, sizeof(ghost_s));

    num_ghosts = 5;
    max_ghosts = 5;
    num_humans = 6;

    // Brigit, a ghost that the player has to free. Father Mulcahy joins later at the same place, see init_priest_over_monument
    {
        Npc *ghost_p;
        DynamicLight *light_p;

        ghost_p = new Npc;
        ghost_p->set_name(ghosts[4].name);
        object_mgr.add_object(ghost_p);
        ghost_p->init(ghosts[4].name, Vec3(835.0f, -165.0f, -1341.0f), 1, 8.0f, NULL, 1, NULL);
        ghosts[4].npc_handle = ghost_p->get_handle();

        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight1");
        object_mgr.add_object(light_p);
        light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight2");
        object_mgr.add_object(light_p);
        light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, LIGHT_NOT_IN_LIST);
        ghost_p->add_child_entity(*light_p);

        ghost_p->set_flag(BODY_NO_LEVEL_LIGHTS | BODY_NO_MOVING_LIGHTS);
        ghost_p->set_fade(0.0f);
        ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

        // onto the floor
        Vec3 ghost_pos = ghost_p->get_pos();
        Vec4 pos = ghost_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 20.0f;
        pos2.y -= 20.0f;

        FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                ghost_pos.y = zone_poly_p->centroid.y;
                ghost_p->set_pos(ghost_pos);
            }
        }
    }

    Vec4 morgan_start_pos(402.0f, -166.0f, -395.0f, 0.0f);
    Vec4 williams_start_pos(-277.0f, -167.0f, -367.0f, 0.0f);
    Vec4 ermey_start_pos(-506.0f, -179.0f, 212.0f, 0.0f);
    Vec4 oreilly_start_pos(-241.0f, -167.0f, -377.0f, 0.0f);
    Vec4 pierce_start_pos(-1040.0f, -170.0f, -650.0f, 0.0f);
    Vec4 mulcahy_start_pos(-850.0f, -170.0f, -800.0f, 0.0f);
    Npc *human_p;

    memcpy(&humans[0], &human_C_O_Morgan, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 30.0f;

    memcpy(&humans[1], &human_Sergeant_Williams, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 30.0f;

    memcpy(&humans[2], &human_Gunner_Ermey, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 40.0f;

    memcpy(&humans[3], &human_Corporal_OReilly, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 35.0f;

    memcpy(&humans[4], &human_Sergeant_Pierce, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 40.0f;

    memcpy(&humans[5], &human_Father_Mulcahy, sizeof(human_s));
    humans[5].health = 100.0f;
    humans[5].resistance = 50.0f;

    human_p = new Npc;
    human_p->set_name("MB_Colonel");
    object_mgr.add_object(human_p);
    human_p->init("MB_Colonel", morgan_start_pos, 1, 8.0f, "Human", 1, "Morgan");
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(Barracks_Morgan_affinities, 3);
    human_p->set_like_todo_table(commander_barracks_too_far_like_todos, 6);
    human_p->set_like_todo_first_table(barracks_too_far_Morgan_first_todos, 2);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    barracks_priest_and_co[0].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&barracks_priest_and_co[0]);
    barracks_priest_and_co[0].m_object_handle = human_p->get_handle();

    human_p = new Npc;
    human_p->set_name("MB_Sergeant");
    object_mgr.add_object(human_p);
    human_p->init("MB_Sergeant", williams_start_pos, 1, 8.0f, "Human", 1, "Williams");
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(Barracks_Williams_affinities, 4);
    human_p->set_like_todo_table(serg_williams_barracks_too_far_like_todos, 3);
    human_p->set_like_todo_first_table(barracks_too_far_Williams_first_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 3;
    humans[human_p->m_panel_index].hungry = 180.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_red_paper_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "DATA_ONEZ");

    human_p = new Npc;
    human_p->set_name("MB_Sergeant");
    object_mgr.add_object(human_p);
    human_p->init("MB_Sergeant", ermey_start_pos, 1, 8.0f, "Human", 1, "Ermey");
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(Barracks_Ermey_affinities, 4);
    human_p->set_like_todo_table(serg_barracks_too_far_like_todos, 2);
    human_p->set_like_todo_first_table(barracks_too_far_Ermey_first_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 5;
    humans[human_p->m_panel_index].hungry = 360.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_blue_paper_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "DATA_TWOZ");

    human_p = new Npc;
    human_p->set_name("MB_Corporal");
    object_mgr.add_object(human_p);
    human_p->init("MB_Corporal", oreilly_start_pos, 1, 8.0f, "Human", 1, "OReilly");
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(Barracks_OReilly_affinities, 4);
    human_p->set_like_todo_table(corp_oreilly_barracks_too_far_like_todos, 7);
    human_p->set_like_todo_first_table(barracks_too_far_OReilly_first_todos, 2);
    humans[human_p->m_panel_index].bored = 240.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 2;
    humans[human_p->m_panel_index].hungry = 600.0f;

    human_p = new Npc;
    human_p->set_name("MB_Sergeant");
    object_mgr.add_object(human_p);
    human_p->init("MB_Sergeant", pierce_start_pos, 1, 8.0f, "Human", 1, "Pierce");
    humans[4].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(Barracks_Pierce_affinities, 4);
    human_p->set_like_todo_table(serg_barracks_too_far_like_todos, 2);
    human_p->set_like_todo_first_table(barracks_too_far_Pierce_first_todos, 3);
    humans[human_p->m_panel_index].bored = 59999940.0f;       // 999999 minutes: never
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 999999;
    humans[human_p->m_panel_index].hungry = 59999940.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_green_paper_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "DATA_THREEZ");

    human_p = new Npc;
    human_p->set_name("Priest");
    object_mgr.add_object(human_p);
    human_p->init("Priest", mulcahy_start_pos, 1, 8.0f, "Human", 1, "Mulcahy");
    humans[5].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(Barracks_Mulcahy_affinities, 3);
    human_p->set_like_todo_table(corp_barracks_too_far_like_todos, 6);
    human_p->set_like_todo_first_table(barracks_too_far_Mulcahy_first_todos, 1);
    humans[human_p->m_panel_index].bored = 59999940.0f;       // 999999 minutes: never
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 999999;
    humans[human_p->m_panel_index].hungry = 59999940.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_photo_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "LOOK_AT_PHOTOZ");

    barracks_priest_and_co[1].init();
    human_p->get_ai_p()->set_ai_callback(HumanData::human_ai_callback_proxy);
    human_p->set_user_data_p(&barracks_priest_and_co[1]);
    barracks_priest_and_co[1].m_object_handle = human_p->get_handle();

    g_panel_p->load_ghost_human_panel_level_resources();
    current_floor = 1;
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 5;

    // hide the three notes
    for (int s = 0; s < g_scene_graph.m_num_sectors; s++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[s];

        for (int i = 0; i < sector_p->m_num_objects; i++) {
            GeometryObject &object = sector_p->m_objects_p[i];

            if (stristr(object.m_name, "NOTE")) {
                if (strcmp(object.m_name, "LOD0_120_R36_NOTE01") == 0 || strcmp(object.m_name, "LOD0_120_R36_NOTE02") == 0
                        || strcmp(object.m_name, "LOD0_120_R36_NOTE03") == 0) {
                    object.m_flags |= GEOM_HIDDEN;
                }
            }
        }
    }

    num_ghosts = 4;
}

can_dos_first_s cv_handyman_first_todos[2] = {
    { CANDO_CV_SECRET_WALL, (int) cando_can_handyman_break_wall, 0 },
    { CANDO_CV_SECRET_FLOOR, (int) cando_can_handyman_break_floor, 0 }
};

can_dos_first_s cv_steve_first_todos[1] = {
    { CANDO_UNLOCKED_CHEST, (int) cv_cando_is_steve_within_radius_and_kids_in_room, 100 }
};

affinity_s cv_kids_affinities[4] = {
    { 0, 1, 80.0f },
    { 1, 1, 80.0f },
    { 1, 6, 80.0f },
    { 1, 7, 80.0f }
};

can_dos_e cv_kids_like_todos[5] = {
    CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SIT_WATCH_TV, CANDO_PLAY_MUSIC, CANDO_LOOK_MIRROR
};

affinity_s cv_handyman_affinities[10] = {
    { 0, 0, 80.0f },
    { 0, 1, 10.0f },
    { 0, 2, 5.0f },
    { 0, 3, 5.0f },
    { 0, 4, 5.0f },
    { 0, 5, 5.0f },
    { 0, 6, 5.0f },
    { 0, 7, 5.0f },
    { 0, 8, 5.0f },
    { 0, 9, 5.0f }
};

can_dos_e cv_handyman_like_todos[2] = { CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO };

affinity_s cv_police_affinities[4] = {
    { 0, 1, 80.0f },
    { 1, 1, 80.0f },
    { 1, 6, 80.0f },
    { 1, 7, 80.0f }
};

can_dos_e cv_police_like_todos[2] = { CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO };

affinity_s cv_general_affinities[18] = {
    { 1, 0, 80.0f },
    { 1, 1, 80.0f },
    { 1, 2, 80.0f },
    { 1, 3, 80.0f },
    { 1, 4, 80.0f },
    { 1, 5, 80.0f },
    { 1, 6, 80.0f },
    { 1, 7, 80.0f },
    { 1, 8, 80.0f },
    { 2, 0, 80.0f },
    { 2, 1, 80.0f },
    { 2, 2, 80.0f },
    { 2, 3, 80.0f },
    { 2, 4, 80.0f },
    { 2, 5, 80.0f },
    { 2, 6, 80.0f },
    { 2, 7, 80.0f },
    { 2, 8, 80.0f }
};

can_dos_e cv_general_like_todos[7] = {
    CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO, CANDO_SLEEP_LEFT, CANDO_SLEEP_RIGHT, CANDO_SIT_WATCH_TV, CANDO_PLAY_MUSIC,
    CANDO_LOOK_MIRROR
};

affinity_s cv_priest1_affinities[9] = {
    { 0, 3, 80.0f },
    { 1, 1, 80.0f },
    { 1, 2, 80.0f },
    { 1, 3, 80.0f },
    { 1, 4, 80.0f },
    { 1, 5, 80.0f },
    { 1, 6, 80.0f },
    { 1, 7, 80.0f },
    { 1, 8, 80.0f }
};

can_dos_e cv_priest1_like_todos[3] = { CANDO_CV_BODY1, CANDO_CURIOUS_ONE, CANDO_CURIOUS_TWO };

/*
================
cv_init_priest1

Brings the priest, Father Kennedy, into Calamityville Horror. Returns the new actor
================
*/
Actor *cv_init_priest1()
{
    Npc *human_p;

    human_s &Kennedy = add_human_to_panel_array(human_Father_Kennedy, 1);    // our name
    Kennedy.health = 100.0f;
    Kennedy.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("Calusari");
    object_mgr.add_object(human_p);
    human_p->init("Calusari", Vec4(-2.27f, -260.12f, 31.86f, 0.0f), 1, 8.0f, "Human", 1, "Priest");
    Kennedy.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_priest1_affinities, 9);
    human_p->set_like_todo_table(cv_priest1_like_todos, 3);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    return human_p;
}

/*
================
cv_init_police

Brings the police officers Russo and Franz into Calamityville Horror
================
*/
void cv_init_police()
{
    Npc *human_p;

    human_s &Russo = add_human_to_panel_array(human_Russo, 1);    // our name
    Russo.health = 100.0f;
    Russo.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("PS_CopFem");
    object_mgr.add_object(human_p);
    human_p->init("PS_CopFem", Vec4(-537.0f, -197.0f, -49.0f, 0.0f), 1, 8.0f, "Human", 1, "Russo");
    Russo.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_police_affinities, 4);
    human_p->set_like_todo_table(cv_police_like_todos, 2);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_s &Franz = add_human_to_panel_array(human_Franz, 1);    // our name
    Franz.health = 100.0f;
    Franz.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("PS_Policeman");
    object_mgr.add_object(human_p);
    human_p->init("PS_Policeman", Vec4(-580.0f, -197.0f, -31.0f, 0.0f), 1, 8.0f, "Human", 1, "Franz");
    Franz.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_general_affinities, 18);
    human_p->set_like_todo_table(cv_general_like_todos, 7);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
}

/*
================
cv_init_witches

Brings the witches Marcia and Cher into Calamityville Horror
================
*/
void cv_init_witches()
{
    Npc *human_p;

    human_s &Marcia = add_human_to_panel_array(human_Marcia, 1);    // our name
    Marcia.health = 100.0f;
    Marcia.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("CV_Teengirl");
    object_mgr.add_object(human_p);
    human_p->init("CV_Teengirl", Vec4(-441.0f, -197.0f, 12.0f, 0.0f), 1, 8.0f, "Human", 1, "Marcia");
    Marcia.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_general_affinities, 18);
    human_p->set_like_todo_table(cv_general_like_todos, 7);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_s &Cher = add_human_to_panel_array(human_Cher, 1);    // our name
    Cher.health = 100.0f;
    Cher.resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("TeenWitch1");
    object_mgr.add_object(human_p);
    human_p->init("TeenWitch1", Vec4(-489.0f, -197.0f, 14.0f, 0.0f), 1, 8.0f, "Human", 1, "Cher");
    Cher.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_general_affinities, 18);
    human_p->set_like_todo_table(cv_general_like_todos, 7);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
}

/*
================
level_init_calamityville_horror

Calamityville Horror: Bobby, Carol Anne, Steve and Gregg, who live in the haunted house, and a handyman.
The priest, the police and the witches come later
================
*/
void level_init_calamityville_horror()
{
    Npc *human_p;

    preload_character_resources("Sparkle", 1);
    preload_character_resources("Electrospasm", 1);
    preload_character_resources("Weatherwitch", 1);
    preload_character_resources("BlairWisp", 1);
    preload_character_resources("ClatterClaws", 1);

    memcpy(&ghosts[0], &ghost_sparkle, sizeof(ghost_s));
    memcpy(&ghosts[1], &ghost_electrospasm, sizeof(ghost_s));
    memcpy(&ghosts[2], &ghost_weatherwitch, sizeof(ghost_s));
    memcpy(&ghosts[3], &ghost_clatterclaws, sizeof(ghost_s));
    memcpy(&ghosts[4], &ghost_BlairWisp, sizeof(ghost_s));

    load_char_anim_bank("PS_COPFEM");
    load_char_anim_bank("CV_FATHER");
    load_char_anim_bank("CV_BOY");
    load_char_anim_bank("WORKMAN");

    max_ghosts = 5;
    num_ghosts = 4;
    num_humans = 5;

    memcpy(&humans[0], &human_Bobby, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 100.0f;

    memcpy(&humans[1], &human_Carol_Anne, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 100.0f;

    memcpy(&humans[2], &human_Steve, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 100.0f;

    memcpy(&humans[3], &human_Gregg, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 100.0f;

    memcpy(&humans[4], &human_Handyman, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 100.0f;

    human_p = new Npc;
    human_p->set_name("CV_Boy");
    object_mgr.add_object(human_p);
    human_p->init("CV_Boy", Vec4(-254.0f, -156.0f, -154.0f, 0.0f), 1, 8.0f, "Human", 1, "Bobby");
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_kids_affinities, 4);
    human_p->set_like_todo_table(cv_kids_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("CV_Girl");
    object_mgr.add_object(human_p);
    human_p->init("CV_Girl", Vec4(-313.0f, -156.0f, -126.0f, 0.0f), 1, 8.0f, "Human", 1, "CarolAnne");
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_kids_affinities, 4);
    human_p->set_like_todo_table(cv_kids_like_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("CV_Father");
    object_mgr.add_object(human_p);
    human_p->init("CV_Father", Vec4(210.0f, -324.0f, -189.0f, 0.0f), 1, 8.0f, "Human", 1, "Steve");
    humans[2].npc_handle = human_p->get_handle();
    human_p->set_like_todo_first_table(cv_steve_first_todos, 1);
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_general_affinities, 18);
    human_p->set_like_todo_table(cv_general_like_todos, 7);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("CV_Teenboy2");
    object_mgr.add_object(human_p);
    human_p->init("CV_Teenboy2", Vec4(0.0f, 0.0f, 0.0f, 0.0f), 1, 8.0f, "Human", 1, "Gregg");
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_general_affinities, 18);
    human_p->set_like_todo_table(cv_general_like_todos, 7);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("Workman");
    object_mgr.add_object(human_p);
    human_p->init("Workman", Vec4(-140.0f, -324.0f, -127.0f, 0.0f), 1, 8.0f, "Human", 1, "Handyman");
    humans[4].npc_handle = human_p->get_handle();
    human_p->set_like_todo_first_table(cv_handyman_first_todos, 2);
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_handyman_affinities, 10);
    human_p->set_like_todo_table(cv_handyman_like_todos, 2);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    g_panel_p->load_ghost_human_panel_level_resources();
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    current_floor = 1;
    hours_before_midnight = 3;
}

int replacement_student_idx = 0;

/*
================
init_circumstantial_evidence_actor_for_cellar

Gives a human of Circumstantial Evidence what to do in the cellar, and keeps it on floor 0
================
*/
void init_circumstantial_evidence_actor_for_cellar(int idx)
{
    Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[idx].npc_handle);    // our name

    human_p->set_affinity_table(circumstantial_evidence_all_affinities_cellar, 1);
    human_p->set_like_todo_table(circumstantial_evidence_cellar_like_todos_all, 2);
    humans[idx].cando_floor_check = 0;
}

/*
================
set_circumstantial_evidence_bht_cnt

Sets after how many seconds a human of Circumstantial Evidence is bored and hungry, and how often it goes to the toilet (bht).
With defaults the values depend on who it is and the other parameters are ignored
================
*/
void set_circumstantial_evidence_bht_cnt(int idx, float bf, float b, float h, int t, lbool defaults)
{
    if (defaults) {
        humans[idx].bored_factor = 0.75f;
        if (strcasecmp("Mandy", humans[idx].name) == 0 || strcasecmp("Kay", humans[idx].name) == 0) {
            humans[idx].bored = 120.0f;
            humans[idx].hungry = 180.0f;
            humans[idx].toilet = 4;
        } else {
            humans[idx].bored = 120.0f;
            humans[idx].hungry = 240.0f;
            humans[idx].toilet = 2;
        }
    } else {
        humans[idx].bored_factor = bf;
        humans[idx].bored = b;
        humans[idx].hungry = h;
        humans[idx].toilet = t;
    }
}

/*
================
init_circumstantial_evidence_students_leave

The students Norman, Harold and Belinda get what they do at the end of Circumstantial Evidence. Any of them can be NULL
================
*/
void init_circumstantial_evidence_students_leave(Actor *Norman_p, Actor *Harold_p, Actor *Belinda_p)
{
    Npc *human_p;

    if (Norman_p) {
        human_p = (Npc *) Norman_p;
        human_p->set_affinity_table(circumstantial_evidence_norman_affinities_end, 9);
        human_p->set_like_todo_table(circumstantial_evidence_norman_like_todos_end, 7);
        humans[human_p->m_panel_index].sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
        humans[human_p->m_panel_index].mind_control_cando = CANDO_TOILET;
        humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor
    }
    if (Harold_p) {
        human_p = (Npc *) Harold_p;
        human_p->set_affinity_table(circumstantial_evidence_harold_affinities_end, 9);
        human_p->set_like_todo_table(circumstantial_evidence_harold_like_todos_end, 7);
        humans[human_p->m_panel_index].sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
        humans[human_p->m_panel_index].cando_floor_check = -2;
    }
    if (Belinda_p) {
        human_p = (Npc *) Belinda_p;
        human_p->set_affinity_table(circumstantial_evidence_jennie_affinities_end, 9);
        human_p->set_like_todo_table(circumstantial_evidence_jennie_like_todos_end, 9);
        humans[human_p->m_panel_index].sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 240.0f, 3, 0);
        humans[human_p->m_panel_index].cando_floor_check = -2;
    }
}

/*
================
init_circumstantial_evidence_task1_done

Brings Mandy and Jennie into Circumstantial Evidence, when the first task is done
================
*/
void init_circumstantial_evidence_task1_done()
{
    Npc *human_p;
    Vec4 point6(-510.0f, -60.0f, -920.0f, 0.0f);
    Vec4 point7(-530.0f, -60.0f, -900.0f, 0.0f);

    human_s &Mandy = add_human_to_panel_array(human_Mandy, 0);    // our name
    Mandy.health = 100.0f;
    Mandy.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name(Mandy.name);
    object_mgr.add_object(human_p);
    human_p->init(Mandy.icon_name, point6, 1, 8.0f, "Human", 1, Mandy.name);
    Mandy.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_mandy_affinities, 6);
    human_p->set_like_todo_table(circumstantial_evidence_mandy_like_todos, 7);
    human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
    Mandy.sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 240.0f, 2, 0);
    Mandy.cando_floor_check = -2;      // only what is on the same floor

    human_s &Jennie = add_human_to_panel_array(human_Jennie, 0);    // our name
    Jennie.health = 100.0f;
    Jennie.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name(Jennie.name);
    object_mgr.add_object(human_p);
    human_p->init(Jennie.icon_name, point7, 1, 8.0f, "Human", 1, Jennie.name);
    Jennie.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_jennie_affinities, 6);
    human_p->set_like_todo_table(circumstantial_evidence_jennie_like_todos, 7);
    Jennie.sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 240.0f, 3, 0);
    Jennie.mind_control_cando = CANDO_TOILET;
    Jennie.cando_floor_check = -2;
}

/*
================
init_circumstantial_evidence_replacement_student

Brings the next of four more students into Circumstantial Evidence: Robby, Iain, Randy and Kay. With cellar the student does what there is to do in
the cellar. Returns how many have come so far
================
*/
int init_circumstantial_evidence_replacement_student(lbool cellar)
{
    Npc *human_p;

    if (replacement_student_idx >= 4) {
        return replacement_student_idx;
    }

    Vec4 point(-510.0f, -60.0f, -900.0f, 0.0f);

    switch (replacement_student_idx) {
    case 0: {
        human_s &Robby = add_human_to_panel_array(human_Robby, 0);
        Robby.health = 100.0f;
        Robby.resistance = 20.0f;

        human_p = new Npc;
        human_p->set_name(Robby.name);
        object_mgr.add_object(human_p);
        human_p->init(Robby.icon_name, point, 1, 8.0f, "Human", 1, Robby.name);
        Robby.npc_handle = human_p->get_handle();
        human_p->create_shadow(SHADOW_TYPE_DISC);

        if (cellar) {
            human_p->set_affinity_table(circumstantial_evidence_all_affinities_cellar, 1);
            human_p->set_like_todo_table(circumstantial_evidence_cellar_like_todos_all, 2);
            Robby.cando_floor_check = 0;
        } else {
            human_p->set_affinity_table(circumstantial_evidence_robby_affinities, 7);
            human_p->set_like_todo_table(circumstantial_evidence_robby_like_todos, 4);
            Robby.cando_floor_check = -2;       // only what is on the same floor
        }
        human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
        Robby.sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
        break;
    }
    case 1: {
        human_s &Iain = add_human_to_panel_array(human_Iain, 0);
        Iain.health = 100.0f;
        Iain.resistance = 20.0f;

        human_p = new Npc;
        human_p->set_name(Iain.name);
        object_mgr.add_object(human_p);
        human_p->init(Iain.icon_name, point, 1, 8.0f, "Human", 1, Iain.name);
        Iain.npc_handle = human_p->get_handle();
        human_p->create_shadow(SHADOW_TYPE_DISC);

        if (cellar) {
            human_p->set_affinity_table(circumstantial_evidence_all_affinities_cellar, 1);
            human_p->set_like_todo_table(circumstantial_evidence_cellar_like_todos_all, 2);
            Iain.cando_floor_check = 0;
        } else {
            human_p->set_affinity_table(circumstantial_evidence_iain_affinities, 6);
            human_p->set_like_todo_table(circumstantial_evidence_iain_like_todos, 3);
            Iain.cando_floor_check = -2;
        }
        human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
        Iain.sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
        break;
    }
    case 2: {
        human_s &Randy = add_human_to_panel_array(human_Randy, 0);
        Randy.health = 100.0f;
        Randy.resistance = 20.0f;

        human_p = new Npc;
        human_p->set_name(Randy.name);
        object_mgr.add_object(human_p);
        human_p->init(Randy.icon_name, point, 1, 8.0f, "Human", 1, Randy.name);
        Randy.npc_handle = human_p->get_handle();
        human_p->create_shadow(SHADOW_TYPE_DISC);

        if (cellar) {
            human_p->set_affinity_table(circumstantial_evidence_all_affinities_cellar, 1);
            human_p->set_like_todo_table(circumstantial_evidence_cellar_like_todos_all, 2);
            Randy.cando_floor_check = 0;
        } else {
            human_p->set_affinity_table(circumstantial_evidence_randy_affinities, 6);
            human_p->set_like_todo_table(circumstantial_evidence_randy_like_todos, 3);
            Randy.cando_floor_check = -2;
        }
        human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
        Randy.sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
        break;
    }
    case 3: {
        human_s &Kay = add_human_to_panel_array(human_Kay, 0);
        Kay.health = 100.0f;
        Kay.resistance = 20.0f;

        human_p = new Npc;
        human_p->set_name(Kay.name);
        object_mgr.add_object(human_p);
        human_p->init(Kay.icon_name, point, 1, 8.0f, "Human", 1, Kay.name);
        Kay.npc_handle = human_p->get_handle();
        human_p->create_shadow(SHADOW_TYPE_DISC);

        if (cellar) {
            human_p->set_affinity_table(circumstantial_evidence_all_affinities_cellar, 1);
            human_p->set_like_todo_table(circumstantial_evidence_cellar_like_todos_all, 2);
            Kay.cando_floor_check = 0;
        } else {
            human_p->set_affinity_table(circumstantial_evidence_kay_affinities, 6);
            human_p->set_like_todo_table(circumstantial_evidence_kay_like_todos, 3);
            Kay.cando_floor_check = -2;
        }
        human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
        Kay.sleep = 0.0f;
        set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 240.0f, 2, 0);
        break;
    }
    }

    return ++replacement_student_idx;
}

/*
================
init_circumstantial_evidence_task4_done

Brings Norman, Harold and Belinda into Circumstantial Evidence, when the fourth task is done
================
*/
void init_circumstantial_evidence_task4_done()
{
    Npc *human_p;
    Vec4 point6(-140.0f, -180.0f, -75.0f, 0.0f);
    Vec4 point7(-120.0f, -180.0f, -95.0f, 0.0f);

    human_s &Norman = add_human_to_panel_array(human_Norman, 0);    // our name
    Norman.health = 100.0f;
    Norman.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name(Norman.name);
    object_mgr.add_object(human_p);
    human_p->init(Norman.icon_name, point6, 1, 8.0f, "Human", 1, Norman.name);
    Norman.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_norman_affinities, 1);
    human_p->set_like_todo_table(circumstantial_evidence_norman_like_todos, 4);
    Norman.sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
    Norman.cando_floor_check = -2;      // only what is on the same floor

    human_s &Harold = add_human_to_panel_array(human_Harold, 0);    // our name
    Harold.health = 100.0f;
    Harold.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name(Harold.name);
    object_mgr.add_object(human_p);
    human_p->init(Harold.icon_name, point7, 1, 8.0f, "Human", 1, Harold.name);
    Harold.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_harold_affinities, 1);
    human_p->set_like_todo_table(circumstantial_evidence_harold_like_todos, 4);
    Harold.sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
    Harold.cando_floor_check = -2;

    human_s &Belinda = add_human_to_panel_array(human_Belinda, 0);    // our name
    Belinda.health = 100.0f;
    Belinda.resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name(Harold.name);                                 // BUG: sets Harold's name on Belinda
    object_mgr.add_object(human_p);
    human_p->init(Belinda.icon_name, point7, 1, 8.0f, "Human", 1, Belinda.name);
    Belinda.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_harold_affinities, 1);
    human_p->set_like_todo_table(circumstantial_evidence_harold_like_todos, 4);
    Belinda.sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
    Belinda.cando_floor_check = -2;
}

/*
================
level_init_circumstantial_evidence

Circumstantial Evidence begins with Bobby, Kevin and Vince. The tasks bring the other students. Flash is a ghost that has to be freed
================
*/
void level_init_circumstantial_evidence()
{
    replacement_student_idx = 0;

    preload_character_resources("Sparkle", 1);
    preload_character_resources("Boo", 1);
    preload_character_resources("BlairWisp", 1);
    preload_character_resources("MoonScream", 1);
    preload_character_resources("Flash", 1);

    memcpy(&ghosts[0], &ghost_sparkle, sizeof(ghost_s));
    memcpy(&ghosts[1], &ghost_boo, sizeof(ghost_s));
    memcpy(&ghosts[2], &ghost_BlairWisp, sizeof(ghost_s));
    memcpy(&ghosts[3], &ghost_moonscream, sizeof(ghost_s));
    memcpy(&ghosts[4], &ghost_Flash, sizeof(ghost_s));
    num_ghosts = max_ghosts = 5;

    memcpy(&humans[0], &human_Bobby1, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 20.0f;

    memcpy(&humans[1], &human_Kevin, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 20.0f;

    memcpy(&humans[2], &human_Vince, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 20.0f;

    num_humans = 3;

    g_panel_p->load_ghost_human_panel_level_resources();

    Vec4 point0(-510.0f, -60.0f, -980.0f, 0.0f);
    Vec4 point1(-530.0f, -60.0f, -960.0f, 0.0f);
    Vec4 point2(-550.0f, -60.0f, -940.0f, 0.0f);
    Npc *human_p;

    preload_character_resources("FratBoy1", 0);
    preload_character_resources("FratBoy2", 0);
    preload_character_resources("FratBoy3", 0);
    preload_character_resources("FratGeek2", 0);
    preload_character_resources("Priest", 0);

    human_p = new Npc;
    human_p->set_name(humans[0].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[0].icon_name, point0, 1, 8.0f, "Human", 1, humans[0].name);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_bobby1_affinities, 5);
    human_p->set_like_todo_table(circumstantial_evidence_bobby1_like_todos, 6);
    human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
    humans[human_p->m_panel_index].sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
    humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor

    human_p = new Npc;
    human_p->set_name(humans[1].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[1].icon_name, point1, 1, 8.0f, "Human", 1, humans[1].name);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_kevin_affinities, 5);
    human_p->set_like_todo_table(circumstantial_evidence_kevin_like_todos, 6);
    human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
    humans[human_p->m_panel_index].sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
    humans[human_p->m_panel_index].cando_floor_check = -2;

    human_p = new Npc;
    human_p->set_name(humans[2].name);
    object_mgr.add_object(human_p);
    human_p->init(humans[2].icon_name, point2, 1, 8.0f, "Human", 1, humans[2].name);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(circumstantial_evidence_vince_affinities, 6);
    human_p->set_like_todo_table(circumstantial_evidence_vince_like_todos, 5);
    human_p->set_like_todo_first_table(circumstantial_evidence_first_todos, 7);
    humans[human_p->m_panel_index].sleep = 0.0f;
    set_circumstantial_evidence_bht_cnt(human_p->m_panel_index, 0.75f, 120.0f, 180.0f, 4, 0);
    humans[human_p->m_panel_index].mind_control_cando = CANDO_TOILET;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    preload_character_resources("SororityGirl1", 0);
    preload_character_resources("TeenWitch1", 0);
    preload_character_resources("FratBoy4", 0);
    preload_character_resources("FratBoy5", 0);
    preload_character_resources("FratBoy6", 0);
    preload_character_resources("SororityGirl2", 0);

    current_floor = 1;
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 3;

    num_ghosts = 4;
}

/*
================
ghost_breakers_can_unlock_door

Actor::m_can_unlock_door_callback in Ghostbreakers: only a human with the keys gets through a locked door. Anybody else gives up a way that leads
through it
================
*/
bool ghost_breakers_can_unlock_door(Actor *actor_p, GeometryObject *door_p)
{
    bool door_will_open = humans[actor_p->m_panel_index].carrying_objects & CARRY_KEY;

    if (!door_will_open) {
        actor_p->stop_findpath_if_needs_to_go_through_door_and_its_not_already_open(door_p);
    }

    return door_will_open;
}

/*
================
gb_add_new_mortal

Brings a visitor into Ghostbreakers. The numbers 8 to 14 go on from the eight humans who are there at the start
================
*/
void gb_add_new_mortal(int human_number)
{
    human_s human_data;
    float resistance = 0.0f;
    char *name;
    Npc *human_p;

    switch (human_number) {
    case 8:
        human_data = human_Bob;
        resistance = 40.0f;
        name = "FratGeek1";
        break;
    case 9:
        human_data = human_Cheryl;
        resistance = 30.0f;
        name = "GM_Sister";
        break;
    case 10:
        human_data = human_Marion;
        resistance = 20.0f;
        name = "EN_ParaPsycho";
        break;
    case 11:
        human_data = human_Alan;
        resistance = 40.0f;
        name = "DF_Hench4";
        break;
    case 12:
        human_data = human_Keiron;
        resistance = 50.0f;
        name = "FratGeek3";
        break;
    case 13:
        human_data = human_Sam;
        resistance = 60.0f;
        name = "GM_TeenRebel_Girl";
        break;
    case 14:
        human_data = human_Lindsay;
        resistance = 30.0f;
        name = "SH_Eldest_Daughter";
        break;
    }

    human_s &Mortal = add_human_to_panel_array(human_data, 1);    // our name
    Mortal.health = 100.0f;
    Mortal.resistance = resistance;

    human_p = new Npc;
    human_p->set_name(name);
    object_mgr.add_object(human_p);
    human_p->init(name, Vec4(-6.0f, -52.0f, 418.0f, 0.0f), 1, 8.0f, "Human", 1, Mortal.name);
    Mortal.npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(cv_priest1_affinities, 9);
    human_p->set_like_todo_table(ghost_breakers_visitor_like_todos, 3);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].scare_reaction_flags = 1;
}

/*
================
level_init_ghost_breakers

Ghostbreakers: the police officers Haid and Sutton, the Ghostbreakers Ralph, Gerhard, Michael and Tomas, who all have keys, and Sally and Harry
================
*/
void level_init_ghost_breakers()
{
    Npc *human_p;

    preload_character_resources("Lucky", 1);
    memcpy(&ghosts[0], &ghost_lucky, sizeof(ghost_s));

    preload_character_resources("Knuckles", 1);
    memcpy(&ghosts[1], &ghost_knuckles, sizeof(ghost_s));

    preload_character_resources("Cogjammer", 1);
    memcpy(&ghosts[2], &ghost_cogjammer, sizeof(ghost_s));

    preload_character_resources("Static", 1);
    memcpy(&ghosts[3], &ghost_breakers_Static, sizeof(ghost_s));

    preload_character_resources("BlueMurder", 1);
    memcpy(&ghosts[4], &ghost_bluemurder, sizeof(ghost_s));

    load_char_anim_bank("PS_COPFAT");
    load_char_anim_bank("PS_COPFEM");
    load_char_anim_bank("GHOULSRUS_FAT");

    max_ghosts = num_ghosts = 5;
    num_humans = 8;

    memcpy(&humans[0], &human_OfficerHaid, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 60.0f;

    memcpy(&humans[1], &human_OfficerSutton, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 40.0f;

    memcpy(&humans[2], &human_Ralph, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 70.0f;

    memcpy(&humans[3], &human_Gerhard, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 60.0f;

    memcpy(&humans[4], &human_Michael, sizeof(human_s));
    humans[4].health = 100.0f;
    humans[4].resistance = 50.0f;

    memcpy(&humans[5], &human_Tomas, sizeof(human_s));
    humans[5].health = 100.0f;
    humans[5].resistance = 80.0f;

    memcpy(&humans[6], &human_Sally, sizeof(human_s));
    humans[6].health = 100.0f;
    humans[6].resistance = 80.0f;

    memcpy(&humans[7], &human_Harry, sizeof(human_s));
    humans[7].health = 40.0f;
    humans[7].resistance = 20.0f;

    human_p = new Npc;
    human_p->set_name("PS_CopFat");
    object_mgr.add_object(human_p);
    human_p->init("PS_CopFat", Vec4(242.0f, -178.0f, 165.0f, 1.0f), 1, 8.0f, "Human", 1, "Haid");
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_affinities, 1);
    human_p->set_like_todo_table(commander_barracks_too_far_like_todos, 6);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;    // the keys
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("PS_CopFem");
    object_mgr.add_object(human_p);
    human_p->init("PS_CopFem", Vec4(49.0f, -36.0f, 13.0f, 1.0f), 1, 8.0f, "Human", 1, "Sutton");
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_affinities, 1);
    human_p->set_like_todo_table(commander_barracks_too_far_like_todos, 6);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Fat");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Fat", Vec4(268.0f, -36.0f, 54.0f, 1.0f), 1, 8.0f, "Human", 1, "Ralph");
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_affinities, 1);
    human_p->set_like_todo_table(ghost_breaker_like_todos, 2);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Thin");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Thin", Vec4(362.0f, -36.0f, 234.0f, 1.0f), 1, 8.0f, "Human", 1, "Gerhard");
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_affinities, 1);
    human_p->set_like_todo_table(ghost_breaker_like_todos, 2);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Fem");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Fem", Vec4(309.0f, -178.0f, 168.0f, 1.0f), 1, 8.0f, "Human", 1, "Michael");
    humans[4].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_affinities, 1);
    human_p->set_like_todo_table(ghost_breaker_like_todos, 2);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("GhoulsRUs_Thin");
    object_mgr.add_object(human_p);
    human_p->init("GhoulsRUs_Thin", Vec4(-421.0f, -36.0f, 34.0f, 1.0f), 1, 8.0f, "Human", 1, "Tomas");
    humans[5].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_affinities, 1);
    human_p->set_like_todo_table(ghost_breaker_like_todos, 2);
    human_p->m_can_unlock_door_callback = ghost_breakers_can_unlock_door;
    humans[human_p->m_panel_index].carrying_objects |= CARRY_KEY;
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("WuClan1");
    object_mgr.add_object(human_p);
    human_p->init("WuClan1", Vec4(139.0f, -178.0f, -221.0f, 1.0f), 1, 8.0f, "Human", 1, "Sally");
    humans[6].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_sally_affinities, 1);
    human_p->set_like_todo_table(commander_barracks_too_far_like_todos, 6);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    human_p = new Npc;
    human_p->set_name("GM_BrotherA");
    object_mgr.add_object(human_p);
    human_p->init("GM_BrotherA", Vec4(259.0f, -178.0f, -199.0f, 1.0f), 1, 8.0f, "Human", 1, "Harry");
    humans[7].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(ghost_breakers_harry_affinities, 1);
    human_p->set_like_todo_table(commander_barracks_too_far_like_todos, 6);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 4;
    humans[human_p->m_panel_index].hungry = 120.0f;

    g_panel_p->load_ghost_human_panel_level_resources();
    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 3;
}

/*
================
level_init_dummy

The start of the levels that were never made: no ghosts and no humans
================
*/
void level_init_dummy()
{
    max_ghosts = num_ghosts = 0;
    num_humans = 0;

    sound_mgr.play_music_stream("level_start_1", true);

    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;
    hours_before_midnight = 1;
}
