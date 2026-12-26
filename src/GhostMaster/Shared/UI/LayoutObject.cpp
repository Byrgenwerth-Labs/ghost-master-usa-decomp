// LayoutObject.cpp -- the root of the menus: the texts beside the buttons at the bottom of the screen, fading to black, and the pause

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Items/Item.h"
#include "ItemText.h"
#include "Animator.h"
#include "Vector.h"
#include "RenderMgr.h"
#include "LayoutObject.h"
#include "Object.h"
#include "objectmgr.h"
#include "List.h"
#include "MiniFindpath.h"

obj_handle LayoutObject::m_g_screen_fade_object_id = 0;
int LayoutObject::m_g_input_handle = -1;
LayoutObject *LayoutObject::m_g_root = NULL;
lbool game_paused = 0;
Runtimeinfo LayoutObject::m_classLayoutObject = { "LayoutObject", &Object::m_classObject };

/*
================
LayoutObject::get_runtime_info
================
*/
Runtimeinfo *LayoutObject::get_runtime_info() const
{
    return &m_classLayoutObject;
}

/*
================
LayoutObject::LayoutObject

Becomes the root of all menus, covers the whole screen, takes part in the input and creates the four texts beside the buttons:
"select" and "accept" at the left, "back" or "quit" and "cancel" at the right. They begin hidden
================
*/
LayoutObject::LayoutObject(LayoutMgr *layout_mgr_p) : Layout(layout_mgr_p)
{
    m_g_root = this;
    input_mgr.add_client(m_g_input_handle, 4);
    m_g_screen_fade_object_id = 0;
    game_paused = 0;
    set_pos(0.0f, 0.0f, 0.0f);
    set_area(0.0f, 0.0f, 640.0f, 480.0f);

    // the spaces leave room for the picture of the button
    sprintf(m_select_label_text, "%s         ", game_text.get("TEXT_ID_BUTTON_SELECT"));
    m_select_label_p = new Label(RawText(m_select_label_text), NULL);
    add(m_select_label_p);
    m_select_label_p->set_align_right();
    m_select_label_p->set_pos(0.0f, 420.0f, 0.0f);

    sprintf(m_back_label_text, "         %s", game_text.get("TEXT_ID_BUTTON_BACK"));
    sprintf(m_quit_label_text, "         %s", game_text.get("TEXT_ID_BUTTON_QUIT"));
    m_back_quit_label_p = new Label(RawText(m_back_label_text), NULL);
    add(m_back_quit_label_p);
    m_back_quit_label_p->set_align_left();
    m_back_quit_label_p->set_pos(0.0f, 420.0f, 0.0f);

    sprintf(m_accept_label_text, "%s         ", game_text.get("TEXT_ID_BUTTON_ACCEPT"));
    m_accept_label_p = new Label(RawText(m_accept_label_text), NULL);
    add(m_accept_label_p);
    m_accept_label_p->set_align_right();
    m_accept_label_p->set_pos(0.0f, 420.0f, 0.0f);

    sprintf(m_cancel_label_text, "         %s", game_text.get("TEXT_ID_BUTTON_CANCEL"));
    m_cancel_label_p = new Label(RawText(m_cancel_label_text), NULL);
    add(m_cancel_label_p);
    m_cancel_label_p->set_align_left();
    m_cancel_label_p->set_pos(0.0f, 420.0f, 0.0f);

    remove_focus();
    show_select_back(false, false);
}

/*
================
LayoutObject::~LayoutObject

Ends the pause and a fade that still runs
================
*/
LayoutObject::~LayoutObject()
{
    input_mgr.remove_client(m_g_input_handle);
    if (m_g_screen_fade_object_id != 0) {
        object_mgr.remove_object(m_g_screen_fade_object_id, __FILE__, 132, 0);
    }
    game_paused = 0;
}

/*
================
LayoutObject::render
================
*/
void LayoutObject::render()
{
    set_client_pos(get_pos());
    Layout::display();
}

/*
================
LayoutObject::execute

Lets the menus think. When the fade that start_screen_fade_out began is over, nothing is drawn any more and the state that it
was given begins
================
*/
void LayoutObject::execute()
{
    Layout::process();
    if (m_g_screen_fade_object_id != 0) {
        if (!object_mgr.get_object_ptr(m_g_screen_fade_object_id)) {
            m_g_screen_fade_object_id = 0;
            render_mgr.disable_drawing();
            on_screen_fade_finished();
            if (m_state_after_fade != 0x7FFFFFFF) {
                set_state(m_state_after_fade);
            }
        }
    }
}

/*
================
LayoutObject::on_screen_fade_finished

For the derived classes. Does nothing here
================
*/
void LayoutObject::on_screen_fade_finished()
{
}

/*
================
LayoutObject::start_screen_fade_out

Fades the screen to black within a second. Then the menus take the state state_after_fade, or keep theirs when it is 0x7FFFFFFF
================
*/
void LayoutObject::start_screen_fade_out(int state_after_fade)
{
    ScreenFadeObject *screen_fade_p;

    screen_fade_p = new ScreenFadeObject;
    screen_fade_p->set_name("ScreenFade");
    object_mgr.add_object(screen_fade_p);
    screen_fade_p->init(1.0f, 0.0f, 1.0f, 0, 0, 0, true);
    m_g_screen_fade_object_id = screen_fade_p->get_handle();
    m_state_after_fade = state_after_fade;
}

/*
================
LayoutObject::set_paused

Stops the objects of the level or lets them go on. While they stand still only the menus get the input
================
*/
void LayoutObject::set_paused(bool flag)
{
    game_paused = flag;
    object_mgr.set_paused(game_paused);
    if (flag) {
        input_mgr.set_client_exclusive(get_input_handle());
    } else {
        input_mgr.set_client_normal(get_input_handle());
    }
}

/*
================
LayoutObject::show_select_back

Shows "select" and "back" at the bottom of the screen, or hides them. Hides the other texts there
================
*/
void LayoutObject::show_select_back(bool show_select, bool show_back)
{
    m_select_label_p->show(show_select);
    m_back_quit_label_p->show(show_back);
    m_back_quit_label_p->set_text(RawText(m_back_label_text));
    m_accept_label_p->hide(true);
    m_cancel_label_p->hide(true);
}

/*
================
LayoutObject::show_select_quit

The same with "quit" in place of "back"
================
*/
void LayoutObject::show_select_quit(bool show_select, bool show_quit)
{
    show_select_back(show_select, show_quit);
    m_back_quit_label_p->set_text(RawText(m_quit_label_text));
}

/*
================
LayoutObject::show_accept_cancel

Shows "accept" and "cancel", or hides them. Hides the other texts there
================
*/
void LayoutObject::show_accept_cancel(bool show_accept, bool show_cancel)
{
    m_accept_label_p->show(show_accept);
    m_cancel_label_p->show(show_cancel);
    m_select_label_p->hide(true);
    m_back_quit_label_p->hide(true);
}
