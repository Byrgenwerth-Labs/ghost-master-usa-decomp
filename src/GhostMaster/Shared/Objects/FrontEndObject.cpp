// FrontEndObject.cpp -- the front-end menus, name entry, options and level select

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "objectmgr.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"
#include "Animator.h"
#include "Vector.h"
#include "Menu.h"
#include "LayoutMgr.h"
#include "LayoutObject.h"
#include "AppTimer.h"
#include "entity.h"
#include "BaseInputMgr.h"
#include "ItemColour.h"
#include "Image.h"
#include "List.h"
#include "Item.h"
#include "FrontEndObject.h"
#include "LevelSelect.h"
#include "Label.h"
#include "game.h"
#include "Object.h"
#include "ItemText.h"

FrontEndObject *g_frontend_p = NULL;
static int cursor = 0;
board_letter_s board_letters[28] = {
    { 65, 0, 358.0f, 319.0f, 49.0f, 0.0f, 51.0f, 72.0f },
    { 66, 0, 374.0f, 301.0f, 101.0f, 3.0f, 60.0f, 65.0f },
    { 67, 0, 397.0f, 282.0f, 164.0f, 3.0f, 59.0f, 56.0f },
    { 68, 0, 405.0f, 264.0f, 2.0f, 74.0f, 68.0f, 50.0f },
    { 69, 0, 414.0f, 238.0f, 73.0f, 73.0f, 75.0f, 47.0f },
    { 70, 0, 419.0f, 215.0f, 149.0f, 73.0f, 73.0f, 35.0f },
    { 71, 0, 420.0f, 191.0f, 2.0f, 129.0f, 71.0f, 30.0f },
    { 72, 0, 412.0f, 154.0f, 76.0f, 127.0f, 74.0f, 45.0f },
    { 73, 0, 404.0f, 133.0f, 151.0f, 127.0f, 66.0f, 43.0f },
    { 74, 0, 390.0f, 108.0f, 0.0f, 174.0f, 66.0f, 50.0f },
    { 75, 0, 369.0f, 74.0f, 66.0f, 173.0f, 65.0f, 70.0f },
    { 76, 0, 355.0f, 56.0f, 133.0f, 173.0f, 45.0f, 73.0f },
    { 77, 0, 321.0f, 45.0f, 180.0f, 173.0f, 52.0f, 77.0f },
    { 78, 1, 298.0f, 42.0f, 2.0f, 3.0f, 28.0f, 70.0f },
    { 79, 1, 268.0f, 46.0f, 35.0f, 2.0f, 32.0f, 71.0f },
    { 80, 1, 243.0f, 54.0f, 71.0f, 2.0f, 38.0f, 69.0f },
    { 81, 1, 199.0f, 74.0f, 109.0f, 2.0f, 56.0f, 62.0f },
    { 82, 1, 169.0f, 93.0f, 167.0f, 0.0f, 67.0f, 61.0f },
    { 83, 1, 153.0f, 127.0f, 2.0f, 75.0f, 67.0f, 49.0f },
    { 84, 1, 140.0f, 166.0f, 69.0f, 78.0f, 73.0f, 36.0f },
    { 85, 1, 132.0f, 196.0f, 143.0f, 79.0f, 73.0f, 32.0f },
    { 86, 1, 133.0f, 223.0f, 1.0f, 125.0f, 73.0f, 32.0f },
    { 87, 1, 140.0f, 250.0f, 74.0f, 124.0f, 74.0f, 52.0f },
    { 88, 1, 160.0f, 277.0f, 148.0f, 126.0f, 74.0f, 64.0f },
    { 89, 1, 194.0f, 294.0f, 2.0f, 186.0f, 59.0f, 69.0f },
    { 90, 1, 222.0f, 317.0f, 63.0f, 184.0f, 53.0f, 72.0f },
    { 0, 1, 263.0f, 348.0f, 116.0f, 191.0f, 62.0f, 35.0f },
    { 32, 1, 326.0f, 334.0f, 179.0f, 190.0f, 39.0f, 57.0f }
};
lbool g_load_menu_mode = false;
float g_name_entry_timer = 0.0f;
int g_next_speech = 0;
lbool mono_enabled = false;
lbool rumble_enabled = true;
Runtimeinfo FrontEndObject::m_classFrontEndObject = { "FrontEndObject", &LayoutObject::m_classLayoutObject };
char g_cheat_name[16];
static int g_level_select_menu_old_focus_id;
UserConfig g_old_user_config;

/*
================
FrontEndObject::get_runtime_info
================
*/
Runtimeinfo *FrontEndObject::get_runtime_info() const
{
    return &m_classFrontEndObject;
}

/*
================
FrontEndObject::FrontEndObject

There is only one: another that is still there is removed
================
*/
FrontEndObject::FrontEndObject() : LayoutObject(NULL)
{
    if (g_frontend_p) {
        printf("ERROR: Front End Object Previously Not Freed!\n");
        object_mgr.remove_object(g_frontend_p, __FILE__, 188, 0);
        g_frontend_p = NULL;
    }

    m_music_is_playing = false;
    m_loading_loop = false;
    set_just_loaded_game(false);
    m_debounce_kludge = false;
    memset(m_player_name, 0, sizeof(m_player_name));
    m_player_name_entry_letters_pp = NULL;
    set_obj_flag(OBJ_FLAG_NOT_PAUSABLE);
}

