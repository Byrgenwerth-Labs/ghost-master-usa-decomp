// TestCutsceneScriptObject.cpp -- its own enumeration, with the name of test_script.cpp's

#include "types.h"

enum script_state_e {
    STATE_GLOBAL,
    CreateEnemyAtRandomPos,
    CreatePortalAtRandomPos,
    WaitForEnemyKilled,
    WaitForABit
};
