// ps2pad.cpp -- one controller of the PS2. It is brought from one state to the next, because Sony's library needs some frames for each step:
// find out what it is, set the motors up, switch the pressure of the buttons on, and then it is ready

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

// What mType says
#define PAD_DIGITAL 2    // our name
#define PAD_DUALSHOCK 3    // our name
#define PAD_DUALSHOCK2 4    // our name
#define PAD_NEGCON 5    // our name
#define PAD_JOYSTICK 6    // our name
#define PAD_DUALSHOCK_NO_PRESSURE 7    // our name
#define PAD_UNKNOWN 8    // our name

static void PS2PAD_STATE_WAIT_ACTUATOR(PS2PAD *ps2pad);
static void PS2PAD_STATE_PRESSURE(PS2PAD *ps2pad);
static void PS2PAD_STATE_WAIT_PRESSURE(PS2PAD *ps2pad);
static void PS2PAD_STATE_READY(PS2PAD *ps2pad);

/*
================
PS2PAD_ControllerType

Asks for the mode the controller is in and returns what kind of controller that means.
================
*/
static int PS2PAD_ControllerType(PS2PAD *ps2pad)
{
    ps2pad->mOffset = scePadInfoMode(ps2pad->mPort, ps2pad->mSlot, InfoModeCurExOffs, 0);

    ps2pad->mModeId = scePadInfoMode(ps2pad->mPort, ps2pad->mSlot, InfoModeCurID, -1);

    if (ps2pad->mOffset == 2 && ps2pad->mModeId == 7 && ps2pad->mIsPressureSensitive != 1) {
        return PAD_DUALSHOCK_NO_PRESSURE;
    }

    switch (ps2pad->mModeId) {
        case 4:
            return PAD_DIGITAL;

        case 7:
            if (ps2pad->mIsPressureSensitive == 1) {
                return PAD_DUALSHOCK2;
            }
            return PAD_DUALSHOCK;

        case 2:
            return PAD_NEGCON;

        case 5:
            return PAD_JOYSTICK;
    }

    return PAD_UNKNOWN;
}

/*
================
PS2PAD_SetupActuators

Asks for the motors and says which byte of mActuatorDirect is for which one.
Returns 0 if there are none, 1 if the library is working on it, and -1 if it failed.
================
*/
static int PS2PAD_SetupActuators(PS2PAD *ps2pad)
{
    int ac;

    ps2pad->mUseActuators = 1;

    ps2pad->mNumActuators = scePadInfoAct(ps2pad->mPort, ps2pad->mSlot, -1, 0);

    memset(ps2pad->mActuatorAlignment, 0xFF, sizeof(ps2pad->mActuatorAlignment));
    memset(ps2pad->mActuatorDirect, 0, sizeof(ps2pad->mActuatorDirect));
    memset(ps2pad->mPrevActuatorDirect, 0, sizeof(ps2pad->mPrevActuatorDirect));

    if (ps2pad->mNumActuators == 0) {
        return 0;
    }

    for (ac = 0; ac < ps2pad->mNumActuators; ac++) {
        ps2pad->mActuators[ac].mFunction = scePadInfoAct(ps2pad->mPort, ps2pad->mSlot, ac, InfoActFunc);
        ps2pad->mActuators[ac].mSubFunction = scePadInfoAct(ps2pad->mPort, ps2pad->mSlot, ac, InfoActSub);
        ps2pad->mActuators[ac].mSize = scePadInfoAct(ps2pad->mPort, ps2pad->mSlot, ac, InfoActSize);
        ps2pad->mActuators[ac].mConsumption = scePadInfoAct(ps2pad->mPort, ps2pad->mSlot, ac, InfoActCurr);
        ps2pad->mActuatorAlignment[ac] = ac;
    }

    if (scePadSetActAlign(ps2pad->mPort, ps2pad->mSlot, ps2pad->mActuatorAlignment) == 1) {
        ps2pad->mCount = 512;
        return 1;
    }

    return -1;
}

