// AIHuman.cpp -- what the people of a level think: what they do next, where they go for it, and how they take a fright

#include "library.h"
#include "names.h"
#include "functions.h"
#include "globals.h"
#include "Object.h"
#include "entity.h"
#include "FileMgr.h"
#include "Actor.h"
#include "ParticleSystem.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "BaseAI.h"
#include "SceneGraph.h"
#include "Findpath.h"
#include "game.h"
#include "List.h"
#include "geom3d.h"
#include "logging.h"

// What people can do, step by step. The second value of a sound is how loud it is, up to 255. CANDO_WAIT_COUNT counts frames,
// CANDO_WAIT_COUNT_SEC the 65,535th part of a second. A function returns 1 when the next step can follow
can_dos_s cando_null[] = { { CANDO_TERMINATE, 0, 0 } };

can_dos_s cando_light_on_off[] = {
    { CANDO_START_ANIM, ANIM_LIGHT_ON_OFF, 0 },
    { CANDO_WAIT_COUNT, 40, 0 },
    { CANDO_SOUND, SFX_LIGHTSWITCH_OFF, 63 },
    { CANDO_FUNCTION, (int) cando_switch_light, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_tv_on[] = {
    { CANDO_START_ANIM, ANIM_TURN_ON_TV, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_LIGHTSWITCH_ON, 127 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wash_hands[] = {
    { CANDO_START_ANIM, ANIM_WASH_HANDS, 0 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_SOUND, SFX_WASHHANDS, 63 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_dry_hands[] = {
    { CANDO_START_ANIM, ANIM_WASH_HANDS, 0 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_SOUND, SFX_WASHHANDS, 63 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_look_mirror[] = {
    { CANDO_START_ANIM, ANIM_LOOK_MIRROR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_fridge[] = {
    { CANDO_START_ANIM, ANIM_OPEN_FRIDGE_DOOR, 0 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_FUNCTION, (int) cando_open_fridge_door, 0 },
    { CANDO_SOUND, SFX_FRIDGE_OPEN, 63 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FRIDGE, 0 },
    { CANDO_FUNCTION, (int) cando_increase_toilet, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_CLOSE_FRIDGE_DOOR, 0 },
    { CANDO_SOUND, SFX_FRIDGE_CLOSE, 63 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_close_fridge_door, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sit_couch[] = {
    { CANDO_START_ANIM, ANIM_SIT_DOWN_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_WAIT_COUCH, 0 },
    { CANDO_FUNCTION, (int) cando_set_bored, 120 },
    { CANDO_FUNCTION, (int) cando_wait_bored_hungry_toilet, 0 },
    { CANDO_START_ANIM, ANIM_SIT_UP_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_bloke_toilet[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 0 },
    { CANDO_START_ANIM, ANIM_GET_ON_TOILET, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_URINATE, 80 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLUSH_TOILET, 0 },
    { CANDO_WAIT_COUNT, 190, 0 },
    { CANDO_FUNCTION, (int) cando_check_toilet_flush, 0 },
    { CANDO_SOUND, SFX_TOILET, 127 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 1 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_toilet[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 0 },
    { CANDO_FUNCTION, (int) cando_set_toilet_door_opens, 0 },
    { CANDO_START_ANIM, ANIM_GET_ON_TOILET, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_SOUND, SFX_URINATE, 80 },
    { CANDO_START_ANIM, ANIM_WAIT_ON_TOILET, 0 },
    { CANDO_WAIT_COUNT, 500, 0 },
    { CANDO_START_ANIM, ANIM_GET_OFF_TOILET, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLUSH_TOILET, 0 },
    { CANDO_WAIT_COUNT, 190, 0 },
    { CANDO_FUNCTION, (int) cando_check_toilet_flush, 0 },
    { CANDO_SOUND, SFX_TOILET, 127 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_toilet_door_opens, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 1 },
    { CANDO_FUNCTION, (int) cando_set_attractable, 1 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stand_toilet[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 0 },
    { CANDO_FUNCTION, (int) cando_set_toilet_door_opens, 0 },
    { CANDO_START_ANIM, ANIM_GET_ON_TOILET, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_SOUND, SFX_URINATE, 80 },
    { CANDO_START_ANIM, ANIM_WAIT_ON_TOILET, 0 },
    { CANDO_WAIT_COUNT, 500, 0 },
    { CANDO_START_ANIM, ANIM_GET_OFF_TOILET, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLUSH_TOILET, 0 },
    { CANDO_WAIT_COUNT, 190, 0 },
    { CANDO_FUNCTION, (int) cando_check_toilet_flush, 0 },
    { CANDO_SOUND, SFX_TOILET, 127 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_toilet_door_opens, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 1 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stop_think[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_dance_music_off[] = {
    { CANDO_FUNCTION, (int) cando_set_bored, 30 },
    { CANDO_START_ANIM, ANIM_DANCE, 0 },
    { CANDO_FUNCTION, (int) cando_wait_bored_hungry_toilet, 0 },
    { CANDO_START_ANIM, ANIM_TURN_ON_TV, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_FUNCTION, (int) cando_switch_hi_fi, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_music_on_dance[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_hi_fi_on, (int) cando_dance_music_off },
    { CANDO_FUNCTION, (int) cando_wake_people_a_little, 0 },
    { CANDO_START_ANIM, ANIM_TURN_ON_TV, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_SOUND, SFX_LIGHTSWITCH_ON, 127 },
    { CANDO_FUNCTION, (int) cando_switch_hi_fi, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_bored, 30 },
    { CANDO_START_ANIM, ANIM_DANCE, 0 },
    { CANDO_FUNCTION, (int) cando_wait_bored_hungry_toilet, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_dance_macabre[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_START_ANIM, ANIM_DANCE_MACABRE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_DANCE_MACABRE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_DANCE_MACABRE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_just_think[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_magic_attract[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_ende[] = {
    { CANDO_WAIT_COUNT, 5, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sleep[] = {
    { CANDO_START_ANIM, ANIM_SLEEP, 0 },
    { CANDO_WAIT_COUNT, 9999999, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wakeup_left_scared[] = {
    { CANDO_START_ANIM, ANIM_LIE_TO_SIT_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_JUMPUP_FROM_SIT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wakeup_right_scared[] = {
    { CANDO_START_ANIM, ANIM_LIE_TO_SIT_RIGHT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_JUMPUP_FROM_SIT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wakeup_upright_scared[] = {
    { CANDO_START_ANIM, ANIM_JUMPUP_FROM_SIT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_telephone[] = {
    { CANDO_START_ANIM, ANIM_USE_PHONE, 0 },
    { CANDO_WAIT_COUNT, 75, 0 },
    { CANDO_SOUND, SFX_PHONEDIAL, 127 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_look_and_shrug[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_FUNCTION, (int) cando_align_to_point, 0 },
    { CANDO_WAIT_COUNT, 5, 0 },
    { CANDO_FUNCTION, (int) cando_check_turn, 0 },
    { CANDO_START_ANIM, ANIM_STAND_LOOK_LISTEN, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_look_and_question[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_FUNCTION, (int) cando_align_to_point, 0 },
    { CANDO_WAIT_COUNT, 5, 0 },
    { CANDO_FUNCTION, (int) cando_check_turn, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SLIGHT_SUPRISE, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_jump_and_look[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_FUNCTION, (int) cando_align_to_point, 0 },
    { CANDO_WAIT_COUNT, 5, 0 },
    { CANDO_FUNCTION, (int) cando_check_turn, 0 },
    { CANDO_START_ANIM, ANIM_STAND_JUMP_SHOCKED, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_look_and_scream[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_FUNCTION, (int) cando_align_to_point, 0 },
    { CANDO_WAIT_COUNT, 5, 0 },
    { CANDO_FUNCTION, (int) cando_check_turn, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_SCREAM, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_scream[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_SCREAM, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_COUNT, 40, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_multi_scream[] = {
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_START_ANIM, ANIM_STAND_CROUCH_SHIVER, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_IN_CROUCH, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_CRY_4, 200 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_START_ANIM, ANIM_STAND_GETUP_FROM_CROUCH, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_multi_scream_feint[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_START_ANIM, ANIM_STAND_CROUCH_SHIVER, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_IN_CROUCH, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_START_ANIM, ANIM_STAND_FAINT_ON_FLOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_LIE_ON_FLOOR, 0 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_START_ANIM, ANIM_STAND_GETUP_FROM_FLOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_react_laugh[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_START_ANIM, ANIM_STAND_LAUGH, 0 },
    { CANDO_SOUND, SFX_VALLEYGIRL_NEUTRAL_LAUGH_3, 127 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_check_shelf[] = {
    { CANDO_START_ANIM, ANIM_CHECK_SHELF, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_use_axe[] = {
    { CANDO_START_ANIM, ANIM_USE_AXE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_axe[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_AXE, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object, (int) "LOD0_12O_AXE" },
    { CANDO_FUNCTION, (int) cando_pickup_axe_func, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, CARRY_AXE },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_OPEN_TD },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sleep_left[] = {
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_LIE_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_state, 0 },
    { CANDO_FUNCTION, (int) cando_clear_sleep_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_value_if_fwab, 30 },
    { CANDO_FUNCTION, (int) cando_set_sleep_direction, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_duration, 0 },
    { CANDO_START_ANIM, ANIM_LIE_TO_SIT_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sleep_right[] = {
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_LIE_RIGHT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_state, 0 },
    { CANDO_FUNCTION, (int) cando_clear_sleep_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_value_if_fwab, 30 },
    { CANDO_FUNCTION, (int) cando_set_sleep_direction, 1 },
    { CANDO_FUNCTION, (int) cando_set_sleep_duration, 0 },
    { CANDO_START_ANIM, ANIM_LIE_TO_SIT_RIGHT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_eat_pizza_after_sat_down[] = {
    { CANDO_WAIT_COUNT, 4500, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_hide_pizza_box, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_set_eating_pizza, 0 },
    { CANDO_START_ANIM, ANIM_SIT_AT_DESK_TO_STAND_LEFT, 0 },
    { CANDO_FUNCTION, (int) cando_rotate_90_anticlockwise, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_thought_bubble, (int) &bubble_door_id },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_CLOSE_DOORS },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_keep_doors_open, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_shut_open_doors, 1 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sit_at_desk_left[] = {
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_AT_DESK_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) ObjectiveFreeWillyAndBilly::cando_is_level_fwab_and_eating_pizza, (int) cando_eat_pizza_after_sat_down },
    { CANDO_WAIT_COUNT, 1000, 0 },
    { CANDO_START_ANIM, ANIM_SIT_AT_DESK_TO_STAND_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sit_at_desk_right[] = {
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_AT_DESK_RIGHT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_WAIT_COUNT, 1000, 0 },
    { CANDO_START_ANIM, ANIM_SIT_AT_DESK_TO_STAND_RIGHT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_fix_light_anims[] = {
    { CANDO_FUNCTION, (int) cando_fix_light_camera, 0 },
    { CANDO_START_ANIM, ANIM_CHECK_SHELF, 0 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_FUNCTION, (int) cando_fix_light, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_force_next_cando, CANDO_OPEN_TD },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_find_insecticide[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object, (int) "LOD0_11O_R7_INSECTISIDE" },
    { CANDO_FUNCTION, (int) cando_pick_up_object, 2 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_USE_INSECTISIDE },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_key[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, CARRY_KEY },
    { CANDO_FUNCTION, (int) cando_hide_object2, (int) "KEY01" },
    { CANDO_FUNCTION, (int) cando_pickup_key_next_cando, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_book_fwab[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "OLDBOOK" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_MEDITATE },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_meditate[] = {
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_state, 0 },
    { CANDO_FUNCTION, (int) cando_set_sleep_direction, -1 },
    { CANDO_FUNCTION, (int) cando_set_sleep_value, 100 },
    { CANDO_FUNCTION, (int) cando_set_sleep_duration, 100 },
    { CANDO_FUNCTION, (int) cando_set_sleep_value, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PLACE_BOOK },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_book[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_level_free_willy_and_billy, (int) cando_pickup_book_fwab },
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "OLDBOOK" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_place_book[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_show_object2_same_sector, (int) "OLDBOOK" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_search_medium_shelf[] = {
    { CANDO_START_ANIM, ANIM_SEARCH_MEDIUM_SHELF, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_search_chest_of_drawers[] = {
    { CANDO_START_ANIM, ANIM_SEARCH_CHEST_OF_DRAWERS, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_search_under_bed[] = {
    { CANDO_START_ANIM, ANIM_SEARCH_UNDER_BED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_search_pirate_chest[] = {
    { CANDO_START_ANIM, ANIM_SEARCH_PIRATE_CHEST, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_search_wardrobe[] = {
    { CANDO_START_ANIM, ANIM_SEARCH_WARDROBE, 0 },
    { CANDO_WAIT_COUNT, 150, 0 },
    { CANDO_FUNCTION, (int) cando_open_special_door, 0 },
    { CANDO_WAIT_COUNT, 250, 0 },
    { CANDO_FUNCTION, (int) cando_close_special_door, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_curious_one[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_curious_two[] = {
    { CANDO_START_ANIM, ANIM_STAND_LOOK_LISTEN, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_unlocked_chest[] = {
    { CANDO_FUNCTION, (int) cando_masterclass_camera_for_chest, 0 },
    { CANDO_FUNCTION, (int) cando_haunting101_camera_for_chest, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_START_ANIM, ANIM_OPEN_TRAP_DOOR, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 150, 0 },
    { CANDO_FUNCTION, (int) cando_open_chest_lid, 1 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_JUMP_SHOCKED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_CROUCH_SHIVER, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_IN_CROUCH, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_START_ANIM, ANIM_STAND_GETUP_FROM_CROUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_unlock_chest_with_axe[] = {
    { CANDO_START_ANIM, ANIM_USE_AXE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_unlocked_chest }
};

can_dos_s cando_locked_chest[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_mortal_carrying_key, (int) cando_unlocked_chest },
    { CANDO_JUMP_IF_TRUE, (int) cando_is_mortal_carrying_axe, (int) cando_unlock_chest_with_axe },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_scared[] = {
    { CANDO_FUNCTION, (int) cando_check_not_stand, 0 },
    { CANDO_START_ANIM, ANIM_STAND_CROUCH_SHIVER, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_IN_CROUCH, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_CRY_2, 200 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_CRY_4, 200 },
    { CANDO_WAIT_COUNT, 75, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_CRY_6, 200 },
    { CANDO_WAIT_COUNT, 75, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_CRY_8, 200 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_attract_one[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_attract_two[] = {
    { CANDO_START_ANIM, ANIM_STAND_LOOK_LISTEN, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_attract_three[] = {
    { CANDO_START_ANIM, ANIM_STAND_LOOK_LISTEN, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_LOOK_LISTEN, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_use_insecticide[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_set_attractable, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_insecticide_camera, 0 },
    { CANDO_START_ANIM, ANIM_SPRAYCAN, 0 },
    { CANDO_WAIT_COUNT, 30, 0 },
    { CANDO_FUNCTION, (int) cando_add_spray, 0 },
    { CANDO_SOUND, SFX_SF_SPRAY, 200 },
    { CANDO_WAIT_COUNT, 120, 0 },
    { CANDO_FUNCTION, (int) cando_kill_wasps, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_power_callback, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_use_axe_open_trap_door[] = {
    { CANDO_START_ANIM, ANIM_USE_AXE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_OPEN_TRAP_DOOR, 0 },
    { CANDO_FUNCTION, (int) cando_open_trap_door_func, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_open_trap_door[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_check_trap_doors_open, (int) cando_curious_one },
    { CANDO_JUMP_IF_TRUE, (int) cando_is_mortal_carrying_key_trap_door, (int) cando_use_axe_open_trap_door },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_summoners_book[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_set_game_camera, 4 },
    { CANDO_FUNCTION, (int) cando_hide_summoners_book, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_DWBOOK },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_put_down_summoners_book[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_move_and_show_summoners_book, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_summoning[] = {
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_START_ANIM, ANIM_STAND_NORMAL, 0 },
    { CANDO_FUNCTION, (int) cando_at_target, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_summoning_loop, (int) cando_summoning },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 1 },
    { CANDO_FUNCTION, (int) cando_at_target, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_summoning_two[] = {
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_START_ANIM, ANIM_STAND_NORMAL, 0 },
    { CANDO_FUNCTION, (int) cando_at_target, 2 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_summoning_two_loop, (int) cando_summoning_two },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_WAIT_COUNT, 400, 0 },
    { CANDO_FUNCTION, (int) cando_start_particle_effect_on_book, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_init_darkling, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_4, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_5, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 1 },
    { CANDO_FUNCTION, (int) cando_at_target, 4 },
    { CANDO_WAIT_COUNT, 99999, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_calm_effect[] = {
    { CANDO_START_ANIM, ANIM_CHILLOUT_1, 0 },
    { CANDO_WAIT_COUNT, 30, 0 },
    { CANDO_FUNCTION, (int) cando_reset_y_offsets, 0 },
    { CANDO_FUNCTION, (int) cando_set_y_offset_state, 1 },
    { CANDO_FUNCTION, (int) cando_set_max_y_offset, 10 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_CHILLOUT_2, 0 },
    { CANDO_WAIT_COUNT, 400, 0 },
    { CANDO_START_ANIM, ANIM_CHILLOUT_3, 0 },
    { CANDO_WAIT_COUNT, 30, 0 },
    { CANDO_FUNCTION, (int) cando_set_max_y_offset, 0 },
    { CANDO_FUNCTION, (int) cando_set_y_offset_state, 3 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_reset_y_offsets, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_summoning_doc[] = {
    { CANDO_START_ANIM, ANIM_GUN_THREAT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_HOLD_UP_GUN, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SHOUT_AND_SCREAM, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_TALK_A_BIT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_summoning_make_mortals_leave_loop, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_use_putdown_axe[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_AXE, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object, (int) "LOD0_12O_AXE" },
    { CANDO_FUNCTION, (int) cando_pickup_axe_func, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_USE_AXE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_USE_AXE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_USE_AXE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_PICK_UP_AXE, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_FUNCTION, (int) cando_show_object, (int) "LOD0_12O_AXE" },
    { CANDO_FUNCTION, (int) cando_putdown_axe_func, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_bless_grave[] = {
    { CANDO_FUNCTION, (int) cando_bless_grave_camera, 0 },
    { CANDO_FUNCTION, (int) cando_set_attractable, 0 },
    { CANDO_START_ANIM, ANIM_PRIEST_HOLD_OUT_CROSS, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_CHANT, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_worm_effect_to_brigit, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_blessing, 0 },
    { CANDO_START_ANIM, ANIM_DETECT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_attractable, 1 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sit_upright[] = {
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_AT_DESK_IDLE_LOOP, 0 },
    { CANDO_WAIT_COUNT, 1000, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_sit_loop2[] = {
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_START_ANIM, ANIM_SIT_AT_DESK_IDLE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_if_finished, (int) cando_sit_loop2 },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_FUNCTION, (int) cando_set_attractable, 1 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_to_attention_salute_at_ease[] = {
    { CANDO_START_ANIM, ANIM_ARMY_TO_ATTENTION, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_ARMY_SALUTE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_ARMY_AT_EASE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_sit_loop2 }
};

can_dos_s cando_sit_loop1[] = {
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_START_ANIM, ANIM_SIT_AT_DESK_IDLE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_salute_for_loop, (int) cando_sit_loop1 },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_to_attention_salute_at_ease }
};

can_dos_s cando_sit_and_wait[] = {
    { CANDO_FUNCTION, (int) cando_set_attractable, 0 },
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_salute_for_jump, (int) cando_to_attention_salute_at_ease },
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_sit_loop1 }
};

can_dos_s cando_prisoner_pick_up_cell_key[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OFF_FLOOR, 0 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_pick_up_cell_key, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_set_prisoner_free, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_IM_FREE_3 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_set_me_free2[] = {
    { CANDO_JUMP_IF_TRUE, (int) ObjectiveFreeWillyAndBilly::cando_check_key_in_cell_and_not_being_recovered, (int) cando_prisoner_pick_up_cell_key },
    { CANDO_START_ANIM, ANIM_CANT_OPEN_DOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_grab_key[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OFF_FLOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_set_me_free2 }
};

can_dos_s cando_try_to_grab_key[] = {
    { CANDO_JUMP_IF_TRUE, (int) ObjectiveFreeWillyAndBilly::cando_check_key_in_cell_and_not_being_recovered, (int) cando_grab_key },
    { CANDO_START_ANIM, ANIM_SEARCH_UNDER_BED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_set_me_free2 }
};

can_dos_s cando_set_me_free[] = {
    { CANDO_JUMP_IF_TRUE, (int) ObjectiveFreeWillyAndBilly::cando_actor_not_in_jail_cell_2, (int) cando_set_me_free2 },
    { CANDO_JUMP_IF_TRUE, (int) ObjectiveFreeWillyAndBilly::cando_check_key_on_floor, (int) cando_try_to_grab_key },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_set_me_free2 }
};

can_dos_s cando_officer_recover_cell_key[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OFF_FLOOR, 0 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_pick_up_cell_key, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_REPLACE_KEY },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_officer_replace_cell_key[] = {
    { CANDO_START_ANIM, ANIM_GRAB_OBJECT, 0 },
    { CANDO_WAIT_COUNT, 20, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_officer_replace_cell_key_on_wall, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wait_4eva[] = {
    { CANDO_WAIT_COUNT, 20, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_wait_4eva }
};

can_dos_s cando_hide[] = {
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_set_hidden, 1 },
    { CANDO_START_ANIM, ANIM_STAND_CROUCH_SHIVER, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_wait_4eva }
};

can_dos_s cando_pickup_evidence[] = {
    { CANDO_FUNCTION, (int) cando_pickup_evidence_camera, 0 },
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, CARRY_EVIDENCE },
    { CANDO_FUNCTION, (int) cando_pickup_evidence_func, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_paper[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "PICKUP_EVIDENCE" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_put_down_evidence1[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_put_down_object, CARRY_EVIDENCE },
    { CANDO_FUNCTION, (int) cando_putdown_evidence, 1 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_put_down_evidence2[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_put_down_object, CARRY_EVIDENCE },
    { CANDO_FUNCTION, (int) cando_putdown_evidence, 2 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_put_down_evidence3[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_put_down_object, CARRY_EVIDENCE },
    { CANDO_FUNCTION, (int) cando_putdown_evidence, 3 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_spanner[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, 16 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "PICKUP_SPANNER" },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_FIX_GENERATOR },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_screwdriver[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, 256 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "SCREWDRIVER" },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_FIX_LIGHT },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_fix_generator[] = {
    { CANDO_START_ANIM, ANIM_FIX_GENERATOR_1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FIX_GENERATOR_2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FIX_GENERATOR_3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FIX_GENERATOR_4, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FIX_GENERATOR_5, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_patrol_point[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_curious_two },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_place_toilet_roll[] = {
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_shut_open_doors, 0 },
    { CANDO_FUNCTION, (int) cando_clear_brainwave_bubble, 0 },
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_show_object2_same_sector, (int) "PICKUP_TROLLz" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_use_toilet_fwab[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 0 },
    { CANDO_FUNCTION, (int) cando_set_toilet_door_opens, 0 },
    { CANDO_START_ANIM, ANIM_GET_ON_TOILET, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_SOUND, SFX_URINATE, 80 },
    { CANDO_START_ANIM, ANIM_WAIT_ON_TOILET, 0 },
    { CANDO_WAIT_COUNT, 2000, 0 },
    { CANDO_START_ANIM, ANIM_GET_OFF_TOILET, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLUSH_TOILET, 0 },
    { CANDO_WAIT_COUNT, 190, 0 },
    { CANDO_FUNCTION, (int) cando_check_toilet_flush, 0 },
    { CANDO_SOUND, SFX_TOILET, 127 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_toilet_door_opens, 1 },
    { CANDO_FUNCTION, (int) cando_can_talk_flag, 1 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_keep_doors_open, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_shut_open_doors, 1 },
    { CANDO_FUNCTION, (int) cando_set_thought_bubble, (int) &bubble_door_id },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PLACE_TOILET_ROLL },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_use_toilet[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_level_free_willy_and_billy, (int) cando_use_toilet_fwab },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_toilet_roll_fwab[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "PICKUP_TROLLz" },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_keep_doors_open, 1 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_USE_TOILET },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_toilet_roll[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_level_free_willy_and_billy, (int) cando_pickup_toilet_roll_fwab },
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, 64 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "PICKUP_TROLL" },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_USE_TOILET },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_knife_and_fork[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, 128 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "PICKUP_KNIFE" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_menu[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object2_same_sector, (int) "MENU" },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PHONE_FOR_PIZZA },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_putdown_menu[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_show_object2_same_sector, (int) "MENU" },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_pickup_pizza[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OFF_FLOOR_BOTH_HANDS, 0 },
    { CANDO_WAIT_COUNT, 70, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_hide_pizza_box, 1 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PLACE_PIZZA },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_place_pizza[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_show_pizza_box, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_set_eating_pizza, 1 },
    { CANDO_FUNCTION, (int) cando_set_got_to_do_cando, CANDO_SIT_AT_DESK_LEFT },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_close_doors[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_brainwave_bubble, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_keep_doors_open, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_shut_open_doors, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PATROL_POINT },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_brief[] = {
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_if_finished, (int) cando_brief },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wait_start_brief[] = {
    { CANDO_START_ANIM, ANIM_STAND_NORMAL, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_if_finished, (int) cando_wait_start_brief },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_read_evidence[] = {
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_set_level_task_flag, 8 },
    { CANDO_FUNCTION, (int) cando_read_evidence_camera, 0 },
    { CANDO_START_ANIM, ANIM_READ_PAPER, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_swallowed_up_power[] = {
    { CANDO_START_ANIM, ANIM_SWALLOWED_UP_1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SWALLOWED_UP_2, 0 },
    { CANDO_WAIT_COUNT, 1000, 0 },
    { CANDO_START_ANIM, ANIM_SWALLOWED_UP_3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stand_by_grave[] = {
    { CANDO_FUNCTION, (int) cando_stand_by_grave_camera, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_set_level_task_flag, 64 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_SCREAM, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_FUNCTION, (int) cando_barracks_task_7, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stand_bewildered[] = {
    { CANDO_START_ANIM, ANIM_STAND_NORMAL, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stand_bewildered2[] = {
    { CANDO_START_ANIM, ANIM_STAND_LOOK_LISTEN, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_panic_button[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_set_panic_mode, 1 },
    { CANDO_START_ANIM, ANIM_GRAB_OBJECT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PATROL_POINT },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_loop_while_panicking[] = {
    { CANDO_WAIT_COUNT, 30, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_panic_attack[] = {
    { CANDO_START_ANIM, ANIM_DOUBLE_TAKE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_TERRORFIED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PANIC_BUTTON },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_check_witch_sleeping[] = {
    { CANDO_FUNCTION, (int) cando_clear_recorded_cando_in_use, 0 },
    { CANDO_START_ANIM, ANIM_PEEK, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_room_check[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_frat_boyz, (int) cando_check_witch_sleeping },
    { CANDO_JUMP_IF_TRUE, (int) ObjectiveFreeWillyAndBilly::cando_all_rooms_checked, (int) cando_loop_while_panicking },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_goto_safe_room_1[] = {
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_GO_TO_ROOM_1 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_examine_map[] = {
    { CANDO_JUMP_IF_TRUE, (int) cando_is_in_sector_0_5, (int) cando_goto_safe_room_1 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_GO_TO_ROOM_2 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_phone_for_pizza[] = {
    { CANDO_START_ANIM, ANIM_USE_PHONE, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_PHONEDIAL, 127 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_order_pizza, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_PUTDOWN_MENU },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_look_at_photo[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_BLESS_GRAVE },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_frozen_stiff[] = {
    { CANDO_FUNCTION, (int) cando_frozen_stiff_add_light, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_START_ANIM, ANIM_STAND_TO_COLD, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_COLD_LOOPED, 0 },
    { CANDO_WAIT_COUNT, 800, 0 },
    { CANDO_FUNCTION, (int) cando_frozen_stiff_remove_light, 0 },
    { CANDO_START_ANIM, ANIM_COLD_TO_STAND, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_faint[] = {
    { CANDO_START_ANIM, ANIM_STAND_FAINT_ON_FLOOR, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_MORTAL_FAINT, 200 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_LIE_ON_FLOOR, 0 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_START_ANIM, ANIM_STAND_GETUP_FROM_FLOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_embrace_male[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_set_doctor_awaiting_embrace, 1 },
    { CANDO_FUNCTION, (int) cando_human_wait_until_doctor_arrives, 0 },
    { CANDO_START_ANIM, ANIM_KISS_START, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_KISS_LOOP, 0 },
    { CANDO_WAIT_COUNT, 400, 0 },
    { CANDO_FUNCTION, (int) cando_inspector_in_same_room, 0 },
    { CANDO_START_ANIM, ANIM_KISS_STOP, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLIRT_AND_GIGGLE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_doctor_awaiting_embrace, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_embrace_female[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_set_nurse_awaiting_embrace, 1 },
    { CANDO_FUNCTION, (int) cando_human_wait_until_nurse_arrives, 0 },
    { CANDO_START_ANIM, ANIM_KISS_START, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_KISS_LOOP, 0 },
    { CANDO_WAIT_COUNT, 400, 0 },
    { CANDO_FUNCTION, (int) cando_inspector_in_same_room, 0 },
    { CANDO_START_ANIM, ANIM_KISS_STOP, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_nurse_awaiting_embrace, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_embrace_male_two[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_set_doctor_awaiting_embrace, 1 },
    { CANDO_FUNCTION, (int) cando_human_wait_until_doctor_arrives, 0 },
    { CANDO_START_ANIM, ANIM_KISS_START, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_KISS_LOOP, 0 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_START_ANIM, ANIM_KISS_STOP, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLIRT_AND_GIGGLE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_doctor_awaiting_embrace, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_embrace_female_two[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_set_nurse_awaiting_embrace, 1 },
    { CANDO_FUNCTION, (int) cando_human_wait_until_nurse_arrives, 0 },
    { CANDO_FUNCTION, (int) cando_set_game_camera, 5 },
    { CANDO_START_ANIM, ANIM_KISS_START, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_KISS_LOOP, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_FUNCTION, (int) cando_free_watching_ghost, 0 },
    { CANDO_WAIT_COUNT, 100, 0 },
    { CANDO_START_ANIM, ANIM_KISS_STOP, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_nurse_awaiting_embrace, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_beckon[] = {
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 40, 0 },
    { CANDO_START_ANIM, ANIM_BECKON, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_slap[] = {
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 300, 0 },
    { CANDO_WAIT_COUNT, 25, 0 },
    { CANDO_START_ANIM, ANIM_SLAP, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_WAIT_COUNT, 30, 0 },
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 20, 0 },
    { CANDO_START_ANIM, ANIM_POINT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 20, 0 },
    { CANDO_START_ANIM, ANIM_ANGRY, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_receive_slap[] = {
    { CANDO_START_ANIM, ANIM_KISS_START, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_KISS_LOOP, 0 },
    { CANDO_START_ANIM, ANIM_SLAP_REACTION, 0 },
    { CANDO_WAIT_COUNT, 30, 0 },
    { CANDO_FUNCTION, (int) cando_move_local_zpos, -1 },
    { CANDO_WAIT_COUNT, 1, 0 },
    { CANDO_FUNCTION, (int) cando_move_local_zpos, -1 },
    { CANDO_WAIT_COUNT, 2, 0 },
    { CANDO_FUNCTION, (int) cando_move_local_zpos, -1 },
    { CANDO_WAIT_COUNT, 4, 0 },
    { CANDO_FUNCTION, (int) cando_move_local_zpos, -1 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_CALM, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_dismiss_doctor_or_nurse[] = {
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 40, 0 },
    { CANDO_START_ANIM, ANIM_ANGRY, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 20, 0 },
    { CANDO_START_ANIM, ANIM_POINT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_actor_get_dismissed[] = {
    { CANDO_FUNCTION, (int) cando_wait_until_turned, 0 },
    { CANDO_WAIT_COUNT, 80, 0 },
    { CANDO_START_ANIM, ANIM_CALM, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_urgency, 2 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_skive[] = {
    { CANDO_WAIT_COUNT, 18000, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wait_sitting[] = {
    { CANDO_START_ANIM, ANIM_SIT_DOWN_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_WAIT_COUCH, 0 },
    { CANDO_START_ANIM, ANIM_SIT_UP_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wait_examination[] = {
    { CANDO_FUNCTION, (int) cando_set_collide_flag, 0 },
    { CANDO_FUNCTION, (int) cando_set_patient_waiting, 1 },
    { CANDO_START_ANIM, ANIM_STAND_TO_SIT_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_LIE_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_wait_until_examined, 0 },
    { CANDO_START_ANIM, ANIM_LIE_TO_SIT_LEFT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_TO_STAND_APART, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_force_actor_busted_walk, 0 },
    { CANDO_FUNCTION, (int) cando_set_collide_flag, 1 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_examine[] = {
    { CANDO_START_ANIM, ANIM_WASH_HANDS, 0 },
    { CANDO_WAIT_COUNT, 180, 0 },
    { CANDO_START_ANIM, ANIM_WASH_HANDS, 0 },
    { CANDO_WAIT_COUNT, 180, 0 },
    { CANDO_FUNCTION, (int) cando_set_patient_waiting, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_fwab_remove_npc[] = {
    { CANDO_FUNCTION, (int) ObjectiveFreeWillyAndBilly::cando_set_escaped, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_end[] = {
    { CANDO_FUNCTION, (int) cando_check_and_remove_camera, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_is_level_free_willy_and_billy, (int) cando_fwab_remove_npc },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wake_witch[] = {
    { CANDO_START_ANIM, ANIM_FIX_GENERATOR_1, 0 },
    { CANDO_WAIT_COUNT, 60, 0 },
    { CANDO_FUNCTION, (int) cando_wake_witch_a_little, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_witch_last_to_wake, (int) cando_wake_witch },
    { CANDO_FUNCTION, (int) cando_clear_recorded_cando_in_use, 0 },
    { CANDO_FUNCTION, (int) cando_record_cando_in_use, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_idle_tutorial[] = {
    { CANDO_FUNCTION, (int) cando_tutorial_idle, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_idle_tutorial }
};

can_dos_s cando_talk_normal[] = {
    { CANDO_FUNCTION, (int) cando_set_speech_handshake, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_GREET_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_QUESTION_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_QUESTION_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_BYE_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_listen_normal[] = {
    { CANDO_FUNCTION, (int) cando_set_speech_handshake, 0 },
    { CANDO_FUNCTION, (int) cando_start_listen_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_wait_speech_handshake, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_GREET_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_listen_animsequence, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (0.6f * 65535.0f), (int) cando_maintain_listen_animseq },
    { CANDO_FUNCTION, (int) cando_set_speech_handshake, 1 },
    { CANDO_FUNCTION, (int) cando_wait_speech_handshake, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_STATEMENT_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_listen_animsequence, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (0.6f * 65535.0f), (int) cando_maintain_listen_animseq },
    { CANDO_FUNCTION, (int) cando_set_speech_handshake, 1 },
    { CANDO_FUNCTION, (int) cando_wait_speech_handshake, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_STATEMENT_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_listen_animsequence, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (0.6f * 65535.0f), (int) cando_maintain_listen_animseq },
    { CANDO_FUNCTION, (int) cando_set_speech_handshake, 1 },
    { CANDO_FUNCTION, (int) cando_wait_speech_handshake, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_animsequence, 0 },
    { CANDO_FUNCTION, (int) cando_start_talk_speech, SFX_VALLEYGIRL_NEUTRAL_BYE_3 },
    { CANDO_FUNCTION, (int) cando_wait_speech, 0 },
    { CANDO_FUNCTION, (int) cando_start_listen_animsequence, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (0.6f * 65535.0f), (int) cando_maintain_listen_animseq },
    { CANDO_FUNCTION, (int) cando_set_speech_handshake, 1 },
    { CANDO_FUNCTION, (int) cando_reset_speech, 0 },
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_witch_detect[] = {
    { CANDO_START_ANIM, ANIM_WITCH_INTO_DETECT, 0 },
    { CANDO_FUNCTION, (int) cando_set_detect_bubble, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_DETECT_LOOP, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (5.0f * 65535.0f), 0 },
    { CANDO_START_ANIM, ANIM_WITCH_DETECT_END, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_clear_waypoint_p, 0 },
    { CANDO_FUNCTION, (int) cando_set_decision_cando, CANDO_WITCH_CURIOUS_AFTER_DETECT },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_medium_detect[] = {
    { CANDO_START_ANIM, ANIM_WITCH_INTO_DETECT, 0 },
    { CANDO_FUNCTION, (int) cando_set_detect_bubble, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_DETECT_LOOP, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (5.0f * 65535.0f), 0 },
    { CANDO_START_ANIM, ANIM_WITCH_DETECT_END, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_clear_waypoint_p, 0 },
    { CANDO_FUNCTION, (int) cando_set_decision_cando, CANDO_WITCH_ATTACK_AFTER_DETECT },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_witch_attack[] = {
    { CANDO_START_ANIM, ANIM_WITCH_INTO_ATTACK, 0 },
    { CANDO_FUNCTION, (int) cando_set_attack_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_ATTACK_LOOP, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_WITCH },
    { CANDO_WAIT_COUNT_SEC, (int) (2.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_ATTACK_END, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (1.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_set_target_bubble, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (9.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_clear_witch_attack, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_witch_masterclass_attack[] = {
    { CANDO_START_ANIM, ANIM_WITCH_INTO_ATTACK, 0 },
    { CANDO_FUNCTION, (int) cando_set_attack_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_ATTACK_LOOP, 0 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_WITCH },
    { CANDO_WAIT_COUNT_SEC, (int) (2.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_ATTACK_END, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (1.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_set_target_bubble, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (10000.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_clear_witch_attack, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_witch_defend[] = {
    { CANDO_START_ANIM, ANIM_WITCH_INTO_DEFEND, 0 },
    { CANDO_FUNCTION, (int) cando_set_shield_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_DEFEND_LOOP, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (2.0f * 65535.0f), 0 },
    { CANDO_START_ANIM, ANIM_WITCH_DEFEND_END, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_FUNCTION, (int) cando_clear_witch_defend, 0 },
    { CANDO_FUNCTION, (int) cando_set_witch_defend_delay, 5 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_attracted_by_power[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cv_secret_wall[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cv_init_secret_room, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_WAIT_COUNT_SEC, (int) (1.0f * 65535.0f), 0 },
    { CANDO_START_ANIM, ANIM_STAND_JUMP_SHOCKED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cv_end_secret_room, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cv_secret_floor[] = {
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cv_init_secret_room, 1 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cv_end_secret_room, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cv_telephone[] = {
    { CANDO_START_ANIM, ANIM_USE_PHONE, 0 },
    { CANDO_WAIT_COUNT, 75, 0 },
    { CANDO_SOUND, SFX_PHONEDIAL, 127 },
    { CANDO_WAIT_COUNT, 200, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_cv_init_priest, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cv_body1[] = {
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 60, 0 },
    { CANDO_START_ANIM, ANIM_STAND_JUMP_SHOCKED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_force_next_cando, CANDO_CV_TELEPHONE1 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_cv_body2[] = {
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_START_ANIM, ANIM_STAND_JUMP_SHOCKED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_force_next_cando, CANDO_CV_TELEPHONE2 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_play_pinball_win[] = {
    { CANDO_SOUND, SFX_FB_PINBALL_HIGHSCORE, 127 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_play_pinball[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_turn_on_off_pinball_machine, 1 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_1, 127 },
    { CANDO_SOUND, SFX_FB_PINBALL_2, 127 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_7, 127 },
    { CANDO_WAIT_COUNT, 25, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_1, 127 },
    { CANDO_SOUND, SFX_FB_PINBALL_5, 127 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_1, 127 },
    { CANDO_SOUND, SFX_FB_PINBALL_3, 127 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_7, 127 },
    { CANDO_WAIT_COUNT, 25, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_1, 127 },
    { CANDO_SOUND, SFX_FB_PINBALL_6, 127 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_1, 127 },
    { CANDO_SOUND, SFX_FB_PINBALL_4, 127 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_7, 127 },
    { CANDO_WAIT_COUNT, 25, 0 },
    { CANDO_SOUND, SFX_FB_PINBALL_1, 127 },
    { CANDO_SOUND, SFX_FB_PINBALL_8, 127 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_turn_on_off_pinball_machine, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_fifty_fifty, (int) cando_play_pinball_win },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_walk_to[] = {
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_START_ANIM, ANIM_ARMY_TO_ATTENTION, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_ARMY_SALUTE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_3, 0 },
    { CANDO_WAIT_COUNT, 150, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_walk_to_two[] = {
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_START_ANIM, ANIM_ARMY_TO_ATTENTION, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_ARMY_SALUTE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SUMMONERS_ANIM_2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_ghostbreaker[] = {
    { CANDO_START_ANIM, ANIM_WITCH_INTO_ATTACK, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_START_ANIM, ANIM_WITCH_ATTACK_LOOP, 0 },
    { CANDO_FUNCTION, (int) cando_set_witch_type, 6 },
    { CANDO_FUNCTION, (int) cando_ghost_power, POWER_WITCH },
    { CANDO_FUNCTION, (int) cando_set_witch_type, 4 },
    { CANDO_WAIT_COUNT_SEC, (int) (2.0f * 65535.0f), 0 },
    { CANDO_FUNCTION, (int) cando_clear_enemy_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_START_ANIM, ANIM_WITCH_ATTACK_END, 0 },
    { CANDO_TERMINATE, 0, 0 }
};
lbool test_react = 0;                                     // for trying out a reaction to a fright: AIHuman::be_scared
int test_react_index = 0;                                 // the place in cando_test_reacts
can_dos_s *cando_test_reacts[8] = {
    cando_react_look_and_shrug, cando_react_look_and_question, cando_react_jump_and_look,
    cando_react_look_and_scream, cando_react_scream, cando_react_multi_scream, cando_react_multi_scream_feint,
    cando_react_laugh
};

can_dos_s *cando_reacts[2] = { cando_react_multi_scream, cando_react_scream };

can_dos_s cando_book_land[] = {
    { CANDO_FUNCTION, (int) cando_ce_camera_start, 0 },
    { CANDO_START_ANIM, ANIM_TRY_TRAP_DOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_hide_ce_obj, 0 },
    { CANDO_FUNCTION, (int) cando_set_level_task_flag, 2 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_stand_round_tape_machine[] = {
    { CANDO_START_ANIM, ANIM_STAND_NORMAL, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_ce_tapes_done, (int) cando_stand_round_tape_machine },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_plans_land[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_ce_at_tape_machine, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_always_true, (int) cando_stand_round_tape_machine },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_wait_loop[] = {
    { CANDO_FUNCTION, (int) cando_do_wait_anim, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_JUMP_IF_TRUE, (int) cando_check_wait_time, (int) cando_wait_loop },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_trap_door_wait[] = {
    { CANDO_FUNCTION, (int) cando_set_attractable, 0 },
    { CANDO_FUNCTION, (int) cando_record_cando_in_use, 0 },
    { CANDO_FUNCTION, (int) cando_clear_thought_bubble, 1 },
    { CANDO_JUMP_IF_TRUE, (int) cando_waited, (int) cando_wait_loop },
    { CANDO_FUNCTION, (int) cando_set_attractable, 1 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_doctor_and_nurse_wait[] = {
    { CANDO_START_ANIM, ANIM_SIT_DOWN_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_WAIT_COUCH, 0 },
    { CANDO_FUNCTION, (int) cando_check_level_task_flag, 16 },
    { CANDO_START_ANIM, ANIM_SIT_UP_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_patient_one[] = {
    { CANDO_START_ANIM, ANIM_SIT_DOWN_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SIT_WAIT_COUCH, 0 },
    { CANDO_WAIT_COUNT, 2000, 0 },
    { CANDO_FUNCTION, (int) cando_wait_for_random_time, 0 },
    { CANDO_START_ANIM, ANIM_SIT_UP_COUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_nurse_task_one[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_nurse_task_two[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_find_key[] = {
    { CANDO_START_ANIM, ANIM_PICK_UP_OBJECT, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_FUNCTION, (int) cando_hide_object2, (int) "KEY01" },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_next_cando, CANDO_DOOR_UNLOCKED },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_staykold_chest[] = {
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK2, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK3, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_clear_attract_bubble, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 1 },
    { CANDO_START_ANIM, ANIM_OPEN_TRAP_DOOR, 0 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_WAIT_COUNT, 150, 0 },
    { CANDO_FUNCTION, (int) cando_open_chest_lid, 0 },
    { CANDO_FUNCTION, (int) cando_free_staykold, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_JUMP_SHOCKED, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_CROUCH_SHIVER, 0 },
    { CANDO_WAIT_COUNT, 10, 0 },
    { CANDO_SOUND, SFX_MORTAL_FEMALE_SCREAM_8, 200 },
    { CANDO_FUNCTION, (int) cando_emit_plasm, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STAND_SHIVER_IN_CROUCH, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_START_ANIM, ANIM_STAND_GETUP_FROM_CROUCH, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_freak_out, 0 },
    { CANDO_FUNCTION, (int) cando_set_interupt, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_try_door[] = {
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_START_ANIM, ANIM_TRY_DOOR, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_door_unlocked[] = {
    { CANDO_FUNCTION, (int) cando_set_game_camera, 6 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_START_ANIM, ANIM_STOP_THINK1, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_GRAB_OBJECT, 0 },
    { CANDO_WAIT_COUNT, 50, 0 },
    { CANDO_FUNCTION, (int) cando_pick_up_object, 512 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_caught_kiss[] = {
    { CANDO_FUNCTION, (int) cando_pick_up_object, 1024 },
    { CANDO_FUNCTION, (int) cando_dont_do_again, 0 },
    { CANDO_START_ANIM, ANIM_POINT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLIRT_AND_TALK, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SEDUCE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_CALM, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_FUNCTION, (int) cando_set_told_off_by_inspector, 1 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_caught_in_the_act[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_told_off_by_inspector, 0 },
    { CANDO_FUNCTION, (int) cando_set_nurse_awaiting_embrace, 0 },
    { CANDO_FUNCTION, (int) cando_set_doctor_awaiting_embrace, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_male_sharking[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_set_male_ready, 0 },
    { CANDO_FUNCTION, (int) cando_wait_for_famale_ready, 0 },
    { CANDO_START_ANIM, ANIM_POINT, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_FLIRT_AND_TALK, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};

can_dos_s cando_female_sharked[] = {
    { CANDO_START_ANIM, ANIM_STAND, 0 },
    { CANDO_FUNCTION, (int) cando_set_female_ready, 0 },
    { CANDO_FUNCTION, (int) cando_wait_for_male_ready, 0 },
    { CANDO_START_ANIM, ANIM_STAND_NORMAL, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_START_ANIM, ANIM_SEDUCE, 0 },
    { CANDO_WAIT_END_ANIM, 0, 0 },
    { CANDO_TERMINATE, 0, 0 }
};
cando_data_table_t cando_data_table[190] = {
    { "CANDO_NULL", CANDO_NULL, cando_null, 0 },
    { "CANDO_LIGHT", CANDO_LIGHT, cando_light_on_off, 0 },
    { "CANDO_TURN_ON_TV", CANDO_TURN_ON_TV, cando_tv_on, 0 },
    { "CANDO_SIT_WATCH_TV", CANDO_SIT_WATCH_TV, cando_sit_couch, 0 },
    { "CANDO_WASH_HANDS", CANDO_WASH_HANDS, cando_wash_hands, 0 },
    { "CANDO_DRY_HANDS", CANDO_DRY_HANDS, cando_dry_hands, 0 },
    { "CANDO_LOOK_MIRROR", CANDO_LOOK_MIRROR, cando_look_mirror, 0 },
    { "CANDO_FRIDGE", CANDO_FRIDGE, cando_fridge, 0 },
    { "CANDO_TOILET", CANDO_TOILET, cando_toilet, 0 },
    { "CANDO_STANDTOILET", CANDO_STAND_TOILET, cando_stand_toilet, 0 },
    { "CANDO_WORK", CANDO_WORK, cando_null, 0 },
    { "CANDO_CHECK_BOILER", CANDO_CHECK_BOILER, cando_null, 0 },
    { "CANDO_LOOK_BOXES", CANDO_LOOK_BOXES, cando_search_pirate_chest, 0 },
    { "CANDO_USE_WASHER", CANDO_USE_WASHER, cando_null, 0 },
    { "CANDO_PLAY_MUSIC", CANDO_PLAY_MUSIC, cando_music_on_dance, 0 },
    { "CANDO_TELEPHONE", CANDO_TELEPHONE, cando_telephone, 0 },
    { "CANDO_CHECK_SHELF", CANDO_CHECK_SHELF, cando_check_shelf, 0 },
    { "CANDO_SEARCH_BOXES", CANDO_SEARCH_BOXES, cando_search_pirate_chest, 0 },
    { "CANDO_SIT_AT_DESK_L", CANDO_SIT_AT_DESK_LEFT, cando_sit_at_desk_left, 0 },
    { "CANDO_SIT_AT_DESK_R", CANDO_SIT_AT_DESK_RIGHT, cando_sit_at_desk_right, 0 },
    { "CANDO_IDLE01", CANDO_IDLE1, cando_idle_tutorial, 0 },
    { "CANDO_IDLE02", CANDO_IDLE2, cando_idle_tutorial, 0 },
    { "CANDO_UNLOCKED_CHEST", CANDO_UNLOCKED_CHEST, cando_unlocked_chest, 0 },
    { "CANDO_LOCKED_CHEST", CANDO_LOCKED_CHEST, cando_locked_chest, 0 },
    { "CANDO_USE_INSECTISIDE", CANDO_USE_INSECTISIDE, cando_use_insecticide, 0 },
    { "CANDO_FIX_LIGHT", CANDO_FIX_LIGHT, cando_fix_light_anims, 0 },
    { "CANDO_PICK_UP_AXE", CANDO_PICK_UP_AXE, cando_pickup_axe, 0 },
    { "CANDO_SLEEP_LEFT", CANDO_SLEEP_LEFT, cando_sleep_left, 0 },
    { "CANDO_SLEEP_RIGHT", CANDO_SLEEP_RIGHT, cando_sleep_right, 0 },
    { "CANDO_FIND_INSECTICID", CANDO_FIND_INSECTICIDE, cando_find_insecticide, 0 },
    { "CANDO_CURIOUS_ONE", CANDO_CURIOUS_ONE, cando_curious_one, 0 },
    { "CANDO_CURIOUS_TWO", CANDO_CURIOUS_TWO, cando_curious_two, 0 },
    { "CANDO_SRC_MED_SLF", CANDO_SRC_MED_SLF, cando_search_medium_shelf, 0 },
    { "CANDO_SRC_DRAWER", CANDO_SRC_CHST_OF_DRAW, cando_search_chest_of_drawers, 0 },
    { "CANDO_SRC_UNDER_BED", CANDO_SRC_UNDER_BED, cando_search_under_bed, 0 },
    { "CANDO_SRC_WARDROBE", CANDO_SRC_WARDROBE, cando_search_wardrobe, 0 },
    { "CANDO_SCARED", CANDO_SCARED, cando_scared, 0 },
    { "CANDO_PICK_UP_KEY", CANDO_PICK_UP_KEY, cando_pickup_key, 0 },
    { "CANDO_PICK_UP_BOOK", CANDO_PICK_UP_BOOK, cando_pickup_book, 0 },
    { "CANDO_PLACE_BOOK", CANDO_PLACE_BOOK, cando_place_book, 0 },
    { "CANDO_MEDITATE", CANDO_MEDITATE, cando_meditate, 0 },
    { "CANDO_OPEN_TD", CANDO_OPEN_TD, cando_open_trap_door, 0 },
    { "CANDO_ATTRACT_ONE", CANDO_ATTRACT_ONE, cando_attract_one, 0 },
    { "CANDO_ATTRACT_TWO", CANDO_ATTRACT_TWO, cando_attract_two, 0 },
    { "CANDO_ATTRACT_THREE", CANDO_ATTRACT_THREE, cando_attract_three, 0 },
    { "CANDO_TALK_NORMAL", CANDO_TALK_NORMAL, cando_talk_normal, 0 },
    { "CANDO_LISTEN_NORMAL", CANDO_LISTEN_NORMAL, cando_listen_normal, 0 },
    { "CANDO_TALK_SCARED", CANDO_TALK_SCARED, cando_talk_normal, 0 },
    { "CANDO_LISTEN_SCARED", CANDO_LISTEN_SCARED, cando_listen_normal, 0 },
    { "CANDO_TALK_TERRORFIED", CANDO_TALK_TERRORFIED, cando_talk_normal, 0 },
    { "CANDO_LISTEN_TERRORFIED", CANDO_LISTEN_TERRORFIED, cando_listen_normal, 0 },
    { "CANDO_SUMMONERS_TWO", CANDO_SUMMONERS_TWO, cando_summoning_two, 0 },
    { "CANDO_DWBOOK", CANDO_DWBOOK, cando_put_down_summoners_book, 0 },
    { "CANDO_DRKRUZ", CANDO_DRKRUZ, cando_summoning_doc, 0 },
    { "CANDO_BOOKLAND", CANDO_BOOKLAND, cando_pickup_summoners_book, 0 },
    { "CANDO_DRCURIOUS_ONE03", CANDO_DRCURIOUS_THREE, cando_curious_one, 0 },
    { "CANDO_DRCURIOUS_TWO04", CANDO_DRCURIOUS_FOUR, cando_curious_two, 0 },
    { "CANDO_DRCURIOUS_ONE", CANDO_DRCURIOUS_ONE, cando_curious_one, 0 },
    { "CANDO_DRCURIOUS_TWO", CANDO_DRCURIOUS_TWO, cando_curious_two, 0 },
    { "CANDO_SUMMONERS", CANDO_SUMMONERS, cando_summoning, 0 },
    { "CANDO_PLAY_PINBALL", CANDO_PLAY_PINBALL, cando_play_pinball, 0 },
    { "CANDO_WATCH_PINBALL", CANDO_WATCH_PINBALL, cando_curious_one, 0 },
    { "CANDO_CHOP_AXE", CANDO_CHOP_AXE, cando_pickup_use_putdown_axe, 0 },
    { "CANDO_SIT_UPRIGHT", CANDO_SIT_UPRIGHT, cando_sit_upright, 0 },
    { "CANDO_SET_ME_FREE", CANDO_SET_ME_FREE, cando_set_me_free, 0 },
    { "CANDO_WITCH_DETECT", CANDO_WITCH_DETECT, cando_witch_detect, 0 },
    { "CANDO_MEDIUM_DETECT", CANDO_MEDIUM_DETECT, cando_medium_detect, 0 },
    { "CANDO_WITCH_ATTACK", CANDO_WITCH_ATTACK, cando_witch_attack, 0 },
    { "CANDO_WITCH_M_ATTACK", CANDO_WITCH_M_ATTACK, cando_witch_masterclass_attack, 0 },
    { "CANDO_WITCH_DEFEND", CANDO_WITCH_DEFEND, cando_witch_defend, 0 },
    { "CANDO_BLESS_GRAVE", CANDO_BLESS_GRAVE, cando_bless_grave, 0 },
    { "CANDO_STAND_BY_GRAVE", CANDO_STAND_BY_GRAVE, cando_stand_by_grave, 0 },
    { "CANDO_DATA_ONE", CANDO_PICKUP_EVIDENCE_ONE, cando_pickup_evidence, 0 },
    { "CANDO_PICKUP_PAPER", CANDO_PICKUP_PAPER, cando_pickup_paper, 0 },
    { "CANDO_EVIDENCE_ONE", CANDO_PUTDOWN_EVIDENCE1, cando_put_down_evidence1, 0 },
    { "CANDO_SIT_AND_WAIT", CANDO_SIT_AND_WAIT, cando_sit_and_wait, 0 },
    { "CANDO_BRIEF", CANDO_BRIEF, cando_wait_start_brief, 0 },
    { "CANDO_PATROL_POINT", CANDO_PATROL_POINT, cando_patrol_point, 0 },
    { "CANDO_END", CANDO_END, cando_end, 0 },
    { "CANDO_A_PATROL_ONE", CANDO_ARMY_PATROL_ONE, cando_null, 0 },
    { "CANDO_A_PATROL_TWO", CANDO_ARMY_PATROL_TWO, cando_null, 0 },
    { "CANDO_PICKUP_TROLL", CANDO_PICKUP_TOILET_ROLL, cando_pickup_toilet_roll, 0 },
    { "CANDO_PLACE_TROLL", CANDO_PLACE_TOILET_ROLL, cando_place_toilet_roll, 0 },
    { "CANDO_PICKUP_MENU", CANDO_PICKUP_MENU, cando_pickup_menu, 0 },
    { "CANDO_PUT_DOWN_MENU", CANDO_PUTDOWN_MENU, cando_putdown_menu, 0 },
    { "CANDO_PICK_UP_PIZZA", CANDO_PICKUP_PIZZA, cando_pickup_pizza, 0 },
    { "CANDO_PLACE_PIZZA", CANDO_PLACE_PIZZA, cando_place_pizza, 0 },
    { "CANDO_CLOSE_DOORS", CANDO_CLOSE_DOORS, cando_close_doors, 0 },
    { "CANDO_PICKUP_KNIFE", CANDO_PICKUP_KNIFE_AND_FORK, cando_pickup_knife_and_fork, 0 },
    { "CANDO_LOOK_AT_PHOTO", CANDO_LOOK_AT_PHOTO, cando_look_at_photo, 0 },
    { "CANDO_USE_TOILET", CANDO_USE_TOILET, cando_use_toilet, 0 },
    { "CANDO_WAIT_FOR_TOILET", CANDO_WAIT_FOR_TOILET, cando_null, 0 },
    { "CANDO_FIX_GENERATOR", CANDO_FIX_GENERATOR, cando_fix_generator, 0 },
    { "CANDO_SPANNER", CANDO_PICKUP_SPANNER, cando_pickup_spanner, 0 },
    { "CANDO_CHECK_LOCK", CANDO_CHECK_LOCK, cando_null, 0 },
    { "CANDO_PANIC_BUTTON", CANDO_PANIC_BUTTON, cando_panic_button, 0 },
    { "CANDO_READ", CANDO_READ_EVIDENCE, cando_read_evidence, 0 },
    { "CANDO_ROOM_CHECK1", CANDO_ROOM_CHECK_1, cando_room_check, 0 },
    { "CANDO_ROOM_CHECK2", CANDO_ROOM_CHECK_2, cando_room_check, 0 },
    { "CANDO_ROOM_CHECK3", CANDO_ROOM_CHECK_3, cando_room_check, 0 },
    { "CANDO_ROOM_CHECK4", CANDO_ROOM_CHECK_4, cando_room_check, 0 },
    { "CANDO_ROOM_CHECK5", CANDO_ROOM_CHECK_5, cando_room_check, 0 },
    { "CANDO_ROOM_CHECK6", CANDO_ROOM_CHECK_6, cando_room_check, 0 },
    { "CANDO_KEYFLOOR", CANDO_KEY_FLOOR, cando_null, 0 },
    { "CANDO_REPLACE_KEY", CANDO_REPLACE_KEY, cando_officer_replace_cell_key, 0 },
    { "CANDO_MEETUP", CANDO_MEET_UP, cando_null, 0 },
    { "CANDO_IM_FREE01", CANDO_IM_FREE_1, cando_null, 0 },
    { "CANDO_IM_FREE02", CANDO_IM_FREE_2, cando_null, 0 },
    { "CANDO_IM_FREE03", CANDO_IM_FREE_3, cando_null, 0 },
    { "CANDO_GOTO_JAIL", CANDO_GO_TO_JAIL, cando_null, 0 },
    { "CANDO_HIDE", CANDO_HIDE, cando_hide, 0 },
    { "CANDO_SCREWDRIVER", CANDO_SCREWDRIVER, cando_pickup_screwdriver, 0 },
    { "CANDO_MAP", CANDO_MAP, cando_examine_map, 0 },
    { "CANDO_GOTO_ROOM01", CANDO_GO_TO_ROOM_1, cando_null, 0 },
    { "CANDO_GOTO_ROOM02", CANDO_GO_TO_ROOM_2, cando_null, 0 },
    { "CANDO_PHONE_FOR_PIZZA", CANDO_PHONE_FOR_PIZZA, cando_phone_for_pizza, 0 },
    { "CANDO_ATTRACTED_BY_POWER", CANDO_ATTRACTED_BY_POWER, cando_attracted_by_power, 0 },
    { "CANDO_BOOK_LAND", CANDO_BOOK_LAND, cando_book_land, 0 },
    { "CANDO_CV_SECRET_WALL", CANDO_CV_SECRET_WALL, cando_cv_secret_wall, 0 },
    { "CANDO_CV_SECRET_FLOOR", CANDO_CV_SECRET_FLOOR, cando_cv_secret_floor, 0 },
    { "CANDO_CV_BODY1", CANDO_CV_BODY1, cando_cv_body1, 0 },
    { "CANDO_CV_BODY2", CANDO_CV_BODY2, cando_cv_body2, 0 },
    { "CANDO_CV_TELEPHONE1", CANDO_CV_TELEPHONE1, cando_cv_telephone, 0 },
    { "CANDO_CV_TELEPHONE2", CANDO_CV_TELEPHONE2, cando_cv_telephone, 0 },
    { "CANDO_EVIDENCE_TWO", CANDO_PUTDOWN_EVIDENCE2, cando_put_down_evidence2, 0 },
    { "CANDO_EVIDENCE_THREE", CANDO_PUTDOWN_EVIDENCE3, cando_put_down_evidence3, 0 },
    { "CANDO_VISITOR_SIT", CANDO_VISITOR_SIT, cando_sit_upright, 0 },
    { "CANDO_VISITOR_STAND", CANDO_VISITOR_STAND, cando_curious_one, 0 },
    { "CANDO_VISITOR_LOOK", CANDO_VISITOR_LOOK, cando_curious_two, 0 },
    { "CANDO_BREAKER_ONE", CANDO_BREAKER_ONE, cando_curious_one, 0 },
    { "CANDO_BREAKER_TWO", CANDO_BREAKER_TWO, cando_curious_two, 0 },
    { "CANDO_TRAPD_WAIT_ONE", CANDO_TRAPD_WAIT_ONE, cando_trap_door_wait, 0 },
    { "CANDO_EMBRACEM_TWO", CANDO_EMBRACE_MALE_TWO, cando_embrace_male_two, 0 },
    { "CANDO_EMBRACEF_TWO", CANDO_EMBRACE_FEMALE_TWO, cando_embrace_female_two, 0 },
    { "CANDO_SKIVE", CANDO_SKIVE, cando_skive, 0 },
    { "CANDO_DISMISSED", CANDO_DISMISSED, cando_null, 0 },
    { "CANDO_WAIT_SITTING", CANDO_WAIT_SITTING, cando_wait_sitting, 0 },
    { "CANDO_WAIT_EXAMINE", CANDO_WAIT_EXAMINATION, cando_wait_examination, 0 },
    { "CANDO_EXAMINE", CANDO_EXAMINE, cando_examine, 0 },
    { "CANDO_RED_SWITCH", CANDO_RED_SWITCH, cando_null, 0 },
    { "CANDO_PLANS_LAND", CANDO_PLANS_LAND, cando_plans_land, 0 },
    { "CANDO_DATA_TWO", CANDO_PICKUP_EVIDENCE_TWO, cando_pickup_evidence, 0 },
    { "CANDO_DATA_THREE", CANDO_PICKUP_EVIDENCE_THREE, cando_pickup_evidence, 0 },
    { "CANDO_LAND_POINT", CANDO_LAND_POINT, cando_null, 0 },
    { "CANDO_SEARCH_BOXTWO", CANDO_SEARCH_BOXES_TWO, cando_search_pirate_chest, 0 },
    { "CANDO_W_SLEEP_RIGHT", CANDO_WITCH_SLEEP_RIGHT, cando_sleep_right, 0 },
    { "CANDO_W_SLEEP_LEFT", CANDO_WITCH_SLEEP_LEFT, cando_sleep_left, 0 },
    { "CANDO_WAKE_WITCH", CANDO_WAKE_WITCH, cando_wake_witch, 0 },
    { "CANDO_WALKTO01", CANDO_WALKTO, cando_walk_to, 0 },
    { "CANDO_WALKTO", CANDO_WALKTO_TWO, cando_walk_to_two, 0 },
    { "CANDO_GBREAKER_ONE", CANDO_GHOSTBREAKER_ONE, cando_ghostbreaker, 0 },
    { "CANDO_EMBRACEM_THREE", CANDO_EMBRACE_MALE_THREE, cando_embrace_male, 0 },
    { "CANDO_EMBRACEF_THREE", CANDO_EMBRACE_FEMALE_THREE, cando_embrace_female, 0 },
    { "CANDO_DOCTOR_WAIT", CANDO_DOCTOR_WAIT, cando_doctor_and_nurse_wait, 0 },
    { "CANDO_NURSE_WAIT", CANDO_NURSE_WAIT, cando_doctor_and_nurse_wait, 0 },
    { "CANDO_PATIENT_ONE", CANDO_PATIENT_ONE, cando_patient_one, 0 },
    { "CANDO_PATIENT_TWO", CANDO_PATIENT_TWO, cando_curious_two, 0 },
    { "CANDO_NURSE_TASK_ONE", CANDO_NURSE_TASK_ONE, cando_nurse_task_one, 0 },
    { "CANDO_NURSE_TASK_TWO", CANDO_NURSE_TASK_TWO, cando_nurse_task_two, 0 },
    { "CANDO_NURSE_TASK_THR", CANDO_NURSE_TASK_THREE, cando_wash_hands, 0 },
    { "CANDO_NURSE_TASK_FOUR", CANDO_NURSE_TASK_FOUR, cando_curious_one, 0 },
    { "CANDO_NURSE_TASK_FIVE", CANDO_NURSE_TASK_FIVE, cando_curious_two, 0 },
    { "CANDO_EMBRACEM", CANDO_EMBRACE_MALE, cando_embrace_male, 0 },
    { "CANDO_EMBRACEF", CANDO_EMBRACE_FEMALE, cando_embrace_female, 0 },
    { "CANDO_DOCTOR_ONE", CANDO_DOCTOR_ONE, cando_curious_one, 0 },
    { "CANDO_DOCTOR_TWO", CANDO_DOCTOR_TWO, cando_curious_two, 0 },
    { "CANDO_FIND_KEY", CANDO_FIND_KEY, cando_find_key, 0 },
    { "CANDO_DOOR_UNLOCKED", CANDO_DOOR_UNLOCKED, cando_door_unlocked, 0 },
    { "CANDO_STAYKOLD_CHEST", CANDO_STAYKOLD_CHEST, cando_staykold_chest, 0 },
    { "CANDO_GBREAKER_TWO", CANDO_GHOSTBREAKER_TWO, cando_ghostbreaker, 0 },
    { "CANDO_GBREAKER_THREE", CANDO_GHOSTBREAKER_THREE, cando_ghostbreaker, 0 },
    { "CANDO_GBREAKER_FOUR", CANDO_GHOSTBREAKER_FOUR, cando_ghostbreaker, 0 },
    { "CANDO_GBREAKER_FIVE", CANDO_GHOSTBREAKER_FIVE, cando_ghostbreaker, 0 },
    { "CANDO_GBREAKER_SIX", CANDO_GHOSTBREAKER_SIX, cando_ghostbreaker, 0 },
    { "CANDO_KRAUS_ONE", CANDO_KRAUS_ONE, cando_null, 0 },
    { "CANDO_KRAUS_TWO", CANDO_KRAUS_TWO, cando_null, 0 },
    { "CANDO_KRAUS_THREE", CANDO_KRAUS_THREE, cando_null, 0 },
    { "CANDO_TRY_DOOR", CANDO_TRY_DOOR, cando_try_door, 0 },
    { "CANDO_CAUGHT_KISS", CANDO_CAUGHT_KISS, cando_caught_kiss, 0 },
    { "CANDO_CONFUSED", CANDO_CONFUSED, cando_curious_one, 0 },
    { "CANDO_TRAPD_WAIT_TWO", CANDO_TRAPD_WAIT_TWO, cando_trap_door_wait, 0 },
    { "CANDO_TRAPD_WAIT_THR", CANDO_TRAPD_WAIT_THREE, cando_trap_door_wait, 0 },
    { "CANDO_TRAPD_WAIT_FOUR", CANDO_TRAPD_WAIT_FOUR, cando_trap_door_wait, 0 },
    { "CANDO_OUTSIDE_ONE", CANDO_OUTSIDE_ONE, cando_curious_one, 0 },
    { "CANDO_OUTSIDE_TWO", CANDO_OUTSIDE_TWO, cando_curious_two, 0 },
    { "CANDO_OUTSIDE_THREE", CANDO_OUTSIDE_THREE, cando_curious_one, 0 },
    { "CANDO_OUTSIDE_FOUR", CANDO_OUTSIDE_FOUR, cando_curious_two, 0 },
    { "CANDO_OUTSIDE_FIVE", CANDO_OUTSIDE_FIVE, cando_curious_one, 0 },
    { "CANDO_WITCH_ATTACK_AFTER_DETECT", CANDO_WITCH_ATTACK_AFTER_DETECT, cando_witch_attack, 0 },
    { "CANDO_WITCH_CURIOUS_AFTER_DETECT", CANDO_WITCH_CURIOUS_AFTER_DETECT, cando_curious_one, 0 }
};

/*
================
add_cando

Gives a place of the level what can be done there: the entry of the table whose name is part of the place's name. Returns 0 when no
entry fits.
================
*/
lbool add_cando(char *name_p, int floor_num, int room_num, int num_waypoints_fr)
{
    int num = sizeof(cando_data_table) / sizeof(cando_data_table[0]);

    for (int i = 0; i < num; i++) {
        if (stristr(name_p, cando_data_table[i].cando_name)) {
            current_scene_p->floors_p[floor_num].rooms_p[room_num].ai_waypoint_p[num_waypoints_fr].anim_info =
                    cando_data_table[i].cando_type;
            cando_data_table[i].num_of_type++;

            return 1;
        }
    }

    return 0;
}

/*
================
debug_cando_output

How many places the level has for each thing to do.
================
*/
void debug_cando_output()
{
    int num = sizeof(cando_data_table) / sizeof(cando_data_table[0]);

    printf("\nCando's in level........\n\n");

    for (int i = 0; i < num; i++) {
        if (cando_data_table[i].num_of_type > 0) {
            printf("%d\t'%s'\n", cando_data_table[i].num_of_type, cando_data_table[i].cando_name);
        }
    }

    printf("\n");
}

/*
================
AIHuman::AIHuman

floor and room are where the person begins, and count one more person from now on.
================
*/
AIHuman::AIHuman(int floor, int room)
{
    current_scene_p->floors_p[floor].rooms_p[room].num_people_in_room++;

    m_state_fp = &AIHuman::init_ai_decision;

    m_waypoint_p = NULL;
    m_wakeup = 0;
}

/*
================
AIHuman::~AIHuman
================
*/
AIHuman::~AIHuman()
{
}

/*
================
AIHuman::display_debug_info
================
*/
void AIHuman::display_debug_info()
{
    BaseAI::display_debug_info();
}

/*
================
AIHuman::sub_process

Once each frame: gets bored and hungry, then does what the state at hand does.
================
*/
void AIHuman::sub_process()
{
    float seconds_passed = app_timer.get_frametime_passed_in_seconds();
    Npc *human_p = (Npc *) get_parent_actor();

    humans[human_p->m_panel_index].bored_count += seconds_passed;
    humans[human_p->m_panel_index].hungry_count += seconds_passed;

    (this->*m_state_fp)();
}

float witch_defend_time = 20.0f;                          // never used
float witch_activity_time = 10.0f;                        // never used

/*
================
AIHuman::check_scared

What can break into anything that a person is doing: a power that frightens or attracts them, an order of the level (m_force_cando,
m_forced_action), a call on the telephone, and for a witch an attack or a ghost's power close by. Returns 1 when the person has
something else to do now, or can't be disturbed.
================
*/
lbool AIHuman::check_scared()
{
    if (m_cando_uninterruptable) {
        if (get_ai_callback()) {
            get_ai_callback()(this, AICallbackData(1, 0));
        }

        return 1;
    }

    if (m_scarable == 0) {
        return 1;
    }

    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;

    // in the middle of a fright already: a new one only gives plasm
    if (am_i_scared(m_cando_p)) {
        if (actor_get_human_scared()) {
            if (humans[panel_index].plasm_add) {
                cando_emit_plasm(human_p, humans[panel_index].plasm_add);
                humans[panel_index].plasm_add = 0;
            }
        }

        return 1;
    }

    // a new fright: a power may have its own reaction to it
    if (actor_get_human_scared()) {
        cando_clear_attract_bubble(human_p, 0);

        if (actor_get_human_scared_react()) {
            if (humans[panel_index].m_power_hit_callback_fp) {
                clear_waypoint_in_use();
                cando_reset_speech(human_p, 0);

                humans[panel_index].m_power_hit_callback_fp(human_p);
                humans[panel_index].m_power_hit_callback_fp = NULL;

                m_state_fp = &AIHuman::init_cando;
            } else {
                be_scared();
                m_state_fp = &AIHuman::init_cando;
            }
        } else {
            m_decision_p = set_new_cando_waypoint_chased_away(CANDO_SCARED);
        }

        cando_clear_witch_attack(human_p, 0);

        actor_set_human_scared(0);

        cando_clear_enemy_bubble(human_p, 0);

        cando_check_clear_sleep_bubble(human_p, 0);

        human_p->reset_y_offsets();

        humans[panel_index].attractable = 1;

        human_p->turn_collision_on();

        return 1;
    }

    FindpathStatus *human_fp_p = human_p->get_findpath_p();
    if (human_fp_p) {
        int floor;

        floor = human_fp_p->get_face_on_floor();
        if (floor == -1) {
            return 1;
        }
    }

    // something attracts them: they go there
    if (actor_get_human_attracted()) {
        cando_reset_speech(human_p, 0);

        clear_waypoint_in_use();

        m_decision_p = m_waypoint_p = &humans[panel_index].ai_waypoint;

        m_waypoint_p->point_x = humans[panel_index].attract_pos.x;
        m_waypoint_p->point_y = humans[panel_index].attract_pos.y;
        m_waypoint_p->point_z = humans[panel_index].attract_pos.z;
        m_waypoint_p->point_w = 1.0f;

        m_waypoint_p->anim_info = CANDO_ATTRACTED_BY_POWER;

        sprintf(m_waypoint_p->waypoint_name, "Temp Wayp");

        actor_set_human_attracted(0, NULL);

        Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
        actor_set_waypoint_target(point, 1.0f);

        m_waypoint_p->in_use_by = human_p->get_handle();

        m_state_fp = &AIHuman::init_move_to_target;

        return 1;
    }

    // orders of the level
    if (m_force_cando) {
        m_decision_p = set_new_cando_waypoint(m_force_cando);

        m_cando_uninterruptable = m_force_cando_dont_interrupt;

        m_force_cando_dont_interrupt = 0;
        m_force_cando = CANDO_NULL;
        return 1;
    }

    if (m_forced_action == 1) {
        m_cando_p = NULL;
        m_state_fp = &AIHuman::init_forced_run_scared;
        return 1;
    }

    if (m_forced_action == 2) {
        m_cando_p = NULL;
        m_state_fp = &AIHuman::init_forced_walk_not_scared;
        return 1;
    }

    if (get_parent_actor()->m_use_telephone == 1) {
        m_cando_uninterruptable = 1;

        get_parent_actor()->m_use_telephone += 1;             // on the way to it

        m_decision_p = set_new_cando_waypoint(CANDO_TELEPHONE);

        return 1;
    }

    if (get_ai_callback()) {
        get_ai_callback()(this, AICallbackData(0, 0));
    }

    // a witch who is awake
    if (humans[panel_index].witch && humans[panel_index].sleep < 0.0001f) {
        if (humans[panel_index].witch_defend_delay > 0.000001f) {
            humans[panel_index].witch_defend_delay -= app_timer.get_frametime_passed_in_seconds();
        }

        // a power has hit: the witch turns to where it came from and puts up a defence
        if (humans[panel_index].defend) {
            humans[panel_index].defend = 0;

            actor_stop_findpath();

            clear_waypoint_in_use();

            m_waypoint_p = m_decision_p = &humans[panel_index].ai_waypoint;

            m_decision_p->point_x = humans[panel_index].attract_pos.x;
            m_decision_p->point_y = humans[panel_index].attract_pos.y;
            m_decision_p->point_z = humans[panel_index].attract_pos.z;

            Vec3 dir(humans[panel_index].attract_pos - human_p->get_pos());

            dir.y = 0.0f;
            dir.normalize();

            m_decision_p->align_dir_x = dir.x;
            m_decision_p->align_dir_y = dir.y;
            m_decision_p->align_dir_z = dir.z;
            m_decision_p->align_dir_w = 1.0f;

            m_decision_p->point_w = 1.0f;

            m_decision_p->anim_info = CANDO_WITCH_DEFEND;

            sprintf(m_decision_p->waypoint_name, "Temp Wayp");

            m_decision_p->in_use_by = 0;

            human_p->set_dir(dir);

            humans[panel_index].witch_detect_count = 0.0f;

            humans[panel_index].witch_defend_count = 1.0f;

            do_cando(cando_data_table[m_decision_p->anim_info].can_dos_function);

            m_state_fp = &AIHuman::init_cando;
            return 1;
        }

        float freaked_out_check;

        if (humans[panel_index].health > freaked_out_max) {
            freaked_out_check = humans[panel_index].health;
        } else {
            freaked_out_check = freaked_out_max;
        }

        // a calm witch looks for ghosts, and attacks for a while after each defence
        if (humans[panel_index].freaked_out >= freaked_out_check) {
            if (humans[panel_index].witch_detect_count < 0.000001f && humans[panel_index].witch_attack_count < 0.000001f) {
                lbool active_powers = 0;
                lbool do_a_witch_power = 0;
                Vec3 detect_pos;

                Npc *human_p = (Npc *) object_mgr.get_object_ptr(humans[panel_index].npc_handle);

                FindpathStatus *fp_p = human_p->get_findpath_p();
                if (fp_p) {
                    int floor = fp_p->get_face_on_floor();
                    int room = fp_p->get_face_on_room();

                    Room *current_room_p = &current_scene_p->floors_p[floor].rooms_p[room];

                    if (current_room_p->num_adj_rooms <= 0) {
                        SHUT_DOWN("Error: This room has NO adjacent ROOMS!!!!!\n", 3152);
                    }

                    // no power at work here: is there one of a ghost next door?
                    if (current_room_p->num_active_powers == 0) {
                        if (current_room_p->num_adj_rooms > 0) {
                            for (int i = 0; i < current_room_p->num_adj_rooms; i++) {
                                int dest_floor = current_room_p->door_info[i].adj_rooms[0];
                                int dest_room = current_room_p->door_info[i].adj_rooms[1];
                                Room *dest_room_p = &current_scene_p->floors_p[dest_floor].rooms_p[dest_room];
                                int react_to_power;

                                react_to_power = -1;

                                if (dest_room_p->num_active_powers) {
                                    for (int i2 = 0; i2 < dest_room_p->num_active_powers; i2++) {
                                        int its_a_ghost = dest_room_p->active_power_ghosts[i2] >> 16;

                                        if (its_a_ghost != human_p->m_ghost_or_human) {
                                            react_to_power = i2;
                                            i2 = dest_room_p->num_active_powers;          // the first one is enough
                                        }
                                    }
                                }

                                if (react_to_power != -1) {
                                    detect_pos = dest_room_p->active_power_position[react_to_power];
                                    i = current_room_p->num_adj_rooms;                    // the first room is enough

                                    current_room_p = dest_room_p;
                                    active_powers = 1;
                                }
                            }
                        }

                        if (active_powers) {
                            if (human_p->is_bubble_enabled()) {
                                if (human_p->get_bubble_type() == BUBBLE_ATTRACT) {
                                    return 0;
                                }
                            }

                            actor_stop_findpath();

                            humans[panel_index].witch_detect_count = 1.0f;

                            clear_waypoint_in_use();

                            m_waypoint_p = m_decision_p = &humans[panel_index].ai_waypoint;

                            m_decision_p->point_x = detect_pos.x;
                            m_decision_p->point_y = detect_pos.y;
                            m_decision_p->point_z = detect_pos.z;

                            m_decision_p->point_w = 1.0f;

                            if (humans[panel_index].witch == 1) {
                                m_decision_p->anim_info = CANDO_WITCH_DETECT;
                            } else {
                                m_decision_p->anim_info = CANDO_MEDIUM_DETECT;
                            }

                            sprintf(m_decision_p->waypoint_name, "Temp Wayp");

                            m_decision_p->in_use_by = 0;

                            m_state_fp = &AIHuman::init_turn_to_cando;
                            return 1;
                        } else {
                            if (humans[panel_index].witch_defend_delay > 0.000001f) {
                                do_a_witch_power = 1;
                            }
                        }
                    } else {
                        if (humans[panel_index].witch_defend_delay > 0.000001f) {
                            do_a_witch_power = 1;
                        }
                    }

                    // the attack needs a ghost in this room
                    if (do_a_witch_power) {
                        FindpathStatus *fp_p;
                        lbool do_a_power = 0;

                        fp_p = human_p->get_findpath_p();
                        if (fp_p) {
                            int floor = fp_p->get_face_on_floor();
                            int room = fp_p->get_face_on_room();

                            for (int i = 0; i < num_ghosts; i++) {
                                Actor *ghost_p = (Actor *) object_mgr.get_object_ptr(ghosts[i].npc_handle);

                                if (ghost_p) {
                                    FindpathStatus *gfp_p;

                                    gfp_p = ghost_p->get_findpath_p();
                                    if (gfp_p) {
                                        int gfloor;
                                        int groom;

                                        gfloor = gfp_p->get_face_on_floor();
                                        groom = gfp_p->get_face_on_room();

                                        if (gfloor == floor && groom == room) {
                                            Room *ncurrent_room_p;

                                            ncurrent_room_p = &current_scene_p->floors_p[floor].rooms_p[room];

                                            for (int i99 = 0; i99 < ncurrent_room_p->num_active_powers; i99++) {
                                                power_e *pow_p;           // never used

                                                if (!(ncurrent_room_p->active_power_ghosts[i99] & ~0xFFFF)) {
                                                    if ((ncurrent_room_p->active_power_ghosts[i99]
                                                            & 0xFFFF) == ghost_p->m_panel_index) {
                                                        if (ghost_p->get_ai_p()->m_hit_by_frame != humans[panel_index].last_hit_power) {
                                                            do_a_power = 1;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            if (do_a_power == 0) {
                                if (humans[panel_index].witch_defend_delay > 0.000001f) {
                                    for (int i = 0; i < num_ghosts; i++) {
                                        Actor *ghost_p = (Actor *) object_mgr.get_object_ptr(ghosts[i].npc_handle);

                                        if (ghost_p) {
                                            FindpathStatus *gfp_p = ghost_p->get_findpath_p();
                                            if (gfp_p) {
                                                int gfloor;
                                                int groom;

                                                gfloor = gfp_p->get_face_on_floor();
                                                groom = gfp_p->get_face_on_room();

                                                if (gfloor == floor && groom == room) {
                                                    do_a_power = 1;
                                                    i = num_ghosts;                       // one is enough
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            if (do_a_power) {
                                humans[panel_index].witch_defend_delay = 0.0f;

                                actor_stop_findpath();

                                humans[panel_index].witch_attack_count = 1.0f;

                                clear_waypoint_in_use();

                                m_decision_p = m_waypoint_p = &humans[panel_index].ai_waypoint;

                                m_waypoint_p->point_x = humans[panel_index].attract_pos.x;
                                m_waypoint_p->point_y = humans[panel_index].attract_pos.y;
                                m_waypoint_p->point_z = humans[panel_index].attract_pos.z;

                                Vec3 dir(humans[panel_index].attract_pos - human_p->get_pos());

                                dir.y = 0.0f;
                                dir.normalize();

                                m_waypoint_p->align_dir_x = dir.x;
                                m_waypoint_p->align_dir_y = dir.y;
                                m_waypoint_p->align_dir_z = dir.z;
                                m_waypoint_p->align_dir_w = 1.0f;

                                m_waypoint_p->point_w = 1.0f;

                                if (game.get_level_number() != LEVEL_MASTERCLASS) {
                                    m_waypoint_p->anim_info = CANDO_WITCH_ATTACK;
                                } else {
                                    m_waypoint_p->anim_info = CANDO_WITCH_M_ATTACK;
                                }

                                sprintf(m_waypoint_p->waypoint_name, "Temp Wayp");

                                m_waypoint_p->in_use_by = 0;

                                human_p->set_dir(dir);

                                do_cando(cando_data_table[m_waypoint_p->anim_info].can_dos_function);
                                m_state_fp = &AIHuman::init_cando;
                                return 1;
                            }
                        }
                    }
                }
            }
        }
    }

    return 0;
}

/*
================
AIHuman::init_ai_decision

What next? An order comes first, then the task of a mind control power, then what check_first_list_todos finds. After that a calm
person does the next thing on the list of what they like. A scared one looks for the light switch if it is dark, or flees, or shows
fear in the room.
================
*/
void AIHuman::init_ai_decision()
{
    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;
    Room *room_p;                                         // never used

    if (humans[panel_index].got_to_do_cando) {
        m_decision_p = set_new_cando_waypoint_no_in_use_by_checks(humans[panel_index].got_to_do_cando);
        if (m_decision_p) {
            humans[panel_index].got_to_do_cando = CANDO_NULL;
            return;
        }
    }

    if (humans[panel_index].mind_control_cando) {
        if (game.get_level_number() != LEVEL_SUMMONERS_FOLLY) {
            m_decision_p = set_new_cando_waypoint_any_floor(humans[panel_index].mind_control_cando);
        } else {
            m_decision_p = set_new_cando_waypoint(humans[panel_index].mind_control_cando);
        }

        if (m_decision_p) {
            return;
        }
    }

    clear_waypoint_in_use();
    m_decision_p = NULL;
    m_waypoint_p = NULL;

    if (!check_first_list_todos()) {
        float real_scared_level;

        if (humans[panel_index].witch) {
            real_scared_level = witch_scared_level;
        } else {
            real_scared_level = scared_level;
        }

        if (humans[panel_index].freaked_out >= real_scared_level) {
            if (m_like_todo_p) {
                if (humans[panel_index].sleep < 0.0001f) {
                    int num_e;

                    num_e = 0;

                    // somebody who has slept enough doesn't go to bed
                    while ((*m_like_todo_p == CANDO_SLEEP_RIGHT || *m_like_todo_p == CANDO_SLEEP_LEFT
                            || *m_like_todo_p == CANDO_WITCH_SLEEP_RIGHT || *m_like_todo_p == CANDO_WITCH_SLEEP_LEFT)
                            && num_e < m_num_like_todos) {
                        m_like_todo_p++;
                        num_e++;

                        if (m_like_todo_p >= m_like_todo_table_p + m_num_like_todos) {
                            m_like_todo_p = m_like_todo_table_p;
                        }
                    }
                }

                m_decision_p = set_new_cando_waypoint(*m_like_todo_p);
                m_like_todo_p++;

                if (m_like_todo_p >= m_like_todo_table_p + m_num_like_todos) {
                    m_like_todo_p = m_like_todo_table_p;
                }
            } else {
                m_state_fp = &AIHuman::init_idle;
                return;
            }
        } else {
            if (humans[panel_index].sleep < 0.00001f) {
                FindpathStatus *fp_p;

                fp_p = human_p->get_findpath_p();
                if (fp_p) {
                    int floor;
                    int room;

                    floor = fp_p->get_face_on_floor();
                    room = fp_p->get_face_on_room();

                    if (floor == -1 || room == -1) {
                        return;
                    }
                    if (!current_scene_p->floors_p[floor].rooms_p[room].light_on) {
                        Room *room_p;

                        room_p = &current_scene_p->floors_p[floor].rooms_p[room];

                        for (int i = 0; i < current_scene_p->floors_p[floor].rooms_p[room].num_things_todo; i++) {
                            if (room_p->ai_waypoint_p[i].anim_info == CANDO_LIGHT) {
                                if (room_p->ai_waypoint_p[i].in_use_by == 0) {
                                    m_decision_p = &room_p->ai_waypoint_p[i];
                                    set_waypoint_p(&room_p->ai_waypoint_p[i]);
                                    return;
                                }
                            }
                        }
                    }
                }
            }

            if (humans[panel_index].run_from_room) {
                humans[panel_index].run_from_room = 0;
                m_decision_p = set_new_cando_waypoint_chased_away(CANDO_SCARED);
            } else {
                m_decision_p = set_new_cando_waypoint_keep_in_room(CANDO_SCARED);
            }
        }

        if (!m_decision_p) {
            check_scared();
        }
    }
}

/*
================
AIHuman::ai_decision
================
*/
void AIHuman::ai_decision()
{
}

/*
================
AIHuman::check_switch_on_lights

Somebody who is awake in a dark room goes to the light switch.
================
*/
void AIHuman::check_switch_on_lights()
{
    Npc *human_p = (Npc *) get_parent_actor();

    if (humans[human_p->m_panel_index].sleep < 0.00001f) {
        FindpathStatus *fp_p;

        fp_p = human_p->get_findpath_p();
        if (fp_p) {
            int floor;
            int room;

            floor = fp_p->get_face_on_floor();
            room = fp_p->get_face_on_room();

            if (floor == -1 || room == -1) {
                return;
            }
            if (!current_scene_p->floors_p[floor].rooms_p[room].light_on) {
                Room *room_p;

                room_p = &current_scene_p->floors_p[floor].rooms_p[room];

                for (int i = 0; i < current_scene_p->floors_p[floor].rooms_p[room].num_things_todo; i++) {
                    if (room_p->ai_waypoint_p[i].anim_info == CANDO_LIGHT) {
                        if (room_p->ai_waypoint_p[i].in_use_by == 0) {
                            m_decision_p = &room_p->ai_waypoint_p[i];
                            set_waypoint_p(&room_p->ai_waypoint_p[i]);
                            break;
                        }
                    }
                }
            }
        }
    }
}

/*
================
AIHuman::init_move_to_target

Within one unit of the place nobody needs to walk.
================
*/
void AIHuman::init_move_to_target()
{
    Actor *actor_p = get_parent_actor();
    Vec3 pos;
    Vec3 dest_pos;
    float dist;

    pos = actor_p->get_pos();

    dest_pos.x = m_waypoint_p->point_x;
    dest_pos.y = m_waypoint_p->point_y;
    dest_pos.z = m_waypoint_p->point_z;

    dist = pos.distance(dest_pos);

    if (dist > 1.0f) {
        actor_init_move_to_target();
        m_too_close = 0;
    } else {
        m_too_close = 1;
    }

    m_state_fp = &AIHuman::move_to_target;
}

float think_range = 30.0f;                                // never used
float think_angle = 30.0f;                                // never used
float attract_distance_check = 40.0f;                     // so close to what attracts them people stop
float attack_distance_check = 60.0f;                      // so close to the ghost's place a witch stops

/*
================
AIHuman::move_to_target

Once each frame, on the way to the place. Counts the people of the rooms that the person comes through, and turns to the light switch
when the room at the end of the way is dark and empty. At the place the task counts as done for the powers and the thought bubble.
================
*/
void AIHuman::move_to_target()
{
    lbool is_leader;                                      // never read
    int num_attacking;                                    // never read
    float near_radius;                                    // never used
    Actor *actor_p;

    if (m_too_close == 0) {
        actor_walk_to_target();

        if (actor_findpath_complete()) {
            actor_init_move_to_target();
        }
    }

    is_leader = is_group_leader();
    num_attacking = group_get_num_attacking();

    actor_p = get_parent_actor();

    if (m_waypoint_p) {
        FindpathStatus *fp_p;

        fp_p = actor_p->get_findpath_p();
        if (fp_p) {
            int floor;
            int room;
            Sector *sector_p;

            floor = fp_p->get_face_on_floor();
            room = fp_p->get_face_on_room();

            sector_p = get_sector_from_floor_and_room(floor, room);

            if (sector_p) {
                actor_p->get_tracker().set_current_sector(sector_p);
            }

            if (floor != m_last_floor || room != m_last_room) {
                if (m_last_floor != -1) {
                    current_scene_p->floors_p[m_last_floor].rooms_p[m_last_room].num_people_in_room--;
                }
                m_last_floor = floor;
                m_last_room = room;

                if (m_moving_to_floor == floor && m_moving_to_room == room) {
                    if (current_scene_p->floors_p[m_last_floor].rooms_p[m_last_room].num_active_powers) {
                        printf("Walking into the room when powers going off\n");
                    }

                    if (humans[actor_p->m_panel_index].sleep < 0.00001f) {
                        if (current_scene_p->floors_p[floor].rooms_p[room].num_people_in_room <= 0) {
                            if (!current_scene_p->floors_p[floor].rooms_p[room].light_on) {
                                Room *room_p;

                                actor_stop_findpath();

                                room_p = &current_scene_p->floors_p[floor].rooms_p[room];

                                for (int i = 0; i < current_scene_p->floors_p[floor].rooms_p[room].num_things_todo; i++) {
                                    if (room_p->ai_waypoint_p[i].anim_info == CANDO_LIGHT) {
                                        set_waypoint_p(&room_p->ai_waypoint_p[i]);
                                        current_scene_p->floors_p[floor].rooms_p[room].num_people_in_room++;
                                        return;
                                    }
                                }
                            }
                        }
                    }

                    switch (m_waypoint_p->anim_info) {    // nothing under these cases in the release
                    case CANDO_SIT_WATCH_TV:
                        break;
                    default:
                        break;
                    }
                }
                if (floor != -1) {
                    current_scene_p->floors_p[floor].rooms_p[room].num_people_in_room++;
                }
            }
        }
    }

    lbool end_move_to = 0;

    if (is_actor_at_end_of_findpath()) {
        end_move_to = 1;
    }

    if (m_too_close) {
        end_move_to = 1;
    }

    if (m_waypoint_p) {
        if (m_waypoint_p->anim_info == CANDO_ATTRACTED_BY_POWER) {
            Vec3 close_to_attract_point;

            close_to_attract_point.x = m_waypoint_p->point_x;
            close_to_attract_point.y = m_waypoint_p->point_y;
            close_to_attract_point.z = m_waypoint_p->point_z;

            Vec3 pos = actor_p->get_pos();
            Vec3 diff = close_to_attract_point - pos;

            if (diff.length() < attract_distance_check) {
                diff.normalize();

                m_waypoint_p->align_dir_x = diff.x;
                m_waypoint_p->align_dir_y = diff.y;
                m_waypoint_p->align_dir_z = diff.z;

                end_move_to = 1;
            }
        }
    }

    if (humans[actor_p->m_panel_index].witch) {
        if (m_decision_p) {
            if (m_decision_p->anim_info == CANDO_WITCH_ATTACK_AFTER_DETECT
                    || m_decision_p->anim_info == CANDO_WITCH_CURIOUS_AFTER_DETECT) {
                Vec3 close_to_attract_point;

                close_to_attract_point.x = m_decision_p->point_x;
                close_to_attract_point.y = m_decision_p->point_y;
                close_to_attract_point.z = m_decision_p->point_z;

                Vec3 pos = actor_p->get_pos();
                Vec3 diff = close_to_attract_point - pos;

                if (diff.length() < attack_distance_check) {
                    diff.normalize();

                    m_decision_p->align_dir_x = diff.x;
                    m_decision_p->align_dir_y = diff.y;
                    m_decision_p->align_dir_z = diff.z;

                    end_move_to = 1;
                }
            }
        }
    }

    if (end_move_to) {
        actor_stop_findpath();

        if (m_waypoint_p) {
            if (m_waypoint_p->anim_info != CANDO_WITCH_DETECT) {
                humans[actor_p->m_panel_index].witch_detect_count = 0.0f;
            }

            if (cando_data_table[m_waypoint_p->anim_info].can_dos_function) {
                if (m_waypoint_p->anim_info != CANDO_SCARED) {
                    int panel_index = get_parent_actor()->m_panel_index;

                    if (humans[panel_index].mind_control_cando == m_waypoint_p->anim_info) {
                        humans[panel_index].mind_control_cando = CANDO_NULL;
                    }
                    if (humans[panel_index].mind_control_first_todo_p->cando == m_waypoint_p->anim_info) {
                        humans[panel_index].mind_control_first_todo_p = &null_first_todo;
                        humans[panel_index].display_highlight = 0;
                    }

                    if (humans[panel_index].thought_bubble_clear_cando.cando == m_waypoint_p->anim_info) {
                        if (humans[panel_index].thought_bubble_clear_cando.check_complete_func == 0
                                || ((int (*)(Actor *, int)) humans[panel_index].thought_bubble_clear_cando.check_complete_func)(
                                        get_parent_actor(), 0)) {
                            humans[panel_index].thought_bubble_clear_cando.cando = CANDO_NULL;
                            humans[panel_index].thought_bubble_clear_cando.check_complete_func = 0;
                            cando_clear_thought_bubble(actor_p, humans[panel_index].thought_bubble_clear_cando.can_do_again);
                        }
                    }

                    m_state_fp = &AIHuman::init_turn_to_cando;
                    return;
                } else {
                    do_cando(cando_data_table[m_waypoint_p->anim_info].can_dos_function);
                    m_state_fp = &AIHuman::init_cando;
                    return;
                }
            } else {
                SHUT_DOWN("AIHuman::move_to_target(): should NEVER get here now!", 3857);
            }
        }

        m_state_fp = &AIHuman::init_wait;
        return;
    }

    check_first_list_todos();
    check_scared();
}

/*
================
AIHuman::init_turn_to_cando

Turns the way one has to stand at this place.
================
*/
void AIHuman::init_turn_to_cando()
{
    Vec4 point = *(Vec4 *) &m_waypoint_p->align_dir_x;

    set_actor_turn_to_dir(point);
    m_state_fp = &AIHuman::turn_to_cando;
}

/*
================
AIHuman::turn_to_cando
================
*/
void AIHuman::turn_to_cando()
{
    if (actor_is_standing()) {
        do_cando(cando_data_table[m_waypoint_p->anim_info].can_dos_function);
        m_state_fp = &AIHuman::init_cando;

        return;
    }
}

/*
================
AIHuman::init_wait
================
*/
void AIHuman::init_wait()
{
    m_state_fp = &AIHuman::wait;
}

/*
================
AIHuman::wait
================
*/
void AIHuman::wait()
{
    if (timer_finished()) {
        if (m_waypoint_p != m_decision_p) {
            set_waypoint_p(m_decision_p);
            return;
        }

        m_state_fp = &AIHuman::init_ai_decision;
        return;
    }

    check_scared();
}

/*
================
AIHuman::init_idle
================
*/
void AIHuman::init_idle()
{
    m_state_fp = &AIHuman::idle;
}

/*
================
AIHuman::idle

For somebody without a list of things to do.
================
*/
void AIHuman::idle()
{
    if (m_waypoint_p != m_decision_p) {
        set_waypoint_p(m_decision_p);
        return;
    }

    if (m_like_todo_table_p && m_num_like_todos > 0) {
        m_state_fp = &AIHuman::init_ai_decision;
    }

    check_scared();
    check_switch_on_lights();
}

/*
================
AIHuman::init_cando

Starts the next step.
================
*/
void AIHuman::init_cando()
{
    if (!m_cando_p) {
        m_state_fp = &AIHuman::init_ai_decision;
        return;
    }

    process_cando();
    m_state_fp = &AIHuman::cando;
}

/*
================
AIHuman::cando

Once each frame, while the person does something. At its end, somebody without health runs away. Otherwise a call on the telephone goes
first, then washing the hands after the toilet, an order, a mind control power, hunger and the toilet, before the person decides anew.
================
*/
void AIHuman::cando()
{
    Actor *actor_p = get_parent_actor();

    if (m_save_cando_p != m_last_cando_p) {
        m_state_fp = &AIHuman::init_cando;
        return;
    }

    if (!m_cando_p) {
        m_state_fp = &AIHuman::init_ai_decision;
        return;
    }

    if (m_goto_sleep) {
        m_goto_sleep = 0;

        init_sleep();
        return;
    }

    if (check_cando_end()) {
        if (m_cando_p->type != CANDO_TERMINATE) {
            m_state_fp = &AIHuman::init_cando;
            return;
        }

        if (am_i_scared(m_cando_p)) {
            lbool run_away;

            run_away = 0;

            if (humans[actor_p->m_panel_index].health < 3.0f) {
                run_away = 1;
            }

            if (run_away) {
                m_cando_p = NULL;
                m_state_fp = &AIHuman::init_run_scared;
                return;
            }

            actor_set_human_scared(0);
        }

        m_cando_p = NULL;

        if (get_parent_actor()->m_use_telephone == 1) {
            m_cando_uninterruptable = 1;
            get_parent_actor()->m_use_telephone += 1;
            m_decision_p = set_new_cando_waypoint(CANDO_TELEPHONE);
            return;
        }

        if (humans[actor_p->m_panel_index].freaked_out >= scared_level) {
            lbool check_hungry_bladder;

            if (actor_is_navigating()) {
                m_state_fp = &AIHuman::init_move_to_target;
                return;
            }

            if (m_waypoint_p && m_waypoint_p->anim_info == CANDO_TOILET) {
                m_decision_p = set_new_cando_waypoint(CANDO_WASH_HANDS);
                if (m_decision_p) {
                    return;
                }
            }

            if (humans[actor_p->m_panel_index].got_to_do_cando) {
                m_decision_p = set_new_cando_waypoint_no_in_use_by_checks(humans[actor_p->m_panel_index].got_to_do_cando);
                if (m_decision_p) {
                    humans[actor_p->m_panel_index].got_to_do_cando = CANDO_NULL;
                    return;
                }
            }

            if (humans[actor_p->m_panel_index].mind_control_cando) {
                if (game.get_level_number() != LEVEL_SUMMONERS_FOLLY) {
                    m_decision_p = set_new_cando_waypoint_any_floor(humans[actor_p->m_panel_index].mind_control_cando);
                } else {
                    m_decision_p = set_new_cando_waypoint(humans[actor_p->m_panel_index].mind_control_cando);
                }

                if (m_decision_p) {
                    return;
                }
            }

            check_hungry_bladder = 0;

            if (m_waypoint_p) {
                if (m_waypoint_p->anim_info != CANDO_LIGHT) {
                    check_hungry_bladder = 1;
                }
            } else {
                check_hungry_bladder = 1;
            }

            if (check_hungry_bladder) {
                if (humans[actor_p->m_panel_index].hungry_count > humans[actor_p->m_panel_index].hungry) {
                    m_decision_p = set_new_cando_waypoint(CANDO_FRIDGE);
                    if (m_decision_p) {
                        humans[actor_p->m_panel_index].hungry_count = 0.0f;
                        return;
                    }
                }

                if (humans[actor_p->m_panel_index].toilet_count > humans[actor_p->m_panel_index].toilet) {
                    m_decision_p = set_new_cando_waypoint(CANDO_TOILET);
                    if (m_decision_p) {
                        humans[actor_p->m_panel_index].toilet_count = 0;
                        return;
                    }
                }
            }

            if (m_decision_p) {
                if (m_waypoint_p != m_decision_p) {
                    if (m_decision_p->in_use_by == 0) {
                        set_waypoint_p(m_decision_p);
                        return;
                    }
                }
            }
        }

        m_state_fp = &AIHuman::init_ai_decision;
        return;
    }

    check_scared();
}

/*
================
AIHuman::init_forced_run_scared

Out of the level by way of a place that the level has chosen (BaseAI::force_actor_busted).
================
*/
void AIHuman::init_forced_run_scared()
{
    clear_waypoint_in_use();

    actor_set_move_rate(1.2f);

    cando_set_interupt(get_parent_actor(), 1);

    actor_set_waypoint_target((Vec4 &) m_forced_waypoint, 1.0f);

    actor_set_human_busted(2);

    actor_init_move_to_target();

    m_state_fp = &AIHuman::run_scared;
}

/*
================
AIHuman::init_forced_walk_not_scared

The same without a fright (BaseAI::force_actor_busted_walk).
================
*/
void AIHuman::init_forced_walk_not_scared()
{
    clear_waypoint_in_use();

    actor_set_move_rate(1.2f);

    cando_set_interupt(get_parent_actor(), 1);

    actor_set_waypoint_target((Vec4 &) m_forced_waypoint, 1.0f);

    actor_set_human_busted(2);

    actor_init_move_to_target();

    m_state_fp = &AIHuman::walk_not_scared;
}

/*
================
AIHuman::init_run_scared

Somebody has had enough and runs for the exit, with a camera of its own to show it. In the ghoul room only the time is noted.
================
*/
void AIHuman::init_run_scared()
{
    ai_waypoint_s *waypoint;

    clear_waypoint_in_use();

    actor_set_move_rate(1.2f);

    humans[get_parent_actor()->m_panel_index].cando_floor_check = -1;

    waypoint = find_cando(CANDO_END, 0);

    cando_set_interupt(get_parent_actor(), 1);

    actor_set_waypoint_target(waypoint, 1.0f);

    if (game.get_level_number() == LEVEL_GHOULROOM) {
        g_panel_p->roll_in();
    }
    actor_set_human_busted(1);

    actor_init_move_to_target();

    m_state_fp = &AIHuman::run_scared;

    if (game.get_level_number() != LEVEL_GHOULROOM) {
        Actor *human_p;

        if (camera_mgr.get_cut_scene_camera_p()) {
            camera_mgr.remove_cutscene_camera();
        }
        human_p = get_parent_actor();
        Target from;
        Target to;

        Vec4 pos = camera_mgr.get_current_camera().get_pos();

        int floor = human_p->get_floor();

        pos.y = floor_y[floor] + 60.0f;

        from.set(pos, 200.0f);

        to.set(human_p, &cam_actor_head_offset);

        camera_mgr.create_cutscene_camera(from, to, floor, 0.0f, CSC_SKIPPABLE | CSC_MORTAL_EXIT);
    } else {
        tutorial_start_time = app_timer.get_total_time();
    }
}

/*
================
AIHuman::run_scared

On the way out. At the exit the person fades away.
================
*/
void AIHuman::run_scared()
{
    if (get_ai_callback()) {
        if (m_cando_uninterruptable) {
            get_ai_callback()(this, AICallbackData(1, 0));
        } else {
            get_ai_callback()(this, AICallbackData(0, 0));
        }
    }

    actor_run_to_target();

    actor_set_human_scared(0);

    if (is_actor_at_end_of_findpath()) {
        actor_clear_human_busted_count();

        actor_stop_findpath();

        actor_set_fade_data(-0.02f, 0.0f, 1.0f);

        camera_mgr.remove_cutscene_camera();

        start_timer(1000000);

        m_state_fp = &AIHuman::wait_fade;
        return;
    }
}

/*
================
AIHuman::walk_not_scared

The same as run_scared, without hurry.
================
*/
void AIHuman::walk_not_scared()
{
    if (get_ai_callback()) {
        if (m_cando_uninterruptable) {
            get_ai_callback()(this, AICallbackData(1, 0));
        } else {
            get_ai_callback()(this, AICallbackData(0, 0));
        }
    }

    actor_walk_to_target_pos();

    if (is_actor_at_end_of_findpath()) {
        actor_clear_human_busted_count();

        actor_stop_findpath();

        actor_set_fade_data(-0.02f, 0.0f, 1.0f);

        camera_mgr.remove_cutscene_camera();

        start_timer(1000000);

        m_state_fp = &AIHuman::wait_fade;

        return;
    }
}

/*
================
AIHuman::wait_fade

Takes the person out of the game when they have faded away.
================
*/
void AIHuman::wait_fade()
{
    Actor *actor_p = get_parent_actor();

    if (actor_p->get_fade() < 0.000001f) {
        object_mgr.remove_object(actor_p, __FILE__, 4415, 0);
    }
}

int z_delay = 100;                                        // frames until the next Z over a sleeper
int z_offset = 15;                                        // how high over the head it begins
float vol_test = 0.3f;                                    // never used

/*
================
AIHuman::init_sleep

Lies on the left or the right side. m_misc_flags has 1 for the right one, and 2 for somebody who sleeps upright and keeps the
animation that they have.
================
*/
void AIHuman::init_sleep()
{
    start_timer(1);
    if (!(m_misc_flags & 2)) {
        if (m_misc_flags & 1) {
            actor_play_anim(ANIM_SLEEP_RIGHT);
        } else {
            actor_play_anim(ANIM_SLEEP);
        }
    }
    actor_clear_bored();
    m_state_fp = &AIHuman::sleep;
}

/*
================
AIHuman::sleep

Until the time is up, somebody wakes the person (m_wakeup 2), or powers have used up the sleep. Meanwhile letters Z rise from the head,
fewer of them the lighter the sleep is.
================
*/
void AIHuman::sleep()
{
    if (get_ai_callback()) {
        get_ai_callback()(this, AICallbackData(0, 0));
    }

    if (sleep_timer_finished()) {
        m_wakeup = 0;

        stop_sleeping();
        return;
    } else {
        update_sleep_timer();
    }
    if (m_wakeup == 2) {
        m_wakeup = 1;

        stop_sleeping();
        return;
    }

    Actor *actor_p = get_parent_actor();

    humans[actor_p->m_panel_index].display_sleep = humans[actor_p->m_panel_index].sleep;

    if (timer_finished()) {
        Vec3 pos;
        int limb;

        limb = actor_p->find_limb("MDL-jnt-HEADBONE");

        pos = *(Vec3 *) actor_p->m_skeleton_matrix_p[limb].m_elements.m_4x4[3];

        pos.y += z_offset;

        if (humans[actor_p->m_panel_index].sleep < 0.0001f) {
            // nothing under this test in the release
        } else {
            if (humans[actor_p->m_panel_index].sleep > 90.0f) {
                z_particle_handle = run_effect("MediumZeds", Vec4(pos), NULL);
                z_delay = 100;
            } else {
                if (humans[actor_p->m_panel_index].sleep > 40.0f) {
                    z_particle_handle = run_effect("MediumZeds", Vec4(pos), NULL);
                    z_delay = 200;
                } else {
                    z_particle_handle = run_effect("MediumZeds", Vec4(pos), NULL);
                    z_delay = 300;
                }
            }
        }

        start_timer(z_delay);
    }

    if (humans[get_parent_actor()->m_panel_index].sleep < 0.0001f) {
        m_wakeup = 0;

        if (m_misc_flags & 2) {
            do_cando(cando_wakeup_upright_scared);
        } else if (m_misc_flags & 1) {
            do_cando(cando_wakeup_right_scared);
        } else {
            do_cando(cando_wakeup_left_scared);
        }
        stop_sleeping();
        return;
    }
}

/*
================
AIHuman::stop_sleeping
================
*/
void AIHuman::stop_sleeping()
{
    set_sleep_timer_forever();

    humans[get_parent_actor()->m_panel_index].sleep = 0.0f;
    humans[get_parent_actor()->m_panel_index].display_sleep = 0.0f;

    m_misc_flags &= ~2;
    m_state_fp = &AIHuman::init_cando;
}

/*
================
AIHuman::am_i_scared

Is this step from one of the tables for a fright? One element behind each table counts as well.
================
*/
lbool AIHuman::am_i_scared(can_dos_s *cando_p)
{
    if ((int) cando_p >= (int) cando_react_look_and_shrug
            && (int) cando_p <= (int) cando_react_look_and_shrug + sizeof(cando_react_look_and_shrug)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_look_and_question
            && (int) cando_p <= (int) cando_react_look_and_question + sizeof(cando_react_look_and_question)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_jump_and_look
            && (int) cando_p <= (int) cando_react_jump_and_look + sizeof(cando_react_jump_and_look)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_look_and_scream
            && (int) cando_p <= (int) cando_react_look_and_scream + sizeof(cando_react_look_and_scream)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_scream
            && (int) cando_p <= (int) cando_react_scream + sizeof(cando_react_scream)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_multi_scream
            && (int) cando_p <= (int) cando_react_multi_scream + sizeof(cando_react_multi_scream)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_multi_scream_feint
            && (int) cando_p <= (int) cando_react_multi_scream_feint + sizeof(cando_react_multi_scream_feint)) {
        return 1;
    }
    if ((int) cando_p >= (int) cando_react_laugh
            && (int) cando_p <= (int) cando_react_laugh + sizeof(cando_react_laugh)) {
        return 1;
    }
    return 0;
}

int global_scare = 0;                                     // the place in cando_reacts for the next fright

/*
================
AIHuman::be_scared

Drops everything for a fright. The two reactions take turns. test_react is for trying out a certain one.
================
*/
void AIHuman::be_scared()
{
    Actor *actor_p = get_parent_actor();

    clear_waypoint_in_use();
    cando_reset_speech(actor_p, 0);

    if (test_react) {
        do_cando(cando_test_reacts[test_react_index]);
    } else {
        do_cando(cando_reacts[global_scare]);

        global_scare++;

        if (global_scare >= 2) {
            global_scare = 0;
        }
    }
}

/*
================
AIHuman::find_cando

The next free place for this: in this room, then in the rooms that the person likes, then on this floor or the one of
cando_floor_check, then on the others. In other rooms, one that also has a place for the first task of a mind control power is left
out. dont_check_in_use_by takes places that somebody else has, too. NULL when there is none.
================
*/
ai_waypoint_s *AIHuman::find_cando(can_dos_e can_do, lbool dont_check_in_use_by)
{
    Room *room_p;
    Npc *human_p = (Npc *) get_parent_actor();
    FindpathStatus *fp_p;
    int floor;
    int room;

    fp_p = human_p->get_findpath_p();

    floor = fp_p->get_face_on_floor();
    room = fp_p->get_face_on_room();

    if (floor != -1) {
        room_p = &current_scene_p->floors_p[floor].rooms_p[room];

        for (int i2 = 0; i2 < room_p->num_things_todo; i2++) {
            if (&room_p->ai_waypoint_p[i2] != m_waypoint_p) {
                if (room_p->ai_waypoint_p[i2].anim_info == can_do) {
                    if (room_p->ai_waypoint_p[i2].in_use_by && dont_check_in_use_by == 0) {
                        continue;
                    }

                    m_moving_to_floor = floor;
                    m_moving_to_room = room;

                    return &room_p->ai_waypoint_p[i2];
                }
            }
        }
    }

    for (int i = 0; i < m_num_affinities; i++) {
        lbool brainwave_first_todo_in_same_room;
        int found_waypoint_number;

        if (m_affinity_table_p[i].floor >= current_scene_p->num_floors) {
            continue;
        }
        if (m_affinity_table_p[i].room >= current_scene_p->floors_p[m_affinity_table_p[i].floor].num_rooms) {
            continue;
        }
        room_p = &current_scene_p->floors_p[m_affinity_table_p[i].floor].rooms_p[m_affinity_table_p[i].room];

        brainwave_first_todo_in_same_room = 0;
        found_waypoint_number = -1;

        for (int i2 = 0; i2 < room_p->num_things_todo; i2++) {
            if (room_p->ai_waypoint_p && &room_p->ai_waypoint_p[i2] != m_waypoint_p) {
                if (humans[human_p->m_panel_index].mind_control_first_todo_p->cando
                        && humans[human_p->m_panel_index].mind_control_first_todo_p->cando == room_p->ai_waypoint_p[i2].anim_info) {
                    brainwave_first_todo_in_same_room = 1;
                }

                if (room_p->ai_waypoint_p[i2].anim_info == can_do) {
                    if (room_p->ai_waypoint_p[i2].in_use_by && dont_check_in_use_by == 0) {
                        continue;
                    }

                    if (found_waypoint_number == -1) {
                        found_waypoint_number = i2;
                    }
                }
            }
        }

        if (brainwave_first_todo_in_same_room == 0 && found_waypoint_number != -1) {
            m_moving_to_floor = m_affinity_table_p[i].floor;
            m_moving_to_room = m_affinity_table_p[i].room;

            return &room_p->ai_waypoint_p[found_waypoint_number];
        }
    }

    if (humans[human_p->m_panel_index].cando_floor_check >= 0) {
        floor = humans[human_p->m_panel_index].cando_floor_check;
    }

    if (floor != -1) {
        for (int i = 0; i < current_scene_p->floors_p[floor].num_rooms; i++) {
            lbool brainwave_first_todo_in_same_room;
            int found_waypoint_number;

            room_p = &current_scene_p->floors_p[floor].rooms_p[i];

            brainwave_first_todo_in_same_room = 0;
            found_waypoint_number = -1;

            for (int i2 = 0; i2 < room_p->num_things_todo; i2++) {
                if (&room_p->ai_waypoint_p[i2] != m_waypoint_p) {
                    if (humans[human_p->m_panel_index].mind_control_first_todo_p->cando
                            && humans[human_p->m_panel_index].mind_control_first_todo_p->cando == room_p->ai_waypoint_p[i2].anim_info) {
                        brainwave_first_todo_in_same_room = 1;
                    }

                    if (room_p->ai_waypoint_p[i2].anim_info == can_do) {
                        if (room_p->ai_waypoint_p[i2].in_use_by && dont_check_in_use_by == 0) {
                            continue;
                        }

                        if (found_waypoint_number == -1) {
                            found_waypoint_number = i2;
                        }
                    }
                }
            }

            if (brainwave_first_todo_in_same_room == 0 && found_waypoint_number != -1) {
                m_moving_to_floor = floor;
                m_moving_to_room = i;

                return &room_p->ai_waypoint_p[found_waypoint_number];
            }
        }
    }

    if (humans[human_p->m_panel_index].cando_floor_check != -1) {
        return NULL;
    }

    for (int i3 = 0; i3 < current_scene_p->num_floors; i3++) {
        if (i3 != floor) {
            for (int i = 0; i < current_scene_p->floors_p[i3].num_rooms; i++) {
                lbool brainwave_first_todo_in_same_room;
                int found_waypoint_number;

                room_p = &current_scene_p->floors_p[i3].rooms_p[i];

                brainwave_first_todo_in_same_room = 0;
                found_waypoint_number = -1;

                for (int i2 = 0; i2 < room_p->num_things_todo; i2++) {
                    if (&room_p->ai_waypoint_p[i2] != m_waypoint_p) {
                        if (humans[human_p->m_panel_index].mind_control_first_todo_p->cando
                                && humans[human_p->m_panel_index].mind_control_first_todo_p->cando == room_p->ai_waypoint_p[i2].anim_info) {
                            brainwave_first_todo_in_same_room = 1;
                        }

                        if (room_p->ai_waypoint_p[i2].anim_info == can_do) {
                            if (room_p->ai_waypoint_p[i2].in_use_by && dont_check_in_use_by == 0) {
                                continue;
                            }

                            if (found_waypoint_number == -1) {
                                found_waypoint_number = i2;
                            }
                        }
                    }
                }

                if (brainwave_first_todo_in_same_room == 0 && found_waypoint_number != -1) {
                    m_moving_to_floor = i3;
                    m_moving_to_room = i;

                    return &room_p->ai_waypoint_p[found_waypoint_number];
                }
            }
        }
    }

    return NULL;
}

/*
================
AIHuman::set_new_cando_waypoint_any_floor

Like set_new_cando_waypoint, without the limit to one floor.
================
*/
ai_waypoint_s *AIHuman::set_new_cando_waypoint_any_floor(can_dos_e can_do)
{
    Actor *actor_p = get_parent_actor();
    int cando_floor_check = humans[actor_p->m_panel_index].cando_floor_check;

    humans[actor_p->m_panel_index].cando_floor_check = -1;
    m_decision_p = set_new_cando_waypoint(can_do);
    humans[actor_p->m_panel_index].cando_floor_check = cando_floor_check;

    return m_decision_p;
}

/*
================
AIHuman::find_cando_on_current_floor

The first free place for this on the floor where the person is. NULL when there is none.
================
*/
ai_waypoint_s *AIHuman::find_cando_on_current_floor(can_dos_e can_do)
{
    Room *room_p;
    Npc *human_p = (Npc *) get_parent_actor();
    FindpathStatus *fp_p;
    int floor;
    int room;                                             // never read

    fp_p = human_p->get_findpath_p();

    floor = fp_p->get_face_on_floor();
    room = fp_p->get_face_on_room();

    if (floor != -1) {
        for (int i = 0; i < current_scene_p->floors_p[floor].num_rooms; i++) {
            lbool brainwave_first_todo_in_same_room;      // never read
            int found_waypoint_number;                    // never read

            room_p = &current_scene_p->floors_p[floor].rooms_p[i];

            brainwave_first_todo_in_same_room = 0;
            found_waypoint_number = -1;

            for (int i2 = 0; i2 < room_p->num_things_todo; i2++) {
                if (&room_p->ai_waypoint_p[i2] != m_waypoint_p) {
                    if (room_p->ai_waypoint_p[i2].anim_info == can_do) {
                        if (room_p->ai_waypoint_p[i2].in_use_by == 0) {
                            m_moving_to_floor = floor;
                            m_moving_to_room = i;

                            return &room_p->ai_waypoint_p[i2];
                        }
                    }
                }
            }
        }
    }

    return NULL;
}

/*
================
AIHuman::set_new_cando_waypoint

Takes the next free place for this and goes there. Returns it, or NULL when there is none: then the person has no place at all.
================
*/
ai_waypoint_s *AIHuman::set_new_cando_waypoint(can_dos_e can_do)
{
    Actor *actor_p = get_parent_actor();

    clear_waypoint_in_use();

    humans[actor_p->m_panel_index].bored_count = 0.0f;

    m_waypoint_p = find_cando(can_do, 0);

    if (m_waypoint_p) {
        Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
        actor_set_waypoint_target(point, 1.0f);

        m_waypoint_p->in_use_by = actor_p->get_handle();

        m_state_fp = &AIHuman::init_move_to_target;
    }

    return m_waypoint_p;
}

/*
================
AIHuman::set_new_cando_waypoint_no_in_use_by_checks

Goes to a place for this, even if somebody else has it: that person has to think of something else.
================
*/
ai_waypoint_s *AIHuman::set_new_cando_waypoint_no_in_use_by_checks(can_dos_e can_do)
{
    Actor *actor_p = get_parent_actor();

    clear_waypoint_in_use();

    humans[actor_p->m_panel_index].bored_count = 0.0f;

    m_waypoint_p = find_cando(can_do, 1);

    if (m_waypoint_p) {
        if (m_waypoint_p->in_use_by) {
            Actor *in_use_by_actor_p;
            AIHuman *in_use_by_actor_ai_p;

            in_use_by_actor_p = (Actor *) object_mgr.get_object_ptr(m_waypoint_p->in_use_by);
            in_use_by_actor_ai_p = (AIHuman *) in_use_by_actor_p->get_ai_p();

            in_use_by_actor_ai_p->actor_stop_findpath();
            in_use_by_actor_ai_p->clear_waypoint_in_use();
            in_use_by_actor_ai_p->m_state_fp = &AIHuman::init_ai_decision;
        }

        Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
        actor_set_waypoint_target(point, 1.0f);

        m_waypoint_p->in_use_by = actor_p->get_handle();

        m_state_fp = &AIHuman::init_move_to_target;
    }

    return m_waypoint_p;
}

/*
================
AIHuman::set_new_cando_waypoint_room_only

Takes a free place for this in the same room and goes there. When there is none, everything stays as it is.
================
*/
ai_waypoint_s *AIHuman::set_new_cando_waypoint_room_only(can_dos_e can_do)
{
    ai_waypoint_s *temp_waypoint_p;
    Actor *actor_p = get_parent_actor();

    humans[actor_p->m_panel_index].bored_count = 0.0f;

    temp_waypoint_p = find_cando_in_room_only(can_do);

    if (temp_waypoint_p) {
        clear_waypoint_in_use();

        m_waypoint_p = temp_waypoint_p;

        Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
        actor_set_waypoint_target(point, 1.0f);

        m_waypoint_p->in_use_by = actor_p->get_handle();

        m_state_fp = &AIHuman::init_move_to_target;
    }

    return temp_waypoint_p;
}

/*
================
AIHuman::get_new_cando_waypoint_room_only

Looks for a free place for this in the same room, and doesn't take it yet.
================
*/
ai_waypoint_s *AIHuman::get_new_cando_waypoint_room_only(can_dos_e can_do)
{
    ai_waypoint_s *temp_waypoint_p;
    Actor *actor_p = get_parent_actor();

    humans[actor_p->m_panel_index].bored_count = 0.0f;

    temp_waypoint_p = find_cando_in_room_only(can_do);

    return temp_waypoint_p;
}

/*
================
AIHuman::set_new_cando_waypoint_chased_away

Flees to a place for this in one of the next rooms.
================
*/
ai_waypoint_s *AIHuman::set_new_cando_waypoint_chased_away(can_dos_e can_do)
{
    Actor *actor_p = get_parent_actor();

    clear_waypoint_in_use();

    humans[actor_p->m_panel_index].bored_count = 0.0f;

    m_waypoint_p = find_cando_chased_away(can_do);

    if (m_waypoint_p) {
        Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
        actor_set_waypoint_target(point, 1.0f);

        m_waypoint_p->in_use_by = actor_p->get_handle();

        m_state_fp = &AIHuman::init_move_to_target;
    }

    return m_waypoint_p;
}

/*
================
AIHuman::set_new_cando_waypoint_keep_in_room

Goes to a place for this in the same room, or to the middle of it.
================
*/
ai_waypoint_s *AIHuman::set_new_cando_waypoint_keep_in_room(can_dos_e can_do)
{
    Actor *actor_p = get_parent_actor();

    clear_waypoint_in_use();

    humans[actor_p->m_panel_index].bored_count = 0.0f;

    m_waypoint_p = find_cando_keep_in_room(can_do);

    if (m_waypoint_p) {
        Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
        actor_set_waypoint_target(point, 1.0f);

        m_waypoint_p->in_use_by = actor_p->get_handle();

        m_state_fp = &AIHuman::init_move_to_target;
    }

    return m_waypoint_p;
}

/*
================
AIHuman::set_waypoint_p

Takes this place, gives the old one back, and goes there.
================
*/
void AIHuman::set_waypoint_p(ai_waypoint_s *new_waypoint_p)
{
    Actor *actor_p = get_parent_actor();

    clear_waypoint_in_use();

    m_waypoint_p = new_waypoint_p;

    Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
    actor_set_waypoint_target(point, 1.0f);

    m_waypoint_p->in_use_by = actor_p->get_handle();

    m_state_fp = &AIHuman::init_move_to_target;
}

/*
================
AIHuman::clear_waypoint_in_use

Gives the place back, so that others can have it. A place that was made for this person alone is forgotten.
================
*/
void AIHuman::clear_waypoint_in_use()
{
    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;

    if (m_waypoint_p) {
        if (m_waypoint_p->in_use_by == human_p->get_handle()) {
            m_waypoint_p->in_use_by = 0;
        }
    }
    if (m_waypoint_p == &humans[panel_index].ai_waypoint) {
        m_waypoint_p = NULL;
    }
}

float visited_room_balance = 20.0f;                       // how much it counts that somebody was in a room lately, or likes it

/*
================
compare_temp_room

For qsort: the room with the highest value comes first.
================
*/
int compare_temp_room(const void *temp_room_p1, const void *temp_room_p2)
{
    return (int) (((temp_room_s *) temp_room_p2)->sort - ((temp_room_s *) temp_room_p1)->sort);
}

/*
================
AIHuman::find_cando_chased_away

Flees into the next room. When there are several, the best one is where no ghost is on the way, that the person likes, that they
haven't been in lately, and where something can be done. Returns a place there for can_do, or NULL.
================
*/
ai_waypoint_s *AIHuman::find_cando_chased_away(can_dos_e can_do)
{
    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;
    Room *current_room_p;
    Room *dest_room_p;
    int num_rooms;
    FindpathStatus *fp_p;
    int floor;
    int room;
    temp_room_s temp_rooms[16];

    num_rooms = 0;

    fp_p = human_p->get_findpath_p();

    floor = fp_p->get_face_on_floor();
    room = fp_p->get_face_on_room();

    if (floor == -1) {
        return NULL;
    }
    current_room_p = &current_scene_p->floors_p[floor].rooms_p[room];

    // the ghoul room has two rooms to choose from: the other one
    if (game.get_level_number() == LEVEL_GHOULROOM) {
        if (room == 1) {
            dest_room_p = &current_scene_p->floors_p[1].rooms_p[2];
        } else {
            dest_room_p = &current_scene_p->floors_p[1].rooms_p[1];
        }
        return find_cando_in_room(dest_room_p, can_do, 0);
    }

    if (current_room_p->num_adj_rooms <= 0) {
        SHUT_DOWN("Error: This room has NO adjacent ROOMS!!!!!\n", 5063);
    }
    printf("-----------------------\n");

    if (current_room_p->num_adj_rooms >= 2) {
        num_rooms = current_room_p->num_adj_rooms;

        for (int i2 = 0; i2 < num_rooms; i2++) {
            temp_rooms[i2].sort = 0.0f;
        }

        // a door in the direction of a ghost, seen from the person, is bad
        for (int i2 = 0; i2 < num_ghosts; i2++) {
            Actor *ghost_p = (Actor *) object_mgr.get_object_ptr(ghosts[i2].npc_handle);

            if (ghost_p) {
                Vec3 ghost_pos = ghost_p->get_pos();
                Vec3 human_pos = human_p->get_pos();

                Vec3 to_ghost_vec = ghost_pos - human_pos;

                for (int i3 = 0; i3 < current_room_p->num_adj_rooms; i3++) {
                    Vec3 to_door_vec = Vec3(current_room_p->door_info[i3].door_vert) - ghost_pos;

                    float to_door_angle = to_ghost_vec.signed_xz_angle_between(to_door_vec) * geom3d::TO_DEG;

                    float door_ghost_check = to_door_angle > 0.0f ? to_door_angle : -to_door_angle;

                    if (door_ghost_check < 90.0f) {
                        temp_rooms[i3].sort -= 90.0f - door_ghost_check;
                    }
                }
            }
        }

        // cando_floor_check: a floor, or -2 for this floor, or -1 for all.
        // BUG: sort was counted for door i, but from here on num_real_rooms is its number, which is smaller once a room is left out
        int num_real_rooms = 0;

        for (int i = 0; i < num_rooms; i++) {
            lbool check_floor = 0;

            if (humans[human_p->m_panel_index].cando_floor_check >= 0) {
                if (humans[human_p->m_panel_index].cando_floor_check
                        == current_scene_p->floors_p[floor].rooms_p[room].door_info[i].adj_rooms[0]) {
                    check_floor = 1;
                }
            } else {
                if (humans[human_p->m_panel_index].cando_floor_check == -2) {
                    if (floor == current_scene_p->floors_p[floor].rooms_p[room].door_info[i].adj_rooms[0]) {
                        check_floor = 1;
                    }
                } else {
                    check_floor = 1;
                }
            }

            if (check_floor) {
                Room *this_room_p;

                temp_rooms[num_real_rooms].room[0] =
                        current_scene_p->floors_p[floor].rooms_p[room].door_info[i].adj_rooms[0];
                temp_rooms[num_real_rooms].room[1] =
                        current_scene_p->floors_p[floor].rooms_p[room].door_info[i].adj_rooms[1];

                this_room_p = &current_scene_p->floors_p[temp_rooms[num_real_rooms].room[0]]
                                       .rooms_p[temp_rooms[num_real_rooms].room[1]];

                temp_rooms[num_real_rooms].affinity_p = NULL;

                for (int i2 = 0; i2 < m_num_affinities; i2++) {
                    if (temp_rooms[num_real_rooms].room[0] == m_affinity_table_p[i2].floor
                            && temp_rooms[num_real_rooms].room[1] == m_affinity_table_p[i2].room) {
                        temp_rooms[num_real_rooms].affinity_p = &m_affinity_table_p[i2];
                        i2 = m_num_affinities;                // found
                    }
                }

                int bindex = humans[panel_index].old_rooms_index;

                temp_rooms[num_real_rooms].visited = 0;

                for (int i2 = 5; i2 > 0; i2--) {
                    bindex--;
                    if (bindex < 0) {
                        bindex = 4;
                    }

                    if (temp_rooms[num_real_rooms].room[0] == humans[panel_index].old_rooms[0][bindex]
                            && temp_rooms[num_real_rooms].room[1] == humans[panel_index].old_rooms[1][bindex]) {
                        temp_rooms[num_real_rooms].visited = i2;
                        i2 = 0;                               // found: 5 for the last room, 1 for the oldest
                    }
                }

                if (temp_rooms[num_real_rooms].affinity_p) {
                    temp_rooms[num_real_rooms].sort += temp_rooms[num_real_rooms].affinity_p->affinity / 100.0f
                            * visited_room_balance;
                }

                if (current_scene_p->floors_p[temp_rooms[num_real_rooms].room[0]].rooms_p[temp_rooms[num_real_rooms].room[1]]
                                .num_things_todo == 0) {
                    temp_rooms[num_real_rooms].sort -= 5.0f;
                }

                for (int i2 = 0; i2 < this_room_p->num_active_powers; i2++) {
                    if (ghost_power_table[this_room_p->active_ghost_powers[i2]].type == POWER_TYPE_ATTRACT) {
                        temp_rooms[num_real_rooms].sort += 50.0f;
                    }
                }

                temp_rooms[num_real_rooms].sort -= temp_rooms[num_real_rooms].visited * visited_room_balance;

                if (temp_rooms[num_real_rooms].room[0] != floor) {
                    temp_rooms[num_real_rooms].sort -= 1.0f;
                }
                num_real_rooms++;
            }
        }

        // the best room, or by chance one of the best
        qsort(temp_rooms, num_real_rooms, sizeof(temp_room_s), compare_temp_room);

        int num_same_rooms = 1;

        if (num_real_rooms >= 2) {
            for (int i2 = 1; i2 < num_real_rooms; i2++) {
                if (temp_rooms[0].sort == temp_rooms[i2].sort) {
                    num_same_rooms++;
                }
            }
        }

        int dest_room = get_random_number(0, num_same_rooms);

        dest_room_p = &current_scene_p->floors_p[temp_rooms[dest_room].room[0]].rooms_p[temp_rooms[dest_room].room[1]];
        update_old_room(panel_index, floor, room, temp_rooms[dest_room].room[0], temp_rooms[dest_room].room[1]);
    } else {
        dest_room_p = &current_scene_p->floors_p[current_room_p->door_info[0].adj_rooms[0]]
                               .rooms_p[current_room_p->door_info[0].adj_rooms[1]];
        update_old_room(panel_index, floor, room, current_room_p->door_info[0].adj_rooms[0],
                current_room_p->door_info[0].adj_rooms[1]);
    }

    return find_cando_in_room(dest_room_p, can_do, 0);
}

/*
================
AIHuman::find_cando_in_room

By chance one of the free places for this in the room. When there is none: NULL if cando_must_exist, else a place of the person's own
in the middle of the room.
================
*/
ai_waypoint_s *AIHuman::find_cando_in_room(Room *dest_room_p, can_dos_e can_do, lbool cando_must_exist)
{
    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;
    ai_waypoint_s *temp_waypoints_p[16];
    int num_candos;

    num_candos = 0;

    for (int i2 = 0; i2 < dest_room_p->num_things_todo; i2++) {
        if (dest_room_p->ai_waypoint_p[i2].anim_info == can_do) {
            if (dest_room_p->ai_waypoint_p[i2].in_use_by == 0 && m_waypoint_p != &dest_room_p->ai_waypoint_p[i2]) {
                temp_waypoints_p[num_candos] = &dest_room_p->ai_waypoint_p[i2];
                num_candos++;
            }
        }
    }

    if (num_candos) {
        int random_waypoint;

        random_waypoint = get_random_number(0, num_candos);

        return temp_waypoints_p[random_waypoint];
    } else {
        if (cando_must_exist) {
            return NULL;
        }
    }
    ai_waypoint_s *ai_waypoint_p = &humans[panel_index].ai_waypoint;

    ai_waypoint_p->point_x = dest_room_p->zone_poly_p->centroid.x;
    ai_waypoint_p->point_y = dest_room_p->zone_poly_p->centroid.y;
    ai_waypoint_p->point_z = dest_room_p->zone_poly_p->centroid.z;

    ai_waypoint_p->point_w = 1.0f;

    ai_waypoint_p->anim_info = can_do;

    sprintf(ai_waypoint_p->waypoint_name, "Temp Wayp");

    ai_waypoint_p->in_use_by = 0;

    return ai_waypoint_p;
}

/*
================
AIHuman::update_old_room

Remembers the last five rooms that the person has left.
================
*/
void AIHuman::update_old_room(int panel_index, int floor, int room, int new_floor, int new_room)
{
    m_moving_to_floor = new_room;                         // BUG: the two have changed places
    m_moving_to_room = new_floor;

    humans[panel_index].old_rooms[0][humans[panel_index].old_rooms_index] = floor;
    humans[panel_index].old_rooms[1][humans[panel_index].old_rooms_index] = room;
    humans[panel_index].old_rooms_index++;
    if (humans[panel_index].old_rooms_index >= 5) {
        humans[panel_index].old_rooms_index = 0;
    }
}

/*
================
AIHuman::find_cando_keep_in_room

By chance one of the free places for this in the person's room, or else a place of their own in the middle of it.
================
*/
ai_waypoint_s *AIHuman::find_cando_keep_in_room(can_dos_e can_do)
{
    Room *current_room_p;
    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;
    FindpathStatus *fp_p;
    int floor;
    int room;
    ai_waypoint_s *temp_waypoints_p[16];
    int num_candos;

    fp_p = human_p->get_findpath_p();

    floor = fp_p->get_face_on_floor();
    room = fp_p->get_face_on_room();

    if (floor == -1) {
        return NULL;
    }
    current_room_p = &current_scene_p->floors_p[floor].rooms_p[room];

    num_candos = 0;

    for (int i2 = 0; i2 < current_room_p->num_things_todo; i2++) {
        if (current_room_p->ai_waypoint_p[i2].anim_info == can_do) {
            if (current_room_p->ai_waypoint_p[i2].in_use_by == 0
                    && m_waypoint_p != &current_room_p->ai_waypoint_p[i2]) {
                temp_waypoints_p[num_candos] = &current_room_p->ai_waypoint_p[i2];
                num_candos++;
            }
        }
    }

    if (num_candos) {
        int random_waypoint;

        random_waypoint = get_random_number(0, num_candos);

        return temp_waypoints_p[random_waypoint];
    }

    ai_waypoint_s *ai_waypoint_p = &humans[panel_index].ai_waypoint;

    ai_waypoint_p->point_x = current_room_p->zone_poly_p->centroid.x;
    ai_waypoint_p->point_y = current_room_p->zone_poly_p->centroid.y;
    ai_waypoint_p->point_z = current_room_p->zone_poly_p->centroid.z;

    ai_waypoint_p->point_w = 1.0f;

    ai_waypoint_p->anim_info = can_do;

    sprintf(ai_waypoint_p->waypoint_name, "Temp Wayp");

    ai_waypoint_p->in_use_by = 0;

    return ai_waypoint_p;
}

/*
================
AIHuman::find_cando_in_room_only

The first free place for this in the person's room. NULL when there is none.
================
*/
ai_waypoint_s *AIHuman::find_cando_in_room_only(can_dos_e can_do)
{
    Room *current_room_p;
    Npc *human_p = (Npc *) get_parent_actor();
    int panel_index = human_p->m_panel_index;             // never read
    FindpathStatus *fp_p;
    int floor;
    int room;
    ai_waypoint_s *temp_waypoints_p[16];
    int num_candos;

    fp_p = human_p->get_findpath_p();

    floor = fp_p->get_face_on_floor();
    room = fp_p->get_face_on_room();

    if (floor == -1) {
        return NULL;
    }
    current_room_p = &current_scene_p->floors_p[floor].rooms_p[room];

    num_candos = 0;

    for (int i2 = 0; i2 < current_room_p->num_things_todo; i2++) {
        if (current_room_p->ai_waypoint_p[i2].anim_info == can_do) {
            if (current_room_p->ai_waypoint_p[i2].in_use_by == 0
                    && m_waypoint_p != &current_room_p->ai_waypoint_p[i2]) {
                temp_waypoints_p[num_candos] = &current_room_p->ai_waypoint_p[i2];
                num_candos++;
            }
        }
    }

    if (num_candos) {
        return temp_waypoints_p[0];
    } else {
        return NULL;
    }
}

/*
================
AIHuman::setup_first_cando
================
*/
void AIHuman::setup_first_cando(ai_waypoint_s *first_p)
{
    cando_clear_attract_bubble(get_parent_actor(), 0);

    clear_waypoint_in_use();

    m_decision_p = m_waypoint_p = first_p;

    Vec4 point = *(Vec4 *) &m_waypoint_p->point_x;
    actor_set_waypoint_target(point, 1.0f);

    m_waypoint_p->in_use_by = get_parent_actor()->get_handle();

    m_state_fp = &AIHuman::init_move_to_target;
}

/*
================
AIHuman::check_first_list_todos

What goes before everything else, as soon as the room has a place for it: the first task of a mind control power, then the list
of the level, as long as the person isn't terrified. An entry can have a function that must agree. Returns the place, or NULL
when the person can go on as before.
================
*/
ai_waypoint_s *AIHuman::check_first_list_todos()
{
    Npc *human_p;
    int panel_index;
    ai_waypoint_s *first_p;

    if (m_cando_uninterruptable) {
        return NULL;
    }
    if (m_decision_p) {
        if (m_decision_p->anim_info == CANDO_WITCH_DETECT || m_decision_p->anim_info == CANDO_MEDIUM_DETECT
                || m_decision_p->anim_info == CANDO_WITCH_DEFEND || m_decision_p->anim_info == CANDO_WITCH_ATTACK
                || m_decision_p->anim_info == CANDO_WITCH_CURIOUS_AFTER_DETECT
                || m_decision_p->anim_info == CANDO_WITCH_ATTACK_AFTER_DETECT) {
            return NULL;
        }
    }

    human_p = (Npc *) get_parent_actor();
    panel_index = human_p->m_panel_index;

    if (humans[panel_index].mind_control_cando) {
        return NULL;
    }
    if (humans[panel_index].mind_control_first_todo_p->cando) {
        if (humans[panel_index].mind_control_first_todo_p->data) {
            first_p = get_new_cando_waypoint_room_only(humans[panel_index].mind_control_first_todo_p->cando);

            if (first_p) {
                if (((lbool (*)(Actor *, int, ai_waypoint_s *)) humans[panel_index].mind_control_first_todo_p->data)(
                        get_parent_actor(), humans[panel_index].mind_control_first_todo_p->data2, first_p)) {
                    setup_first_cando(first_p);
                    return first_p;
                }
            }
        } else {
            first_p = get_new_cando_waypoint_room_only(humans[panel_index].mind_control_first_todo_p->cando);

            if (first_p) {
                setup_first_cando(first_p);
                return first_p;
            }
        }
    }

    if (humans[panel_index].freaked_out >= terrorfied_level) {
        if (m_num_like_first_todos) {
            if (m_waypoint_p) {
                for (int i = 0; i < m_num_like_first_todos; i++) {
                    if (m_waypoint_p->anim_info == m_like_todo_first_table_p[i].cando) {
                        return NULL;
                    }
                }
            }
            for (int i2 = 0; i2 < m_num_like_first_todos; i2++) {
                if (m_like_todo_first_table_p[i2].data) {
                    first_p = get_new_cando_waypoint_room_only(m_like_todo_first_table_p[i2].cando);

                    if (first_p) {
                        if (((lbool (*)(Actor *, int, ai_waypoint_s *)) m_like_todo_first_table_p[i2].data)(
                                get_parent_actor(), m_like_todo_first_table_p[i2].data2, first_p)) {
                            setup_first_cando(first_p);
                            return first_p;
                        }
                    }
                } else {
                    first_p = get_new_cando_waypoint_room_only(m_like_todo_first_table_p[i2].cando);

                    if (first_p) {
                        setup_first_cando(first_p);
                        return first_p;
                    }
                }
            }
        }
    }

    return NULL;
}

float talk_distance = 70.0f;                              // so close two people have to be
float talk_reset_count = 30.0f;                           // so long the two don't talk again

/*
================
AIHuman::find_someone_to_talk_to

Looks for somebody in the same room, close by, that the person hasn't talked to for a while.
================
*/
lbool AIHuman::find_someone_to_talk_to()
{
    Npc *human_p = (Npc *) get_parent_actor();
    int talker = human_p->m_panel_index;

    if (m_sociable == 0 || m_cando_uninterruptable || humans[talker].sleep > 0.0f || humans[talker].busted
            || humans[talker].talking_to != -1 || human_p->is_bubble_enabled()) {
        return 0;
    }

    for (int listener = 0; listener < num_humans; listener++) {
        if (listener != talker) {
            if (humans[talker].talk_count[listener] < 0.0001f) {
                Npc *friend_p;

                friend_p = (Npc *) object_mgr.get_object_ptr(humans[listener].npc_handle);

                if (friend_p) {
                    if (!friend_p->is_bubble_enabled()) {
                        FindpathStatus *fp_p;
                        int floor;
                        int room;

                        fp_p = human_p->get_findpath_p();

                        floor = fp_p->get_face_on_floor();
                        room = fp_p->get_face_on_room();

                        fp_p = friend_p->get_findpath_p();

                        if (floor == fp_p->get_face_on_floor() && room == fp_p->get_face_on_room()) {
                            Vec4 pos1 = human_p->get_pos();
                            Vec4 pos2 = friend_p->get_pos();
                            float dist = pos1.distance_xz(pos2);

                            if (dist < talk_distance) {
                                m_waypoint_p = &humans[talker].talk_waypoint;

                                humans[talker].talk_waypoint.anim_info = CANDO_TALK_NORMAL;

                                humans[talker].talking_to = listener;
                                humans[talker].npc_talked_to_handle[listener] = humans[listener].npc_handle;
                                humans[talker].talk_count[listener] = talk_reset_count + get_frandom_number(0.0f, 5.0f);

                                m_waypoint_p->in_use_by = 0;

                                Vec4 dir = pos2 - pos1;
                                dir.y = 0.0f;
                                dir.normalize3();

                                m_waypoint_p->align_dir_x = dir.x;
                                m_waypoint_p->align_dir_y = dir.y;
                                m_waypoint_p->align_dir_z = dir.z;
                                m_waypoint_p->align_dir_w = 1.0f;

                                m_state_fp = &AIHuman::init_turn_to_cando;

                                return 1;
                            }
                        }
                    }
                }
            }
        }
    }

    return 0;
}

Vec4 cam_actor_head_offset(0.0f, 40.0f, 0.0f, 0.0f);      // the camera of AIHuman::init_run_scared looks there
int z_particle_handle;                                    // the last Z
