// ps2controls.cpp -- the two controllers of the PS2 together

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

int pad_initialised = 0;
static int sModuleIdPadman;
static int sNumPadsReady;
static ps2pad sPs2pads[2];
static unsigned long long sPadDmaBuffers[2][16];

/*
================
PS2CONTROLS_Init

Starts Sony's library and opens both ports. Both controllers shall be analog; the first one is kept from changing the mode by its button.
================
*/
int PS2CONTROLS_Init()
{
    if (scePadInit(0) != 1) {
        printf("PS2CTRLS: scePadInit Failed\n");
        return 0;
    }

    PS2PAD_Init(&sPs2pads[0], 0, 0, sPadDmaBuffers[0]);
    PS2PAD_Init(&sPs2pads[1], 1, 0, sPadDmaBuffers[1]);

    PS2PAD_SetInitialMode(&sPs2pads[0], 7, 3);
    PS2PAD_SetInitialMode(&sPs2pads[1], 7, 2);

    pad_initialised = 1;

    return 1;
}

/*
================
PS2CONTROLS_Main

Once a frame: reads both controllers and counts those that are ready.
================
*/
void PS2CONTROLS_Main()
{
    int i;    // our name

    if (!pad_initialised) {
        return;
    }

    sNumPadsReady = 0;

    for (i = 0; i < 2; i++) {
        PS2PAD_StateMachine(&sPs2pads[i]);

        if (PS2PAD_IsReady(&sPs2pads[i])) {
            sNumPadsReady++;
        }
    }
}

/*
================
PS2CONTROLS_Shutdown

Closes both ports and ends Sony's library. Returns 0 if that fails.
================
*/
int PS2CONTROLS_Shutdown()
{
    int i;    // our name

    printf("PS2CTRLS: Shutting down\n");

    for (i = 0; i < 2; i++) {
        PS2PAD_Shutdown(&sPs2pads[i]);
    }

    if (scePadEnd() != 1) {
        printf("PS2CTRLS: scePadEnd failed\n");
        return 0;
    }

    return 1;
}

/*
================
PS2CONTROLS_GetNumReady

Returns how many controllers were ready in the last frame.
================
*/
int PS2CONTROLS_GetNumReady()
{
    return sNumPadsReady;
}

/*
================
PS2CONTROLS_GetPad

Returns a controller, or NULL if it isn't ready.
================
*/
PS2PAD *PS2CONTROLS_GetPad(int id)
{
    if (id > 2) {    // BUG: there are only two, 0 and 1
        printf("PS2CTRLS: Controller ID %d is not valid\n", id);
        return NULL;
    }

    return PS2PAD_IsReady(&sPs2pads[id]) ? &sPs2pads[id] : NULL;
}