/*
================
PS2PAD_STATE_NOTHING

The first state. Waits for a controller, switches it to the mode that is wanted, and sets its motors up in the next frame.
================
*/
static void PS2PAD_STATE_NOTHING(PS2PAD *ps2pad)
{
    int i;

    ps2pad->mIsPressureSensitive = 0;
    ps2pad->mUseActuators = 0;
    ps2pad->mNumActuators = 0;

    if (ps2pad->mConnectState == scePadStateStable || ps2pad->mConnectState == scePadStateFindCTP1) {
        if (!ps2pad->mIsInitialized) {
            ps2pad->mNumModes = scePadInfoMode(ps2pad->mPort, ps2pad->mSlot, InfoModeIdTable, -1);

            for (i = 0; i < ps2pad->mNumModes && i < 8; i++) {
                ps2pad->mModeTable[i] = scePadInfoMode(ps2pad->mPort, ps2pad->mSlot, InfoModeIdTable, i);
            }

            for (i = 0; i < ps2pad->mNumModes && i < 8; i++) {
                if ((ps2pad->mInitialLock == 3 || ps2pad->mModeId != ps2pad->mInitialMode) && ps2pad->mModeTable[i] == ps2pad->mInitialMode) {
                    PS2PAD_SetMainMode(ps2pad, i, ps2pad->mInitialLock);
                    break;
                }
            }

            ps2pad->mIsInitialized = 1;
        } else if (scePadInfoMode(ps2pad->mPort, ps2pad->mSlot, InfoModeCurExID, 1) == 0) {
            ps2pad->mFsmState = PS2PAD_STATE_PRESSURE;
        } else {
            switch (PS2PAD_SetupActuators(ps2pad)) {
                case 1:
                    ps2pad->mFsmState = PS2PAD_STATE_WAIT_ACTUATOR;
                    break;

                case 0:
                    ps2pad->mFsmState = PS2PAD_STATE_PRESSURE;
                    break;

                case -1:
                    ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
                    break;
            }
        }
    }
}

/*
================
PS2PAD_STATE_WAIT_ACTUATOR

Waits until the motors are set up; starts anew after 512 frames or an error.
================
*/
static void PS2PAD_STATE_WAIT_ACTUATOR(PS2PAD *ps2pad)
{
    int async_state;

    async_state = scePadGetReqState(ps2pad->mPort, ps2pad->mSlot);

    if (async_state == scePadReqStateComplete) {
        ps2pad->mFsmState = PS2PAD_STATE_PRESSURE;
    } else if (async_state != scePadReqStateBusy || --ps2pad->mCount <= 0) {
        ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
    }
}

/*
================
PS2PAD_STATE_PRESSURE

Switches the pressure of the buttons on, if the controller has that.
================
*/
static void PS2PAD_STATE_PRESSURE(PS2PAD *ps2pad)
{
    if (ps2pad->mConnectState == scePadStateStable || ps2pad->mConnectState == scePadStateFindCTP1) {
        ps2pad->mIsPressureSensitive = scePadInfoPressMode(ps2pad->mPort, ps2pad->mSlot);

        if (ps2pad->mIsPressureSensitive != 1) {
            ps2pad->mFsmState = PS2PAD_STATE_READY;
        } else if (scePadEnterPressMode(ps2pad->mPort, ps2pad->mSlot) == 1) {
            ps2pad->mCount = 512;
            ps2pad->mFsmState = PS2PAD_STATE_WAIT_PRESSURE;
        } else {
            ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
        }
    }
}

/*
================
PS2PAD_STATE_WAIT_PRESSURE

Waits until the pressure is switched on; starts anew after 512 frames or an error.
================
*/
static void PS2PAD_STATE_WAIT_PRESSURE(PS2PAD *ps2pad)
{
    int async_state;

    if (ps2pad->mConnectState == scePadStateError) {
        ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
        return;
    }

    async_state = scePadGetReqState(ps2pad->mPort, ps2pad->mSlot);

    if (async_state == scePadReqStateComplete) {
        if (ps2pad->mConnectState == scePadStateStable) {
            ps2pad->mFsmState = PS2PAD_STATE_READY;
        }
    } else if (async_state != scePadReqStateBusy || --ps2pad->mCount <= 0) {
        ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
    }
}

/*
================
PS2PAD_STATE_READY

The last state. Starts anew when the controller is gone, and marks what was read from it as useless.
================
*/
static void PS2PAD_STATE_READY(PS2PAD *ps2pad)
{
    if (ps2pad->mConnectState != scePadStateStable && ps2pad->mConnectState != scePadStateFindCTP1) {
        ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
        ps2pad->mButtonInfo.mTransStatus = 0xFF;
        ps2pad->mButtonInfo.mDataFormat = 0;
    }
}

/*
================
PS2PAD_Init

Opens the port. pad_dma_buf0 is where the library puts what comes from the controller.
================
*/
void PS2PAD_Init(PS2PAD *ps2pad, int port, int slot, u_long128 *pad_dma_buf0)
{
    if (scePadPortOpen(port, slot, pad_dma_buf0) != 1) {
        printf("PS2PAD: %d %d scePadPortOpen failed\n", port, slot);
    }

    ps2pad->mType = PAD_UNKNOWN;
    ps2pad->mPort = port;
    ps2pad->mSlot = slot;
    ps2pad->mConnectState = scePadStateDiscon;
    ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
    ps2pad->mNumActuators = 0;
    ps2pad->mIsPressureSensitive = 0;
    ps2pad->mCount = 512;
    ps2pad->mOffset = 0;
    ps2pad->mIsInitialized = 0;
    ps2pad->mInitialLock = 2;
    ps2pad->mInitialMode = 4;
    ps2pad->mUseActuators = 0;
}

