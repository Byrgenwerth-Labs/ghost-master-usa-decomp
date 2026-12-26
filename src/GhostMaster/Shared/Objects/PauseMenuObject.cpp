// PauseMenuObject.cpp -- the menus over a level: pause, current objective, quit, level lost, and the way back to the town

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
#include "Label.h"
#include "Image.h"
#include "Menu.h"
#include "LayoutMgr.h"
#include "LayoutObject.h"
#include "AppTimer.h"
#include "List.h"
#include "Item.h"
#include "LevelSelect.h"
#include "Panel.h"
#include "game.h"
#include "Object.h"
#include "ItemText.h"
#include "PauseMenuObject.h"

PauseMenuObject *PauseMenuObject::m_g_pause_menu_p = NULL;
bool PauseMenuObject::m_g_debounce_kludge = false;
Runtimeinfo PauseMenuObject::m_classPauseMenuObject = { "PauseMenuObject", &LayoutObject::m_classLayoutObject };
int PauseMenuObject::m_g_level_select_menu_old_focus_id;

/*
================
PauseMenuObject::get_runtime_info
================
*/
Runtimeinfo *PauseMenuObject::get_runtime_info() const
{
    return &m_classPauseMenuObject;
}

/*
================
PauseMenuObject::PauseMenuObject

There is only one: another that is still there is removed
================
*/
PauseMenuObject::PauseMenuObject() : LayoutObject(NULL)
{
    if (m_g_pause_menu_p) {
        printf("ERROR: Pause Menu Objected Previously Not Freed!\n");
        object_mgr.remove_object(m_g_pause_menu_p, __FILE__, 86, 0);
        m_g_pause_menu_p = NULL;
    }

    m_g_pause_menu_p = this;
    set_obj_flag(OBJ_FLAG_NOT_PAUSABLE);
}

/*
================
PauseMenuObject::~PauseMenuObject
================
*/
PauseMenuObject::~PauseMenuObject()
{
    m_g_pause_menu_p = NULL;

    cheat_mgr.clear_layout_object();
    cheat_mgr.clear_menu_group();
}

