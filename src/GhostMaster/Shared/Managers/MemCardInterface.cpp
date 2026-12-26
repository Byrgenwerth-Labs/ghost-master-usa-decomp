// MemCardInterface.cpp -- loading and saving: the messages and questions about the memory card, and the list of saved games

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "AppTimer.h"
#include "game.h"
#include "MiniFindpath.h"
#include "ItemText.h"
#include "Font.h"
#include "Menu.h"
#include "FrontEndObject.h"
#include "PauseMenuObject.h"
#include "MemCard.h"
#include "MemCardInterface.h"

MCInterface g_mci;
UserData g_user_data;

// The height of a message on the screen
static const float MESSAGE_Y = 230.0f;                      // our name

/*
================
MCInterface::execute

Does one of the things that the game wants of the memory card. What the parameters are depends on the command. MCI_SET_NAME always
returns MCI_FAILED; nobody looks at it
================
*/
mci_code_e MCInterface::execute(mci_code_e command, void *param1, void *param2, void *param3)
{
    mci_code_e code = MCI_FAILED;

    memory_card.set_port_and_slot(0, 0);
    memory_card.update(false);
    big_font_p->set_window(64.0f, 0.0f, 512.0f, 480.0f);

    switch (command) {
    case MCI_INIT:
        m_slot = m_port = -1;
        m_message_delay = 0.0f;
        code = MCI_OK;
        break;

    case MCI_DO_CONTROLLER_CHECKS:
        code = handle_unplugged_controllers();
        break;

    case MCI_SET_SAVE_ENABLE_FLAG:
        m_saving_enabled = param1 != NULL;
        code = MCI_OK;
        break;

    case MCI_PORT_CHECK:
        code = MCI_OK;
        if (m_saving_enabled) {
            code = do_port_check();
        }
        break;

    case MCI_BOOT_CHECKS:
        do_boot_mc_checks();
        code = MCI_OK;
        break;

    case MCI_LOAD:
        code = load_game((int) param1);
        break;

    case MCI_VALIDATE_SAVE_SLOT:
        code = validate_save_slot((int) param1);
        break;

    case MCI_SAVE:
        if (m_saving_enabled) {
            code = save_game((lbool) param1);
        } else {
            code = MCI_OK;
        }
        break;

    case MCI_GET_DIR:
        code = fill_in_file_list((Menu *) param1);
        break;

    case MCI_CLEAR_DIR:
        cleanup_file_list((Menu *) param1);
        code = MCI_OK;
        break;

    case MCI_SET_NAME:
        strcpy(m_save_name, (char *) param1);
        break;

    case MCI_HAVE_VALID_CARD:
        memory_card.set_port_and_slot(0, 0);
        memory_card.update(false);
        if (!memory_card.card_exists()) {
            code = MCI_FAILED;
        } else {
            code = MCI_OK;
        }
        break;
    }
    return code;
}

/*
================
MCInterface::scene_begin

Begins a picture of its own. The game stands still behind a message, so the pad, the sound and the clock are looked after here
================
*/
void MCInterface::scene_begin()
{
    memory_card.update(false);
    input_mgr.execute();
    sound_mgr.execute();
    app_timer.execute();
    render_mgr.begin_scene();
}

/*
================
MCInterface::scene_end
================
*/
void MCInterface::scene_end()
{
    render_mgr.end_scene();
}

/*
================
MCInterface::draw_backdrop

Does nothing in the release
================
*/
void MCInterface::draw_backdrop()
{
}

