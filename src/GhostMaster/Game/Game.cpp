// Game.cpp -- what the game is doing: menus, loading, playing, leaving a level

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "MiniFindpath.h"
#include "game.h"
#include "CheatMgr.h"
#include "objectmgr.h"
#include "Vector.h"
#include "entity.h"
#include "Object.h"
#include "RenderMgr.h"
#include "Objective.h"
#include "List.h"
#include "BaseWorld.h"
#include "LoadingScreenObject.h"
#include "PauseMenuObject.h"
#include "logging.h"

int g_delay_loading_fudgification = 0;                      // frames until the level loads: the loading screen is drawn first
int fly_camera_handle;
bool g_level_just_been_quit;

Game game;

/*
================
Game::Game
================
*/
Game::Game()
{
    m_level_loaded = m_is_running = 0;
    m_objective = 0;
    g_level_just_been_quit = false;
    show_frontend();
}

/*
================
Game::init

Starts everything that the whole game needs, once
================
*/
lbool Game::init()
{
    initialise_findpath_system(4096);
    camera_mgr.init();
    init_resourcing();
    init_shadow_render_texture();
    init_ghost_cursor();
    sound_mgr.load_sfx_bank("common");
    m_unique_id = 1;
    memory_card.initialise();
    return 1;
}

/*
================
Game::init_resourcing

Says when each kind of resource may leave the memory
================
*/
lbool Game::init_resourcing()
{
    resource_mgr.initialise(2048);
    init_anims();
    body_resources.init(RES_FREE_BETWEEN_SCENE_IF_NOT_USED);
    body_anim_resources.init(RES_FREE_BETWEEN_SCENE_IF_NOT_USED);
    fx_script_resources.init(RES_FREE_NEVER);
    template_resources.init(RES_FREE_NEVER);
    return 1;
}

/*
================
Game::load_level

Loads the level that set_level_number chose
================
*/
lbool Game::load_level()
{
    char name[256];

    disable_multistream();

    sprintf(name, "%s%s", get_level_dir(), get_level_name());
    strupr(name);
    m_world.load_level(name);
    m_world.run_level_gfx();
    g_scene_graph.setup_geom_obj_behaviours();
    m_world.init_game_data();
    initialise_scene_data(name);
    connect_doors();
    m_level_loaded = 1;

    enable_multistream();
    return 1;
}

/*
================
Game::show_frontend
================
*/
lbool Game::show_frontend()
{
    set_state(GS_SHOW_FRONTEND_INIT);
    return 1;
}

int fudge_delay = 20;                                       // frames until the game counts as running

lbool displaying_level_loading_screen = 0;