/*
================
PauseMenuObject::init

Builds all the menus and hides them. The titles of the menu of a lost level are labels of their own, of which one is shown
================
*/
lbool PauseMenuObject::init(pm_state_e initial_state)
{
    set_state(initial_state);
    m_level_just_been_quit = false;

    m_ethereal_background_p = new Image("StandAloneTex\\Blue_bg", 1, -1);
    m_ethereal_background_p->set_flag(ITEM_BEHIND | IMAGE_WAVY);
    add(m_ethereal_background_p);

    m_menu_group_p = new Layout(NULL);
    add(m_menu_group_p);
    m_menu_group_p->set_flag(ITEM_NO_LAYOUT);
    m_menu_group_p->set_area(get_pos(), get_area_size());

    m_pause_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_pause_menu_p);
    m_pause_menu_p->add_action_listener(on_pause_menu_action, NULL);

    Vec3 size(640.0f, 480.0f, 0.0f);
    Label *label_p;

    m_pause_menu_p->set_area_size(size);
    m_pause_menu_p->set_area_start((640.0f - size.x) * 0.5f, (448.0f - size.y) * 0.5f - 0.0f);
    m_pause_menu_p->get_layout_manager()->set_pos(0.0f, 142.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_TITLE", NULL);
    label_p->set_flag(ITEM_NO_FOCUS);
    label_p->set_flash(true);
    label_p->set_scale(1.25f);
    m_pause_menu_p->add(label_p);
    m_pause_menu_p->add(-1, RawText(""))->set_flag(ITEM_NO_FOCUS);
    m_pause_menu_p->remove_focus();
    m_pause_menu_p->add(PM_PAUSE_MENU_ITEM_RESUME, "TEXT_ID_PAUSE_MENU_RESUME_GAME");
    m_pause_menu_p->add(PM_PAUSE_MENU_ITEM_CURRENT_OBJECTIVE, "TEXT_ID_PAUSE_MENU_CURRENT_OBJECTIVE");
    m_pause_menu_p->add(PM_PAUSE_MENU_ITEM_QUIT_LEVEL, "TEXT_ID_PAUSE_MENU_QUIT_LEVEL");
    m_pause_menu_p->add(PM_PAUSE_MENU_ITEM_QUIT_GAME, "TEXT_ID_PAUSE_MENU_QUIT_GAME");
    m_ethereal_background_p->set_area_size(m_pause_menu_p->get_area_size());
    m_ethereal_background_p->set_area_start(m_pause_menu_p->get_pos() + Vec3(0.0f, 20.0f, 0.0f));

    m_current_objective_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_current_objective_menu_p);
    m_current_objective_menu_p->clear_select_sfx();
    m_current_objective_menu_p->set_area(get_pos(), get_area_size());
    m_current_objective_menu_p->get_layout_manager()->set_pos(0.0f, 240.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_PRESS_B_BUTTON", NULL);
    label_p->set_flash(true);
    m_current_objective_menu_p->add(label_p);

    m_quit_level_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_quit_level_menu_p);
    m_quit_level_menu_p->add_action_listener(on_quit_level_or_game_menu_action, NULL);
    m_quit_level_menu_p->set_area(get_pos(), get_area_size());
    m_quit_level_menu_p->get_layout_manager()->set_pos(0.0f, 190.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_QUIT_LEVEL_CONFIRM", NULL);
    label_p->set_flag(ITEM_NO_FOCUS);
    label_p->set_flash(true);
    m_quit_level_menu_p->add(label_p);
    m_quit_level_menu_p->add(PM_QUIT_LEVEL_MENU_ITEM_QUIT, "TEXT_ID_PAUSE_MENU_YES");
    m_quit_level_menu_p->add(PM_QUIT_LEVEL_MENU_ITEM_CANCEL, "TEXT_ID_PAUSE_MENU_NO");
    m_quit_level_menu_p->add(PM_QUIT_LEVEL_MENU_ITEM_RETRY, "TEXT_ID_PAUSE_MENU_RETRY");
    m_quit_level_menu_p->set_default_focus(PM_QUIT_LEVEL_MENU_ITEM_CANCEL);

    m_quit_game_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_quit_game_menu_p);
    m_quit_game_menu_p->add_action_listener(on_quit_level_or_game_menu_action, NULL);
    m_quit_game_menu_p->set_area(get_pos(), get_area_size());
    m_quit_game_menu_p->get_layout_manager()->set_pos(0.0f, 190.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_QUIT_GAME_CONFIRM", NULL);
    label_p->set_flag(ITEM_NO_FOCUS);
    label_p->set_flash(true);
    m_quit_game_menu_p->add(label_p);
    m_quit_game_menu_p->add(PM_QUIT_GAME_MENU_ITEM_QUIT, "TEXT_ID_PAUSE_MENU_YES");
    m_quit_game_menu_p->add(PM_QUIT_GAME_MENU_ITEM_CANCEL, "TEXT_ID_PAUSE_MENU_NO");
    m_quit_game_menu_p->set_default_focus(PM_QUIT_GAME_MENU_ITEM_CANCEL);

    m_quit_game_from_level_select_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_quit_game_from_level_select_menu_p);
    m_quit_game_from_level_select_menu_p->add_action_listener(on_quit_level_or_game_menu_action, NULL);
    m_quit_game_from_level_select_menu_p->set_area(get_pos(), get_area_size());
    m_quit_game_from_level_select_menu_p->get_layout_manager()->set_pos(0.0f, 190.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_QUIT_GAME_CONFIRM", NULL);
    label_p->set_flag(ITEM_NO_FOCUS);
    label_p->set_flash(true);
    m_quit_game_from_level_select_menu_p->add(label_p);
    m_quit_game_from_level_select_menu_p->add(PM_QUIT_GAME_MENU_ITEM_QUIT, "TEXT_ID_PAUSE_MENU_YES");
    m_quit_game_from_level_select_menu_p->add(PM_QUIT_GAME_MENU_ITEM_CANCEL, "TEXT_ID_PAUSE_MENU_NO");
    m_quit_game_from_level_select_menu_p->set_default_focus(PM_QUIT_GAME_MENU_ITEM_CANCEL);

    m_level_failed_menu_p = new Menu(new GridLayoutMgr(), true);
    m_menu_group_p->add(m_level_failed_menu_p);
    m_level_failed_menu_p->add_action_listener(on_quit_level_or_game_menu_action, NULL);
    m_level_failed_menu_p->set_area(get_pos(), get_area_size());
    m_level_failed_menu_p->get_layout_manager()->set_pos(0.0f, 190.0f, 0.0f);
    label_p = new Label("TEXT_ID_PAUSE_MENU_PLAY_LEVEL_AGAIN", NULL);
    label_p->set_flag(ITEM_NO_FOCUS);
    label_p->set_flash(true);
    m_level_failed_menu_p->add(label_p);
    m_level_failed_menu_p->add(PM_QUIT_LEVEL_MENU_ITEM_QUIT, "TEXT_ID_PAUSE_MENU_QUIT");
    m_level_failed_menu_p->add(PM_QUIT_LEVEL_MENU_ITEM_RETRY, "TEXT_ID_PAUSE_MENU_RETRY");
    m_level_failed_menu_p->set_default_focus(PM_QUIT_LEVEL_MENU_ITEM_RETRY);

    for (int i = 0; i < sizeof(m_level_failed_labels_p) / sizeof(m_level_failed_labels_p[0]); i++) {
        static char *label_text[3] = {
            "TEXT_ID_PAUSE_MENU_LEVEL_FAILED", "TEXT_ID_PAUSE_MENU_LEVEL_FAILED_OUT_OF_TIME",
            "TEXT_ID_PAUSE_MENU_LEVEL_FAILED_VITAL_MORTAL_SCARED_AWAY"
        };

        label_p = new Label(label_text[i], NULL);
        add(label_p);
        m_level_failed_labels_p[i] = label_p;
        label_p->set_flag(ITEM_OWN_PLACE);
        label_p->set_flash(true);
        label_p->set_align_centre();
        label_p->set_scale(1.25f);
        label_p->set_pos(0.0f, 110.0f, 0.0f);
    }
    show_level_failure_title(-1);

    m_menu_group_p->deactivate_all();
    m_ethereal_background_p->hide(true);
    m_level_select_p = NULL;

    cheat_mgr.set_layout_object(this);
    cheat_mgr.set_menu_group(m_menu_group_p);
    return true;
}