/*
================
FrontEndObject::~FrontEndObject

The cheats lose the menus that they write into
================
*/
FrontEndObject::~FrontEndObject()
{
    g_frontend_p = NULL;

    cheat_mgr.clear_layout_object();
    cheat_mgr.clear_menu_group();
}

/*
================
FrontEndObject::init

Builds all the menus. The options menu is made anew each time that an option changes
================
*/
lbool FrontEndObject::init(fe_state_e initial_state)
{
    ArcLayoutMgr *layout_mgr_p;
    Label *label_p;

    m_ethereal_background_p = new Image("StandAloneTex\\Blue_bg", 1, -1);
    m_ethereal_background_p->set_flag(ITEM_BEHIND | IMAGE_WAVY);
    m_ethereal_background_p->hide(true);
    add(m_ethereal_background_p);
    m_ethereal_background_p->set_area(0.0f, 20.0f, 640.0f, 440.0f);

    m_start_label_p = NULL;

    m_flashing_label_p = new Label(NULL);
    add(m_flashing_label_p);
    m_flashing_label_p->set_flag(ITEM_OWN_PLACE);
    m_flashing_label_p->set_pos(0.0f, 390.0f, 0.0f);
    m_flashing_label_p->set_flash(true);

    m_menu_group_p = new Layout(NULL);
    add(m_menu_group_p);
    m_menu_group_p->set_flag(ITEM_NO_LAYOUT);
    m_menu_group_p->set_area(get_pos(), get_area_size());

    m_main_menu_p = new Menu(new GridLayoutMgr(), true);
    m_main_menu_p->set_align_centre();
    m_menu_group_p->add(m_main_menu_p);
    m_main_menu_p->add_action_listener(on_main_menu_action, NULL);
    m_main_menu_p->set_area(0.0f, 260.0f, 640.0f, 220.0f);
    m_main_menu_p->add(FE_MAIN_MENU_ITEM_NEW_GAME, "TEXT_ID_FRONT_END_NEW_GAME");
    m_main_menu_p->add(FE_MAIN_MENU_ITEM_LOAD_GAME, "TEXT_ID_FRONT_END_LOAD_GAME");
    m_main_menu_p->add(FE_MAIN_MENU_ITEM_OPTIONS, "TEXT_ID_FRONT_END_OPTIONS");

    layout_mgr_p = new ArcLayoutMgr();
    m_player_name_entry_menu_p = new Menu(layout_mgr_p, false);
    m_menu_group_p->add(m_player_name_entry_menu_p);
    m_player_name_entry_menu_p->set_repeat_rate(0.06f, 0.2f);
    m_player_name_entry_menu_p->set_movement_type(2);
    m_player_name_entry_menu_p->add_action_listener(on_player_name_entry_action, NULL);
    m_player_name_entry_menu_p->clear_focus_sfx();
    m_player_name_entry_menu_p->clear_select_sfx();
    layout_mgr_p->set_pos(80.0f, 160.0f, 0.0f);
    m_player_name_entry_menu_p->set_area(0.0f, 0.0f, 640.0f, 480.0f);

    m_load_game_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_load_game_menu_p);
    m_load_game_menu_p->add_action_listener(on_load_game_menu_action, NULL);
    m_load_game_menu_p->set_area(0.0f, 0.0f, 640.0f, 480.0f);
    m_load_game_menu_p->get_layout_manager()->set_pos(0.0f, 250.0f, 0.0f);

    m_options_menu_p = NULL;
    update_options_text();

    m_quit_game_from_level_select_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_quit_game_from_level_select_menu_p);
    m_quit_game_from_level_select_menu_p->add_action_listener(on_quit_game_menu_action, NULL);
    m_quit_game_from_level_select_menu_p->set_area(get_pos(), get_area_size());
    m_quit_game_from_level_select_menu_p->get_layout_manager()->set_pos(0.0f, 190.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_QUIT_GAME_CONFIRM", NULL);
    label_p->set_flag(ITEM_NO_FOCUS);
    label_p->set_flash(true);
    m_quit_game_from_level_select_menu_p->add(label_p);
    m_quit_game_from_level_select_menu_p->add(FE_QUIT_GAME_MENU_ITEM_QUIT, "TEXT_ID_PAUSE_MENU_YES");
    m_quit_game_from_level_select_menu_p->add(FE_QUIT_GAME_MENU_ITEM_CANCEL, "TEXT_ID_PAUSE_MENU_NO");
    m_quit_game_from_level_select_menu_p->set_default_focus(FE_QUIT_GAME_MENU_ITEM_CANCEL);

    m_mem_card_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_mem_card_menu_p);
    m_mem_card_menu_p->add_action_listener(on_mem_card_menu_action, NULL);
    m_mem_card_menu_p->set_area(get_pos(), get_area_size());
    m_mem_card_menu_p->get_layout_manager()->set_pos(0.0f, 224.0f, 0.0f);
    m_mem_card_menu_title_label_p = new Label("TEXT_ID_PAUSE_MENU_QUIT_GAME_CONFIRM", NULL);
    m_mem_card_menu_title_label_p->set_flag(ITEM_NO_FOCUS);
    m_mem_card_menu_title_label_p->set_flash(true);
    m_mem_card_menu_p->add(m_mem_card_menu_title_label_p);
    m_mem_card_menu_p->add(FE_MEM_CARD_MENU_ITEM_YES, "TEXT_ID_PAUSE_MENU_YES");
    m_mem_card_menu_p->add(FE_MEM_CARD_MENU_ITEM_NO, "TEXT_ID_PAUSE_MENU_NO");
    m_mem_card_menu_p->set_default_focus(FE_MEM_CARD_MENU_ITEM_NO);

    m_menu_group_p->activate(m_main_menu_p, true);
    set_state(initial_state);
    m_level_select_p = NULL;

    cheat_mgr.set_layout_object(this);
    cheat_mgr.set_menu_group(m_menu_group_p);
    return true;
}

