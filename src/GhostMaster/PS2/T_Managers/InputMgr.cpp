// InputMgr.cpp -- the pad and the USB keyboard of the PlayStation 2

#include "library.h"
#include "functions.h"
#include "globals.h"
#include "BaseInputMgr.h"
#include "Vector.h"
#include "geom3d.h"
#include "AppTimer.h"

InputMgr input_mgr;
int system_input_handle = -1;

// The characters of the keyboard's codes, and GET_KEY_ values for some keys that have none
unsigned char usb_to_ascii[256] = {
    0, 0, 0, 0,
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
    '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    '\r', 0, GET_KEY_BACKSPACE, GET_KEY_TAB, ' ', '-', '_', 0, 0, 0, 0, '+', '*', 0, ',', '.', '/',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 203, 204, 0, 206, 207, 208, 209, 210
};

/*
================
InputMgr::init
================
*/
bool InputMgr::init(int max_clients)
{
    if (!BaseInputMgr::init(max_clients)) {
        return false;
    }
    init_joystick();
    init_keyboard();

    m_kb_time_to_max_move = 0.003f;
    m_kb_left_press_time = 0.0f;
    m_kb_right_press_time = 0.0f;
    m_kb_up_press_time = 0.0f;
    m_kb_down_press_time = 0.0f;

    return true;
}

/*
================
InputMgr::add_default_system_client

The game's own client, which hears of both. BUG: there is no return, so the result is whatever add_client left in the register.
================
*/
bool InputMgr::add_default_system_client()
{
    add_client(system_input_handle, ISTR_KEYBOARD | ISTR_JOYPAD);
}

/*
================
InputMgr::execute

Once each frame: reads both devices, and lets the pad shake as long as m_rumble has something left.
================
*/
bool InputMgr::execute()
{
    if (!BaseInputMgr::execute()) {
        return false;
    }
    get_joystick_state();
    get_keyboard_state();

    if (m_rumble > 0.0f) {
        PS2PAD *pad_p;

        m_rumble -= app_timer.get_frames_passed() * m_rumble_decay;

        pad_p = PS2CONTROLS_GetPad(0);

        if (m_rumble > 0.0f) {
            if (pad_p) {
                PS2PAD_SetActuator(pad_p, 0, (int) m_rumble != 0);      // the small motor is on or off
                PS2PAD_SetActuator(pad_p, 1, (int) m_rumble >> 8);      // the large one has a strength
                PS2PAD_DirectActuators(pad_p);
            }
        } else {
            m_rumble = 0.0f;

            if (pad_p) {
                PS2PAD_SetActuator(pad_p, 0, 0);
                PS2PAD_SetActuator(pad_p, 1, 0);
                PS2PAD_DirectActuators(pad_p);
            }
        }
    }

    return true;
}

/*
================
InputMgr::shutdown
================
*/
bool InputMgr::shutdown()
{
    if (!BaseInputMgr::shutdown()) {
        return false;
    }
    shutdown_keyboard();

    return true;
}

/*
================
InputMgr::init_joystick
================
*/
void InputMgr::init_joystick()
{
    PS2CONTROLS_Init();
}

/*
================
InputMgr::test_joystick_valid

Is there a pad? Only the first port is ever asked.
================
*/
lbool InputMgr::test_joystick_valid(int port)
{
    return PS2CONTROLS_GetPad(0) != NULL;
}

float dead_zone = 32.0f;                                  // so far from its centre a stick still counts as released

