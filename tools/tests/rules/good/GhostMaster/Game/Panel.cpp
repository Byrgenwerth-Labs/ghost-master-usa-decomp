// Panel.cpp -- a variable outside of functions that shares its name with a static of a function (Panel::display_help has an int): the original's type is the one of the variable outside

#include "types.h"
#include "functions.h"
#include "globals.h"

panel_state_e last_select_panel_mode;