/*
================
FrontEndObject::init_player_name

Shows the name typed so far. The cheats get a copy of it: some names are cheats
================
*/
void FrontEndObject::init_player_name()
{
    static char name_text[76];                               // never used

    set_area(0.0f, 0.0f, 640.0f, 480.0f);
    m_flashing_label_p->set_flag(ITEM_OWN_PLACE | ITEM_REALIGN);
    set_flag(ITEM_REALIGN);
    m_flashing_label_p->set_align_centre();
    m_flashing_label_p->set_scale(2.0f);
    m_flashing_label_p->set_text(RawText(m_player_name));
    strcpy(g_cheat_name, m_player_name);
}

lbool play_fmv1 = false;

/*
================
FrontEndObject::execute

Triangle goes back from a menu to the one before it. Then the state decides: the ..._INIT states open a menu and go on to the state
that waits in it
================
*/
void FrontEndObject::execute()
{
    LayoutObject::execute();

    if (get_button_hit(BUTTON_TRIANGLE) && !m_debounce_kludge) {
        if (get_state() != FE_STATE_MAIN_MENU) {
            sound_mgr.play_sfx(SFX_UI_ILLEGAL);
        }

        switch (get_state()) {
        case FE_STATE_LOAD_GAME_MENU:
            if (m_mem_card_menu_p->is_enabled()) {
                m_mem_card_menu_selection = FE_MEM_CARD_MENU_ITEM_CANCEL;
                activate_mem_card_menu(NULL);
                m_debounce_kludge = true;
            } else if (m_load_game_menu_p->is_enabled() && g_load_menu_mode == true) {
                g_mci.execute(MCI_CLEAR_DIR, m_load_game_menu_p, NULL, NULL);
                create_ouija_board_letters(false);
                m_menu_group_p->activate(m_player_name_entry_menu_p, true);
                init_player_name();
                m_flashing_label_p->show(true);
                create_X_to_finish_label();
                set_state(FE_STATE_PLAYER_NAME_ENTRY);
            } else {
                set_state(FE_STATE_MAIN_MENU_INIT);
            }
            break;

        case FE_STATE_PLAYER_NAME_ENTRY:
            sound_mgr.stop_music_stream(false);
            m_music_is_playing = false;
            if (!sound_mgr.has_speech_finished()) {
                sound_mgr.stop_speech_stream(false);
            }
            set_state(FE_STATE_MAIN_MENU_INIT);
            break;

        case FE_STATE_OPTIONS_MENU:
            mono_enabled = g_old_user_config.m_is_mono;
            sfx_volume = g_old_user_config.m_sfx_volume;
            music_volume = g_old_user_config.m_music_volume;
            speech_volume = g_old_user_config.m_speech_volume;
            rumble_enabled = g_old_user_config.m_rumble_on_off;
            update_options_text();
            set_state(FE_STATE_MAIN_MENU_INIT);
            break;

        case FE_STATE_LEVEL_SELECT:
            if (m_level_select_p->is_enabled()) {
                m_level_select_p->remove_focus();

                Item *focus_item_p = m_level_select_p->get_level_select_menu()->get_focus();    // our name

                g_level_select_menu_old_focus_id = focus_item_p ? focus_item_p->get_id() : -1;
                m_level_select_p->get_level_select_menu()->remove_focus();
                m_level_select_p->get_level_select_menu()->activate(NULL, true);
                deactivate(m_level_select_p);
                m_ethereal_background_p->show(true);
                show_select_back(true, true);
                m_menu_group_p->activate(m_quit_game_from_level_select_menu_p, true);
            } else {
                m_menu_group_p->activate(m_level_select_p, true);
                m_level_select_p->get_level_select_menu()->set_focus(g_level_select_menu_old_focus_id);
                m_ethereal_background_p->hide(true);
                show_select_quit(true, true);
            }
            break;
        }
    } else {
        m_debounce_kludge = false;
    }

    switch (get_state()) {
    case FE_STATE_SPLASH_SCREEN:
        m_flashing_label_p->set_text(RawText("SPLASH SCREEN PLACE-HOLDER"));
        if (get_button_hit(BUTTON_CROSS) || get_button_hit(BUTTON_START)) {
            set_state(FE_STATE_LEGAL_BLURB);
        }
        break;

    case FE_STATE_LEGAL_BLURB:
        m_flashing_label_p->set_text(RawText("LEGAL BLURB PLACE-HOLDER"));
        if (get_button_hit(BUTTON_CROSS) || get_button_hit(BUTTON_START)) {
            set_state(FE_STATE_CREDITS);
        }
        break;

    case FE_STATE_CREDITS:
        m_flashing_label_p->set_text(RawText("CREDITS PLACE-HOLDER"));
        if (get_button_hit(BUTTON_CROSS) || get_button_hit(BUTTON_START)) {
            start_screen_fade_out(FE_STATE_MAIN_MENU_INIT);
        }
        break;

    case FE_STATE_TRIGGER_LEVEL_LOAD:
        m_loading_loop = 16;
        set_state(FE_STATE_SHOW_LOADING);
        break;

    case FE_STATE_MAIN_MENU_INIT:
        set_background_image("StandAloneTex\\background", 2, 4);
        if (!m_music_is_playing) {
            sound_mgr.play_music_stream("title", true);
            m_music_is_playing = true;
        }
        delete_ouija_board_letters();
        m_menu_group_p->activate(m_main_menu_p, true);
        show_select_back(true, false);
        m_flashing_label_p->hide(true);
        set_state(FE_STATE_MAIN_MENU);
        break;

    case FE_STATE_MAIN_MENU:
        break;

    case FE_STATE_PLAYER_NAME_ENTRY_INIT:
        {
            mci_code_e code;

            sound_mgr.stop_music_stream(false);
            m_music_is_playing = false;
            code = g_mci.execute(MCI_PORT_CHECK, NULL, NULL, NULL);
            switch (code) {
            case MCI_OK:
            case MCI_SKIP_SAVE:
                create_ouija_board_letters(true);
                set_background_image("StandAloneTex\\OuijaBoard", 2, 4);
                m_menu_group_p->activate(m_player_name_entry_menu_p, true);
                show_select_back(true, true);
                init_player_name();
                set_state(FE_STATE_PLAYER_NAME_ENTRY);
                m_main_menu_p->hide(true);
                create_X_to_finish_label();
                play_fmv1 = true;
                break;

            default:
                set_state(FE_STATE_MAIN_MENU_INIT);
                break;
            }
        }
        break;

    case FE_STATE_PLAYER_NAME_ENTRY:
        if (play_fmv1) {
            play_fmv1 = false;
            play_movie("Main1", false);
        }
        update_ouija_board_letters();
        if (get_state() == FE_STATE_PLAYER_NAME_ENTRY) {
            if (!m_music_is_playing) {
                sound_mgr.play_music_stream("hi-scare_table", true);
                m_music_is_playing = true;
                g_name_entry_timer = 10.0f;
                g_next_speech = 0;
            }

            // A voice says something each time that the player has done nothing for ten seconds
            g_name_entry_timer += app_timer.get_frametime_passed_in_seconds();
            if (g_name_entry_timer >= 10.0f) {
                char speech_name[32];

                sprintf(speech_name, "NAME_ENTRY_%d", g_next_speech + 1);
                sound_mgr.play_speech_stream(speech_name, false);
                g_next_speech++;
                if (g_next_speech >= 3) {
                    g_next_speech = 0;
                }
                g_name_entry_timer = 0.0f;
            }
        } else {
            sound_mgr.stop_music_stream(false);
            m_music_is_playing = false;
            if (!sound_mgr.has_speech_finished()) {
                sound_mgr.stop_speech_stream(false);
            }
        }
        break;

    case FE_STATE_OPTIONS_MENU_INIT:
        g_old_user_config.m_is_mono = mono_enabled;
        g_old_user_config.m_sfx_volume = sfx_volume;
        g_old_user_config.m_music_volume = music_volume;
        g_old_user_config.m_speech_volume = speech_volume;
        g_old_user_config.m_rumble_on_off = rumble_enabled;
        show_accept_cancel(true, true);
        m_menu_group_p->activate(m_options_menu_p, true);
        set_state(FE_STATE_OPTIONS_MENU);
        break;

    case FE_STATE_OPTIONS_MENU:
        break;

    case FE_STATE_LOAD_GAME_MENU_INIT:
        {
            mci_code_e code;

            show_select_back(true, true);
            remove_start_label();
            if (g_load_menu_mode) {
                m_start_label_p = new Label(RawText(mc_text.get("TEXT_ID_SLOT_SELCT_SAVE")), NULL);
            } else {
                m_start_label_p = new Label(RawText(mc_text.get("TEXT_ID_SLOT_SELCT_LOAD")), NULL);
            }
            add(m_start_label_p);
            m_start_label_p->set_flag(ITEM_OWN_PLACE);
            m_start_label_p->set_pos(0.0f, 224.0f, 0.0f);
            m_start_label_p->set_align_centre();
            m_start_label_p->set_flash(true);

            m_load_game_menu_p->set_area(0.0f, 0.0f, 640.0f, 480.0f);
            m_load_game_menu_p->get_layout_manager()->set_pos(0.0f, 260.0f, 0.0f);
            code = g_mci.execute(MCI_GET_DIR, m_load_game_menu_p, NULL, NULL);
            if (code == MCI_OK) {
                g_mci.execute(MCI_SET_SAVE_ENABLE_FLAG, (void *) true, NULL, NULL);
                m_menu_group_p->activate(m_load_game_menu_p, true);
                process();
                set_state(FE_STATE_LOAD_GAME_MENU);
            } else if (code == MCI_SKIP_SAVE) {
                remove_start_label();
                g_mci.execute(MCI_CLEAR_DIR, m_load_game_menu_p, NULL, NULL);
                set_state(FE_STATE_LEVEL_SELECT_INIT);
                set_just_loaded_game(false);
            } else {
                remove_start_label();
                g_mci.execute(MCI_CLEAR_DIR, m_load_game_menu_p, NULL, NULL);
                set_state(FE_STATE_MAIN_MENU_INIT);
            }
        }
        break;

    case FE_STATE_LOAD_GAME_MENU:
        if (g_mci.execute(MCI_HAVE_VALID_CARD, NULL, NULL, NULL) != MCI_OK) {
            remove_start_label();
            g_mci.execute(MCI_CLEAR_DIR, m_load_game_menu_p, NULL, NULL);
            set_just_loaded_game(false);
            set_state(FE_STATE_MAIN_MENU_INIT);
        }
        break;

    case FE_STATE_LEVEL_SELECT_INIT:
        setup_loading_icon();
        remove_background_image();
        m_flashing_label_p->set_text("TEXT_ID_SYSTEM_PRESS_START");
        show_select_quit(true, true);
        if (get_just_loaded_game()) {
            m_level_select_p = new LevelSelect(g_user_data.m_g_current_level_group, true, false);
        } else {
            m_level_select_p = new LevelSelect(0, false, false);
        }
        set_just_loaded_game(false);
        m_level_select_p->add_action_listener(on_level_select_action, NULL);
        m_menu_group_p->deactivate_all();
        add(m_level_select_p);
        kill_loading_icon();
        set_state(FE_STATE_LEVEL_SELECT);
        break;

    case FE_STATE_LEVEL_SELECT:
        break;

    case FE_STATE_LEVEL_SELECT_DESTROY:
        remove(m_level_select_p);
        m_level_select_p = NULL;
        set_state(FE_STATE_TRIGGER_LEVEL_LOAD);
        break;

    case FE_STATE_SHOW_LOADING:
        m_flashing_label_p->set_text("TEXT_ID_SYSTEM_LOADING");
        if (m_loading_loop <= 0) {
            sound_mgr.stop_music_stream(false);
            m_music_is_playing = false;
            game.start_new_game();
            object_mgr.remove_object(this, __FILE__, 980, 0);
        } else {
            m_loading_loop--;
        }
        break;
    }
}

