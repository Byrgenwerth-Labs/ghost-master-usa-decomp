// TestCutsceneScriptObject.cpp -- a script for tests: brings an enemy to one of five places, and the next one when that one is dead

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "ScriptObject.h"
#include "ScriptMessage.h"

enum script_state_e {
    STATE_GLOBAL,
    CreateEnemyAtRandomPos,
    CreatePortalAtRandomPos,
    WaitForEnemyKilled,
    WaitForABit
};

/*
================
TestCutsceneScriptObject::get_debug_state_string
================
*/
char *TestCutsceneScriptObject::get_debug_state_string()
{
    switch (get_state()) {
    case STATE_GLOBAL:
        return "GLOBAL";
    case CreateEnemyAtRandomPos:
        return "CreateEnemyAtRandomPos";
    case CreatePortalAtRandomPos:
        return "CreatePortalAtRandomPos";
    case WaitForEnemyKilled:
        return "WaitForEnemyKilled";
    case WaitForABit:
        return "WaitForABit";
    }
    return "Unknown state!";
}

Vec4 pos1(805.0f, 19.0f, 323.0f);
Vec4 pos2(814.0f, 19.0f, -101.0f);
Vec4 pos3(1235.0f, 19.0f, -112.0f);
Vec4 pos4(1254.0f, 19.0f, 311.0f);
Vec4 pos5(1017.0f, 27.0f, 106.0f);

Vec4 *enemy_pos_list_p[] = { &pos1, &pos2, &pos3, &pos4, &pos5 };

/*
================
TestCutsceneScriptObject::process

Each state gets MSG_SYSTEM_Init first. Returns whether the state knows the message
================
*/
bool TestCutsceneScriptObject::process(ScriptMessage *msg_p, ulong state)
{
    set_last_message_type(msg_p->m_type);

    switch (state) {
    case STATE_GLOBAL:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            set_state(CreatePortalAtRandomPos);
            return true;
        case MSG_SYSTEM_Execute:
            return true;
        case MSG_SYSTEM_Exit:
            return true;
        }
        break;
    case CreatePortalAtRandomPos:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init: {
            int i = rand() % (sizeof(enemy_pos_list_p) / sizeof(enemy_pos_list_p[0]));    // our name

            pos_p = enemy_pos_list_p[i];

            Vec4 pos = *pos_p;

            pos.y += 50.0f;
            run_psys_effect("portaljack2", pos);
            send_delayed_message_to_self(MSG_SCRIPT_TimeOut, 65);
            return true;
        }
        case MSG_SCRIPT_TimeOut:
            set_state(CreateEnemyAtRandomPos);
            return true;
        }
        break;
    case CreateEnemyAtRandomPos:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            create_demo_redcap(*pos_p);
            set_state(WaitForEnemyKilled);
            return true;
        }
        break;
    case WaitForEnemyKilled:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            return true;
        case MSG_GAME_EnemyKilled:
            set_state(WaitForABit);
            return true;
        }
        break;
    case WaitForABit:
        switch (msg_p->m_type) {
        case MSG_SYSTEM_Init:
            send_delayed_message_to_self(MSG_SCRIPT_TimeOut, 100);
            return true;
        case MSG_SCRIPT_TimeOut:
            set_state(CreatePortalAtRandomPos);
            return true;
        }
        break;
    }
    // BUG: no value for a message that the state doesn't know
}
