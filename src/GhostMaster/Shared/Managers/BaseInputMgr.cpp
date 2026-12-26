// BaseInputMgr.cpp -- the part of the input that is the same on every machine: who hears of the controller, and what is pressed. A client is a part of
// the game that has asked for the input; while one of them is exclusive, the others hear nothing of the devices that it listens to

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "BaseInputMgr.h"

/*
================
BaseInputMgr::init

Nothing pressed, no vibration, no clients.
================
*/
bool BaseInputMgr::init(int max_clients)
{
    m_joy_pos_left.set(0.0f, 0.0f);
    m_joy_pos_right.set(0.0f, 0.0f);

    m_joy_buttons = 0;
    m_prev_joy_buttons = 0;

    m_rumble = 0.0f;
    m_rumble_decay = 1.0f;

    m_max_clients = max_clients;
    m_exclusive_client_handle = -1;
    m_input_clients_p = new input_client_handle_s[max_clients];
    memset(m_input_clients_p, 0, max_clients * sizeof(input_client_handle_s));

    return true;
}

/*
================
BaseInputMgr::execute

Nothing to do here; InputMgr reads the devices.
================
*/
bool BaseInputMgr::execute()
{
    return true;
}

/*
================
BaseInputMgr::shutdown

Gives the list of the clients back. It came from new[], but goes with delete.
================
*/
bool BaseInputMgr::shutdown()
{
    delete m_input_clients_p;
    return true;
}

/*
================
BaseInputMgr::add_client

Adds a client that wants to hear of the devices in input_streams (ISTR_...). handle gets its number, or stays as it is if the list is full.
================
*/
void BaseInputMgr::add_client(int &handle, int input_streams)
{
    for (int i = 0; i < m_max_clients; i++) {
        if (!m_input_clients_p[i].used) {
            handle = i;
            m_input_clients_p[i].used = 1;
            m_input_clients_p[i].input_streams = input_streams;
            return;
        }
    }
}

/*
================
BaseInputMgr::remove_client

Removes a client. If it was exclusive, the others hear of the input again.
================
*/
void BaseInputMgr::remove_client(int &handle)
{
    if (m_input_clients_p[handle].used) {
        if (handle == m_exclusive_client_handle) {
            set_client_normal(handle);
        }

        m_input_clients_p[handle].used = 0;
        m_input_clients_p[handle].input_streams = ISTR_NONE;
    }
}

/*
================
BaseInputMgr::set_client_exclusive

From now on only this client hears of its devices.
================
*/
void BaseInputMgr::set_client_exclusive(int handle)
{
    m_exclusive_client_handle = handle;
}

/*
================
BaseInputMgr::set_client_normal

Ends that, if it is this client that was exclusive.
================
*/
void BaseInputMgr::set_client_normal(int handle)
{
    if (handle == m_exclusive_client_handle) {
        m_exclusive_client_handle = -1;
    }
}

/*
================
BaseInputMgr::is_client

Is this the number of a client?
================
*/
lbool BaseInputMgr::is_client(int handle)
{
    return handle != -1 && handle < m_max_clients && m_input_clients_p[handle].used;
}

/*
================
BaseInputMgr::button_down

Is one of these buttons (BUTTON_...) down? Only for a client that listens to the controller.
================
*/
lbool BaseInputMgr::button_down(int handle, int button_flags)
{
    if (m_joy_buttons & button_flags) {
        if (m_exclusive_client_handle != -1 && (m_input_clients_p[m_exclusive_client_handle].input_streams & ISTR_JOYPAD)) {
            return handle == m_exclusive_client_handle;
        }

        if (m_input_clients_p[handle].input_streams & ISTR_JOYPAD) {
            return 1;
        }
    }

    return 0;
}

/*
================
BaseInputMgr::buttons_down

Are exactly these buttons down, and no others?
================
*/
lbool BaseInputMgr::buttons_down(int handle, int button_flags)
{
    if (m_joy_buttons == button_flags) {
        if (m_exclusive_client_handle != -1 && (m_input_clients_p[m_exclusive_client_handle].input_streams & ISTR_JOYPAD)) {
            return handle == m_exclusive_client_handle;
        }

        if (m_input_clients_p[handle].input_streams & ISTR_JOYPAD) {
            return 1;
        }
    }

    return 0;
}