/*
================
FrontEndObject::create_X_to_finish_label

The text that says which button ends the typing of a name
================
*/
void FrontEndObject::create_X_to_finish_label()
{
    if (m_start_label_p) {
        remove(m_start_label_p);
    }
    m_start_label_p = new Label("TEXT_ID_SYSTEM_PRESS_CIRCLE_TO_FINISH", NULL);
    add(m_start_label_p);
    m_start_label_p->set_flag(ITEM_OWN_PLACE);
    m_start_label_p->set_align_centre();
    m_start_label_p->set_pos(0.0f, 420.0f, 0.0f);
    m_start_label_p->show(true);
}

/*
================
FrontEndObject::shutdown

Does nothing
================
*/
void FrontEndObject::shutdown()
{
}

/*
================
FrontEndObject::render
================
*/
void FrontEndObject::render()
{
    LayoutObject::render();
}

/*
================
init_sim_camera

Makes the free camera that the player steers, switches to it and returns its handle
================
*/
int init_sim_camera(Vec3 &camera_start)
{
    SimCamera *sim_camera_p = new SimCamera;

    sim_camera_p->set_name("Sim Cam");
    object_mgr.add_object(sim_camera_p);
    sim_camera_p->init(camera_start);
    sim_camera_p->set_pos(camera_start);
    input_mgr.add_client(sim_camera_p->m_input_handle, ISTR_JOYPAD);
    camera_mgr.switch_to_camera(sim_camera_p->get_handle());
    sim_camera_handle = sim_camera_p->get_handle();
    current_camera_handle = sim_camera_handle;

    return current_camera_handle;
}