/*
================
PS2PAD_Shutdown

Closes the port.
================
*/
void PS2PAD_Shutdown(PS2PAD *ps2pad)
{
    ps2pad->mType = PAD_UNKNOWN;
    ps2pad->mFsmState = PS2PAD_STATE_NOTHING;
    if (scePadPortClose(ps2pad->mPort, ps2pad->mSlot) != 1) {
        printf("PS2PAD: %d %d scePadPortClose failed\n", ps2pad->mPort, ps2pad->mSlot);
    }
}

/*
================
PS2PAD_StateMachine

Once a frame: reads the controller, finds out what it is, and does what its state says.
================
*/
void PS2PAD_StateMachine(PS2PAD *ps2pad)
{
    ps2pad->mConnectState = scePadGetState(ps2pad->mPort, ps2pad->mSlot);

    if (ps2pad->mConnectState == scePadStateStable || ps2pad->mConnectState == scePadStateFindCTP1) {
        if (scePadRead(ps2pad->mPort, ps2pad->mSlot, (unsigned char *) &ps2pad->mButtonInfo) == 0) {
            printf("PS2PAD: %d %d scePadRead failed - pad data is not valid\n", ps2pad->mPort, ps2pad->mSlot);
        }

        ps2pad->mType = PS2PAD_ControllerType(ps2pad);
    }

    if (ps2pad->mConnectState == scePadStateDiscon) {
        ps2pad->mIsInitialized = 0;
    }

    ps2pad->mFsmState(ps2pad);
}

/*
================
PS2PAD_SetActuator

Sets a motor: the small one, 0, is on or off; the big one, 1, has a strength up to 255.
================
*/
void PS2PAD_SetActuator(PS2PAD *ps2pad, int act_num, u_int value)
{
    if (act_num == 0 && value <= 1) {
        ps2pad->mActuatorDirect[0] = value;
    } else if (act_num == 1 && value <= 255) {
        ps2pad->mActuatorDirect[1] = value;
    }
}

/*
================
PS2PAD_DirectActuators

Sends the motors' values to the controller if they have changed.
================
*/
void PS2PAD_DirectActuators(PS2PAD *ps2pad)
{
    if (PS2PAD_IsReady(ps2pad) && ps2pad->mUseActuators == 1) {
        if (memcmp(ps2pad->mPrevActuatorDirect, ps2pad->mActuatorDirect, sizeof(ps2pad->mActuatorDirect)) != 0) {
            scePadSetActDirect(ps2pad->mPort, ps2pad->mSlot, ps2pad->mActuatorDirect);
            memcpy(ps2pad->mPrevActuatorDirect, ps2pad->mActuatorDirect, sizeof(ps2pad->mActuatorDirect));
        }
    }
}

/*
================
PS2PAD_SetMainMode

Asks for another mode; offset is its place in mModeTable, and lock 3 keeps the player from changing it. Returns 1 if the library has taken it.
================
*/
int PS2PAD_SetMainMode(PS2PAD *ps2pad, int offset, int lock)
{
    if (offset >= PS2PAD_GetNumModes(ps2pad)) {
        printf("PS2PAD: %d %d Mode is not available at specified offset\n", ps2pad->mPort, ps2pad->mSlot);
        return 0;
    }

    return scePadSetMainMode(ps2pad->mPort, ps2pad->mSlot, offset, lock) == 1;
}

/*
================
PS2PAD_GetNumModes

Returns how many modes the controller has.
================
*/
int PS2PAD_GetNumModes(PS2PAD *ps2pad)
{
    return scePadInfoMode(ps2pad->mPort, ps2pad->mSlot, InfoModeIdTable, -1);
}

/*
================
PS2PAD_SetInitialMode

Says which mode the controller gets when it is found.
================
*/
void PS2PAD_SetInitialMode(PS2PAD *ps2pad, int modeId, int lock)
{
    ps2pad->mInitialMode = modeId;
    ps2pad->mInitialLock = lock;
}

/*
================
PS2PAD_IsReady

Returns 1 if the controller can be read.
================
*/
int PS2PAD_IsReady(PS2PAD *ps2pad)
{
    return ps2pad->mFsmState == PS2PAD_STATE_READY;
}