/*
================
InputMgr::get_joystick_state

The buttons, and both sticks from -1 to 1.
================
*/
void InputMgr::get_joystick_state()
{
    PS2PAD *pad_p;

    m_prev_joy_buttons = m_joy_buttons;

    PS2CONTROLS_Main();

    pad_p = PS2CONTROLS_GetPad(0);

    if (pad_p) {
        m_joy_buttons = ~pad_p->mButtonInfo.mDigitalButtons;          // the pad reports a pressed button as 0

        m_joy_pos_left.x = pad_p->mButtonInfo.mData.mDs2.mLeftAnalogX;
        m_joy_pos_left.y = pad_p->mButtonInfo.mData.mDs2.mLeftAnalogY;

        if (m_joy_pos_left.x > 128.0f - dead_zone && m_joy_pos_left.x < 128.0f + dead_zone) {
            m_joy_pos_left.x = 128.0f;
        }
        if (m_joy_pos_left.y > 128.0f - dead_zone && m_joy_pos_left.y < 128.0f + dead_zone) {
            m_joy_pos_left.y = 128.0f;
        }

        m_joy_pos_left.x -= 128.0f;
        m_joy_pos_left.y -= 128.0f;
        m_joy_pos_left.x /= 127.0f;
        m_joy_pos_left.y /= 127.0f;

        if (m_joy_pos_left.x > 1.0f) {
            m_joy_pos_left.x = 1.0f;
        }
        if (m_joy_pos_left.x < -1.0f) {
            m_joy_pos_left.x = -1.0f;
        }
        if (m_joy_pos_left.y > 1.0f) {
            m_joy_pos_left.y = 1.0f;
        }
        if (m_joy_pos_left.y < -1.0f) {
            m_joy_pos_left.y = -1.0f;
        }

        m_joy_pos_right.x = pad_p->mButtonInfo.mData.mDs2.mRightAnalogX;
        m_joy_pos_right.y = pad_p->mButtonInfo.mData.mDs2.mRightAnalogY;

        if (m_joy_pos_right.x > 128.0f - dead_zone && m_joy_pos_right.x < 128.0f + dead_zone) {
            m_joy_pos_right.x = 128.0f;
        }
        if (m_joy_pos_right.y > 128.0f - dead_zone && m_joy_pos_right.y < 128.0f + dead_zone) {
            m_joy_pos_right.y = 128.0f;
        }

        m_joy_pos_right.x -= 128.0f;
        m_joy_pos_right.y -= 128.0f;
        m_joy_pos_right.x /= 127.0f;
        m_joy_pos_right.y /= 127.0f;

        if (m_joy_pos_right.x > 1.0f) {
            m_joy_pos_right.x = 1.0f;
        }
        if (m_joy_pos_right.x < -1.0f) {
            m_joy_pos_right.x = -1.0f;
        }
        if (m_joy_pos_right.y > 1.0f) {
            m_joy_pos_right.y = 1.0f;
        }
        if (m_joy_pos_right.y < -1.0f) {
            m_joy_pos_right.y = -1.0f;
        }
    } else {
        m_joy_buttons = 0;
        m_joy_pos_left.x = m_joy_pos_left.y = m_joy_pos_right.x = m_joy_pos_right.y = 0.0f;
    }
}