/*
================
init_bob_camera

The same with a BobCamera
================
*/
int init_bob_camera(Vec3 &camera_start)
{
    BobCamera *sim_camera_p = new BobCamera;

    sim_camera_p->set_name("Bob Cam");
    object_mgr.add_object(sim_camera_p);
    sim_camera_p->init(camera_start);
    sim_camera_p->set_pos(camera_start);
    input_mgr.add_client(sim_camera_p->m_input_handle, ISTR_JOYPAD);
    camera_mgr.switch_to_camera(sim_camera_p->get_handle());
    sim_camera_handle = sim_camera_p->get_handle();
    current_camera_handle = sim_camera_handle;

    return current_camera_handle;
}

/*
================
init_flyby_camera

Makes a camera that flies along the given path, switches to it and returns its handle
================
*/
int init_flyby_camera(Vec3 &camera_start, flyby_cam_data_s *flyby_data_p)
{
    FlyByCamera *flyby_camera_p = new FlyByCamera;

    flyby_camera_p->set_name("FlyBy Cam");
    object_mgr.add_object(flyby_camera_p);
    flyby_camera_p->init(camera_start);
    flyby_camera_p->set_pos(camera_start);
    flyby_camera_p->set_input_data(flyby_data_p);
    camera_mgr.switch_to_camera(flyby_camera_p->get_handle());
    current_camera_handle = flyby_camera_p->get_handle();

    return current_camera_handle;
}

