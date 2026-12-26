// object.cpp -- what every object of a level can do: its name, its class at run time, its script

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "AppTimer.h"
#include "Object.h"

Runtimeinfo Object::m_classObject = { "Object", NULL };

/*
================
Runtimeinfo::is_derived_from

Whether this is the given class or one that is derived from it
================
*/
lbool Runtimeinfo::is_derived_from(const Runtimeinfo *runtime_info_p) const
{
    const Runtimeinfo *current_info_p = this;

    while (current_info_p) {
        if (current_info_p == runtime_info_p) {
            return 1;
        }
        current_info_p = current_info_p->m_base_class_p;
    }
    return 0;
}

/*
================
Object::Object
================
*/
Object::Object()
{
    set_name("EMPTY OBJECT");
    m_handle = NULL_OBJ_HANDLE;
    m_flags = OBJ_FLAG_NO_FLAGS;
    m_exec_freq = 0.0f;
    m_last_exec_time = 0.0f;
    m_last_exec_gameloop = 0;
    m_execute_priority = OBJ_EX_PRIORITY_LAST;
    m_script_handle = 0;
    m_object_table_slot = 0;
}

/*
================
Object::~Object
================
*/
Object::~Object()
{
}

/*
================
Object::get_runtime_info
================
*/
Runtimeinfo *Object::get_runtime_info() const
{
    return &m_classObject;
}

/*
================
Object::is_kind_of

Whether the object is of the given class or of one that is derived from it
================
*/
lbool Object::is_kind_of(const Runtimeinfo *runtime_info_p) const
{
    return get_runtime_info()->is_derived_from(runtime_info_p);
}

/*
================
Object::set_name

The name has to fit into m_name, 32 characters with its end: nothing here looks after that
================
*/
void Object::set_name(const char *name_p)
{
    strlen(name_p);     // the length is worked out, and nothing reads it
    strcpy(m_name, name_p);
}

/*
================
Object::display_debug_info

Writes the object's name, handle, class and flags to the screen. Derived classes add their own lines. Always returns 0
================
*/
int Object::display_debug_info()
{
    Runtimeinfo *info_p;

    dbg_text_set_tab_pos();
    dbg_text_set_colour(DBG_GREEN);
    dbg_printf("\"%s\":\n", get_name());
    dbg_text_set_colour(DBG_WHITE);
    dbg_text_set_tab_pos(64.0f);
    dbg_printf("handle = %d\n", get_handle());
    info_p = get_runtime_info();
    if (info_p && info_p->m_base_class_p && info_p->m_class_name_p) {
        dbg_printf("class  = %s --> %s\n", info_p->m_class_name_p, info_p->m_base_class_p->m_class_name_p);
    }
    dbg_printf("flags  = 0x%08x\n", m_flags);
    return 0;
}

/*
================
Object::attach_script

Gives the object the script that gets its messages, in place of the one that it had. Always returns true
================
*/
bool Object::attach_script(script_handle_t handle)
{
    if (!handle) {
        printf("Object::attach_script(): WARNING! No script to attach!");
    }
    if (script_mgr.script_exists(m_script_handle)) {
        printf("WARNING: Object %s already has script attached!", m_name);
    }
    m_script_handle = handle;
    return true;
}

/*
================
Object::detach_script

Always returns true
================
*/
bool Object::detach_script()
{
    m_script_handle = 0;
    return true;
}

/*
================
Object::get_frametime

How many frames the last one took, a whole number and at least 1
================
*/
float Object::get_frametime()
{
    float frametime = app_timer.get_frames_passed();      // our name

    if (frametime < 1.0f) {
        return 1.0f;
    }
    return (int) frametime;
}
