// Scenes.cpp -- example for tools/rules.c: find_fetter_s is the other name of the structure that the records call find_fetter_t. Nothing may be reported about it
#include "library.h"
#include "functions.h"
#include "globals.h"

/*
================
find_next_fetter

Goes on with a search of find_first_fetter. handle has to be from a call that found something.
================
*/
fetter_s *find_next_fetter(find_fetter_s &handle)
{
    for (int i = handle.fetter_index; i < g_scene_graph.m_num_fetters; i++) {
        if (g_scene_graph.m_fetters_p[i].fetter == handle.fetter_type) {
            if (!handle.fetter_sector_p || (handle.fetter_sector_p && handle.fetter_sector_p == g_scene_graph.m_fetters_p[i].sector_p)) {
                handle.fetter_index = i + 1;
                return &g_scene_graph.m_fetters_p[i];
            }
        }
    }
    return NULL;
}