/*
================
temp_kill_cutscene

Takes the camera of the cutscene away
================
*/
void temp_kill_cutscene()
{
    camera_mgr.remove_cutscene_camera();
}

/*
================
FrontEndObject::on_main_menu_action
================
*/
void FrontEndObject::on_main_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        switch (item_p->get_id()) {
        case FE_MAIN_MENU_ITEM_NEW_GAME:
            g_frontend_p->on_main_menu_item_selected_new_game(item_p);
            break;
        case FE_MAIN_MENU_ITEM_LOAD_GAME:
            g_frontend_p->on_main_menu_item_selected_load_game(item_p);
            break;
        case FE_MAIN_MENU_ITEM_OPTIONS:
            g_frontend_p->on_main_menu_item_selected_options(item_p);
            break;
        }
    }
}

/*
================
FrontEndObject::on_main_menu_item_selected_new_game

A new game begins with the player's name
================
*/
void FrontEndObject::on_main_menu_item_selected_new_game(Item *item_p)
{
    memory_card.set_port_and_slot(0, 0);
    memory_card.update(true);
    g_load_menu_mode = true;
    set_state(FE_STATE_PLAYER_NAME_ENTRY_INIT);
    m_main_menu_p->show(false);
}

/*
================
FrontEndObject::on_main_menu_item_selected_load_game
================
*/
void FrontEndObject::on_main_menu_item_selected_load_game(Item *item_p)
{
    memory_card.set_port_and_slot(0, 0);
    memory_card.update(true);
    g_load_menu_mode = false;
    set_state(FE_STATE_LOAD_GAME_MENU_INIT);
}

/*
================
FrontEndObject::on_main_menu_item_selected_options
================
*/
void FrontEndObject::on_main_menu_item_selected_options(Item *item_p)
{
    set_state(FE_STATE_OPTIONS_MENU_INIT);
}

/*
================
FrontEndObject::on_load_game_menu_action

A slot has been chosen: a new game is saved there first, else the game in it is loaded. Both go on to the town
================
*/
void FrontEndObject::on_load_game_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        if (g_load_menu_mode) {
            mci_code_e code = g_mci.execute(MCI_VALIDATE_SAVE_SLOT, (void *) item_p->get_id(), NULL, NULL);

            switch (code) {
            case MCI_OK:
                {
                    LevelSelect::start_new_level_group(0);

                    mci_code_e code = g_mci.execute(MCI_SAVE, (void *) true, NULL, NULL);

                    if (code == MCI_SKIP_SAVE || code == MCI_OK) {
                        g_mci.execute(MCI_CLEAR_DIR, g_frontend_p->m_load_game_menu_p, NULL, NULL);
                        g_frontend_p->remove_start_label();
                        g_frontend_p->delete_ouija_board_letters();
                        g_frontend_p->set_state(FE_STATE_LEVEL_SELECT_INIT);
                        g_frontend_p->set_just_loaded_game(false);
                        play_movie("Main2", false);
                    }
                }
                break;
            }
        } else {
            mci_code_e code = g_mci.execute(MCI_LOAD, (void *) item_p->get_id(), NULL, NULL);     // our name

            if (code == MCI_OK) {
                g_frontend_p->set_state(FE_STATE_LEVEL_SELECT_INIT);
                g_frontend_p->set_just_loaded_game(true);
                g_mci.execute(MCI_CLEAR_DIR, g_frontend_p->m_load_game_menu_p, NULL, NULL);
                g_frontend_p->remove_start_label();
            }
        }
    }
}

/*
================
FrontEndObject::on_player_name_entry_action

Adds or removes a character on the ouija board name entry screen and plays the matching sound effect
================
*/
void FrontEndObject::on_player_name_entry_action(Item *item_p, int action)
{
    static int sfx_idx = SFX_LETTER_ENTRY_1_9;

    if (action == 0) {
        char letter = item_p->get_id();

        if (letter == 0) {
            if (cursor != 0) {
                cursor--;
                g_frontend_p->m_player_name[cursor] = 0;
                g_frontend_p->init_player_name();
                sound_mgr.play_sfx(SFX_LETTER_DELETE);
            } else {
                sound_mgr.play_sfx(SFX_MORTAL_FART);
            }
        } else {
            if (cursor < 12) {
                g_frontend_p->m_player_name[cursor] = letter;
                cursor++;
                g_frontend_p->init_player_name();
                sfx_idx++;
                if (sfx_idx > SFX_LETTER_ENTRY_1_1) {
                    sfx_idx = SFX_LETTER_ENTRY_1_9;
                }
                sound_mgr.play_sfx(sfx_idx);
            }
        }
    } else if (action == 1) {
        sound_mgr.play_sfx(SFX_UI_SCOREUP_2);
    }
    g_name_entry_timer = 0.0f;
}

