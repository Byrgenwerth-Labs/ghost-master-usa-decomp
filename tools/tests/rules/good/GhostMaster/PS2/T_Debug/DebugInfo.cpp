// DebugInfo.cpp -- example for tools/rules.c: behind a loop with a variable of its own, the name means the variable of the block again. Nothing may be reported about it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
print_debug_info
================
*/
void print_debug_info()
{
    int i;
    int key;
    int mod_keys;
    sw_key_s *s_p;
    char name[512];
    char title[256];

    s_p = NULL;
    key = 0;
    mod_keys = 0;
    sprintf(title, "%p %d %d", s_p, key, mod_keys);
    sprintf(name, "%s\n", title);
    dbg_printf(name);

    for (int i = 0; i < 8; i++) {
        dbg_printf("%d = %d\n", i, debug_edit_numbers[i]);
    }
    for (i = 0; monitor_entries[i].type != MON_END; i++) {
        dbg_printf("%s\n", monitor_entries[i].name_p);
    }
}
