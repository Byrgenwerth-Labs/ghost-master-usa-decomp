// InputMgr.cpp -- example for match: an object whose class has only the constructor that the compiler makes. Its record stands in front of that constructor
// in the original as well as here, and that says nothing about a value: no VALUE line
#include "library.h"
#include "functions.h"
#include "globals.h"

InputMgr input_mgr;
int system_input_handle = -1;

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
