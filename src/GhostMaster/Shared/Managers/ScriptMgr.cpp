// ScriptMgr.cpp -- the scripts of a level and the messages between them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "List.h"
#include "ScriptObject.h"
#include "logging.h"

ScriptMgr script_mgr;

/*
================
ScriptMgr::init

At the start of the game. Always returns true
================
*/
bool ScriptMgr::init()
{
    m_info_table.reset();
    m_time = 0;
    return true;
}

/*
================
ScriptMgr::execute

Once in every frame: the messages that are due first, then a step of every script. Always returns true
================
*/
bool ScriptMgr::execute()
{
    process_delayed_messages();
    update_script_objects();
    m_time++;
    return true;
}

/*
================
ScriptMgr::shutdown

Nothing to do. Always returns true
================
*/
bool ScriptMgr::shutdown()
{
    return true;
}

/*
================
ScriptMgr::send_immediate_message

sender is 0 for the game itself. vector_p may be NULL: the place where something happened. Always returns true
================
*/
bool ScriptMgr::send_immediate_message(sm_type_e type, script_handle_t sender, script_handle_t receiver, Vec4 *vector_p)
{
    ScriptMessage msg;

    msg.m_type = type;
    msg.m_sender_handle = sender;
    msg.m_receiver_handle = receiver;
    msg.m_send_time = get_current_time();
    if (vector_p) {
        msg.m_hacked_vector = *vector_p;
    }
    route_message(&msg);
    return true;
}

/*
================
ScriptMgr::send_immediate_message

False when no script has this name
================
*/
bool ScriptMgr::send_immediate_message(sm_type_e type, script_handle_t sender, const char *receiver_name_p)
{
    ScriptObject *script_p;

    if (!receiver_name_p) {
        return false;
    }
    script_p = get_script_ptr_by_name(receiver_name_p);
    if (!script_p) {
        return false;
    }
    return send_immediate_message(type, sender, script_p->get_handle(), NULL);
}

/*
================
ScriptMgr::send_delayed_message

The message arrives after this many frames. Always returns true
================
*/
bool ScriptMgr::send_delayed_message(sm_type_e type, int delay, script_handle_t sender, script_handle_t receiver)
{
    ScriptMessage msg;

    msg.m_type = type;
    msg.m_sender_handle = sender;
    msg.m_receiver_handle = receiver;
    msg.m_send_time = get_current_time() + delay;
    route_message(&msg);
    return true;
}

/*
================
ScriptMgr::send_delayed_message

False when no script has this name
================
*/
bool ScriptMgr::send_delayed_message(sm_type_e type, int delay, script_handle_t sender, const char *receiver_name_p)
{
    ScriptObject *script_p;

    if (!receiver_name_p) {
        return false;
    }
    script_p = get_script_ptr_by_name(receiver_name_p);
    if (!script_p) {
        return false;
    }
    return send_delayed_message(type, delay, sender, script_p->get_handle());
}

/*
================
ScriptMgr::get_current_time

The number of frames since init()
================
*/
long ScriptMgr::get_current_time()
{
    return m_time;
}

/*
================
ScriptMgr::route_message

Gives the message to its receiver, or puts it into the list when its time hasn't come. A state that doesn't
want the message leaves it to the script's global state. Then the script changes its state as often as it asks for it.
BUG: returns nothing at the end, and false only when the message hasn't been given to anybody
================
*/
bool ScriptMgr::route_message(ScriptMessage *msg_p)
{
    int script_timeout = 0;
    ScriptObject *receiver_p;

    receiver_p = get_script_ptr(msg_p->m_receiver_handle);
    if (!receiver_p) {
        return false;
    }
    if (msg_p->m_send_time > get_current_time()) {
        add_delayed_message_to_list(msg_p);
        return false;
    }
    if (!receiver_p->process(msg_p, receiver_p->m_state)) {
        receiver_p->process(msg_p, 0);                          // STATE_GLOBAL, which each script declares for itself
    }
    while (receiver_p->m_force_state_change) {
        if (script_timeout >= 64) {
            SHUT_DOWN_WITH(309, "ScriptObject '%s' has a circular dependency!", receiver_p->m_name);
        }
        ScriptMessage temp_msg;

        temp_msg.m_sender_handle = receiver_p->m_handle;
        temp_msg.m_receiver_handle = receiver_p->m_handle;
        receiver_p->m_force_state_change = false;
        temp_msg.m_type = MSG_SYSTEM_Exit;
        receiver_p->process(&temp_msg, receiver_p->m_state);
        receiver_p->m_state = receiver_p->m_next_state;
        temp_msg.m_type = MSG_SYSTEM_Init;
        receiver_p->process(&temp_msg, receiver_p->m_state);
        script_timeout++;
    }
}