/*
================
InputMgr::init_keyboard

Waits until the keyboard's module on the I/O processor answers.
================
*/
void InputMgr::init_keyboard()
{
    unsigned int i;

    memset(&m_info, 0, sizeof(m_info));
    memset(&m_location, 0, sizeof(m_location));
    memset(&m_kdata, 0, sizeof(m_kdata));

    while (1) {
        if (sceSifBindRpc(&m_cd_usb_keyboard, 0x80000211, 0) < 0) {
            printf("bind errr\n");
            while (1) {
            }
        }
        if (m_cd_usb_keyboard.serve) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
}

/*
================
InputMgr::shutdown_keyboard
================
*/
void InputMgr::shutdown_keyboard()
{
    memset(&m_info, 0, sizeof(m_info));
    memset(&m_location, 0, sizeof(m_location));
    memset(&m_kdata, 0, sizeof(m_kdata));
}

/*
================
InputMgr::key_down
================
*/
lbool InputMgr::key_down(int handle, int x)
{
    return get_key(handle) == x;
}

/*
================
InputMgr::key_hit

The same as key_down: a key that is held counts again and again.
================
*/
lbool InputMgr::key_hit(int handle, int x)
{
    return get_key(handle) == x;
}

/*
================
InputMgr::get_keyboard_state

m_info has the number of keyboards, then a byte for each that says whether it is connected.
================
*/
void InputMgr::get_keyboard_state()
{
    int i;

    if (get_info(m_info)) {
        return;
    }
    sync(0);

    for (i = 0; i < m_info[0]; i++) {
        if (m_info[i + 2] == 0) {
            continue;
        }
        if (read(i, m_kdata)) {
            continue;
        }
        sync(0);

        if (m_kdata[1] == 0) {
            continue;
        }
        if (get_location(i, m_location)) {
            continue;
        }
        sync(0);
    }
}

/*
================
InputMgr::vibrate_pad

Does nothing: set_rumble does it.
================
*/
void InputMgr::vibrate_pad(int vibrate)
{
}

/*
================
InputMgr::get_led
================
*/
int InputMgr::get_led()
{
    return m_kdata[0];
}

/*
================
InputMgr::get_key
================
*/
int InputMgr::get_key(int handle)
{
    return get_key(handle, NULL);
}

/*
================
InputMgr::get_key

The key that is pressed, 0 for none and for a client that doesn't listen to the keyboard. The first of the codes in m_kdata is that of a modifier key such as Shift:
it goes to *modifier_key_p, when the caller wants it.
================
*/
int InputMgr::get_key(int handle, int *modifier_key_p)
{
    int key;
    int i;

    if (!(m_input_clients_p[handle].input_streams & ISTR_KEYBOARD)) {
        return 0;
    }
    key = 0;
    if (modifier_key_p) {
        *modifier_key_p = 0;
    }
    for (i = 0; i < m_kdata[1]; i++) {
        if ((key = m_kdata[i + 2]) != 0) {
            if (i == 0) {
                if (modifier_key_p) {
                    *modifier_key_p = key;
                }
                key = 0;
            } else {
                break;
            }
        }
    }
    if (key >= 256) {
        key = 0;
    }
    return usb_to_ascii[key];
}

// ---------------------------------------------------------------- the calls of the keyboard's module. Each returns 0 when it worked

/*
================
InputMgr::get_info
================
*/
int InputMgr::get_info(u_char *m_info)
{
    int ret = sceSifCallRpc(&m_cd_usb_keyboard, 1, 1, &m_sdata, 32, m_info, 32, NULL, NULL);

    if (ret) {
        return ret;
    }
    return 0;
}

/*
================
InputMgr::read

The keys that are pressed on keyboard no.
================
*/
int InputMgr::read(u_int no, u_char *data)
{
    int ret;

    m_sdata[0] = no;
    ret = sceSifCallRpc(&m_cd_usb_keyboard, 2, 1, &m_sdata, 32, data, 32, NULL, NULL);

    if (ret) {
        return ret;
    }
    return 0;
}

/*
================
InputMgr::get_location

Where keyboard no is connected.
================
*/
int InputMgr::get_location(int no, u_char *location)
{
    int ret;

    m_sdata[0] = no;
    ret = sceSifCallRpc(&m_cd_usb_keyboard, 3, 1, &m_sdata, 32, location, 32, NULL, NULL);

    if (ret) {
        return ret;
    }
    return 0;
}

/*
================
InputMgr::sync

Mode 0 waits until the last call is done, mode 1 only says whether it is still running.
================
*/
int InputMgr::sync(int mode)
{
    int i;

    switch (mode) {
    case 0:
        i = 0;
        while (sceSifCheckStatRpc(&m_cd_usb_keyboard.rpcd)) {
            i++;
        }
        return 0;
    case 1:
        return sceSifCheckStatRpc(&m_cd_usb_keyboard.rpcd);
    }
    return -1;
}