/*
================
Game::execute

One frame of the game: does what the state asks for, then gives all objects their turn
================
*/
lbool Game::execute()
{
    if (m_state != GS_RUN_GAME) {
        m_is_running = 0;
        fudge_delay = 20;
    } else if (fudge_delay == 0) {
        m_is_running = 1;
    } else {
        fudge_delay--;
    }

    switch (m_state) {
    case GS_SHOW_FRONTEND_INIT:
        load_all_anims();
        g_frontend_p = new FrontEndObject;
        g_frontend_p->set_name("FrontEnd");
        object_mgr.add_object(g_frontend_p);
        g_frontend_p->init(FE_STATE_MAIN_MENU_INIT);
        input_mgr.add_default_system_client();
        g_level_just_been_quit = false;
        set_state(GS_SHOW_FRONTEND);
        break;

    case GS_LOAD_LEVEL:
        // the loading screen has to be on the screen before the game stands still
        if (!LoadingScreenObject::get_global_instance()) {
            LoadingScreenObject *loading_screen_p;

            loading_screen_p = new LoadingScreenObject;
            loading_screen_p->set_name("LoadingScreen");
            object_mgr.add_object(loading_screen_p);
            loading_screen_p->init();
            g_delay_loading_fudgification = 4;
        }

        if (g_delay_loading_fudgification) {
            g_delay_loading_fudgification--;
            break;
        }

        sound_mgr.stop_all_sound(1);
        object_mgr.remove_object(LoadingScreenObject::get_global_instance(), __FILE__, 434, 0);
        remove_current_level();

        displaying_level_loading_screen = 1;
        load_level();

        // a camera above the place where the level begins
        {
            Locator *locator_p = m_world.get_first_player_start();
            if (!locator_p) {
                SHUT_DOWN("No start points in the level!", 450);
            }

            Vec3 cam_pos(locator_p->m_position.x + 0.0f, locator_p->m_position.y + 800.0f, locator_p->m_position.z + 500.0f);

            FlyCamera *camera_p = new FlyCamera;
            camera_p->set_name("Default Camera");
            object_mgr.add_object(camera_p);
            camera_p->init(locator_p->m_position);
            camera_p->move_to(cam_pos);
            camera_mgr.switch_to_camera(camera_p->get_handle());
            input_mgr.add_client(camera_p->m_input_handle, 4);
            fly_camera_handle = camera_p->get_handle();

            do_current_level_init();
            create_hand_object();
            hide_world_arrow();
            hide_a_door_ajar_door_and_frame();

            PauseMenuObject *pause_menu_p = new PauseMenuObject;
            pause_menu_p->set_name("PauseMenu");
            object_mgr.add_object(pause_menu_p);
            pause_menu_p->init(PM_STATE_PAUSE_OFF);

            render_mgr.enable_drawing();
            g_panel_p->init();
        }

        get_level_sfx_bank(get_level_number());
        m_objective = new_objective(get_level_number());
        displaying_level_loading_screen = 0;
        set_state(GS_RUN_GAME);
        break;

    case GS_SHOW_MENU:
        set_state(GS_RUN_GAME);
        break;

    case GS_SHOW_FRONTEND:
    case GS_RUN_GAME:
        run_game();
        break;

    case GS_LOAD_NEW_GAME:
        LoadingScreenObject *loading_screen_p;

        setup_loading_icon();
        remove_current_level();

        loading_screen_p = new LoadingScreenObject;
        loading_screen_p->set_name("LoadingScreen");
        object_mgr.add_object(loading_screen_p);
        loading_screen_p->init();
        g_delay_loading_fudgification = 4;

        g_panel_p = new Panel;
        g_panel_p->set_name("Panel");
        object_mgr.add_object(g_panel_p);
        g_panel_p->load_resources();

        kill_loading_icon();
        set_state(GS_LOAD_LEVEL);
        break;

    case GS_QUIT_GAME:
        sound_mgr.stop_all_sound(1);
        remove_current_level();
        if (g_panel_p) {
            g_panel_p->destroy(1);
        }
        resource_mgr.free_quit_game_resources();
        if (g_panel_p) {
            object_mgr.remove_object(g_panel_p, __FILE__, 580, 0);
            g_panel_p = NULL;
        }
        set_state(GS_SHOW_FRONTEND_INIT);
        break;

    case GS_QUIT_LEVEL:
        sound_mgr.stop_all_sound(1);
        remove_current_level();
        if (g_panel_p) {
            g_panel_p->destroy(1);
        }
        resource_mgr.free_quit_game_resources();
        if (g_panel_p) {
            object_mgr.remove_object(g_panel_p, __FILE__, 601, 0);
            g_panel_p = NULL;
        }
        g_level_just_been_quit = true;
        set_state(GS_INIT_LEVEL_SELECT);
        break;

    case GS_RETRY_LEVEL:
        sound_mgr.stop_all_sound(1);
        remove_current_level();
        resource_mgr.free_quit_game_resources();
        if (g_panel_p) {
            g_panel_p->m_active = 0;
        }
        set_state(GS_LOAD_LEVEL);
        break;

    case GS_INIT_LEVEL_SELECT:
        PauseMenuObject *pause_menu_p;

        m_is_running = 0;
        pause_menu_p = new PauseMenuObject;
        pause_menu_p->set_name("PauseMenu");
        object_mgr.add_object(pause_menu_p);
        pause_menu_p->init(PM_STATE_LEVEL_SELECT_INIT);
        pause_menu_p->set_level_just_been_quit(g_level_just_been_quit);
        g_level_just_been_quit = false;
        set_state(GS_RUN_GAME);
        break;

    case GS_REMOVE_LEVEL:
        remove_current_level();
        g_panel_p->destroy(0);
        if (g_panel_p) {
            object_mgr.remove_object(g_panel_p, __FILE__, 664, 0);
            g_panel_p = NULL;
        }
        set_state(GS_SHOW_MENU);
        break;

    case GS_WAITING:
        break;

    default:
        SHUT_DOWN_WITH(734, "Unknown state (%d) in Game::execute()!", m_state);
        break;
    }

    profiler.start_profile("object_mgr.execute()");
    object_mgr.execute();
    profiler.start_profile("End: game.execute()");
    return 1;
}

/*
================
Game::start_level_remove
================
*/
void Game::start_level_remove()
{
    set_state(GS_REMOVE_LEVEL);
}

/*
================
Game::shutdown
================
*/
lbool Game::shutdown()
{
    object_mgr.shutdown();
    camera_mgr.shutdown();
    return 1;
}

/*
================
Game::run_game

Looks after the memory card, and goes back to the choice of a level when the objective is reached. The game ends after the last level
================
*/
bool Game::run_game()
{
    g_mci.execute(MCI_DO_CONTROLLER_CHECKS, NULL, NULL, NULL);
    profiler.new_profile("RUN_GAME");

    if (dbg_render_splines) {
        profiler.start_profile("Render Spline Lists");
        Level &level = m_world.get_level();               // our name
        level.render_spline_lists();
        level.render_naabbs();
    }

    if (objective() && objective()->complete()) {
        bool quit = false;

        if (!LevelSelect::is_current_level_done()) {
            LevelSelect::set_current_level_done();
            g_mci.execute(MCI_SAVE, NULL, NULL, NULL);
            if (LevelSelect::all_levels_done()) {
                game.quit();
                quit = true;
            }
        }

        if (!quit) {
            PauseMenuObject *pause_menu_p;

            object_mgr.remove_object(objective(), __FILE__, 844, 0);
            remove_current_level();
            pause_menu_p = new PauseMenuObject;
            pause_menu_p->set_name("PauseMenu");
            object_mgr.add_object(pause_menu_p);
            pause_menu_p->init(PM_STATE_LEVEL_SELECT_INIT);
        }
    }

    profiler.end_profile();
    return true;
}

