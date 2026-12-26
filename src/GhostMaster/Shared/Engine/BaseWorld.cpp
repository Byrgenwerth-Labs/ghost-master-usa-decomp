// BaseWorld.cpp -- the level that is loaded: its geometry (Level) and the definitions of its entities and triggers (GameEntityData)

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "game.h"
#include "Vector.h"
#include "List.h"
#include "BaseApp.h"
#include "GameEntityData.h"
#include "MiniFindpath.h"
#include "logging.h"

/*
================
BaseWorld::BaseWorld
================
*/
BaseWorld::BaseWorld()
{
    m_level_p = NULL;
    m_game_entity_data_p = NULL;

    strncpy(m_level_directory, "LEVELS\\", sizeof(m_level_directory));
}

/*
================
BaseWorld::load_level

Loads the geometry and the textures of a level, builds the scene graph and, unless that is switched off, loads the definitions of
the entities. filename_p is relative to the folder of the levels. Ends the game when the file isn't there
================
*/
lbool BaseWorld::load_level(const char *filename_p)
{
    char filename[256];

    sprintf(filename, "%s%s", m_level_directory, filename_p);

    strncpy(m_level_filename, filename_p, sizeof(m_level_filename));

    printf("**** LOADING LEVEL: %s ****\n", m_level_filename);

    start_load_timer();

    printf("        Loading '.LEV' File...\n");

    if (file_mgr.load_file(filename, 1, (void **) &m_level_p, NULL) <= 0) {
        SHUT_DOWN_WITH(100, "Failed to load level %s", filename_p);
    }

    stop_load_timer(filename);

    m_level_p->relocate_pointers();

    start_load_timer();

    printf("        Loading Level Textures...\n");

    m_level_p->load_textures(game.get_level_dir());

    stop_load_timer("m_level_p->load_textures");

    g_scene_graph.create(m_level_p);

    if (the_app.get_load_game_data()) {
        load_game_data(game.get_level_dir(), game.get_level_dir_no_ext());
    }

    printf("        Finished...\n");

    return 1;
}

/*
================
BaseWorld::free_level

Frees everything that belongs to the level. false when its textures couldn't be freed: the rest then stays, too
================
*/
bool BaseWorld::free_level()
{
    char dir[64];

    printf("**** REMOVING LEVEL: %s ****\n", m_level_filename);

    free_all_anims();

    resource_mgr.free_between_scene_resources();

    // The folder of the level's file
    strcpy(dir, game.get_world().m_level_filename);
    strrchr(dir, '\\')[1] = '\0';

    if (!m_level_p->free_textures(dir)) {
        return false;
    }
    m_level_p->m_findpath_p->destroy();

    g_scene_graph.destroy();

    free_scene_data();

    dbg_free(m_level_p);
    m_level_p = NULL;

    return true;
}

/*
================
BaseWorld::get_level_locator_p

Finds a locator by its name, in any sector. Capitals and small letters are the same. NULL when there is none
================
*/
Locator *BaseWorld::get_level_locator_p(const char *name_p) const
{
    for (slong i = 0; i < m_level_p->m_num_sectors; i++) {
        Sector *sector_p = &m_level_p->m_sectors_p[i];

        for (slong j = 0; j < sector_p->m_num_locators; j++) {
            Locator *locator_p = &sector_p->m_locators_p[j];

            if (strcasecmp(locator_p->m_obj_name, name_p) == 0) {
                return locator_p;
            }
        }
    }
    return NULL;
}

/*
================
BaseWorld::get_first_player_start
================
*/
Locator *BaseWorld::get_first_player_start()
{
    for (int i = 0; i < m_level_p->m_num_sectors; i++) {
        Sector *sector_p = &m_level_p->m_sectors_p[i];

        for (slong j = 0; j < sector_p->m_num_locators; j++) {
            Locator *locator_p = &sector_p->m_locators_p[j];    // our name

            if (locator_p->m_type == LOC_PLAYERSTART) {
                return locator_p;
            }
        }
    }
    return NULL;
}

// Where find_next_player_start goes on: the sector, and the locator in it
static int ps_sn = 0;
static int ps_ln = 0;