/*
================
PauseMenuObject::show_level_failure_title

Shows one of the titles of the menu of a lost level, or none for -1
================
*/
void PauseMenuObject::show_level_failure_title(int title_index)
{
    for (int i = 0; i < sizeof(m_level_failed_labels_p) / sizeof(m_level_failed_labels_p[0]); i++) {
        m_level_failed_labels_p[i]->show(i == title_index);
    }
}

/*
================
PauseMenuObject::execute

While the game is paused the buttons go on with the game, or back from a menu to the one before it. Then the state decides: the
..._INIT states open a menu and go on to the state that waits in it
================
*/
void PauseMenuObject::execute()
{
    LayoutObject::execute();

    if (get_state() == PM_STATE_PAUSE_ON) {
        if (get_button_hit(BUTTON_START)) {
            if (m_pause_menu_p->is_enabled()) {
                on_pause_menu_item_selected_resume(NULL);
                m_g_debounce_kludge = true;
            }
        }

        if (get_button_hit(BUTTON_TRIANGLE)) {
            if (!m_pause_menu_p->is_enabled()) {
                if (m_current_objective_menu_p->is_enabled()) {
                    sound_mgr.play_sfx(SFX_UI_SELECT);
                } else {
                    sound_mgr.play_sfx(SFX_UI_ILLEGAL);
                }
                m_menu_group_p->activate(m_pause_menu_p, true);
                m_ethereal_background_p->show(true);
                show_select_back(true, false);
                m_show_objective = false;
            } else {
                on_pause_menu_item_selected_resume(NULL);
            }
        }

        if (g_panel_p) {
            if (m_show_objective) {
                g_panel_p->display_last_box_text();
                g_panel_p->set_box_text_pause(99999.0f);
                g_text_box_when_paused = true;
            } else {
                g_panel_p->set_box_text(NULL);
                g_text_box_when_paused = false;
            }
        }
    } else if (get_state() == PM_STATE_LEVEL_SELECT) {
        if (get_button_hit(BUTTON_TRIANGLE)) {
            if (m_level_select_p->is_enabled()) {
                m_level_select_p->remove_focus();

                Item *focus_item_p = m_level_select_p->get_level_select_menu()->get_focus();    // our name

                m_g_level_select_menu_old_focus_id = focus_item_p ? focus_item_p->get_id() : -1;
                m_level_select_p->get_level_select_menu()->remove_focus();
                m_level_select_p->get_level_select_menu()->activate(NULL, true);
                deactivate(m_level_select_p);
                m_ethereal_background_p->show(true);
                show_select_back(true, true);
                m_menu_group_p->activate(m_quit_game_from_level_select_menu_p, true);
            } else {
                m_menu_group_p->activate(m_level_select_p, true);
                m_level_select_p->get_level_select_menu()->set_focus(m_g_level_select_menu_old_focus_id);
                m_ethereal_background_p->hide(true);
                show_select_quit(true, true);
            }
        }
    }

    switch (get_state()) {
    case PM_STATE_PAUSE_ON:
        break;

    case PM_STATE_PAUSE_OFF:
        // Pulling out the controller pauses the game, too
        if (get_button_hit(BUTTON_START) || (game.is_running() && !input_mgr.test_joystick_valid(0))) {
            if (!m_g_debounce_kludge) {
                sound_mgr.pause_speech_stream();
                set_paused(true);
                set_state(PM_STATE_PAUSE_ON);
                m_menu_group_p->activate(m_pause_menu_p, true);
                m_ethereal_background_p->show(true);
                show_select_back(true, false);

                m_old_box_text_p = g_panel_p->m_box_text_p;
                m_old_text_box_displayed_duration = app_timer.get_total_time() - g_panel_p->m_box_text_pause_start_time;
                m_old_box_text_pause_duration = g_panel_p->m_box_text_pause_duration;
                m_old_select_panel_mode = select_panel_mode;
                select_panel_mode = PS_OFF;
                m_show_objective = false;
            }
        }
        m_g_debounce_kludge = false;
        break;

    case PM_STATE_LEVEL_FAILED_INIT:
    case PM_STATE_LEVEL_FAILED_OUT_OF_TIME_INIT:
    case PM_STATE_LEVEL_FAILED_VITAL_MORTAL_SCARED_AWAY_INIT:
        show_level_failure_title(get_state() - PM_STATE_LEVEL_FAILED_INIT);
        sound_mgr.pause_speech_stream();
        set_paused(true);
        set_state(PM_STATE_LEVEL_FAILED);
        m_menu_group_p->activate(m_level_failed_menu_p, true);
        m_ethereal_background_p->show(true);
        show_select_back(true, false);
        break;

    case PM_STATE_LEVEL_FAILED:
        break;

    case PM_STATE_LEVEL_SELECT_INIT:
        game.set_game_running(false);
        setup_loading_icon();
        current_floor = 1;
        m_level_select_p = new LevelSelect(-1, false, m_level_just_been_quit);
        m_level_just_been_quit = false;
        m_level_select_p->add_action_listener(on_level_select_action, NULL);
        m_menu_group_p->deactivate_all();
        m_ethereal_background_p->hide(true);
        add(m_level_select_p);
        show_select_quit(true, true);
        set_state(PM_STATE_LEVEL_SELECT);
        kill_loading_icon();
        break;

    case PM_STATE_LEVEL_SELECT:
        break;

    case PM_STATE_LEVEL_SELECT_DESTROY:
        remove(m_level_select_p);
        m_level_select_p = NULL;
        m_loading_loop = 16;
        set_state(PM_STATE_SHOW_LOADING);
        break;

    case PM_STATE_SHOW_LOADING:
        if (m_loading_loop <= 0) {
            sound_mgr.stop_music_stream(false);
            game.start_new_game();
            object_mgr.remove_object(this, __FILE__, 493, 0);
        } else {
            m_loading_loop--;
        }
        break;
    }
}