/*
================
MCInterface::do_port_check

Shows a message for as long as the card has no room for a saved game. Triangle cancels, cross goes on without saving
================
*/
mci_code_e MCInterface::do_port_check()
{
    m_port = m_slot = 0;
    memory_card.set_port_and_slot(m_port, m_slot);

    while (true) {
        lbool exists = memory_card.card_exists();
        lbool is_formatted = formatted();
        lbool can_save_over = can_overwrite();
        lbool is_enough_space = enough_space() || can_save_over;

        if (!exists) {
            return MCI_OK;
        }
        if (!is_formatted || is_enough_space) {
            return MCI_OK;
        }

        scene_begin();
        draw_backdrop();
        show_message(2, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING_NO_FREE_SPACE"), 1, "Ghost Master", 96);
        scene_end();

        if (input_mgr.debug_button_hit(BUTTON_TRIANGLE)) {
            return MCI_CANCELED;
        }
        if (input_mgr.debug_button_hit(BUTTON_CROSS)) {
            m_port = m_slot = -1;
            return MCI_SKIP_SAVE;
        }
    }
}

/*
================
MCInterface::get_port_and_slot

Waits for a card that can be used: with room for a saved game, or, in the menu for loading, any card at all
================
*/
mci_code_e MCInterface::get_port_and_slot(int &port, int &slot, char *no_card_text_id_p)
{
    memory_card.update(true);
    big_font_p->set_scale(1.0f, 1.0f);
    big_font_p->set_mode(FONT_FORMAT_CENTRE);
    big_font_p->set_colour(0xFFC8C8C8);

    port = slot = m_port = m_slot = 0;
    memory_card.set_port_and_slot(m_port, m_slot);

    lbool displayed_message = false;

    while (true) {
        memory_card.update(false);
        input_mgr.execute();
        sound_mgr.execute();
        app_timer.execute();

        lbool exists = memory_card.card_exists();
        lbool is_formatted = formatted();
        lbool can_save_over = can_overwrite();
        lbool is_enough_space = enough_space() || can_save_over;

        if (!exists) {
            scene_begin();
            if (g_load_menu_mode) {
                show_message(10, MESSAGE_Y, mc_text.get(no_card_text_id_p), 1);
            } else {
                show_message(6, MESSAGE_Y, mc_text.get(no_card_text_id_p), 1);
            }
            displayed_message = true;
        } else if (!is_formatted) {
            return MCI_NOT_FORMATTED;
        } else if (g_load_menu_mode && !is_enough_space) {
            scene_begin();
            show_message(10, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING_NO_FREE_SPACE"), 1, "Ghost Master", 96);
            displayed_message = true;
        } else {
            break;
        }
        scene_end();

        if (!g_load_menu_mode && input_mgr.debug_button_hit(BUTTON_CROSS)) {
            scene_begin();
            scene_end();
            scene_begin();
            scene_end();
            return MCI_CANCELED;
        }
        if ((is_formatted && !is_enough_space) || !exists) {
            if (g_load_menu_mode && input_mgr.debug_button_hit(BUTTON_CROSS)) {
                m_port = m_slot = -1;
                scene_begin();
                scene_end();
                scene_begin();
                scene_end();
                return MCI_SKIP_SAVE;
            }
        }
    }

    if (displayed_message) {
        scene_begin();
        scene_end();
        scene_begin();
        scene_end();
    }
    return MCI_OK;
}

/*
================
MCInterface::do_boot_mc_checks

Looks at the card when the game starts, and says so when there is none or when it is full. Returns true when all is well
================
*/
lbool MCInterface::do_boot_mc_checks()
{
    int exists[1];
    int free_space[1];
    int ok[1];
    int formatted[1];

    memset(exists, 0, sizeof(exists));
    memset(free_space, 0, sizeof(free_space));
    memset(ok, 0, sizeof(ok));
    memset(formatted, 0, sizeof(formatted));

    while (true) {
        char message[2048];

        scene_begin();
        for (int i = 0; i < 1; i++) {
            memory_card.set_port_and_slot(i, 0);
            exists[i] = memory_card.card_exists();
            if (exists[i]) {
                formatted[i] = memory_card.formatted();
                free_space[i] = memory_card.get_free(i, 0);
                if (free_space[i] >= 48) {
                    ok[i] = true;
                }
                if (!formatted[i]) {
                    ok[i] = true;
                }
            }
        }

        if (ok[0]) {
            scene_end();
            break;
        }

        if (!exists[0]) {
            sprintf(message, mc_text.get("TEXT_ID_BOOT_NO_CARD"), "Ghost Master");
            strcat(message, "\n\n\n\n");
            strcat(message, mc_text.get("TEXT_ID_PRESS_TO_CONTINUE"));
            show_message(2, MESSAGE_Y, message);
        }
        if (exists[0] && !can_overwrite()) {
            sprintf(message, mc_text.get("TEXT_ID_BOOT_NO_FREE_SPACE"), 1, 96);
            strcat(message, "\n\n\n\n");
            strcat(message, mc_text.get("TEXT_ID_PRESS_TO_CONTINUE"));
            show_message(2, MESSAGE_Y, message);
        }
        scene_end();

        if (input_mgr.debug_button_hit(BUTTON_CROSS)) {
            return false;
        }
    }
    return true;
}

/*
================
dir_info_compare

Orders two saved games by the last character of their names, the number of the place
================
*/
int dir_info_compare(const mc_find_data_s *node1_p, const mc_find_data_s *node2_p)
{
    int s1 = node1_p->EntryName[strlen((char *) node1_p->EntryName) - 1];
    int s2 = node2_p->EntryName[strlen((char *) node2_p->EntryName) - 1];

    if (s1 > s2) {
        return 1;
    }
    return -1;
}

/*
================
MCInterface::can_overwrite

Tells whether the card has a saved game, which a new one could take the place of
================
*/
lbool MCInterface::can_overwrite()
{
    mc_search_handle_s handle;
    char path[256];                                         // never used

    if (!memory_card.directory_exists("GmSave")) {
        return false;
    }
    return memory_card.find_first_savegame(m_port, m_slot, handle, "GmSave", "SLOT.*");
}

/*
================
MCInterface::fill_in_file_list

Fills the menu with the five places for saved games. In the menu for saving the empty ones can be chosen, too. Two games with the
same name get a number
================
*/
mci_code_e MCInterface::fill_in_file_list(Menu *menu_p)
{
    menu_p->remove_all();

    while (true) {
        lbool got_valid_card = false;
        int num_found;
        mc_search_handle_s handle;
        char path[256];                                     // never used

        m_port = m_slot = -1;

        do {
            mci_code_e code = get_port_and_slot(m_port, m_slot, "TEXT_ID_LOADING_NO_CARD");

            switch (code) {
            case MCI_SKIP_SAVE:
                m_port = m_slot = -1;
                return MCI_SKIP_SAVE;

            case MCI_NOT_FORMATTED:
                if (!g_load_menu_mode) {
                    show_message(4, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_NOT_FORMATTED"), m_port + 1);
                    return MCI_CANCELED;
                }
                // fall through

            case MCI_OK:
                memory_card.set_port_and_slot(m_port, m_slot);
                got_valid_card = true;
                break;

            case MCI_CANCELED:
                return MCI_CANCELED;
            }
        } while (!got_valid_card);

        if (!g_load_menu_mode && !memory_card.directory_exists("GmSave")) {
            show_message(4, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_NO_SAVES"), "Ghost Master", m_port + 1);
            return MCI_FAILED;
        }

        num_found = 0;
        memset(m_dir_list, 0, sizeof(m_dir_list));
        if (memory_card.find_first_savegame(m_port, m_slot, handle, "GmSave", "SLOT.*")) {
            do {
                printf("Found File %s (%d/%d/%d - %d:%d)\n", handle.dir_info.EntryName, handle.dir_info._Modify.Day,
                        handle.dir_info._Modify.Month, handle.dir_info._Modify.Year, handle.dir_info._Modify.Hour,
                        handle.dir_info._Modify.Min);

                int index = handle.dir_info.EntryName[strlen((char *) handle.dir_info.EntryName) - 1] - '0';

                if (index >= 0 && index < 5) {
                    m_dir_list[index] = handle.dir_info;
                    num_found++;
                }
            } while (memory_card.find_next_savegame(handle));

            if (!g_load_menu_mode && !num_found) {
                show_message(4, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_NO_SAVES"), "Ghost Master", m_port + 1);
                return MCI_FAILED;
            }
        } else if (!g_load_menu_mode) {
            show_message(4, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_NO_SAVES"), "Ghost Master", m_port + 1);
            return MCI_FAILED;
        }

        // The file begins with the name that the player gave the game
        memory_card.set_dir("GmSave");
        for (int i = 0; i < 5; i++) {
            if (m_dir_list[i].EntryName[0]) {
                char real_name[256];
                char filename[256];                         // never used

                if (memory_card.exists((char *) m_dir_list[i].EntryName)
                        && memory_card.read_file((char *) m_dir_list[i].EntryName, real_name, sizeof(real_name))) {
                    strcpy((char *) m_dir_list[i].EntryName, real_name);
                } else {
                    memset(&m_dir_list[i], 0, sizeof(m_dir_list[i]));
                }
            }
        }

        // The number for each name that occurs more than once
        int dups[5];

        memset(dups, 0, sizeof(dups));
        for (int i = 0; i < 5; i++) {
            if (m_dir_list[i].EntryName[0]) {
                int old_dups[5];
                int count = 0;

                memcpy(old_dups, dups, sizeof(dups));
                for (int j = 0; j < 5; j++) {
                    if (strcmp((char *) m_dir_list[i].EntryName, (char *) m_dir_list[j].EntryName) == 0) {
                        count++;
                        dups[j] = count;
                    }
                }
                if (count == 1) {
                    memcpy(dups, old_dups, sizeof(dups));
                }
            }
        }

        for (int i = 0; i < 5; i++) {
            if (m_dir_list[i].EntryName[0]) {
                if (dups[i] > 0) {
                    char new_name[256];

                    sprintf(new_name, "%s (%d)", m_dir_list[i].EntryName, dups[i]);
                    strcpy((char *) m_dir_list[i].EntryName, new_name);
                }
                menu_p->add(i, RawText((char *) m_dir_list[i].EntryName));
            } else if (g_load_menu_mode) {
                menu_p->add(i, RawText(mc_text.get("TEXT_ID_EMPTY_SLOT")));
            }
        }
        menu_p->set_focus(0);
        break;
    }
    return MCI_OK;
}

/*
================
MCInterface::cleanup_file_list
================
*/
void MCInterface::cleanup_file_list(Menu *menu_p)
{
    memset(m_dir_list, 0, sizeof(m_dir_list));
}

/*
================
MCInterface::ask_question

Asks a question in the menu for the memory card and waits for the answer: MCI_YES or MCI_NO
================
*/
mci_code_e MCInterface::ask_question(lbool default_selection, char *text_p, ...)
{
    int selection;
    char outstr[2048];
    va_list ap;                                             // our name

    big_font_p->set_vertical_alpha_modifiers(1.0f, 1.0f);
    va_start(ap, text_p);
    vsprintf(outstr, text_p, ap);
    va_end(ap);

    g_frontend_p->activate_mem_card_menu(outstr);
    while ((selection = g_frontend_p->get_mem_card_menu_selection()) == 0) {
        scene_begin();
        g_frontend_p->execute();
        g_frontend_p->render();
        scene_end();
    }
    return selection == 1 ? MCI_YES : MCI_NO;
}

/*
================
MCInterface::set_message_delay

How long the next message with flag 1 stays
================
*/
void MCInterface::set_message_delay(float num_seconds)
{
    m_message_delay = num_seconds;
}

/*
================
MCInterface::formatted
================
*/
lbool MCInterface::formatted()
{
    return memory_card.formatted();
}

/*
================
MCInterface::enough_space

A saved game takes 48 KB
================
*/
lbool MCInterface::enough_space()
{
    return memory_card.get_free(memory_card.get_port(), memory_card.get_slot()) >= 48;
}

/*
================
MCInterface::validate_save_slot

Chooses the place for the saved game. Asks first when there is one already
================
*/
mci_code_e MCInterface::validate_save_slot(int save_slot)
{
    m_current_slot = -1;
    if (!m_dir_list[save_slot].EntryName[0]) {
        m_current_slot = save_slot;
        return MCI_OK;
    }
    if (ask_question(false, mc_text.get("TEXT_ID_SAVING_OVERWRITE"), m_dir_list[save_slot].EntryName) == MCI_YES) {
        m_current_slot = save_slot;
        return MCI_OK;
    }
    return MCI_FAILED;
}

/*
================
MCInterface::save_game

Saves the game in the place that validate_save_slot chose. Formats the card if the player wants that
================
*/
mci_code_e MCInterface::save_game(lbool warn_of_overwrite)
{
    lbool got_valid_card = false;

    m_port = m_slot = -1;

    while (true) {
        lbool error;

        switch (get_port_and_slot(m_port, m_slot, "TEXT_ID_SAVING_NO_CARD")) {
        case MCI_NOT_FORMATTED:
            if (ask_question(false, mc_text.get("TEXT_ID_SAVING_NOT_FORMATTED"), m_port + 1, "Ghost Master", 96) != MCI_YES) {
                return MCI_FAILED;
            }
            set_message_delay(0.1f);
            show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_FORMATTING"), m_port + 1);
            if (!memory_card.format(m_port, m_slot)) {
                set_message_delay(3.0f);
                show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_FORMATTING_FAILED"), m_port + 1);
                return MCI_FAILED;
            }
            got_valid_card = true;
            set_message_delay(1.5f);
            show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_FORMATTING_SUCCESS"));
            break;

        case MCI_NO_CARD:
            show_message(0, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING_NO_CARD"), 1);
            break;

        case MCI_OK:
            memory_card.set_port_and_slot(m_port, m_slot);
            if (can_overwrite() || !formatted() || enough_space()) {
                got_valid_card = true;
            } else {
                show_message(0, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING_NO_FREE_SPACE"), m_port + 1, "Ghost Master", 96);
                return MCI_FAILED;
            }
            break;

        case MCI_CANCELED:
            return MCI_CANCELED;

        case MCI_SKIP_SAVE:
            return MCI_OK;
        }

        if (got_valid_card || (m_port != -1 && m_slot != -1)) {
            error = true;

            set_message_delay(0.1f);
            show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING"));

            memset(&g_user_data.m_config, 0, sizeof(g_user_data.m_config));
            g_user_data.m_config.my_size = sizeof(g_user_data.m_config);
            g_user_data.m_config.m_is_mono = mono_enabled;
            g_user_data.m_config.m_music_volume = music_volume;
            g_user_data.m_config.m_sfx_volume = sfx_volume;
            g_user_data.m_config.m_speech_volume = speech_volume;
            g_user_data.m_config.m_rumble_on_off = rumble_enabled;
            g_user_data.my_size = sizeof(g_user_data);
            strcpy(g_user_data.m_save_name, m_save_name);
            LevelSelect::updata_memcard_data();

            if (memory_card.create_directory("GmSave")) {
                char filename[256];

                memory_card.set_dir("GmSave");
                sprintf(filename, "SLOT.%d", m_current_slot);
                if (memory_card.write_file(filename, &g_user_data, sizeof(g_user_data))) {
                    error = false;
                }
            }

            if (error) {
                set_message_delay(3.0f);
                show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING_FAILED"), 1);
                return MCI_FAILED;
            }

            set_message_delay(1.5f);
            show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_SAVING_SUCCESS"));
            scene_begin();
            scene_end();
            scene_begin();
            scene_end();
            return MCI_OK;
        }
    }
}

/*
================
MCInterface::load_game

Loads the game in one of the five places, and with it the player's options
================
*/
mci_code_e MCInterface::load_game(int dir_list_index)
{
    char name[256];
    char filename[256];

    strcpy(name, (char *) m_dir_list[dir_list_index].EntryName);
    strcpy(m_save_name, name);
    strcpy(g_cheat_name, name);

    set_message_delay(0.1f);
    show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING"));

    if (!memory_card.directory_exists("GmSave")) {
        printf("Directory '%s' Does Not Exist\n", name);
        set_message_delay(3.0f);
        show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_FAILED"), m_port + 1);
        return MCI_FAILED;
    }
    memory_card.set_dir("GmSave");

    sprintf(filename, "SLOT.%d", dir_list_index);
    if (!memory_card.exists(filename)) {
        printf("'%s' Does Not Exist\n", filename);
        set_message_delay(3.0f);
        show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_FAILED"), m_port + 1);
        return MCI_FAILED;
    }
    if (!memory_card.read_file(filename, &g_user_data, sizeof(g_user_data))) {
        set_message_delay(3.0f);
        show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_FAILED"), m_port + 1);
        return MCI_FAILED;
    }

    LevelSelect::restore_data_from_memcard();
    mono_enabled = g_user_data.m_config.m_is_mono;
    music_volume = g_user_data.m_config.m_music_volume;
    sfx_volume = g_user_data.m_config.m_sfx_volume;
    speech_volume = g_user_data.m_config.m_speech_volume;
    rumble_enabled = g_user_data.m_config.m_rumble_on_off;

    m_current_slot = dir_list_index;
    set_message_delay(1.5f);
    show_message(1, MESSAGE_Y, mc_text.get("TEXT_ID_LOADING_SUCCESS"));
    scene_begin();
    scene_end();
    scene_begin();
    scene_end();
    return MCI_OK;
}

float controller_message_y = 320.0f;

/*
================
MCInterface::handle_unplugged_controllers

Shows a message over the game when the first pad is pulled out. Always returns MCI_OK
================
*/
mci_code_e MCInterface::handle_unplugged_controllers()
{
    if (game.is_running() && PauseMenuObject::get_global_instance() && !input_mgr.test_joystick_valid(0)) {
        show_message(2, controller_message_y, "Controller removed.\nPlease Re-insert to resume game.");
    }
    return MCI_OK;
}