/*
================
FrontEndObject::on_options_menu_action

Returns to the main menu on select, or adjusts volume and rumble settings on left and right input
================
*/
void FrontEndObject::on_options_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        g_frontend_p->set_state(FE_STATE_MAIN_MENU_INIT);
    } else if (action == 4 || action == 5) {
        float inc = action == 5 ? 0.25f : -0.25f;
        float old_sfx_volume = sfx_volume;
        float old_music_volume = music_volume;
        float old_speech_volume = speech_volume;
        bool old_rumble_enabled = rumble_enabled != 0;

        switch (item_p->get_id()) {
        case FE_OPTIONS_MENU_ITEM_2:
            sfx_volume += inc;
            if (sfx_volume > 1.0f) {
                sfx_volume = 1.0f;
            }
            if (sfx_volume < 0.0f) {
                sfx_volume = 0.0f;
            }
            break;
        case FE_OPTIONS_MENU_ITEM_3:
            music_volume += inc;
            if (music_volume > 1.0f) {
                music_volume = 1.0f;
            }
            if (music_volume < 0.0f) {
                music_volume = 0.0f;
            }
            sound_mgr.set_music_volume(music_volume);
            break;
        case FE_OPTIONS_MENU_ITEM_4:
            speech_volume += inc;
            if (speech_volume > 1.0f) {
                speech_volume = 1.0f;
            }
            if (speech_volume < 0.0f) {
                speech_volume = 0.0f;
            }
            sound_mgr.play_speech_stream("hc_ws_18", false);
            break;
        case FE_OPTIONS_MENU_ITEM_5:
            rumble_enabled = !rumble_enabled;
            if (rumble_enabled) {
                input_mgr.set_rumble(65535.0f, 2000.0f);
            }
            break;
        }
        if (sfx_volume != old_sfx_volume || music_volume != old_music_volume
                || speech_volume != old_speech_volume || rumble_enabled != old_rumble_enabled) {
            sound_mgr.play_sfx(SFX_UI_SELECT, 1.0f);
        }
        g_frontend_p->update_options_text();
    }
}

/*
================
create_text_with_bar

Puts a bar of five steps behind the text. The characters from 0x7f on are parts of the bar, 0x82 is its knob; bar_size is 0 to 1
================
*/
void create_text_with_bar(char *out_text_p, char *title_p, float bar_size)
{
    int knob_pos;

    sprintf(out_text_p, "%s  \x7f\x80\x80\x80\x80\x80\x81", mc_text.get(title_p));
    knob_pos = (int) (bar_size * 4.0f);
    out_text_p[strlen(out_text_p) + knob_pos - 6] = '\x82';
}

/*
================
FrontEndObject::update_options_text

Writes the options with their values anew, and makes the menu the first time
================
*/
void FrontEndObject::update_options_text()
{
    static char mono_text[64] = "";
    static char sfx_text[64] = "";
    static char music_text[64] = "";
    static char speech_text[64] = "";
    static char rumble_text[64] = "";

    sprintf(mono_text, "%s", mono_enabled ? mc_text.get("TEXT_ID_MONO") : mc_text.get("TEXT_ID_STEREO"));
    create_text_with_bar(sfx_text, "TEXT_ID_SFX_VOL", sfx_volume);
    create_text_with_bar(music_text, "TEXT_ID_MUSIC_VOL", music_volume);
    create_text_with_bar(speech_text, "TEXT_ID_SPEECH_VOL", speech_volume);
    sprintf(rumble_text, "%s %s", mc_text.get("TEXT_ID_RUMBLE"),
            rumble_enabled ? mc_text.get("TEXT_ID_ON") : mc_text.get("TEXT_ID_OFF"));

    if (m_options_menu_p) {
        ((Label *) m_options_menu_p->get(FE_OPTIONS_MENU_ITEM_5)->Item)->set_text(RawText(rumble_text));

        for (int i = 1; i < 5; i++) {
            ((Label *) m_options_menu_p->get(FE_OPTIONS_MENU_ITEM_1 + i)->Item)->set_flag(ITEM_OWN_PLACE);
        }
    }

    if (!m_options_menu_p) {
        m_options_menu_p = new Menu(new GridLayoutMgr(), true);
        m_menu_group_p->add(m_options_menu_p);
        m_options_menu_p->add_action_listener(on_options_menu_action, NULL);
        m_options_menu_p->set_area(get_pos(), get_area_size());
        m_options_menu_p->get_layout_manager()->set_pos(0.0f, 250.0f, 0.0f);
        m_options_menu_p->add(FE_OPTIONS_MENU_ITEM_2, RawText(sfx_text));
        m_options_menu_p->add(FE_OPTIONS_MENU_ITEM_3, RawText(music_text));
        m_options_menu_p->add(FE_OPTIONS_MENU_ITEM_4, RawText(speech_text));
        m_options_menu_p->add(FE_OPTIONS_MENU_ITEM_5, RawText(rumble_text));
    }
}

/*
================
FrontEndObject::on_level_select_action

Starts fading out into the chosen level when a valid level item is selected
================
*/
void FrontEndObject::on_level_select_action(Item *item_p, int action)
{
    if (action == 0) {
        level_e level_number = (level_e) (int) item_p->get_user_data();     // our name

        if (level_number != LEVEL_ERROR) {
            game.set_level_number(level_number);
            g_frontend_p->start_screen_fade_out(FE_STATE_LEVEL_SELECT_DESTROY);
            g_frontend_p->show_select_back(false, false);
        }
    }
}