/*
================
Game::start_new_game
================
*/
lbool Game::start_new_game()
{
    set_state(GS_LOAD_NEW_GAME);
    return 1;
}

/*
================
Game::quit

Back to the main menu
================
*/
lbool Game::quit()
{
    set_state(GS_QUIT_GAME);
    return 1;
}

/*
================
Game::quit_level

Back to the choice of a level
================
*/
lbool Game::quit_level()
{
    set_state(GS_QUIT_LEVEL);
    return 1;
}

/*
================
Game::retry_level
================
*/
lbool Game::retry_level()
{
    set_state(GS_RETRY_LEVEL);
    return 1;
}

/*
================
Game::start_level_load
================
*/
lbool Game::start_level_load()
{
    set_state(GS_LOAD_LEVEL);
    return 1;
}

/*
================
Game::remove_current_level

Frees the level with all its objects. Does nothing when none is loaded
================
*/
lbool Game::remove_current_level()
{
    if (m_level_loaded) {
        texture_mgr.free_all_preloaded_textures();
        camera_mgr.remove_cutscene_camera();
        g_scene_graph.remove_geom_obj_behaviours();

        if (!object_mgr.free_all_objects()) {
            SHUT_DOWN("Game::quit(): Error freeing all game objects!", 969);
        }
        if (!m_world.free_game_data()) {
            SHUT_DOWN("Game::quit(): Error freeing current game entity data!", 973);
        }
        if (!m_world.free_level()) {
            SHUT_DOWN("Game::quit(): Error freeing current game level!", 977);
        }

        input_mgr.free_all_clients();
        input_mgr.add_default_system_client();
    }
    m_level_loaded = 0;
    dbg_show_findpath = 0;
    return 1;
}

/*
================
Game::set_level_number

Chooses the level that load_level loads
================
*/
void Game::set_level_number(level_e new_level)
{
    SceneInstance *scene_data_p;

    m_current_level = new_level;
    scene_data_p = &scene_instance_data[new_level];
    set_level_dir(scene_data_p->m_dir_name_p);
    set_level_name(scene_data_p->m_filename_p);
    set_level_p(&level_data[new_level]);
}

/*
================
Game::set_level_dir
================
*/
void Game::set_level_dir(char *level_name_p)
{
    strcpy(m_level_dir, level_name_p);
}

/*
================
Game::set_level_name

Keeps the name of the level's file with and without its extension
================
*/
void Game::set_level_name(char *level_name_p)
{
    strcpy(m_level_name, level_name_p);
    strcpy(m_level_name_no_ext, level_name_p);
    if (strrchr(m_level_name_no_ext, '.')) {
        *strrchr(m_level_name_no_ext, '.') = 0;
    }
}

/*
================
Game::get_level_sfx_bank

Loads the sounds of a level in place of those of the last one. The later levels have none of their own
================
*/
void Game::get_level_sfx_bank(int level)
{
    sound_mgr.platform_stop_all_sfx(1);
    free_level_sfx_bank(level);

    switch (level) {
    case LEVEL_FRONTEND:
        sound_mgr.load_sfx_bank("common");
        break;
    case LEVEL_A_BARRACKS_TOO_FAR:
        sound_mgr.load_sfx_bank("bankab");
        break;
    case LEVEL_CIRCUMSTANTIAL_EVIDENCE:
        sound_mgr.load_sfx_bank("bankce");
        break;
    case LEVEL_CUCKOOS_NEST:
        sound_mgr.load_sfx_bank("bankcn");
        break;
    case LEVEL_FRAT_BOYZ:
        sound_mgr.load_sfx_bank("bankfb");
        break;
    case LEVEL_FREE_WILLY_AND_BILLY:
        sound_mgr.load_sfx_bank("bankfw");
        break;
    case LEVEL_HAUNTING101:
        sound_mgr.load_sfx_bank("bankh1");
        break;
    case LEVEL_SUMMONERS_FOLLY:
        sound_mgr.load_sfx_bank("banksf");
        break;
    case LEVEL_GHOULROOM:
    case LEVEL_MASTERCLASS:
        sound_mgr.load_sfx_bank("banktr");
        break;
    default:
        printf("**** There is no SFX Bank for level: %d ****\n**** Please create it and add it to ****\n", level);
        printf("**** function Game::get_level_sfx_bank() ****\n");
        printf("**** In File Game.cpp ****\n");
        printf("**** Using default bank common ****\n");
        sound_mgr.load_sfx_bank("common");
        break;
    }
}

/*
================
Game::free_level_sfx_bank
================
*/
void Game::free_level_sfx_bank(int level)
{
    sound_mgr.free_sfx_bank();
}
