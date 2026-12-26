// test_script.cpp -- two enumerations of one name, both with a value that the debug info doesn't have

#include "types.h"

enum script_state_e { //! R1 match
    STATE_GLOBAL,
    Begin,
    End = 3,
    WaitToTrigger
};