/*
================
FrontEndObject::delete_ouija_board_letters

Takes the letters for the player's name off the screen
================
*/
void FrontEndObject::delete_ouija_board_letters()
{
    m_player_name_entry_menu_p->remove_all();

    if (m_player_name_entry_letters_pp) {
        for (int i = 0; i < 28; i++) {
            delete m_player_name_entry_letters_pp[i];
            m_player_name_entry_letters_pp[i] = NULL;
        }

        delete m_player_name_entry_letters_pp;                      // BUG: it comes from new[]
        m_player_name_entry_letters_pp = NULL;
    }

    m_flashing_label_p->hide(true);
    m_flashing_label_p->set_align_left();
    remove_start_label();
}

/*
================
FrontEndObject::create_ouija_board_letters

Makes an image for each letter of the board, in two textures of 256 x 256
================
*/
void FrontEndObject::create_ouija_board_letters(bool clear_player_name)
{
    m_player_name_entry_letters_pp = new Image *[28];

    if (clear_player_name) {
        cursor = 0;
        m_player_name[0] = 0;
    }

    for (int i = 0; i < 28; i++) {
        float u1;
        float v1;
        float u2;
        float v2;

        if (board_letters[i].tex_id_offset) {
            m_player_name_entry_letters_pp[i] = new Image("StandAloneTex\\Letters2", 1, -1);
        } else {
            m_player_name_entry_letters_pp[i] = new Image("StandAloneTex\\Letters", 1, -1);
        }

        Image *const letter_p = m_player_name_entry_letters_pp[i];    // our name

        m_player_name_entry_menu_p->add(letter_p);
        letter_p->set_id(board_letters[i].asiii);
        letter_p->set_flag(ITEM_NO_LAYOUT);
        letter_p->set_area(board_letters[i].x, board_letters[i].y, board_letters[i].w, board_letters[i].h);
        letter_p->set_colour(0x00FFFFFF);
        letter_p->set_focus_colour(0xFFFFFFFF);
        letter_p->set_colour_anim(4.0f, 4.0f);

        u1 = board_letters[i].u / 256.0f;
        v1 = board_letters[i].v / 256.0f;
        u2 = (board_letters[i].u + board_letters[i].w - 1.0f) / 256.0f;
        v2 = (board_letters[i].v + board_letters[i].h - 1.0f) / 256.0f;
        letter_p->set_image_override_uvs(u1, v1, u2, v2);
    }

    if (clear_player_name) {
        memset(m_player_name, 0, sizeof(m_player_name));
    }

    update_ouija_board_letters();
}

/*
================
FrontEndObject::update_ouija_board_letters

Circle ends the typing when the name has at least one letter: next comes the slot to save in
================
*/
void FrontEndObject::update_ouija_board_letters()
{
    m_flashing_label_p->show(true);

    if (input_mgr.debug_button_hit(BUTTON_CIRCLE)) {
        int space_count = 0;

        for (int i = 0; i < cursor; i++) {
            if (m_player_name[i] == ' ') {
                space_count++;
            }
        }

        if (cursor != 0 && space_count != cursor) {
            g_mci.execute(MCI_SET_NAME, m_player_name, NULL, NULL);
            delete_ouija_board_letters();
            set_state(FE_STATE_LOAD_GAME_MENU_INIT);
            set_just_loaded_game(false);
        }
    }
}

/*
================
FrontEndObject::on_quit_game_menu_action

The answer to "really quit?"
================
*/
void FrontEndObject::on_quit_game_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        switch (item_p->get_id()) {
        case FE_QUIT_GAME_MENU_ITEM_QUIT:
            set_paused(false);
            object_mgr.remove_object(g_frontend_p, __FILE__, 1755, 0);
            game.quit();
            break;

        case FE_QUIT_GAME_MENU_ITEM_CANCEL:
            g_frontend_p->m_menu_group_p->activate(g_frontend_p->m_level_select_p, true);
            g_frontend_p->m_level_select_p->get_level_select_menu()->set_focus(g_level_select_menu_old_focus_id);
            g_frontend_p->m_ethereal_background_p->hide(true);
            g_frontend_p->show_select_quit(true, true);
            break;
        }
    }
}

/*
================
FrontEndObject::on_mem_card_menu_action

Keeps the answer for the memory card and closes the menu
================
*/
void FrontEndObject::on_mem_card_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        g_frontend_p->m_mem_card_menu_selection = item_p->get_id();
        g_frontend_p->activate_mem_card_menu(NULL);
    }
}

/*
================
FrontEndObject::activate_mem_card_menu

Asks the player something about the memory card. NULL closes the menu, and the one before it comes back
================
*/
void FrontEndObject::activate_mem_card_menu(const char *menu_title_p)
{
    static Menu *s_old_menu_p = NULL;
    static bool s_start_label_visible;

    if (menu_title_p) {
        s_old_menu_p = (Menu *) m_menu_group_p->get_focus();
        s_start_label_visible = m_start_label_p->is_visible();
        m_menu_group_p->activate(m_mem_card_menu_p, true);
        m_mem_card_menu_title_label_p->set_text(RawText(menu_title_p));
        m_mem_card_menu_selection = FE_MEM_CARD_MENU_ITEM_NONE;
        m_start_label_p->hide(true);
    } else {
        m_menu_group_p->activate(s_old_menu_p, true);
        m_start_label_p->show(s_start_label_visible);
        s_old_menu_p = NULL;
    }
}