/*
================
ScriptMgr::add_delayed_message_to_list

Keeps a copy of the message, in the order of the times. Always returns true
================
*/
bool ScriptMgr::add_delayed_message_to_list(const ScriptMessage *msg_p)
{
    ScriptMessage *saved_msg_p;

    saved_msg_p = (ScriptMessage *) dbg_malloc(0, sizeof(ScriptMessage), 351, __FILE__, NULL);
    if (!saved_msg_p) {
        SHUT_DOWN("add_delayed_mesage_to_list: No memory left in script heap for delayed message!", 353);
    }
    *saved_msg_p = *msg_p;
    m_delayed_message_list.AddSorted(saved_msg_p, saved_msg_p->m_send_time);
    return true;
}

/*
================
ScriptMgr::process_delayed_messages

Gives out the messages whose time has come. The list is in the order of the times, so the first one that isn't due ends it
================
*/
bool ScriptMgr::process_delayed_messages()
{
    script_msg_list_node *node_p;
    script_msg_list_node *next_p;
    ScriptMessage *script_msg_p;
    int current_time = get_current_time();

    node_p = m_delayed_message_list.Head();
    while (!m_delayed_message_list.IsEnd(node_p)) {
        script_msg_p = node_p->Item;
        next_p = node_p->Next;
        if (script_msg_p->m_send_time <= current_time) {
            route_message(script_msg_p);
            m_delayed_message_list.RemoveItem(script_msg_p);
            dbg_free(script_msg_p);
        } else {
            break;
        }
        node_p = next_p;
    }
    return true;
}

/*
================
ScriptMgr::update_script_objects

Always returns true
================
*/
bool ScriptMgr::update_script_objects()
{
    script_list_node *node_p = m_script_list.Head();

    while (!m_script_list.IsEnd(node_p)) {
        node_p->Item->execute();
        node_p = node_p->Next;
    }
    return true;
}

/*
================
ScriptMgr::get_script_ptr

NULL when the script is gone
================
*/
ScriptObject *ScriptMgr::get_script_ptr(script_handle_t handle)
{
    return m_info_table.get_script_ptr(handle);
}

/*
================
ScriptMgr::get_script_ptr_by_name

Capitals and small letters are the same. NULL when there is none
================
*/
ScriptObject *ScriptMgr::get_script_ptr_by_name(const char *name_p)
{
    script_list_node *node_p = m_script_list.Head();
    ScriptObject *script_p;

    while (!m_script_list.IsEnd(node_p)) {
        script_p = node_p->Item;
        if (!strcasecmp(script_p->m_name, name_p)) {
            return script_p;
        }
        node_p = node_p->Next;
    }
    return NULL;
}

/*
================
ScriptMgr::add_script

Always returns true
================
*/
bool ScriptMgr::add_script(ScriptObject *script_p)
{
    m_info_table.add_script(script_p);
    m_script_list.AddToHead(script_p);
    return true;
}

/*
================
ScriptMgr::remove_script

BUG: the script stays in m_script_list and goes on running: only its handle is gone. Always returns true
================
*/
bool ScriptMgr::remove_script(script_handle_t handle)
{
    m_info_table.remove_script(handle);
    return true;
}

/*
================
ScriptMgr::display_script_list

For debugging: writes one script to the screen, or all when current_script is -1. Returns how many there are
================
*/
int ScriptMgr::display_script_list(int current_script)
{
    script_list_node *node_p;
    ScriptObject *script_p;
    char arse_text[256];
    int script_num = 0;

    if (current_script == -1) {
        sprintf(arse_text, "ALL SCRIPTS");
    } else {
        sprintf(arse_text, "SCRIPT: %d", current_script);
    }
    dbg_text_set_colour(DBG_RED);
    dbg_printf("        <<< SCRIPT LIST (%s) >>>\n\n\n", arse_text);
    node_p = m_script_list.Head();
    while (!m_script_list.IsEnd(node_p)) {
        script_p = node_p->Item;
        if ((current_script >= 0 && script_num == current_script) || current_script == -1) {
            script_p->display_debug_info();
        }
        node_p = node_p->Next;
        script_num++;
    }
    return script_num;
}

