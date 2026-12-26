// ScriptMessage.cpp -- the messages that scripts, triggers and the game send each other

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
get_script_message_string

The name of a message, for debug output. MSG_GAME_Triggered and MSG_GAME_EnemyKilled are missing
================
*/
char *get_script_message_string(sm_type_e type)
{
    switch (type) {
    case MSG_Null:
        return "MSG_Null";

    case MSG_SYSTEM_Init:
        return "MSG_SYSTEM_Init";
    case MSG_SYSTEM_Execute:
        return "MSG_SYSTEM_Execute";
    case MSG_SYSTEM_Exit:
        return "MSG_SYSTEM_Exit";

    case MSG_GAME_Collide:
        return "MSG_GAME_Collide";

    case MSG_SCRIPT_TimeOut:
        return "MSG_SCRIPT_TimeOut";
    case MSG_SCRIPT_User1:
        return "MSG_SCRIPT_User1";
    case MSG_SCRIPT_User2:
        return "MSG_SCRIPT_User2";
    case MSG_SCRIPT_User3:
        return "MSG_SCRIPT_User3";
    case MSG_SCRIPT_User4:
        return "MSG_SCRIPT_User4";
    case MSG_SCRIPT_User5:
        return "MSG_SCRIPT_User5";
    }

    return "Unknown message type!!";
}