/*
================
PauseMenuObject::shutdown

Does nothing
================
*/
void PauseMenuObject::shutdown()
{
}

/*
================
PauseMenuObject::render
================
*/
void PauseMenuObject::render()
{
    LayoutObject::render();
}

/*
================
PauseMenuObject::on_pause_menu_action

Opens the menu behind the chosen item of the pause menu
================
*/
void PauseMenuObject::on_pause_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        switch (item_p->get_id()) {
        case PM_PAUSE_MENU_ITEM_RESUME:
            m_g_pause_menu_p->on_pause_menu_item_selected_resume(item_p);
            break;
        case PM_PAUSE_MENU_ITEM_CURRENT_OBJECTIVE:
            m_g_pause_menu_p->m_menu_group_p->activate(m_g_pause_menu_p->m_current_objective_menu_p, true);
            m_g_pause_menu_p->m_ethereal_background_p->hide(true);
            m_g_pause_menu_p->show_select_back(false, false);
            m_g_pause_menu_p->m_show_objective = true;
            break;
        case PM_PAUSE_MENU_ITEM_QUIT_LEVEL:
            m_g_pause_menu_p->m_menu_group_p->activate(m_g_pause_menu_p->m_quit_level_menu_p, true);
            m_g_pause_menu_p->show_select_back(true, true);
            break;
        case PM_PAUSE_MENU_ITEM_QUIT_GAME:
            m_g_pause_menu_p->m_menu_group_p->activate(m_g_pause_menu_p->m_quit_game_menu_p, true);
            m_g_pause_menu_p->show_select_back(true, true);
            break;
        }
        m_g_debounce_kludge = true;
    }
}

