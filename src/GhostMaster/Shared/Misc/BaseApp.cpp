// BaseApp.cpp -- the program as a whole, the part that is the same on every machine: starts all managers, runs them once a frame, and ends them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"
#include "BaseApp.h"
#include "logging.h"

ulong user_id = 0;
lbool debugger;

/*
================
BaseApp::BaseApp

The command line and both switches start empty; m_root_dir gets its value later, by set_root_dir.
================
*/
BaseApp::BaseApp()
{
    m_cmd_line[0] = 0;
    m_cmd_line_p = m_cmd_line;
    m_show_frontend = false;
    m_load_game_data = false;
}

/*
================
BaseApp::init

Starts everything one after the other, under the loading icon, and shows the two films of the companies at the end.
================
*/
lbool BaseApp::init(char *command_line)
{
    disable_multistream();

    object_mgr.init();

    display_mgr.init(640, 448);

    setup_all_heaps();

    process_command_line(command_line);

    input_mgr.init(16);

    noise_mgr.init();
    texture_mgr.init(1);
    render_mgr.init();

    profiler.init();

    setup_language();
    load_all_game_text();
    dbg_init_text();

    init_loading_icon();
    setup_loading_icon();

    script_mgr.init();

    game.init();

    load_global_psystems();

    enable_multistream();

    kill_loading_icon();

    g_mci.execute(MCI_INIT, NULL, NULL, NULL);
    g_mci.execute(MCI_BOOT_CHECKS, NULL, NULL, NULL);

    play_movie("Empire", false);
    play_movie("Spiral", false);

    return 1;
}

/*
================
BaseApp::execute

One round of the main loop: controllers, sound, scripts, cheats, the game, drawing and the clock, each measured by the profiler.
================
*/
lbool BaseApp::execute()
{
    profiler.new_profile("BaseApp");

    profiler.start_profile("reset_skinning()");
    reset_skinning();

    profiler.start_profile("input_mgr.execute()");
    input_mgr.execute();

    profiler.start_profile("sound_mgr.execute()");
    sound_mgr.execute();

    profiler.start_profile("script_mgr.execute()");
    script_mgr.execute();

    profiler.start_profile("cheat_mgr.execute()");
    cheat_mgr.execute();

    update_current_floor_position();

    profiler.start_profile("game.execute()");
    game.execute();

    render_mgr.execute();

    profiler.start_profile("app_timer.execute()");
    app_timer.execute();

    return 1;
}

/*
================
BaseApp::shutdown

Ends the managers, each with a line for the log. The lines are written nowhere in the release.
================
*/
lbool BaseApp::shutdown()
{
    LOG_TEXT("game.shutdown();", 271)
    game.shutdown();

    LOG_TEXT("script_mgr.shutdown();", 273)
    script_mgr.shutdown();

    LOG_TEXT("sound_mgr.shutdown();", 275)
    sound_mgr.shutdown();

    LOG_TEXT("input_mgr.shutdown();", 277)
    input_mgr.shutdown();

    LOG_TEXT("render_mgr.shutdown();", 278)
    render_mgr.shutdown();

    LOG_TEXT("texture_mgr.shutdown();", 280)
    texture_mgr.shutdown();

    return 1;
}

/*
================
BaseApp::process_command_line

Keeps the program's arguments in capitals and looks for the words that it knows: DEBUGGER, SHOW_FRONTEND and LOAD_GAME_DATA.
================
*/
void BaseApp::process_command_line(char *command_line_p)
{
    LOG_FORMAT(298, "Parsing command line = \"%s\"", command_line_p)

    if (command_line_p != m_cmd_line) {
        strcpy(m_cmd_line, command_line_p);
    }
    strupr(m_cmd_line);
    strcat(m_cmd_line, " ");

    if (strstr(m_cmd_line, "DEBUGGER ")) {
        debugger = 1;
    }

    if (strstr(m_cmd_line, "SHOW_FRONTEND ")) {
        m_show_frontend = true;
    } else {
        m_show_frontend = false;
    }

    if (strstr(m_cmd_line, "LOAD_GAME_DATA ")) {
        m_load_game_data = true;
    } else {
        m_load_game_data = false;
    }
}

/*
================
BaseApp::set_root_dir

Sets the drive and folder that stand in front of the names of all files. Whether the text fits into m_root_dir isn't tested.
================
*/
void BaseApp::set_root_dir(char *root_dir)
{
    strlen(root_dir);    // the length is worked out, and nothing reads it

    strcpy(m_root_dir, root_dir);
}

/*
================
BaseApp::get_root_dir

Returns the drive and folder that stand in front of the names of all files.
================
*/
char *BaseApp::get_root_dir()
{
    return m_root_dir;
}
