// Asylum.cpp -- the objective of the level Asylum: only the clock runs. No level of the released game uses it

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "List.h"
#include "MiniFindpath.h"
#include "Objective.h"

/*
================
ObjectiveAsylum::ObjectiveAsylum
================
*/
ObjectiveAsylum::ObjectiveAsylum()
{
    had_time_warning = 0;
}

/*
================
ObjectiveAsylum::~ObjectiveAsylum
================
*/
ObjectiveAsylum::~ObjectiveAsylum()
{
}

/*
================
ObjectiveAsylum::do_execute

Warns the player at three o'clock. At six the night is over and the level is lost
================
*/
lbool ObjectiveAsylum::do_execute()
{
    if (!m_g_unlimited_time_cheat_enabled) {
        if (g_panel_p->its_past_the_hour(6, 1)) {
            g_panel_p->roll_in();
            play_speech("hc_1_6", 0);
            input_mgr.set_client_exclusive(m_input_handle);
            set_state(OBJECTIVE_FAILED_OUT_OF_TIME);
        }

        if (!had_time_warning && g_panel_p->its_past_the_hour(3, 1)) {
            play_speech("hc_1_8", 0);
            had_time_warning = 1;
        }
    }
    return 1;
}