/*
================
BaseInputMgr::button_hit_with_anolog

As button_hit, but the left stick counts as the four direction buttons, too. They stay set in m_joy_buttons for everybody.
================
*/
lbool BaseInputMgr::button_hit_with_anolog(int handle, int button_flags)
{
    Vec2 joy;

    get_joy_pos_left(handle, joy);

    if (joy.x != 0.0f || joy.y != 0.0f) {
        if (joy.y < -0.5f) {
            m_joy_buttons |= BUTTON_UP;
        }
        if (joy.y > 0.5f) {
            m_joy_buttons |= BUTTON_DOWN;
        }
        if (joy.x > 0.5f) {
            m_joy_buttons |= BUTTON_RIGHT;
        }
        if (joy.x < -0.5f) {
            m_joy_buttons |= BUTTON_LEFT;
        }
    }

    if (!(m_prev_joy_buttons & button_flags) && (m_joy_buttons & button_flags)) {
        if (m_exclusive_client_handle != -1 && (m_input_clients_p[m_exclusive_client_handle].input_streams & ISTR_JOYPAD)) {
            return handle == m_exclusive_client_handle;
        }

        if (m_input_clients_p[handle].input_streams & ISTR_JOYPAD) {
            return 1;
        }
    }

    return 0;
}

/*
================
BaseInputMgr::button_hit

Has one of these buttons been pressed in this frame?
================
*/
lbool BaseInputMgr::button_hit(int handle, int button_flags)
{
    if (!(m_prev_joy_buttons & button_flags) && (m_joy_buttons & button_flags)) {
        if (m_exclusive_client_handle != -1 && (m_input_clients_p[m_exclusive_client_handle].input_streams & ISTR_JOYPAD)) {
            return handle == m_exclusive_client_handle;
        }

        if (m_input_clients_p[handle].input_streams & ISTR_JOYPAD) {
            return 1;
        }
    }

    return 0;
}

/*
================
BaseInputMgr::debug_button_hit

As button_hit, for the programmers: without a client.
================
*/
lbool BaseInputMgr::debug_button_hit(int button_flags)
{
    if (!(m_prev_joy_buttons & button_flags) && (m_joy_buttons & button_flags)) {
        return 1;
    }

    return 0;
}

/*
================
BaseInputMgr::debug_button_down

As button_down, for the programmers: without a client.
================
*/
lbool BaseInputMgr::debug_button_down(int button_flags)
{
    return (m_joy_buttons & button_flags) != 0;
}

/*
================
BaseInputMgr::repeatable_button_down_with_analog

Returns which of these buttons are down; the left stick counts as the four direction buttons.
================
*/
int BaseInputMgr::repeatable_button_down_with_analog(int handle, int button_flags)
{
    Vec2 joy;
    int joy_buttons;

    get_joy_pos_left(handle, joy);

    joy_buttons = m_joy_buttons;
    if (joy.x != 0.0f || joy.y != 0.0f) {
        if (joy.y < -0.5f) {
            joy_buttons |= BUTTON_UP;
        }
        if (joy.y > 0.5f) {
            joy_buttons |= BUTTON_DOWN;
        }
        if (joy.x > 0.5f) {
            joy_buttons |= BUTTON_RIGHT;
        }
        if (joy.x < -0.5f) {
            joy_buttons |= BUTTON_LEFT;
        }
    }

    return joy_buttons & button_flags;
}

/*
================
BaseInputMgr::get_joy_pos_left

Where the left stick stands, from -1 to 1; the middle for a client that doesn't hear of the controller.
================
*/
void BaseInputMgr::get_joy_pos_left(int handle, Vec2 &pos)
{
    if (m_exclusive_client_handle != -1 && (m_input_clients_p[m_exclusive_client_handle].input_streams & ISTR_JOYPAD)) {
        if (handle == m_exclusive_client_handle) {
            pos = m_joy_pos_left;
            return;
        } else {
            pos.set(0.0f, 0.0f);
            return;
        }
    }

    if (m_input_clients_p[handle].input_streams & ISTR_JOYPAD) {
        pos = m_joy_pos_left;
        return;
    }

    pos.set(0.0f, 0.0f);
}

/*
================
BaseInputMgr::get_joy_pos_right

Where the right stick stands, from -1 to 1; the middle for a client that doesn't hear of the controller.
================
*/
void BaseInputMgr::get_joy_pos_right(int handle, Vec2 &pos)
{
    if (m_exclusive_client_handle != -1 && (m_input_clients_p[m_exclusive_client_handle].input_streams & ISTR_JOYPAD)) {
        if (handle == m_exclusive_client_handle) {
            pos = m_joy_pos_right;
            return;
        } else {
            pos.set(0.0f, 0.0f);
            return;
        }
    }

    if (m_input_clients_p[handle].input_streams & ISTR_JOYPAD) {
        pos = m_joy_pos_right;
        return;
    }

    pos.set(0.0f, 0.0f);
}

/*
================
BaseInputMgr::free_all_clients

Removes all clients.
================
*/
lbool BaseInputMgr::free_all_clients()
{
    for (int i = 0; i < m_max_clients; i++) {
        m_input_clients_p[i].used = 0;
        m_input_clients_p[i].input_streams = ISTR_NONE;
    }

    return 1;
}