/*
================
PauseMenuObject::on_pause_menu_item_selected_resume

Goes on with the game. The panel and its text box get back what they had before the pause
================
*/
void PauseMenuObject::on_pause_menu_item_selected_resume(Item *item_p)
{
    sound_mgr.pause_speech_stream();
    set_state(PM_STATE_PAUSE_OFF);
    set_paused(false);
    m_menu_group_p->deactivate_all();
    m_ethereal_background_p->hide(true);
    m_g_pause_menu_p->show_select_back(false, false);
    select_panel_mode = m_old_select_panel_mode;
    g_panel_p->m_box_text_p = m_old_box_text_p;
    g_panel_p->m_box_text_pause_duration = m_old_box_text_pause_duration;
    g_panel_p->m_box_text_pause_start_time = app_timer.get_total_time() - m_old_text_box_displayed_duration;
}

/*
================
PauseMenuObject::on_quit_level_or_game_menu_action

The answer to "really quit?" and to "play the level again?"
================
*/
void PauseMenuObject::on_quit_level_or_game_menu_action(Item *item_p, int action)
{
    if (action == 0) {
        if (m_g_debounce_kludge) {
            m_g_debounce_kludge = false;
            return;
        }

        switch (item_p->get_id()) {
        case PM_QUIT_LEVEL_MENU_ITEM_QUIT:
            m_g_pause_menu_p->on_quit_level_menu_item_selected_quit(item_p);
            break;

        case PM_QUIT_GAME_MENU_ITEM_QUIT:
            m_g_pause_menu_p->on_quit_game_menu_item_selected_quit(item_p);
            break;

        case PM_QUIT_LEVEL_MENU_ITEM_CANCEL:
        case PM_QUIT_GAME_MENU_ITEM_CANCEL:
            if (m_g_pause_menu_p->get_state() == PM_STATE_LEVEL_SELECT) {
                m_g_pause_menu_p->m_menu_group_p->activate(m_g_pause_menu_p->m_level_select_p, true);
                m_g_pause_menu_p->m_level_select_p->get_level_select_menu()->set_focus(m_g_level_select_menu_old_focus_id);
                m_g_pause_menu_p->m_ethereal_background_p->hide(true);
                m_g_pause_menu_p->show_select_quit(true, true);
            } else {
                m_g_pause_menu_p->m_menu_group_p->activate(m_g_pause_menu_p->m_pause_menu_p, true);
            }
            break;

        case PM_QUIT_LEVEL_MENU_ITEM_RETRY:
        case PM_QUIT_GAME_MENU_ITEM_RETRY:
            g_panel_p->m_active = false;
            set_paused(false);
            object_mgr.remove_object(m_g_pause_menu_p, __FILE__, 656, 0);
            game.retry_level();
            break;
        }
    }
}

/*
================
PauseMenuObject::on_quit_level_menu_item_selected_quit
================
*/
void PauseMenuObject::on_quit_level_menu_item_selected_quit(Item *item_p)
{
    set_paused(false);
    object_mgr.remove_object(this, __FILE__, 667, 0);
    game.quit_level();
}

/*
================
PauseMenuObject::on_quit_game_menu_item_selected_quit
================
*/
void PauseMenuObject::on_quit_game_menu_item_selected_quit(Item *item_p)
{
    set_paused(false);
    object_mgr.remove_object(this, __FILE__, 675, 0);
    game.quit();
}

/*
================
PauseMenuObject::on_level_select_action

Fades the town out when a level has been chosen there
================
*/
void PauseMenuObject::on_level_select_action(Item *item_p, int action)
{
    if (action == 0) {
        level_e level_number = (level_e) (int) item_p->get_user_data();     // our name

        if (level_number != LEVEL_ERROR) {
            game.set_level_number(level_number);
            m_g_pause_menu_p->start_screen_fade_out(PM_STATE_LEVEL_SELECT_DESTROY);
            m_g_pause_menu_p->show_select_back(false, false);
        }
    }
}
