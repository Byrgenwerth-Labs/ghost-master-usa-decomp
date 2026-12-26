// InputMgr.cpp -- examples for tools/rules.c: planted violations in a file that was compiled without optimisation, and in what C++ adds

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
InputMgr::shutdown_keyboard
================
*/
void InputMgr::shutdown_keyboard(void)    //! R35
{
    asm("nop");    //! R18 match
    memset(&this->m_info, 0, sizeof(m_info));    //! R35
}

/*
================
InputMgr::test_joystick_valid
================
*/
lbool InputMgr::test_joystick_valid(int port)    //! R15
{
    struct PS2PAD *pad_p = PS2CONTROLS_GetPad(0);    //! R7

    if (pad_p) {    //! R17 match
        // nothing under this test in the release
    }
    return pad_p != NULL;
}
