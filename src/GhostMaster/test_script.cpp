// test_script.cpp -- a script for tests: somebody appears where the script is triggered, as long as there are less than four enemies

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "ScriptObject.h"
#include "ScriptMessage.h"

enum script_state_e {
    STATE_GLOBAL,
    Begin,
    End,
    WaitToTrigger
};

/*
================
TestScriptObject::get_debug_state_string
================
*/
char *TestScriptObject::get_debug_state_string()
{
    switch (get_state()) {
    case STATE_GLOBAL:
        return "GLOBAL";
    case Begin:
        return "Begin";
    case End:
        return "End";
    case WaitToTrigger:
        return "WaitToTrigger";
    }
    return "Unknown state!";
}

/*
================
TestScriptObject::process

Each state gets MSG_SYSTEM_Init first. Returns whether the state knows the message
================
*/
bool TestScriptObject::process(ScriptMessage *msg_p, ulong state)
{
    set_last_message_type(msg_p->m_type);

    switch (state) {
    case STATE_GLOBAL:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            set_state(Begin);
            return true;
        case MSG_SYSTEM_Execute:
            return true;
        case MSG_SYSTEM_Exit:
            return true;
        }
        break;
    case Begin:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            return true;
        case MSG_GAME_Triggered:
            m_vector = msg_p->get_vector();
            if (num_enemies_less_than(4)) {
                create_fx_script("TeleportAITest", m_vector);
                set_state(End);
            } else {
                set_state(WaitToTrigger);
            }
            return true;
        }
        break;
    case WaitToTrigger:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            send_delayed_message_to_self(MSG_SCRIPT_TimeOut, 100);
            return true;
        case MSG_SCRIPT_TimeOut:
            if (num_enemies_less_than(4)) {
                create_fx_script("TeleportAITest", m_vector);
                set_state(End);
            } else {
                send_delayed_message_to_self(MSG_SCRIPT_TimeOut, 100);
            }
            return true;
        }
        break;
    case End:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            return true;
        case MSG_SCRIPT_TimeOut:
            return true;
        }
        break;
    }
    // BUG: no value for a message that the state doesn't know
}