/*
================
BaseWorld::find_first_player_start

Finds the first place where a player may start. find_next_player_start gives those behind it, one with each call
================
*/
Locator *BaseWorld::find_first_player_start()
{
    ps_sn = 0;
    ps_ln = 0;

    for (; ps_sn < m_level_p->m_num_sectors; ps_sn++) {
        Sector *sector_p = &m_level_p->m_sectors_p[ps_sn];

        for (; ps_ln < sector_p->m_num_locators; ps_ln++) {
            Locator *locator_p = &sector_p->m_locators_p[ps_ln];    // our name

            if (locator_p->m_type == LOC_PLAYERSTART) {
                ps_ln++;
                return locator_p;
            }
        }
        ps_ln = 0;
    }
    return NULL;
}

/*
================
BaseWorld::find_next_player_start

NULL when there are no more
================
*/
Locator *BaseWorld::find_next_player_start()
{
    for (; ps_sn < m_level_p->m_num_sectors; ps_sn++) {
        Sector *sector_p = &m_level_p->m_sectors_p[ps_sn];

        for (; ps_ln < sector_p->m_num_locators; ps_ln++) {
            Locator *locator_p = &sector_p->m_locators_p[ps_ln];    // our name

            if (locator_p->m_type == LOC_PLAYERSTART) {
                ps_ln++;
                return locator_p;
            }
        }
        ps_ln = 0;
    }
    return NULL;
}

/*
================
BaseWorld::run_level_gfx

Starts the effects that belong to the level. false without a level
================
*/
bool BaseWorld::run_level_gfx()
{
    if (!m_level_p) {
        return false;
    }
    m_level_p->run_level_gfx();

    return true;
}

/*
================
BaseWorld::reset_level

false without a level
================
*/
bool BaseWorld::reset_level()
{
    if (!m_level_p) {
        return false;
    }
    m_level_p->reset();

    return true;
}

/*
================
BaseWorld::destruct_level

Breaks everything in the level that can be broken. false without a level
================
*/
bool BaseWorld::destruct_level()
{
    if (!m_level_p) {
        return false;
    }
    m_level_p->destruct_all();

    return true;
}

/*
================
BaseWorld::reset_gfx

Loads the effects of the level again. false without a level
================
*/
bool BaseWorld::reset_gfx()
{
    if (!m_level_p) {
        return false;
    }
    m_level_p->reload_gfx();

    return true;
}

/*
================
BaseWorld::load_game_data

Loads the definitions of the level's entities and triggers. level_dir_p is the folder below LEVELS, level_name_p the name of the
file without its ending
================
*/
lbool BaseWorld::load_game_data(const char *level_dir_p, const char *level_name_p)
{
    char filename[256];

    sprintf(filename, "%s%s%s.%s", "LEVELS\\", level_dir_p, level_name_p, "GED");

    printf("**** LOADING GAME DATA: %s ****\n", filename);

    if (file_mgr.load_file(filename, 1, (void **) &m_game_entity_data_p, NULL) <= 0) {
        printf("Failed to load game data '%s'!\n", filename);
        return 0;
    }

    m_game_entity_data_p->relocate_pointers();

    m_game_entity_data_p->find_sector_pointers(m_level_p);

    return 1;
}

/*
================
BaseWorld::free_game_data
================
*/
lbool BaseWorld::free_game_data()
{
    if (m_game_entity_data_p) {
        dbg_free_memory_func((void **) &m_game_entity_data_p);
    }
    m_game_entity_data_p = NULL;

    return 1;
}

/*
================
BaseWorld::init_game_data

Creates the entities and triggers of the level from their definitions. 0 when there are none
================
*/
lbool BaseWorld::init_game_data()
{
    int i;
    int num_entities;
    int num_triggers;

    if (!m_game_entity_data_p) {
        return 0;
    }

    num_entities = m_game_entity_data_p->get_num_entity_defs();
    for (i = 0; i < num_entities; i++) {
        EntityDef *entity_def_p = m_game_entity_data_p->get_entity_def(i);    // our name
        Matrix *matrix_p = entity_def_p->get_world_matrix();    // our name
        Vec4 pos(matrix_p->m_elements.m_4x4[3][0], matrix_p->m_elements.m_4x4[3][1], matrix_p->m_elements.m_4x4[3][2]);

        init_template(entity_def_p->get_template_name(), &pos, NULL);
    }

    num_triggers = m_game_entity_data_p->get_num_trigger_defs();
    for (i = 0; i < num_triggers; i++) {
        create_trigger_from_trigger_def(m_game_entity_data_p->get_trigger_def(i));
    }
    return 1;
}