/*
================
ScriptObjectInfoTable::reset

Slot 0 stays free, so that no script has the handle 0
================
*/
void ScriptObjectInfoTable::reset()
{
    memset(m_object_table, 0, sizeof(m_object_table));
    m_num_scripts = 0;
    m_object_table[0].m_slot_use_count = 1;
    m_free_slot = 1;
}

/*
================
ScriptObjectInfoTable::get_script_ptr

A handle is the number of its slot, and above that how often the slot has been used: so the handle of a script
that is gone doesn't lead to the next one in its slot. NULL then
================
*/
ScriptObject *ScriptObjectInfoTable::get_script_ptr(script_handle_t handle)
{
    if (!handle) {
        return NULL;
    }
    if (m_object_table[handle & 0xFF].m_handle != handle) {
        return NULL;
    }
    return m_object_table[handle & 0xFF].m_script_object_p;
}

/*
================
ScriptObjectInfoTable::add_script

Gives the script its handle. Always returns true
================
*/
bool ScriptObjectInfoTable::add_script(ScriptObject *script_p)
{
    script_handle_t new_handle;

    new_handle = (m_object_table[m_free_slot].m_slot_use_count << 8) + m_free_slot;
    script_p->m_handle = new_handle;
    m_object_table[m_free_slot].m_script_object_p = script_p;
    m_object_table[m_free_slot].m_handle = new_handle;
    find_next_free_slot();
    return true;
}

/*
================
ScriptObjectInfoTable::find_next_free_slot

BUG: without end when all 256 slots are taken
================
*/
void ScriptObjectInfoTable::find_next_free_slot()
{
    do {
        m_free_slot++;
        if (m_free_slot == 256) {
            m_free_slot = 0;
        }
    } while (m_object_table[m_free_slot].m_handle);
}

/*
================
ScriptObjectInfoTable::remove_script

Marks the script as deleted and frees its slot. Always returns true, also when there is no such script
================
*/
bool ScriptObjectInfoTable::remove_script(script_handle_t handle)
{
    ulong slot;

    slot = handle & 0xFF;
    if (m_object_table[slot].m_handle == 0) {
        return true;
    }
    if (m_object_table[slot].m_script_object_p->m_delete) {
        return true;
    }
    m_object_table[slot].m_script_object_p->m_delete = true;
    m_object_table[slot].m_script_object_p = NULL;
    m_object_table[slot].m_handle = 0;
    m_object_table[slot].m_slot_use_count++;
    return true;
}

/*
================
ScriptMgr::script_exists
================
*/
bool ScriptMgr::script_exists(script_handle_t handle)
{
    return get_script_ptr(handle) != NULL;
}

/*
================
ScriptMgr::send_immediate_game_message_to_all_scripts

To every script that is active. Always returns true
================
*/
bool ScriptMgr::send_immediate_game_message_to_all_scripts(sm_type_e type)
{
    script_list_node *node_p;
    ScriptObject *script_p;

    // BUG: always false, because == comes before &. guess: the condition. The release only has the text and the room for it
    if (type & MSG_IS_GAME == 0) {
        SHUT_DOWN_WITH(780, "Trying to send non-GAME message to send_immediate_game_message_to_all_scripts!\nSending '%s'...",
                get_script_message_string(type));
    }
    node_p = m_script_list.Head();
    while (!m_script_list.IsEnd(node_p)) {
        script_p = node_p->Item;
        if (script_p->is_active()) {
            send_immediate_message(type, 0, script_p->get_handle(), NULL);
        }
        node_p = node_p->Next;
    }
    return true;
}

/*
================
ScriptMgr::get_script_name

NULL when there is no such script
================
*/
char *ScriptMgr::get_script_name(script_handle_t handle)
{
    ScriptObject *script_p;

    if (handle) {
        script_p = get_script_ptr(handle);
        if (script_p) {
            return script_p->m_name;
        }
    }
    return NULL;
}
